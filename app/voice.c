/* SPDX-License-Identifier: MPL-2.0 */
/* PERILCROSSER's voice (PLAN M4a and decision 46): eight two-operator voices, one envelope and one brightness each,
 * summed through a soft-knee limiter. M1-M3 had a single voice - the last key won - so a chord could not be heard, and
 * the left hand's progressions (M5) would have been silent. M4a gave it the eight voices and kept the tone; the tone
 * was then tuned so that a struck key sounds struck rather than switched on - no sample, and no more arithmetic than
 * the four lines below cost (M4a's second pass; the owner's bar is "a practice sound with some piano in it, not an
 * instrument to play a recital on", because when he really practises the digital piano is the sound):
 *
 * - the modulator runs with the carrier (1.0006 of it, not twice it), so the partials are the *harmonic* series a
 *   string has, not the odd-only ladder a 2:1 modulator leaves - which is why the old tone read as reedy;
 * - the brightness has its own envelope, falling faster than the level (real strings lose their upper partials first),
 *   and it settles at a small residual index instead of a bare sine;
 * - the amplitude's decay is the note's own: a bass string rings longer than a treble one;
 * - every strike carries a short, low-passed noise of its own - the hammer - which is gone in 50 ms.
 *
 * The velocity moves the level and nothing else: the panel's keys have no velocity, the aim is the hand's geography
 * rather than dynamics, and a knob that costs a multiplication a voice buys nothing here.
 *
 * Three rules hold this file together:
 *
 * 1. app_render runs in the audio interrupt and must run from RAM, never from the flash (base/device/app.ld: code in
 *    .ram_text is copied there at boot, and build.py refuses a .ram_text that calls out of itself). The whole render -
 *    the ring's drain, the voices, the table's lookups - is in this file, and every helper it uses is always_inline.
 * 2. The UI is the only writer of the note events, the interrupt the only reader: a single-producer ring of sixteen
 *    events, published with a compiler barrier. The interrupt therefore never touches the drill, and the drill's judge
 *    (which reads the MIDI queue and the keys) never runs in the interrupt (the stage review's finding, PLAN §8.6).
 * 3. The sine is a table, because fm_sinf's polynomial twice a voice and sixteen times a sample does not fit eight
 *    voices. 256 points with a straight line between them leave at most 7.5e-5 of full scale, -82 dB against the
 *    mixer's ceiling: no ear finds it, and no spectrum check of this firmware can see it. */
#include "fastmath.h"
#include "app.h"
#ifdef PLAT_HOST
#include <stdio.h>
#endif
#include "voice.h"

#define TAB_N 256                              /* the sine's points in one turn; tab[0] repeats at tab[TAB_N] */
#define A_VOICE 0.22f                          /* a voice's peak at full velocity: the monophonic tone's own */
#define LEVEL_RATE 0.003f                      /* ~7 ms: a key does not click */
#define LEVEL_EPS 1.0e-4f                      /* below this, a released voice is free */
#define MOD_RATIO 1.0006f                      /* the modulator with the carrier, a hair sharp: the partials are the
                                                * string's harmonic series, stretched by 0.06 % an order */
#define IDX_HIT 1.9f                           /* the index at the strike: bright, not buzzy */
#define IDX_TAIL 0.22f                         /* what the brightness settles at: a held note is not a bare sine */
#define BRIGHT_DECAY 0.9996f                   /* the brightness's own decay, ~57 ms: upper partials go first */
#define AMP_TAU 1.1f                           /* the level's time constant at middle C, in seconds: it halves an
                                                * octave up (see voice_on's decay), as a string's does */
#define HIT_LEVEL 0.06f                        /* the hammer's knock, against a voice's 0.22 */
#define HIT_DECAY 0.9990f                      /* ~10 ms a step down: gone in 50 ms, a knock and not a hiss */
#define HAMMER_CUT 0.35f                       /* the hammer's noise through a one-pole low pass (~2.5 kHz) */
#define LIMIT_T 0.70f                          /* under this the mix is the signal itself: a triad never reaches it */
#define LIMIT_C 0.90f                          /* the knee's ceiling: under the 24-bit full scale, with room */
#define QN 16                                  /* the note ring: sixteen events between two blocks (5.8 ms) */

#define BARRIER() __asm__ volatile("" ::: "memory")   /* the empty compiler barrier: no instruction (base's rule) */
#define RAMFN __attribute__((section(".ram_text"), noinline, used))
#define INLINE static __attribute__((always_inline)) inline

typedef struct {
    float phase, mod_phase;                    /* in turns: one turn is one cycle */
    float inc, inc2;                           /* the carrier's step a sample, and the modulator's */
    float env, dec;                            /* the level's envelope, and this note's own decay rate */
    float bright;                              /* the brightness, falling to its residual index */
    float hit, lp;                             /* the hammer's knock, and its own low pass */
    float level, target;                       /* the smoothed level, and where it is going */
    uint32_t age, seed;                        /* when it was struck (the oldest is stolen), and its noise */
    uint8_t note;                              /* the MIDI note it plays (a voice is held while its target is above 0) */
} voice_t;

static voice_t vox[VOICE_MAX];
static float tab[TAB_N + 1];                   /* .bss, filled at boot: the audio code reads no flash at all */
static uint32_t age_now;
static float gain_now;                         /* MASTER's smoothing, carried from block to block */

/* The ring: the UI writes, the interrupt reads. An event carries the generation it was written in, and a mute bumps
 * the generation, so a note queued in the same frame as GLO dies with it instead of sounding after the silence (the
 * indices stay monotonic either way: only the producer writes qh, only the interrupt writes qt). A full ring drops
 * its event - sixteen events in 5.8 ms is more fingers than the FM-1 has keys. */
typedef struct { float inc, inc2, target, dec; uint32_t gen; uint8_t kind, note; } ev_t;
enum { EV_ON, EV_OFF };
static ev_t q[QN];
static volatile uint8_t qh, qt;
static volatile uint32_t gen;                  /* bumped by a mute: the events of the old generation are dropped */
static volatile int32_t last_note = -1;        /* what the host asks for: the note struck last */
static volatile float click_env;               /* the metronome's tick, set by the UI, played in the interrupt */
static float click_hz = 70.0f, click_phase;
static uint16_t dropped;                        /* events the ring was too full to take: a counter, so the host can see
                                                 * that it never happens in play (the note is lost if it does) */
/* (the hammer's noise is each strike's own: eight keys struck together knock eight times, not once eight times as
 * loud - the shift register and its low pass live in the voice) */

/* sin(2 pi x), the table with a straight line between its points, for x from -8 to +8: the offset keeps u positive,
 * so the fraction is never negative and the line is always drawn forwards from its own point (a negative fraction
 * would extrapolate past an extremum, where the error is eight times the interpolation's). The sine has a whole turn a
 * period, so eight of them change nothing; every caller here is inside [-2.3, 3.3] (a phase and a modulator's index). */
INLINE float tab_sin(float x)
{
    float u = (x + 8.0f) * (float)TAB_N;
    int32_t i = (int32_t)u;
    float f = u - (float)i;
    i &= TAB_N - 1;
    return tab[i] + (tab[i + 1] - tab[i]) * f;
}

void voice_init(void)
{
    int i;
    for (i = 0; i <= TAB_N; i++)
        tab[i] = fm_sin_turns((float)i * (1.0f / (float)TAB_N));
    for (i = 0; i < VOICE_MAX; i++) {
        vox[i].note = 0;
        vox[i].phase = vox[i].mod_phase = 0.0f;
        vox[i].inc = vox[i].inc2 = 0.0f;
        vox[i].env = vox[i].dec = 1.0f;
        vox[i].bright = 1.0f;
        vox[i].hit = vox[i].lp = 0.0f;
        vox[i].level = vox[i].target = 0.0f;
        vox[i].age = vox[i].seed = 0;
    }
    qh = qt = 0;
    gen = 0;
    dropped = 0;
    last_note = -1;
    click_env = 0.0f;
    click_phase = 0.0f;
    gain_now = 0.0f;
}

void voice_on(int note, int velocity)
{
    uint8_t h = qh;
    ev_t *e;
    float hz, v;
    if ((uint8_t)(h - qt) >= QN) {
        dropped++;
        return;
    }
    v = (float)(velocity < 0 ? 0 : velocity > 127 ? 127 : velocity) * (1.0f / 127.0f);
    hz = 440.0f * fm_exp2f(((float)note - 69.0f) * (1.0f / 12.0f));
    e = &q[h & (QN - 1)];
    /* the pitch and the strike, here and not in the interrupt: an exponent a key, out of the audio's way */
    e->inc = hz * (1.0f / 44100.0f);
    e->inc2 = e->inc * MOD_RATIO;
    e->target = A_VOICE * v;
    e->dec = fm_exp2f(-1.137e-7f * hz);        /* AMP_TAU at middle C, halving an octave up: 2^-1.137e-7 * hz */
    e->gen = gen;
    e->kind = EV_ON;
    e->note = (uint8_t)note;
    last_note = note;
    BARRIER();                                 /* the event before the index that publishes it */
    qh = (uint8_t)(h + 1);
}

void voice_off(int note)
{
    uint8_t h = qh;
    ev_t *e;
    if (last_note == note)
        last_note = -1;
    if ((uint8_t)(h - qt) >= QN)
        return;
    e = &q[h & (QN - 1)];
    e->inc = e->inc2 = e->target = e->dec = 0.0f;
    e->gen = gen;
    e->kind = EV_OFF;
    e->note = (uint8_t)note;
    BARRIER();
    qh = (uint8_t)(h + 1);
}

/* every voice down at once, and every event already queued made harmless: GLO's mute must take a held note away at
 * once, not let the ring put it back. A field written here is one aligned store, so the interrupt reads a voice at
 * one end of the change or the other. */
static void silence(int now)
{
    int i;
    gen++;                                     /* (from the producer's side: the events of the old generation die) */
    BARRIER();
    for (i = 0; i < VOICE_MAX; i++) {
        vox[i].target = 0.0f;
        if (now) {
            vox[i].level = 0.0f;
            vox[i].env = 0.0f;
        }
    }
    click_env = 0.0f;
    last_note = -1;
}

void voice_all_off(void) { silence(0); }       /* released but not cut: the level ramps down as a key's does */
void voice_panic(void)   { silence(1); }       /* gone now: the flash is about to be rewritten */

void voice_beat(float level, float hz)
{
    click_hz = hz;
    click_env = level;
}

#ifdef PLAT_HOST
int voice_count(void)
{
    int i, n = 0;
    for (i = 0; i < VOICE_MAX; i++)
        if (vox[i].target > 0.0f)
            n++;
    return n;
}

void voice_notes(int *out, int max)
{
    int i, n = 0;
    for (i = 0; i < VOICE_MAX; i++)
        if (vox[i].target > 0.0f) {
            int j = n++;
            while (j > 0 && out[j - 1] > (int)vox[i].note) {   /* ascending, so a test can name a chord */
                out[j] = out[j - 1];
                j--;
            }
            out[j] = vox[i].note;
        }
    while (n < max)
        out[n++] = -1;
}

int32_t voice_last_note(void) { return last_note; }
int voice_dropped(void) { return (int)dropped; }
#endif


/* the ring, drained inside the interrupt: which voice a note takes, and what happens to the one it takes it from */
INLINE void drain(void)
{
    while (qt != qh) {
        const ev_t *e = &q[qt & (QN - 1)];
        uint8_t note = e->note;
        uint32_t g = gen;
        int i;
        if (e->gen == g) {                     /* (an event from before a mute is dropped here) */
            if (e->kind == EV_ON) {
                voice_t *v = 0, *let_go = 0, *oldest = 0;
                for (i = 0; i < VOICE_MAX; i++) {
                    voice_t *c = &vox[i];
                    if (c->note == note && c->target > 0.0f) {     /* the same key again: it strikes itself */
                        v = c;
                        break;
                    }
                    if (c->target > 0.0f) {
                        if (!oldest || c->age < oldest->age)
                            oldest = c;
                    } else if (c->level < LEVEL_EPS) {
                        if (!v)
                            v = c;                                 /* free: taken at once */
                    } else if (!let_go || c->age < let_go->age)
                        let_go = c;                                /* let go, still ramping down */
                }
                if (!v)
                    v = let_go ? let_go : oldest;                  /* nothing free: the oldest goes */
                v->note = note;
                v->inc = e->inc;
                v->inc2 = e->inc2;
                v->target = e->target;
                v->dec = e->dec;
                v->env = 1.0f;                                     /* struck: the brightness and the level resume */
                v->bright = 1.0f;
                v->hit = HIT_LEVEL;
                v->lp = 0.0f;
                v->age = ++age_now;
                v->seed = v->age * 2654435761u + (uint32_t)note * 40503u;   /* a hammer of its own */
            } else {
                for (i = 0; i < VOICE_MAX; i++)
                    if (vox[i].note == note && vox[i].target > 0.0f)
                        vox[i].target = 0.0f;
            }
        }
        qt = (uint8_t)(qt + 1);
    }
}

/* The limiter: under LIMIT_T the mix is the signal itself, so a triad (three voices, 0.52 of full scale) is untouched;
 * above it a tanh knee reaches LIMIT_C as the sum grows. Eight voices at once would otherwise be 1.4 - and a repeated
 * key's click on top of them past the 24-bit full scale the platform writes (the stage review's arithmetic: one voice
 * 0.22 plus the click 0.45 = 0.67, and eight of those would have been 5.4). */
INLINE float limit(float s)
{
    float a = s < 0.0f ? -s : s;
    if (a > LIMIT_T) {
        a = LIMIT_T + (LIMIT_C - LIMIT_T) * fm_tanhf((a - LIMIT_T) * (1.0f / (LIMIT_C - LIMIT_T)));
        return s < 0.0f ? -a : a;
    }
    return s;
}

/* the body of the render, in RAM: the platform's audio interrupt comes here through app_render below, and asks
 * nothing of the rest of the firmware */
RAMFN void voice_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;
    drain();
    for (i = 0; i < n; i++) {
        float s = 0.0f;
        int v;
        gain_now += (gain - gain_now) * 0.004f;        /* ~5 ms: turning MASTER does not click */
        for (v = 0; v < VOICE_MAX; v++) {
            voice_t *o = &vox[v];
            float ph;
            if (o->target == 0.0f && o->level < LEVEL_EPS)
                continue;                              /* free: two comparisons, not a sine */
            o->phase += o->inc;
            if (o->phase >= 1.0f)
                o->phase -= 1.0f;
            o->mod_phase += o->inc2;
            if (o->mod_phase >= 1.0f)
                o->mod_phase -= 1.0f;
            ph = o->phase + (IDX_TAIL + (IDX_HIT - IDX_TAIL) * o->bright) * tab_sin(o->mod_phase);
            s += tab_sin(ph) * o->level * o->env;
            o->level += (o->target - o->level) * LEVEL_RATE;
            o->env *= o->dec;
            o->bright *= BRIGHT_DECAY;
            if (o->hit > 0.0005f) {                    /* the strike's knock, and nothing after it */
                o->seed = o->seed * 1103515245u + 12345u;
                o->lp += ((float)(int32_t)o->seed * (1.0f / 2147483648.0f) - o->lp) * HAMMER_CUT;
                s += o->lp * o->hit;
                o->hit *= HIT_DECAY;
            }
        }
        if (click_env > 0.001f) {                      /* the beat: a low sine, quickly gone */
            click_phase += click_hz * (1.0f / 44100.0f);
            if (click_phase >= 1.0f)
                click_phase -= 1.0f;
            s += click_env * tab_sin(click_phase);
            click_env *= 0.997f;
        }
        s = limit(s) * gain_now;
        lr[2 * i] = (int32_t)s;
        lr[2 * i + 1] = (int32_t)s;
    }
}

/* the platform's contract (app.h) calls by name from XIP, and XIP -> RAM is beyond the 23-bit call range: the four
 * instructions that stand in the flash here hand the block over through a pointer the compiler cannot fold back
 * (felucca-bsp's own idiom, fm1_flash.h's FL_FAR). Everything that runs per sample is in voice_render, in RAM. */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    void *volatile p = (void *)voice_render;
    ((void (*)(int32_t *, uint32_t, uint32_t))p)(lr, n, master_q12);
}

#ifdef PLAT_HOST
/* What this file is, at the level a script cannot reach: the table's sine against the polynomial it stands in for, the
 * limiter's curve, and the tone's own shape - the partials are a string's harmonic series, the brightness falls before
 * the level does, a bass note rings longer than a treble one, and the hammer is a knock that is gone in 40 ms. Those
 * four are the properties the tone was tuned for (decision 46), so they are asserted here rather than left to the ear
 * alone; whether it sounds like a piano is still the owner's judgement. The notes and the voices themselves are the
 * script's business (app/tests/basic.txt). */
static int vs_checks, vs_fails;

static void vs(int ok, const char *what)
{
    vs_checks++;
    if (!ok) {
        vs_fails++;
        printf("voice: FAIL %s\n", what);
    }
}

/* a block of the real render, and two ways of reading it: the amplitude of one frequency (a Goertzel pass, the same
 * measure tools/audio_check.py uses) and the level of a stretch of samples */
#define VS_N 16384
static int32_t vs_lr[2 * VS_N];

static void vs_strike(int note, int vel, int frames)     /* one note, from the ring, as the UI plays it */
{
    voice_panic();
    voice_on(note, vel);
    voice_render(vs_lr, (uint32_t)frames, 4096u);
}

static float vs_tone(int from, int to, float hz)
{
    float w = 2.0f * FM_PI * hz * (1.0f / 44100.0f), c2 = 2.0f * fm_cosf(w), s1 = 0.0f, s2 = 0.0f;
    int i;
    for (i = from; i < to; i++) {
        float t = (float)vs_lr[2 * i] * (1.0f / 8388608.0f) + c2 * s1 - s2;
        s2 = s1;
        s1 = t;
    }
    return 2.0f * fm_sqrtf(s1 * s1 + s2 * s2 - c2 * s1 * s2) / (float)(to - from);
}

static float vs_rms(int from, int to, int stride)       /* (stride: a few samples apart is enough for a level) */
{
    float sum = 0.0f;
    int i, n = 0;
    for (i = from; i < to; i += stride) {
        float v = (float)vs_lr[2 * i] * (1.0f / 8388608.0f);
        sum += v * v;
        n++;
    }
    return fm_sqrtf(sum / (float)n);
}

static float vs_db(float x) { return 20.0f * fm_log2f(x > 0.0f ? x : 1e-9f) * 0.30103f; }

int voice_selftest(void)
{
    int i;
    float worst = 0.0f;
    float hz_c4 = 440.0f * fm_exp2f((60.0f - 69.0f) * (1.0f / 12.0f));
    vs_checks = vs_fails = 0;
    /* the table with a line between its points, against fm_sin_turns */
    for (i = 0; i < 5600; i++) {
        float x = (float)i / 1000.0f - 2.3f;              /* -2.3 .. 3.3: every phase and index this voice has */
        float e = fm_fabsf(tab_sin(x) - fm_sin_turns(x));
        if (e > worst)
            worst = e;
    }
    printf("voice: the table's sine, worst error %.1f dB\n", vs_db(worst));
    vs(worst < 1.0e-4f, "the table's sine is within 1e-4 of the polynomial's (-80 dB)");

    /* The tone: a middle C struck as hard as the panel strikes it, read where the strike has settled (45-90 ms).
     * The partials must be the harmonic series - the second partial is the whole difference from the odd-only 2:1
     * tone of M4a's first pass, and against it this number was below -40 dB. */
    vs_strike(60, 100, 8000);
    {
        float h1 = vs_tone(2000, 4000, hz_c4);
        float h2 = vs_tone(2000, 4000, 2.0f * MOD_RATIO * hz_c4);
        float h3 = vs_tone(2000, 4000, 3.0f * MOD_RATIO * hz_c4);
        printf("voice: C4 partials, 2nd %.1f dB and 3rd %.1f dB against the 1st\n", vs_db(h2 / h1), vs_db(h3 / h1));
        vs(h2 > h1 * 0.125f, "the 2nd partial is there: the series is a string's, not the odd-only 2:1 ladder");
        vs(h2 < h1, "and the fundamental is the strongest of the first three (a piano's is)");
        vs(h3 > h1 * 0.02f, "the 3rd is there as well: the tone is not a sine when it settles");
    }

    /* the brightness falls before the level does: (2nd + 3rd) / 1st at 9-32 ms against 113-136 ms */
    {
        float early = (vs_tone(400, 1400, 2.0f * MOD_RATIO * hz_c4) + vs_tone(400, 1400, 3.0f * MOD_RATIO * hz_c4))
                      / vs_tone(400, 1400, hz_c4);
        float late = (vs_tone(4000, 6000, 2.0f * MOD_RATIO * hz_c4) + vs_tone(4000, 6000, 3.0f * MOD_RATIO * hz_c4))
                     / vs_tone(4000, 6000, hz_c4);
        printf("voice: brightness, %.1f dB at 20 ms and %.1f dB at 100 ms: it falls %.1f dB faster than the level\n",
               vs_db(early), vs_db(late), vs_db(early) - vs_db(late));
        vs(vs_db(early) - vs_db(late) > 3.0f, "the upper partials go first, as a struck string's do");
    }
    vs(vox[0].hit < 0.001f, "the hammer is over by 180 ms: a knock, not a hiss");
    vs(fm_fabsf(vox[0].level - vox[0].target) < vox[0].target * 0.1f, "the level has reached its target by 180 ms");

    /* A bass string rings longer than a treble one. The bass is read where its decay is made - the envelope after
     * 0.37 s of the same strike, which is what multiplies the samples (a 65 Hz tone's RMS over a window short enough
     * to be a "before" and an "after" is three periods of noise); the treble is read in the samples themselves. */
    {
        float lo, hi;
        vs_strike(36, 100, 16384);
        lo = vs_db(vox[0].env);
        vs_strike(84, 100, 16384);
        hi = vs_db(vs_rms(12000, 15000, 4) / vs_rms(2000, 6000, 4));
        printf("voice: the decay, 370 ms after the strike: C2 %.1f dB (its envelope), C6 %.1f dB (its samples)\n",
               lo, hi);
        vs(lo > -2.0f, "a bass note keeps its level for 370 ms (C2), its own decay and not one for all");
        vs(hi < -4.0f, "a treble note has fallen away by then (C6), and the samples say so");
    }

    /* the hammer, at the start of a strike */
    voice_panic();
    voice_on(60, 127);
    voice_render(vs_lr, 1, 4096u);
    printf("voice: the hammer, %.3f at the strike, %.4f after one block\n", vox[0].hit, vox[0].hit * HIT_DECAY);
    vs(vox[0].hit > HIT_LEVEL * 0.9f, "the strike carries a hammer");
    vs(vox[0].seed != 0u, "and it is the strike's own noise, not the voice's last one");

    /* a repeated key keeps the phase it was in: no restart, so no click */
    {
        float ph, d;
        vs_strike(60, 127, 600);
        ph = vox[0].phase;
        voice_on(60, 127);
        voice_render(vs_lr, 1, 4096u);
        d = vox[0].phase - ph;
        if (d < -0.5f)
            d += 1.0f;
        if (d > 0.5f)
            d -= 1.0f;
        printf("voice: a repeated key, phase %.3f before and %.3f after (one sample on: %.3f)\n", ph, vox[0].phase, d);
        vs(fm_fabsf(d) < 0.01f, "a repeated key keeps its phase (the same voice strikes itself)");
    }
    /* the limiter: the signal under the knee, a curve above it, a ceiling that the 24-bit output cannot pass */
    vs(limit(0.0f) == 0.0f && limit(0.25f) == 0.25f && limit(0.52f) == 0.52f,
       "under the knee the mix is the signal itself (a triad is untouched)");
    vs(limit(LIMIT_T) == LIMIT_T, "the knee starts where the signal stops (-3.1 dBFS)");
    vs(limit(1.0f) > LIMIT_T && limit(1.5f) > limit(1.0f) && limit(1.76f) < LIMIT_C,
       "above the knee the sum is still monotone, and under the ceiling");
    vs(limit(-1.4f) == -limit(1.4f), "the knee is the same both ways");
    vs(limit(1.0e6f) <= LIMIT_C && limit(1.0e6f) > LIMIT_C - 1.0e-4f, "no sum passes the ceiling");
    vs(limit(1.0e6f) * 8300000.0f < 8388607.0f, "the ceiling times MASTER is inside the 24-bit output");
    vs(limit(1.76f) * 8300000.0f < 8388607.0f, "eight voices at full velocity are inside the 24-bit output");
    /* and the whole mixer, through the ring: eight voices at full velocity on the same pitch class, so their peaks
     * meet - one block through voice_render, and its peak is the knee's, not the sum's (eight voices as they are would
     * be 13 M, past the 24-bit output's 8.39 M) */
    {
        static int32_t lr[2 * 1024];
        int32_t peak = 0;
        for (i = 0; i < VOICE_MAX; i++)
            voice_on(24 + 12 * i, 127);
        voice_render(lr, 1024, 4096u);
        for (i = 0; i < 2048; i++) {
            int32_t a = lr[i] < 0 ? -lr[i] : lr[i];
            if (a > peak)
                peak = a;
        }
        printf("voice: the mix, eight voices at full velocity: peak %.3f of full scale\n", (float)peak / 8300000.0f);
        vs(peak <= (int32_t)(LIMIT_C * 8300000.0f), "the mix's peak is the ceiling, not the sum");
        vs(peak > (int32_t)(0.85f * LIMIT_C * 8300000.0f), "and the knee is what holds it there (eight voices at once)");
        vs(peak < 8388607, "the mix is inside the 24-bit output");
        voice_panic();
    }
    printf("voice: %d checks, %d failed\n", vs_checks, vs_fails);
    return vs_fails;
}
#endif
