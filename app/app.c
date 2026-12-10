/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal (the template this app grew from) */
/* PERILCROSSER (M2, M3): the scale and arpeggio drills on the staff, the shell around them, and the host simulator's
 * own checks. The music tables (music.c), the drill (drill.c), the score of M1's staff (scores.c) and the renderer
 * (staff.c) are the app's own files, compiled into this one unit after the platform, as fm1-base builds an app. */
#ifdef PLAT_HOST
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#endif
#include "fastmath.h"
#include "btdev.h"
#include "music.h"
#include "staff.h"
#include "drill.h"
#include "voice.h"
#include "chord.h"

#include "gen/splash.h"
#include "gen/mark.h"
#include "music.c"
#include "scores.c"
#include "staff.c"
#include "prog.c"
#include "drill.c"
#include "flow.c"
#include "chord.c"

/* The voice is app/voice.c (PLAN M4a): eight two-operator voices, their mixer's limiter, and app_render in
 * .ram_text. The UI hands notes over through voice_on / voice_off and never touches the render's state
 * (the platform calls app_render from the ALNK0 audio interrupt). */

static void midi_in(void);

#define C_LIT RGB(20, 20, 26)                /* the canvas, one step up on the beat */
#define BEAT_MS 90u

/* silence now, before the flash is rewritten (app.h) */
void app_panic(void)
{
    voice_panic();
}

/* -------------------------------------------------------------------- app --- */
enum { SCR_PRACTICE, SCR_DRILL, SCR_CHORD };     /* the shell's screens (PLAN decision 20, plus Chord ID) */
enum { MENU_SCALES, MENU_ARPEGGIOS, MENU_PROGRESSIONS, MENU_FLOW, MENU_CHORD, MENU_N };
/* How the held notes are written: AUTO uses the grand staff and puts each note on the staff its register belongs
 * to; the other two fold everything onto one staff, for a player who wants one clef only. */
enum { CHORD_VIEW_AUTO, CHORD_VIEW_TREBLE, CHORD_VIEW_BASS, NCHORD_VIEW };

/* The store's object: a magic and a layout version in front of the settings, so that a build whose layout changed is
 * recognised instead of being trusted. Bump SET_VER whenever app_set_t changes, and when a stored value's meaning
 * changes: a mismatch resets to factory, which is the only safe reading of bytes written by another layout (no score
 * lives here - PLAN decision 29). */
#define SET_MAGIC 0x50435231u                    /* "PCR1" */
#define SET_VER 10u                                 /* 10: Chord ID's view (AUTO / one clef) and spelling;
                                                      * 9: Chord ID's clef and spelling, held in the store;
                                                      * 8: Scale Flow (DRILL_FLOW) fields added to drill_set_t;
                                                     * 7: five more progressions, so a stored `prog` means something
                                                     * else (MY OWN moved from 8 to 13); 6: MY OWN's mode - prog_mine_t
                                                     * replaced custom[8], so 0.5.9's settings are not this layout; 5: M5's
                                                     * second pass - a progression may be the player's own, and OCT moves
                                                     * one by an octave */
typedef struct {
    uint32_t magic;
    uint8_t ver;
    uint8_t pad;                                 /* (keeps the struct's fields aligned the same on every toolchain) */
    drill_set_t drill;
    char ble[21];                                /* the Bluetooth keyboard connected last */
    uint8_t ble_ok;
    uint8_t chord_view;                          /* Chord ID: CHORD_VIEW_* - two staves, or one clef only */
    uint8_t chord_spell;                         /* Chord ID: the enharmonic spelling of its names (SPELL_*) */
} app_set_t;

static app_set_t set;
static drill_t drill;
static int screen = SCR_PRACTICE;
static int menu_pick = MENU_SCALES;

/* Chord ID: the notes down (MIDI bits) come from the same key events the judge and the voice hear; the name and the
 * staff are rebuilt on every press and release. The score is a single step of the held notes, so the staff renderer
 * draws them with its own clefs, accidentals and ledger lines instead of a second notation path. */
static uint32_t chord_held[DRILL_NM];
static uint16_t chord_pcs;
static int chord_notes;
static chord_id_t chord;
static score_t chord_score;
static int chord_view = CHORD_VIEW_AUTO;
static int chord_spell = SPELL_BOOKS;
static int chord_was_paused;
static int chord_was_slot;
static const char *const CHORD_SPELL[NSPELL] = {"BOOK", "SHARP", "FLAT"};
static const char *const CHORD_VIEW_NAME[NCHORD_VIEW] = {"AUTO 2 STAVES", "TREBLE", "BASS"};
static uint8_t set_dirty;
static char hud_r[20];
static int bt_scan;
static int selftest_fails;
#ifdef PLAT_HOST
static uint32_t cpu_q4;                       /* the render's share of the audio budget, in 1/16 %, averaged */
#endif
static int32_t key_pitch[DRILL_KEYS];         /* the pitch each of the FM-1's keys sounds, set when it goes down */

static int same(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

static struct {
    char msg[2][24];
    uint32_t msg_until;
    uint32_t beat_until;
    char modal[24];                     /* a word in the middle of the screen: what just happened */
    char modal2[24];                    /* its second line: a progression's name over its numerals */
    uint32_t modal_until;
    uint32_t keys;
    uint32_t btn;
    uint8_t redraw;
} ui;

#define C_BLUE RGB(110, 160, 220)       /* the scale's own colour, between the root and the hand */
static uint16_t draw_bg = C_BLACK;      /* the canvas behind everything: lifted a step on the beat */

static uint32_t beat_ms(void)                 /* one step's beat at K3's gear */
{
    return 60000u / DRILL_SPEED[drill.set.speed];
}

/* The blink both the PLAY light and the footer's NEEDS PIANO keep: on for half a second, off for the next, on the
 * wall clock rather than the beat - a tempo at 60 would leave the light dark for nine beats of ten and read as a
 * light at rest. Two uses, one rhythm: the panel's way of saying that something is alive (0.5.24). */
#define BLINK_MS 500u
static int blink_on(void)
{
    return !((plat_ms() / BLINK_MS) & 1u);
}

/* PLAY's blink is the drill's own clock, so a press lights it at once: the queue's start, not the minute's. */
static uint32_t play_t0;                    /* when the queue started running: the blink's own clock */
static uint8_t run_was;
static uint8_t play_light;                    /* PLAY as the panel has it: 2 lit, 1 its steady glow, 0 dark */

static int blink_running(void)
{
    return !(((plat_ms() - play_t0) / BLINK_MS) & 1u);
}

/* the metronome's beat: a tick (accented on the bar's first) and the canvas's pulse */
static void beat(int accent)
{
    uint32_t ms = beat_ms() / 2;               /* at a walking tempo the pulse is the old 90 ms; at 600 it is 50, so
                                                * the beats read as beats instead of one lifted canvas */
    voice_beat(accent ? 0.45f : 0.3f, accent ? 90.0f : 70.0f);
    ui.beat_until = plat_ms() + (ms < BEAT_MS ? ms : BEAT_MS);
    ui.redraw = 1;
}

#define BEAT_TOL_DIV 4                        /* the window: a quarter of a beat either side (tune with a listen) */

static uint32_t beat_next;
static int beat_n;
static int32_t beat_abs;                      /* the absolute slot of the click that has just sounded */
static uint8_t shown_pos;                     /* the cursor the queue was last sent to (a key taken between frames
                                               * counts too: app_input_only runs input(), not app_frame) */

/* the bars a progression's period holds on a step grid: a BLOCK step is a bar, a broken pattern's is a beat */
static int steps_per_bar(void)
{
    return drill.score.bars ? (int)drill.n / (int)drill.score.bars : 1;
}

/* MY OWN is a grid of eight bars, written or not: the cursor walks all eight, so a progression can be extended, and it
 * stays where it is put (an edit does not send it back to the first bar). The score plays the bars before the first
 * empty one, so a slot past the end has nothing to show: the message and the HUD's count say where the cursor is. */
static uint8_t mine_bar;                      /* the bar of the player's own being written, 0..7 */

static void mine_cursor(int bar)
{
    bar %= PROG_MINE_BARS;
    if (bar < 0)                                  /* a reverse turn off the first bar wraps to the eighth, as a */
        bar += PROG_MINE_BARS;                    /* forward turn off the eighth wraps to the first */
    mine_bar = (uint8_t)bar;
    if (mine_bar < drill.score.bars) {            /* a bar the score holds: the queue goes there, and the score follows */
        int p = mine_bar * steps_per_bar();
        drill.pos = (uint8_t)(p < drill.n ? p : drill.n ? drill.n - 1 : 0);
        shown_pos = drill.pos;
        staff_settle(drill_slot_abs(&drill));
    }
    ui.redraw = 1;
}

/* Decision 44: with SEQ on the queue is still the player's - a wrong key or a missed window holds it - but every note
 * taken sends the queue on in the time that is left of the beat, so the next note's head is on the cursor at the
 * instant the next click sounds. `beat_next` is the click the glide must land on. */
static void metro_advance(uint32_t now)
{
    int32_t due, left;
    uint32_t target, ms;
    if (!drill.set.metro || staff_paused() || drill.done)
        return;
    due = drill_slot_abs(&drill);                 /* the step's own beat, an absolute slot */
    left = due - beat_abs;                        /* and how many clicks away it is: one for a scale, four for a
                                                   * chord a bar (PLAN M5) */
    if (left < 1)
        left = 1;
    target = beat_next + (uint32_t)(left - 1) * beat_ms();
    ms = (int32_t)(target - now) > 0 ? target - now : beat_ms();
    if (ms > (uint32_t)left * beat_ms())
        ms = (uint32_t)left * beat_ms();
    staff_glide(due, ms);
}

/* a beat now, its window with it: the host's script needs a phase to land notes on */
#ifdef PLAT_HOST
static void beat_force(void)
{
    uint32_t ms = beat_ms(), now = plat_ms();
    beat(0);
    beat_abs++;                                   /* the forced click has just sounded, like a natural one:
                                                   * without it the glide's `left` grows forever and the
                                                   * staff decelerates while the judge stays on-beat */
    drill.win_from = now - ms / BEAT_TOL_DIV;
    drill.win_to = now + ms / BEAT_TOL_DIV;
    beat_next = now + ms;
    beat_n++;
}
#endif

static int beat_group(void)
{
    if (drill.score.bar_slots)
        return drill.score.bar_slots;
    if (drill.set.kind == DRILL_FLOW)
        return flow_accent_beats(drill.set.flow_pat);
    return 4;
}

static void beats(uint32_t now)               /* a click a beat, the bar's first accented, the click never stopping */
{
    uint32_t next = beat_next;
    int n = beat_n, bar = beat_group();
    uint32_t ms, tol;
    if (!drill.set.metro || screen != SCR_DRILL || staff_paused() || drill.done) {
        beat_next = 0;                            /* the statics too: resuming must not replay the beats that passed */
        beat_n = 0;
        beat_abs = -1;
        drill.win_to = 0;
        return;
    }
    if (!next) {
        ms = beat_ms();
        next = now + ms;
        drill.win_from = next - ms / BEAT_TOL_DIV;  /* the first window opens a beat in */
        drill.win_to = next + ms / BEAT_TOL_DIV;
    }
    ms = beat_ms();
    tol = ms / BEAT_TOL_DIV;
    while ((int32_t)(now - next) >= 0) {
        beat_abs++;                                   /* the click that has just sounded */
        if (drill.pos < drill.n && drill.score.step[drill.pos].mark != 1
            && beat_abs > drill_slot_abs(&drill)) {   /* its own beat has passed, and it was not played: red */
            drill.score.step[drill.pos].mark = 2;
            ui.redraw = 1;
        }
        beat(n % bar == 0);
        n++;
        next += ms;
        drill.win_from = next - tol;
        drill.win_to = next + tol;
    }
    beat_next = next;
    beat_n = n;
}

static int beat_now(void)
{
    return ui.beat_until && plat_ms() < ui.beat_until;
}

static void modal(const char *what);

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

void app_say(const char *a, const char *b)
{
    char t[48];
    uint32_t i;
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

/* a reader that asked for the screen hears where it stands */
static void speak(void)
{
    if (ann_on() && ann_where()) {
        char t[96], n[12];
        t[0] = 0;
        if (screen == SCR_PRACTICE) {
            static const char *const M[MENU_N] = {"SCALES", "ARPEGGIOS", "PROGRESSIONS", "SCALE FLOW", "CHORD ID"};
            text_cat(t, "PRACTICE. ");
            text_cat(t, M[menu_pick]);
        } else if (screen == SCR_CHORD) {
            text_cat(t, "CHORD ID. ");
            text_cat(t, chord.sym[0] ? chord.sym : "NO CHORD");
        } else {
            const step_t *s = staff_step_at_cursor();
            text_cat(t, drill.name);
            text_cat(t, ". ");
            if (drill.set.kind == DRILL_PROGS) {       /* the pattern, and then where the loop stands */
                char b[12];
                text_cat(t, drill_k2_name(&drill.set));
                text_cat(t, ". BAR ");
                int_text(drill_bar(&drill) + 1, b);
                text_cat(t, b);
                text_cat(t, " OF ");
                int_text(drill.score.bars, b);
                text_cat(t, b);
                text_cat(t, ". ");
            }
            if (drill.done)
                text_cat(t, "DONE");
            else if (s) {
                music_name(&s->note[0], n);
                text_cat(t, n);
                text_cat(t, staff_paused() ? ". STOP" : ". WAIT");
            }
        }
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

/* ---------------------------------------------------------------- settings --- */
static void set_defaults(void)
{
    set.magic = SET_MAGIC;
    set.ver = (uint8_t)SET_VER;
    set.pad = 0;
    drill_defaults(&set.drill);
    set.ble[0] = 0;
    set.ble_ok = 0;
    set.chord_view = CHORD_VIEW_AUTO;
    set.chord_spell = SPELL_BOOKS;
}

static void set_load(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC
        || set.ver != (uint8_t)SET_VER || set.drill.scale >= NSCALES || set.drill.chord >= NCHORDS
        || set.drill.kind >= NDRILL || set.drill.root >= 12 || set.drill.shape >= NSHAPES
        || set.drill.prog > PROG_MINE
        || set.drill.hand >= NHANDS || set.drill.pos > 3 || set.drill.speed >= DRILL_SPEEDS
        || set.drill.kb >= NKB || set.drill.help >= NHELP
        || set.drill.oct < -3 || set.drill.oct > 3
        || set.drill.sound > 1
        || set.drill.metro > 1 || set.drill.mine.minor > 1
        || set.drill.flow_pat >= NFLOW_PAT || set.drill.flow_span >= NFLOW_SPAN || set.drill.flow_strict > 1
        || set.chord_view >= NCHORD_VIEW || set.chord_spell >= NSPELL)
        set_defaults();
    set.ble[20] = 0;                              /* the name is a string: it ends inside its buffer */
    {
        int i;
        for (i = 0; i < PROG_MINE_BARS; i++)       /* a bar the player wrote is a degree of the key, or the end */
            if (set.drill.mine.deg[i] > 7)
                set_defaults();
    }
}

/* does the live setting differ from the store's? The SAVE light says so, and SAVE writes it */
static int set_changed(void)
{
    const unsigned char *a = (const unsigned char *)&set.drill, *b = (const unsigned char *)&drill.set;
    unsigned i;
    for (i = 0; i < sizeof drill.set; i++)
        if (a[i] != b[i])
            return 1;
    return set.chord_view != chord_view || set.chord_spell != chord_spell;
}

static int set_store(void)                       /* 0 = written */
{
    set.magic = SET_MAGIC;
    set.ver = (uint8_t)SET_VER;
    set.drill = drill.set;                       /* the live settings are the ones kept */
    set.chord_view = (uint8_t)chord_view;
    set.chord_spell = (uint8_t)chord_spell;
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
        set_dirty = 0;
        return 0;
    }
    return -1;
}

/* ------------------------------------------------------------------ drill --- */
/* The click starts at the cursor: the beat the cursor stands on is the first to sound, and the exercise's first note
 * reaches the cursor on it (decision 44). Used when PLAY starts the queue, and when a change of exercise keeps it
 * running. */
static void beat_from_cursor(void)
{
    beat_next = 0;
    beat_n = 0;
    beat_abs = drill_slot_abs(&drill) - 1;
    if (drill.pos == 0 && drill.loop == 0) {      /* the first note arrives on the first click */
        staff_place(-1.0f, 0);
        staff_glide(0, beat_ms());
    } else
        staff_goal(drill_slot_abs(&drill));
}

/* Hand the rebuilt score to the staff. `keep_playing` asks PLAY to carry on through a change of exercise: K1's key,
 * SELECT's scale, K2's shape, ALGORITHM's hand and OCT's register are one drill with another exercise in it, not a new
 * screen, so a player who is running the drill meets the new exercise's first note still running instead of pressing
 * PLAY again after every turn (the owner, 2026-11-18). A change made while the drill is stopped does not start it, and
 * entering the drill from the menu or SEL's "from the first note" still stand at the first step. */
static void drill_apply(int keep_playing)
{
    int playing = keep_playing && screen == SCR_DRILL && !staff_paused();
    drill_restart(&drill);
    shown_pos = drill.pos;
    staff_set_score(&drill.score);
    staff_speed(DRILL_SPEED[drill.set.speed]);
    staff_settle(drill_slot_abs(&drill));
    staff_pause(!playing);
    if (playing && drill.set.metro)
        beat_from_cursor();                       /* the click and the first note meet again */
    ui.redraw = 1;
}

static int drill_active(void)
{
    return screen == SCR_DRILL && !staff_paused() && !drill.done;
}

/* --------------------------------------------------------------- chord id --- */
/* The device's libc declares no memset, so zero the two byte blocks with a loop (as drill.c does). */
static void chord_zero(void *p, unsigned n)
{
    unsigned char *b = (unsigned char *)p;
    while (n--)
        *b++ = 0;
}

/* The held notes as the identifier sees them: pitch classes, the lowest note as the bass, and a staff the renderer
 * can draw. One step, slot 0, parked at the cursor; the notes are played, so no exercise's marks or queue apply. */
static int chord_lowest(void)
{
    int i;
    for (i = 0; i < 128; i++)
        if (chord_held[i >> 5] & (1u << (i & 31)))
            return i;
    return -1;
}

static void chord_rebuild(void)
{
    int i, lo, staff, n[2] = {0, 0};
    lo = chord_lowest();
    chord_pcs = 0;
    for (i = 0; i < 128; i++)
        if (chord_held[i >> 5] & (1u << (i & 31)))
            chord_pcs |= (uint16_t)(1u << (i % 12));
    chord_identify(&chord, chord_pcs, lo < 0 ? 0 : lo % 12, chord_spell);

    /* AUTO is the same grand staff the other screens use: a note below middle C goes on the bass staff, the rest on
     * the treble, at the octave the player actually played. One-clef views fold everything onto the chosen staff. */
    chord_zero(&chord_score, sizeof chord_score);
    chord_score.slots = 1;
    chord_score.staves = (uint8_t)(chord_view == CHORD_VIEW_AUTO ? 2 : 1);
    chord_score.clef[0] = CLEF_TREBLE;
    chord_score.clef[1] = CLEF_BASS;
    chord_score.step[0].staff = 0;
    chord_score.step[1].staff = 1;
    chord_notes = 0;
    for (i = 0; i < 128; i++) {
        note_t *nt;
        if (!(chord_held[i >> 5] & (1u << (i & 31))))
            continue;
        staff = chord_view == CHORD_VIEW_BASS ? 1
              : chord_view == CHORD_VIEW_TREBLE ? 0 : (i < 60 ? 1 : 0);
        if (n[staff] >= STEP_NOTES_MAX)
            continue;
        nt = &chord_score.step[staff].note[n[staff]];
        chord_pc_note(i % 12, chord_spell, i / 12 - 1, nt);
        /* only a note outside even the staff's two ledger lines is moved by whole octaves */
        while (music_step(nt, staff) < -MUSIC_TOP_STEP / 2)
            nt->octave++;
        while (music_step(nt, staff) > 3 * MUSIC_TOP_STEP / 2)
            nt->octave--;
        n[staff]++;
        chord_notes++;
    }
    chord_score.step[0].count = (uint8_t)n[0];
    chord_score.step[1].count = (uint8_t)n[1];
    if (!n[0] && n[1]) {                        /* a bass-only chord still starts at step 0, so the cursor sees it */
        chord_score.step[0] = chord_score.step[1];
        chord_zero(&chord_score.step[1], sizeof chord_score.step[1]);
    }
    for (staff = 0; staff < 2; staff++) {
        step_t *st = &chord_score.step[staff];
        if (!st->count)
            continue;
        st->slot = 0;
        st->dur = 1;
        step_fill(st, 0);
        chord_score.count++;                     /* steps at slot 0, not a queue: one per staff that has notes */
    }
    staff_set_score(&chord_score);
    staff_settle(0);
    staff_pause(1);
    staff_held(chord_pcs, chord_held, 1);
    ui.redraw = 1;
}

static void chord_hold(int midi, int down)
{
    if (midi < 0 || midi > 127)
        return;
    if (down)
        chord_held[midi >> 5] |= 1u << (midi & 31);
    else
        chord_held[midi >> 5] &= ~(1u << (midi & 31));
    chord_rebuild();
}

static void chord_clear(void)
{
    chord_zero(chord_held, sizeof chord_held);
    chord_rebuild();
}

static void chord_enter(void)
{
    chord_was_paused = staff_paused();
    chord_was_slot = drill_slot_abs(&drill);
    chord_clear();
    screen = SCR_CHORD;
    ui.redraw = 1;
}

static void chord_leave(void)
{
    chord_zero(chord_held, sizeof chord_held);
    screen = SCR_PRACTICE;
    staff_set_score(&drill.score);
    staff_settle(chord_was_slot);
    staff_pause(chord_was_paused);
    ui.redraw = 1;
}

/* rebuild from drill.set; "old" is what to go back to when the exercise does not fit the screen, and `keep_playing`
 * asks PLAY to run on through the change (drill_apply). 0 = built. */
static int drill_commit(int keep_playing, const drill_set_t *old)
{
    drill_t tmp = drill;
    if (drill_build(&tmp) != 0) {
        if (old) {
            drill.set = *old;
            drill_build(&drill);
        }
        modal("NOT ENOUGH ROOM");
        return -1;
    }
    drill = tmp;
    drill.score.name = drill.name;               /* (the copy's pointer was to the temporary's own buffer) */
    drill_apply(keep_playing);
    return 0;
}

/* K2 walks the shapes that fit here: a two-octave shape is wide, and not every key has room for it; an arpeggio
 * has only the two octave shapes (PLAN M3) and a progression's are its three patterns (PLAN M5). A knob can turn more
 * than a notch between two frames, and a notch that fits is a notch taken: the fastest turn and the slowest land on the
 * same shape. */
static void drill_shape_step(int d)
{
    int step = d > 0 ? 1 : -1, k, i;
    int n = drill.set.kind == DRILL_ARPS ? 2 : drill.set.kind == DRILL_PROGS ? NPATTERNS : NSHAPES;
    for (k = 0; k < (d < 0 ? -d : d); k++) {
        int moved = 0;
        for (i = 1; i < n && !moved; i++) {
            int cand = ((int)drill.set.shape + step * i + n * 2) % n;
            drill_t tmp = drill;
            tmp.set.shape = (uint8_t)cand;
            if (drill_build(&tmp) == 0) {
                drill = tmp;
                drill.score.name = drill.name;   /* (the copy's pointer was to the temporary's own buffer) */
                drill_apply(1);                   /* (a change of shape is a change of exercise, not a stop) */
                moved = 1;
            }
        }
        if (!moved) {
            modal("NO SHAPE FITS HERE");
            return;
        }
    }
}

/* the HUD's left end: the root, the scale and the hand, each in its own colour */
static void draw_hud(void)                   /* into the canvas of half 0: no canvas of its own, no blit */
{
    int32_t x = 6;
    if (screen == SCR_PRACTICE) {
        cv_text(x, 4, &FONT_XS, "PRACTICE", C_WHITE);
        cv_text(234 - text_w(&FONT_XS, "SEL IN"), 4, &FONT_XS, "SEL IN", C_GRAY);
    } else if (screen == SCR_CHORD) {
        cv_text(x, 4, &FONT_XS, "CHORD ID", C_WHITE);
    } else {
        if (drill.nroot[0]) {
            x = cv_text(x, 4, &FONT_XS, drill.nroot, C_WHITE);
            x += 4;
        }
        if (drill.nscale[0]) {
            if (drill.set.kind == DRILL_ARPS) {   /* "MAJ7 ARP": the XS font's space is 2 px, so the arpeggio's two
                                                   * words are set apart by the same 4 px the parts are */
                char q[8];
                int k = 0;
                while (drill.nscale[k] && drill.nscale[k] != ' ' && k < 7) {
                    q[k] = drill.nscale[k];
                    k++;
                }
                q[k] = 0;
                x = cv_text(x, 4, &FONT_XS, q, C_BLUE);
                x = cv_text(x + 4, 4, &FONT_XS, drill.nscale[k] ? &drill.nscale[k + 1] : "", C_BLUE);
            } else
                x = cv_text(x, 4, &FONT_XS, drill.nscale, C_BLUE);
            x += 4;
        }
        if (drill.nhand[0])
            cv_text(x, 4, &FONT_XS, drill.nhand, C_WHITE);
        {
            /* K2's state in the top row's middle, with the arpeggio's position beside it: "1 OCT 1ST" - or, in a
             * progression, the pattern and the bar of the loop it stands on: "BROKEN 1 2/4" (PLAN M5) */
            char t[20], n1[12];
            const char *use = drill_k2_name(&drill.set);
            if (drill.set.kind == DRILL_ARPS && drill.set.pos) {
                t[0] = 0;
                text_cat(t, use);
                text_cat(t, " ");
                text_cat(t, drill_pos_name(drill.set.pos));
                use = t;
            } else if (drill.set.kind == DRILL_PROGS && drill.set.prog == PROG_MINE) {
                t[0] = 0;                          /* the bar being written, of the eight the grid holds */
                text_cat(t, "MINE ");
                int_text(mine_bar + 1, n1);
                text_cat(t, n1);
                text_cat(t, "/8");
                use = t;
            } else if (drill.set.kind == DRILL_PROGS) {
                t[0] = 0;
                text_cat(t, use);
                text_cat(t, " ");
                int_text(drill_bar(&drill) + 1, n1);
                text_cat(t, n1);
                text_cat(t, "/");
                int_text(drill.score.bars, n1);
                text_cat(t, n1);
                use = t;
            }
            cv_text(120 - text_w(&FONT_XS, use) / 2, 4, &FONT_XS, use, C_GRAY);
        }
        if (hud_r[0])
            cv_text(234 - text_w(&FONT_XS, hud_r), 4, &FONT_XS, hud_r, C_GRAY);
    }
}

static void modal(const char *what)
{
    int i;
    for (i = 0; i < 23 && what[i]; i++)
        ui.modal[i] = what[i];
    ui.modal[i] = 0;
    ui.modal2[0] = 0;
    ui.modal_until = plat_ms() + 1000u;
    ui.redraw = 1;
}

/* Two lines: the name in the small bold face on top and the numerals under it - what SELECT's turn landed on, in the
 * words the player knows it by and the figures the staff writes ("CANON" over "I V vi iii IV I IV V"). */
static void modal2(const char *top, const char *bottom)
{
    modal(bottom);
    if (top && top[0]) {
        int i;
        for (i = 0; i < 23 && top[i]; i++)
            ui.modal2[i] = top[i];
        ui.modal2[i] = 0;
    }
}

static void draw_modal(void)
{
    int two = ui.modal2[0] != 0;
    int32_t w = 170, h = two ? 60 : 44, x = (240 - w) / 2, y = two ? 88 : 96;
    cv_begin(w, h, draw_bg);
    cv_rect(0, 0, w, 1, C_GRAY);
    cv_rect(0, h - 1, w, 1, C_GRAY);
    cv_rect(0, 0, 1, h, C_GRAY);
    cv_rect(w - 1, 0, 1, h, C_GRAY);
    if (two) {
        cv_text((w - text_w(&FONT_S, ui.modal2)) / 2, 8, &FONT_S, ui.modal2, C_HI);
        cv_text((w - text_w(&FONT_XS, ui.modal)) / 2, 34, &FONT_XS, ui.modal, C_WHITE);
    } else
        cv_text((w - text_w(&FONT_XS, ui.modal)) / 2, 14, &FONT_XS, ui.modal, C_WHITE);
    cv_blit(x, y);
}

/* the HUD's right end: the speed, or the round's verdict */
static void hud_update(void)
{
    char n[12];
    hud_r[0] = 0;
    if (screen == SCR_PRACTICE)
        return;
    if (screen == SCR_CHORD) {
        text_cat(hud_r, CHORD_VIEW_NAME[chord_view]);
        text_cat(hud_r, " ");
        text_cat(hud_r, CHORD_SPELL[chord_spell]);
        return;
    }
    if (drill.done) {
        text_cat(hud_r, "DONE");                  /* practice is not graded: finished is finished */
    } else {
        /* The gear alone (0.5.24): whether the drill waits or stands stopped is the PLAY light's to say - it blinks
         * while the queue runs and holds a steady glow at rest - so the HUD no longer writes WAIT or STOP. */
        int_text(DRILL_SPEED[drill.set.speed], n);
        text_cat(hud_r, n);
    }
}

/* the keys the drill asks for, the scale's own, and the root: PLAN's lights, faded by the help level */
static uint32_t key_mask_pc(int pc)
{
    uint32_t m = 0;
    int k;
    for (k = 0; k < DRILL_KEYS; k++)
        if ((((drill_key_midi(k, drill.ko)) % 12) + 12) % 12 == pc)
            m |= 1u << k;
    return m;
}

/* The buttons that do something on this screen: they glow, so a panel of fourteen keys says which ones are live
 * (the fork's grammar). Encoders have no lights, which is what the hint band is for. */
static uint32_t live_buttons(void)
{
    uint32_t m = (1u << B_SEL) | (1u << B_REC) | (1u << B_SAVE) | (1u << B_GLO);
    if (screen == SCR_PRACTICE)
        return m;
    if (screen == SCR_CHORD)                      /* CLEAR, back, sound, record, save, clef, spelling */
        return m | (1u << B_HOME) | (1u << B_ENV) | (1u << B_ARP);
    m |= (1u << B_PLAY) | (1u << B_HOME) | (1u << B_SEQ) | (1u << B_ENV);
    if (drill.set.kind == DRILL_FLOW) {
        int omin = 0, omax = 0;
        flow_oct_bounds(drill.set.scale, drill.set.root, drill.set.flow_pat,
                        drill.set.hand, drill.set.flow_span, &omin, &omax);
        if (drill.set.oct > omin)
            m |= 1u << B_OCTDN;
        if (drill.set.oct < omax)
            m |= 1u << B_OCTUP;
    } else if (drill.set.kind != DRILL_PROGS) {
        if (drill.set.oct > -2)
            m |= 1u << B_OCTDN;                   /* a light only where the press would do something */
        if (drill.set.oct < 2)
            m |= 1u << B_OCTUP;
    } else {                                      /* progressions move within [-1, +1] */
        if (drill.set.oct > -1)
            m |= 1u << B_OCTDN;
        if (drill.set.oct < 1)
            m |= 1u << B_OCTUP;
    }
    if (drill.set.kind == DRILL_ARPS || (drill.set.kind == DRILL_PROGS && drill.set.prog == PROG_MINE))
        m |= 1u << B_ARP;                         /* the arpeggio's position, or the player's own mode */
    return m;
}

/* The LEDs, once a frame and in one place: the buttons held lit, the live ones at the mid level, the keys bright (the
 * note to play and the ones down), the exercise's own notes and the root at the mid level with it. Writing the whole
 * matrix twice a frame with two different masks (as this did) tears it against the panel's 910 Hz scan, which is the
 * flicker a player sees.
 *
 * The glow is DIM HI (2), the panel's own default and the brighter of the two pulse levels: the fork draws its idle
 * glow with it. DIM LO (1) was too faint to read in a lit room - a hint a player cannot see is not a hint. The ladder
 * is lit > mid (the live buttons, PLAY at rest, the scale's own notes and the root) > dark. The mid step is
 * written with the glow left under it, the pair fm1_input.h describes: a lit frame in eight, the glow's pulse on the
 * others. The hint keys took DIM HI alone until 0.5.18, and the player still read them as too faint on the device; the
 * panel has no level between the glow and this one, so the whole hint set - the root with it, since a scale whose root
 * alone sat a step darker would read as a mistake - moves up one, and the note to play is still the only lit key. */
static void lights(void)
{
    uint32_t b_lit, b_live = live_buttons();
    uint32_t bright = ui.keys, mid = 0, dim = 0;
    int help = drill.set.help, i, running = !staff_paused() && !drill.done;
    set_dirty = (uint8_t)set_changed();            /* the host asks ("dirty"); decision 42: SAVE never lights to ask */
    if (running != run_was) {                      /* the press that starts it lights it at once */
        run_was = (uint8_t)running;
        if (running)
            play_t0 = plat_ms();
    }
    b_lit = ui.btn;                               /* (SAVE stays the same quiet glow as the other live buttons) */
    if (screen == SCR_DRILL) {
        if (running) {                            /* PLAY blinks while the drill runs - lit, dark, lit, dark - so a
                                                   * glance says it is going; at rest it holds its steady glow, and
                                                   * the screen no longer writes WAIT or STOP (0.5.24) */
            b_live &= ~(1u << B_PLAY);
            if (blink_running())
                b_lit |= 1u << B_PLAY;
        }
        if (!drill.done && help <= HELP_FRAME) {
            uint32_t hint = key_mask_pc(drill_root_pc_of(&drill.set));
            for (i = 0; i < drill_tone_count(&drill); i++)
                hint |= key_mask_pc(drill_tone_pc(&drill, i));
            dim |= hint;                          /* (the glow under the mid frames) */
            mid |= hint;
            if (drill.pos < drill.n) {             /* the notes to play: their own keys, not their whole classes */
                int j;
                for (j = 0; j < drill.score.step[drill.pos].count; j++) {
                    int k = drill_note_key(music_midi(&drill.score.step[drill.pos].note[j]), drill.ko);
                    if (k >= 0)
                        bright |= 1u << k;
                }
            }
        } else if (!drill.done && help == HELP_ANCHOR) {
            uint32_t root = key_mask_pc(drill_root_pc_of(&drill.set));
            dim |= root;                          /* the root looks the same at every help level */
            mid |= root;
        }
    }
    plat_lights(b_lit, bright, b_live, dim, 2);   /* glow 2: DIM HI, the panel's default - readable in a lit room */
    plat_lights_mid(b_live, mid);                 /* (PLAY at rest is in b_live on the drill; it blinks when running) */
    play_light = (uint8_t)((b_lit >> B_PLAY & 1u) ? 2 : (b_live >> B_PLAY & 1u) ? 1 : 0);
}

/* The knobs have no lights, so they are named: the control in the bold face and bright, what it does in the tiny
 * face and quiet, two spaces between the two and a wider gap between the pairs. One line above the staff (where the
 * treble staff's ledger lines want the room), and - when the bass staff carries no notes, so nothing is drawn under it -
 * two more lines at the bottom, where the spare is otherwise empty. */
struct hint { const char *k, *w; };

static int32_t hint_w(const struct hint *h, int n)
{
    int32_t w = 0;
    int i;
    for (i = 0; i < n; i++)
        w += text_w(&FONT_T, h[i].k) + 4 + text_w(&FONT_T, h[i].w) + (i + 1 < n ? 8 : 0);
    return w;
}

/* One line, one face: the control in white and its job in grey, two spaces between them and a wider gap between the
 * pairs - drawn straight into the canvas of the half it belongs to (its local y), so the line costs no transfer. */
static void hint_line(int32_t y, const struct hint *h, int n, int right)
{
    int32_t w = hint_w(h, n), x = right ? 234 - w : (240 - w) / 2;
    int i;
    for (i = 0; i < n; i++) {
        x = cv_text(x, y, &FONT_T, h[i].k, C_WHITE);
        x = cv_text(x + 4, y, &FONT_T, h[i].w, C_GRAY);
        x += 8;
    }
}

static void draw_hints(int half)
{
    static const struct hint KNOBS[4] = {{"K1", "KEY"}, {"K2", "SHAPE"}, {"K3", "TEMPO"}, {"K4", "HELP"}};
    static const struct hint KNOBS_ARP[4] = {{"K1", "KEY"}, {"K2", "OCT"}, {"K3", "TEMPO"}, {"K4", "HELP"}};
    static const struct hint KNOBS_PROG[4] = {{"K1", "KEY"}, {"K2", "PATTERN"}, {"K3", "TEMPO"}, {"K4", "HELP"}};
    static const struct hint KNOBS_FLOW[4] = {{"K1", "KEY"}, {"K2", "MODE"}, {"K3", "TEMPO"}, {"K4", "HELP"}};
    static const struct hint SCALE1[3] = {{"SELECT", "SCALE"}, {"ALGO", "HAND"}, {"PRESET", "SEEK"}};
    static const struct hint ARP1[3] = {{"SELECT", "CHORD"}, {"ARP", "POSITION"}, {"ALGO", "HAND"}};
    static const struct hint PROG1[2] = {{"SELECT", "PROG"}, {"PRESET", "SEEK"}};
    static const struct hint MINE1[3] = {{"PRESET", "BAR"}, {"ALGO", "DEGREE"}, {"ARP", "MODE"}};
    static const struct hint FLOW1[3] = {{"SELECT", "SCALE"}, {"ALGO", "HAND"}, {"PRESET", "SPAN"}};
    static const struct hint SOUND[3] = {{"SEQ", "CLICK"}, {"GLO", "SOUND"}, {"ENV", "KEYS"}};
    static const struct hint SOUND_FLOW[3] = {{"SEQ", "CLICK"}, {"GLO", "SOUND"}, {"ENV", "PITCH"}};
    static const struct hint KNOBS_CHORD[2] = {{"K1", "VIEW"}, {"K2", "SPELL"}};
    static const struct hint CHORD_BUTTONS[3] = {{"ARP", "VIEW"}, {"ENV", "SPELL"}, {"HOME", "BACK"}};
    int arp = drill.set.kind == DRILL_ARPS, prog = drill.set.kind == DRILL_PROGS;
    int flow = drill.set.kind == DRILL_FLOW;
    int mine = prog && drill.set.prog == PROG_MINE;
    if (screen == SCR_CHORD) {
        if (half == 0)
            hint_line(23, KNOBS_CHORD, 2, 0);
        else
            hint_line(226 - 120, CHORD_BUTTONS, 3, 1);
        return;
    }
    if (half == 0)                                             /* under the HUD: the staff keeps its ledger room */
        hint_line(23, flow ? KNOBS_FLOW : prog ? KNOBS_PROG : arp ? KNOBS_ARP : KNOBS, 4, 0);
    else {                                                     /* right-aligned, below every finger number: the
                                                                * buttons' band above, whose row the footer's ask
                                                                * shares (0.5.25), and the encoders' below, beside
                                                                * the help level because it is the longer one */
        hint_line(214 - 120, flow ? SOUND_FLOW : SOUND, 3, 1);
        hint_line(226 - 120, flow ? FLOW1 : mine ? MINE1 : prog ? PROG1 : arp ? ARP1 : SCALE1,
                  (prog && !mine) ? 2 : 3, 1);
    }
}


/* ------------------------------------------------------------- bluetooth --- */
/* REC (PLAN decision 22): a press scans, a press connects the pick, a press while connected lets it go. The keyboard
 * connected last is remembered by name and picked as soon as the scan shows it. */
static void bt_tick(void)
{
    int ev, n = bt_scan ? btdev_count() : 0, i;
    char name[21];
    btdev_page(bt_scan);
    if (n && set.ble_ok && set.ble[0]) {        /* the remembered keyboard, first */
        for (i = 0; i < n; i++)
            if (btdev_found(i, name, 0) && same(name, set.ble)) {
                btdev_choose(i);
                break;
            }
    }
    while ((ev = btdev_event()) != BTDEV_NONE) {
        if (ev == BTDEV_CONNECTED) {
            const char *nm = btdev_name();
            int j;
            for (j = 0; nm[j] && j < 20; j++)
                set.ble[j] = nm[j];
            set.ble[j] = 0;
            set.ble_ok = 1;
        }
        if (ev == BTDEV_CONNECTED || ev == BTDEV_LOST || ev == BTDEV_NO_ANSWER || ev == BTDEV_LET_GO
            || ev == BTDEV_COMPUTER)
            app_say("BLUETOOTH", btdev_word(ev));
    }
}

static void bt_button(void)
{
    int ev;
    if (!btdev_busy() && !bt_scan) {
        bt_scan = 1;
        app_say("BLUETOOTH", "SCANNING");
        return;
    }
    if (bt_scan && !btdev_count()) {
        bt_scan = 0;
        app_say("BLUETOOTH", "NO DEVICE");
        return;
    }
    ev = btdev_save();
    bt_scan = 0;
    app_say("BLUETOOTH", btdev_word(ev));
}

static void midi_in(void)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24;
        if ((st & 0xF0u) == 0x90u && d2) {
            if (drill.set.sound)                  /* the FM-1 speaks, or the piano of one's own does (GLO) */
                voice_on((int)d1, (int)d2);
            if (screen == SCR_CHORD)
                chord_hold((int)d1, 1);
            else if (drill_active()) {
                int r = drill_key(&drill, (int)d1, 1, plat_ms());
                if (r)
                    ui.redraw = 1;
            }
        } else if ((st & 0xF0u) == 0x80u || ((st & 0xF0u) == 0x90u && !d2)) {
            voice_off((int)d1);
            if (screen == SCR_CHORD)
                chord_hold((int)d1, 0);
            else if (drill_active())
                drill_key(&drill, (int)d1, 0, plat_ms());
        }
    }
}

/* ------------------------------------------------------------------ input --- */
static void menu_turn(int d)
{
    int p = menu_pick + d;
    menu_pick = p < 0 ? 0 : p >= MENU_N ? MENU_N - 1 : p;
    ui.redraw = 1;
}

static void menu_enter(void)
{
    static const uint8_t KIND[MENU_N] = {DRILL_SCALES, DRILL_ARPS, DRILL_PROGS, DRILL_FLOW, 0};
    drill_set_t old = drill.set, want;
    if (menu_pick == MENU_CHORD) {               /* no exercise to build: the player's own notes are the score */
        chord_enter();
        return;
    }
    drill.set.kind = KIND[menu_pick];
    if (drill.set.kind == DRILL_ARPS && drill.set.shape > SHAPE_2OCT)
        drill.set.shape = SHAPE_1OCT;                 /* an arpeggio knows only the two octave shapes (PLAN M3) */
    if (drill.set.kind == DRILL_PROGS) {
        if (drill.set.shape >= NPATTERNS)
            drill.set.shape = PAT_BLOCK;              /* a progression's shapes are its three patterns (PLAN M5) */
        if (drill.set.oct < -1 || drill.set.oct > 1)
            drill.set.oct = 0;                        /* and its register is one octave either side of C3..E4 */
    }
    if (drill.set.kind == DRILL_FLOW)
        drill.flow_seed = plat_ms() ? plat_ms() : 1u;   /* (the register: build_flow already clamps it to the key's
                                                         * own reach - flow_oct_bounds - so a saved oct is kept) */
    want = drill.set;
    if (drill_commit(0, &old) == 0) {
        screen = SCR_DRILL;
        mine_bar = 0;
        return;
    }
    /* An octave carried in from another family can be one this exercise does not fit - a two-octave scale at OCT+ is
     * the case the owner hit (a progression's BROKEN 1, HOME, SCALES, SEL: the exercise was refused and the menu would
     * not open it, 2026-11-17). The menu is the way in, so the register comes back to the frame's own rather than
     * leaving the player outside; the knob still moves it again. */
    if (want.oct != 0) {
        drill.set = want;
        drill.set.oct = 0;
        if (drill_commit(0, &old) == 0) {
            screen = SCR_DRILL;
            mine_bar = 0;
            modal("OCT 0");
        }
    }
}

/* A knob's turn is a step count and only its value modulo the number of gears matters: a fast turn and a slow one
 * land on the same value, and a reverse turn off the bottom wraps to the top (a knob can turn more than a notch
 * between two frames - see drill_shape_step). A plain modulo is not enough: C truncates a negative one toward zero,
 * which would leave the setting outside its table. */
static int wrap(int v, int n)
{
    v %= n;
    return v < 0 ? v + n : v;
}

static void drill_turn(int role, int d)
{
    drill_set_t *s = &drill.set, old = drill.set;
    switch (role) {
    case EN_SELECT:
        if (s->kind == DRILL_ARPS)
            s->chord = (uint8_t)wrap(s->chord + d, NCHORDS);   /* the chord, where a scale is the scale */
        else if (s->kind == DRILL_PROGS)                                /* the thirteen, then the player's own */
            s->prog = (uint8_t)wrap(s->prog + d, PROG_MINE + 1);
        else
            s->scale = (uint8_t)wrap(s->scale + d, NSCALES);
        break;
    case EN_K1: s->root = (uint8_t)drill_root_step(s, d); break;   /* the books' order: C G D A E B F# Db Ab Eb Bb F */
    case EN_K2:
        if (s->kind == DRILL_FLOW) {
            s->flow_pat = (uint8_t)wrap(s->flow_pat + d, NFLOW_PAT);
            drill.flow_seed = plat_ms() ? plat_ms() : 1u;
            break;
        }
        drill_shape_step(d);
        return;
    case EN_K3:                                      /* the speed alone: the round is not started again */
        s->speed = (uint8_t)wrap(s->speed + d, DRILL_SPEEDS);
        staff_speed(DRILL_SPEED[s->speed]);
        ui.redraw = 1;
        return;
    case EN_K4: s->help = (uint8_t)wrap(s->help + d, NHELP); ui.redraw = 1; return;
    case EN_ALGO:
        if (s->kind == DRILL_PROGS) {
            char t[16];
            int bar;
            if (s->prog != PROG_MINE)
                return;                           /* the left hand is the exercise: there is no other to change to */
            bar = mine_bar;                       /* the slot the cursor stands on, which PRESET moved */
            if (bar == 0)                         /* the first bar always has a chord: a progression that starts with
                                                   * nothing has nothing to play */
                s->mine.deg[0] = (uint8_t)(wrap((int)s->mine.deg[0] - 1 + d, 7) + 1);
            else
                s->mine.deg[bar] = (uint8_t)wrap((int)s->mine.deg[bar] + d, 8);   /* 1..7, then 0 (the end), then 1 */
            drill_commit(1, &old);                /* (a rebuild, and PLAY runs on through it) */
            mine_cursor(bar);
            t[0] = 0;
            if (s->mine.deg[bar]) {
                text_cat(t, "DEGREE ");
                int_text(s->mine.deg[bar], t + 7);
            } else
                text_cat(t, "END");
            modal(t);
            return;
        }
        s->hand = (uint8_t)wrap(s->hand + d, NHANDS);   /* the hand and its fingering */
        break;
    case EN_PRESET:                                  /* the seek: along the exercise, a note a notch */
        if (drill.set.kind == DRILL_FLOW) {
            char t[16];
            s->flow_span = (uint8_t)wrap(s->flow_span + d, NFLOW_SPAN);
            drill.flow_seed = plat_ms() ? plat_ms() : 1u;
            drill_commit(1, &old);
            t[0] = 0;
            text_cat(t, "SPAN ");
            text_cat(t, flow_span_name(s->flow_span));
            modal(t);
            return;
        }
        if (drill.set.kind == DRILL_PROGS && drill.set.prog == PROG_MINE) {
            /* the player's own: a *bar* a notch over the eight slots, written or not, and the screen says which */
            char t[16];
            mine_cursor((int)mine_bar + d);
            t[0] = 0;
            text_cat(t, "BAR ");
            int_text(mine_bar + 1, t + 4);
            if (mine_bar >= drill.score.bars)
                text_cat(t, " EMPTY");
            modal(t);
            return;
        }
        if (!drill.done) {
            int p = drill.pos + d;
            drill.pos = (uint8_t)(p < 0 ? 0 : p >= drill.n ? drill.n - 1 : p);
            drill.struck = 0;
            drill.struck_n[0] = drill.struck_n[1] = drill.struck_n[2] = drill.struck_n[3] = 0;
            drill.wrong = 0;
            drill.wrong_pc = -1;
            drill.ok_at = 0;
            staff_settle(drill_slot_abs(&drill));
            ui.redraw = 1;
        }
        return;
    default:
        return;
    }
    if (drill.set.kind == DRILL_FLOW)
        drill.flow_seed = plat_ms() ? plat_ms() : 1u;
    drill_commit(1, &old);                     /* a setting turned in the drill keeps PLAY running */
    if (role == EN_SELECT && drill.set.kind == DRILL_PROGS) {
        /* SELECT walks the progressions, so it says which one it landed on: its name in the books' words and its
         * numerals under it, or MY OWN for the player's. The scores' labels say the same thing on the staff. The
         * buffer holds the longest the table makes - eight bars of six-char numerals ("Imaj7") and the spaces
         * between them; modal() cuts what it draws at its own width. */
        char t[56];
        int i;
        mine_bar = 0;
        if (drill.set.prog == PROG_MINE)
            modal("MY OWN");
        else {
            t[0] = 0;
            for (i = 0; i < drill.score.bars; i++) {
                const char *p = drill.score.bar_roman[i];
                if (i && t[0])
                    text_cat(t, " ");
                text_cat(t, p);
            }
            modal2(prog_name(drill.set.prog), t);
        }
    }
    if (role == EN_ALGO && drill.set.kind != DRILL_PROGS)
        modal(drill.set.hand == HAND_RH ? "RIGHT HAND" : "LEFT HAND");
}

/* The MIDI queue belongs to the main loop: on the device app_render() runs inside the ALNK0 audio interrupt, and a
 * note event handled there would write the drill's state under the loop's feet (the M3 review's finding - a race the
 * host and the browser cannot show, being one thread). */
static void input(void)
{
    uint32_t keys = plat_keys(), btn = plat_buttons(), k;
    int e, role;
    drill_ready(&drill, staff_settled());        /* (the queue's arrival, which gates a progression's chord) */
    midi_in();
    for (k = 0; k < DRILL_KEYS; k++) {
        uint32_t bit = 1u << k;
        int32_t note = drill_key_midi((int)k, drill.ko);
        if ((keys & bit) && !(ui.keys & bit)) {
            key_pitch[k] = note;                  /* (the pitch it sounds now: OCT- may change it before the release) */
            if (drill.set.sound)
                voice_on(note, 100);
            plat_midi_send(0x09u | 0x90u << 8 | (uint32_t)note << 16 | 100u << 24, TO_USB | TO_BLE);
            if (screen == SCR_CHORD)
                chord_hold(note, 1);
            else if (drill_active()) {
                int r = drill_key(&drill, note, 1, plat_ms());
                if (r)
                    ui.redraw = 1;
            }
        } else if (!(keys & bit) && (ui.keys & bit)) {
            if (key_pitch[k] >= 0)
                note = key_pitch[k];              /* the pitch it was struck at, whatever the octave is now */
            key_pitch[k] = -1;
            voice_off(note);
            plat_midi_send(0x08u | 0x80u << 8 | (uint32_t)note << 16, TO_USB | TO_BLE);
            if (screen == SCR_CHORD)
                chord_hold(note, 0);
            else if (drill_active() && drill_key(&drill, note, 0, plat_ms()))
                ui.redraw = 1;                    /* a chord note let go takes its green back to amber (0.5.26) */
        }
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        if (screen == SCR_CHORD) {
            if (k == B_HOME)
                chord_leave();
            else if (k == B_SEL)
                chord_clear();                    /* let go of everything: a fresh answer from an empty keyboard */
            else if (k == B_ARP) {
                chord_view = wrap(chord_view + 1, NCHORD_VIEW);
                chord_rebuild();
                modal(CHORD_VIEW_NAME[chord_view]);
            } else if (k == B_ENV) {
                chord_spell = wrap(chord_spell + 1, NSPELL);
                chord_rebuild();
                modal(CHORD_SPELL[chord_spell]);
            } else if (k == B_GLO) {
                drill.set.sound = (uint8_t)!drill.set.sound;
                if (!drill.set.sound)
                    voice_all_off();
                modal(drill.set.sound ? "SOUND ON" : "SOUND OFF");
            } else if (k == B_SAVE)
                app_say(set_store() == 0 ? "SAVED" : "SAVE FAILED", "");
            else if (k == B_REC)
                bt_button();
            else
                app_say("BUTTON", "");
            continue;
        }
        if (k == B_HOME) {
            if (screen == SCR_DRILL) {
                screen = SCR_PRACTICE;
                ui.redraw = 1;
            }
        } else if (k == B_SEL) {
            if (screen == SCR_PRACTICE)
                menu_enter();
            else if (screen == SCR_DRILL) {
                if (drill.set.kind == DRILL_FLOW)
                    drill.flow_seed = plat_ms() ? plat_ms() : 1u;
                drill_commit(0, 0);                   /* go: from the first note, and stand there */
            }
        } else if (k == B_PLAY) {
            if (screen == SCR_DRILL) {
                if (drill.done) {
                    drill_commit(0, 0);
                    staff_pause(0);
                } else
                    staff_play();
                if (!staff_paused() && drill.set.metro)
                    beat_from_cursor();
                ui.redraw = 1;
            }
        } else if (k == B_OCTDN || k == B_OCTUP) {
            int omin = (drill.set.kind == DRILL_PROGS) ? -1 : -2;
            int omax = (drill.set.kind == DRILL_PROGS) ? 1 : 2;
            int o = drill.set.oct + (k == B_OCTUP ? 1 : -1);
            if (drill.set.kind == DRILL_FLOW)
                flow_oct_bounds(drill.set.scale, drill.set.root, drill.set.flow_pat,
                                drill.set.hand, drill.set.flow_span, &omin, &omax);
            if (o >= omin && o <= omax) {
                drill_set_t old = drill.set;
                drill.set.oct = (int8_t)o;
                if (drill.set.kind == DRILL_FLOW)
                    drill.flow_seed = plat_ms() ? plat_ms() : 1u;
                drill_commit(1, &old);
            }
        } else if (k == B_ARP) {
            /* ARP: the arpeggio's position, a press a step (the root, then the inversions - PLAN M3.5) - or, in the
             * player's own progression, its mode: major or minor, the key's own triads either way */
            if (screen == SCR_DRILL && drill.set.kind == DRILL_PROGS && drill.set.prog == PROG_MINE) {
                drill_set_t old = drill.set;
                drill.set.mine.minor = (uint8_t)!drill.set.mine.minor;
                drill_commit(1, &old);
                mine_cursor(mine_bar);
                modal(drill.set.mine.minor ? "MINOR" : "MAJOR");
            } else if (screen == SCR_DRILL && drill.set.kind == DRILL_ARPS) {
                drill_set_t old = drill.set;
                uint8_t want = (uint8_t)((drill.set.pos + 1) % drill_pos_count(&drill.set));
                char t[24];
                drill.set.pos = want;
                drill_commit(1, &old);
                if (drill.set.pos == want) {              /* (a refusal says so itself) */
                    t[0] = 0;
                    text_cat(t, "POSITION ");
                    text_cat(t, drill_pos_name(want));
                    modal(t);
                }
            } else
                app_say("BUTTON", "");
        } else if (k == B_GLO) {
            drill.set.sound = (uint8_t)!drill.set.sound;   /* the piano alone, or the FM-1 too */
            if (!drill.set.sound)
                voice_all_off();
            modal(drill.set.sound ? "SOUND ON" : "SOUND OFF");
        } else if (k == B_SEQ) {
            drill.set.metro = (uint8_t)!drill.set.metro;
            if (!drill.set.metro) {
                beat_next = 0;
                beat_n = 0;
                beat_abs = -1;
                drill.win_to = 0;
                staff_goal(drill_slot_abs(&drill));  /* wait mode takes the queue back where the cursor is */
            } else
                beat_abs = drill_slot_abs(&drill) - 1;
            modal(drill.set.metro ? "METRONOME ON" : "METRONOME OFF");
        } else if (k == B_SAVE) {
            app_say(set_store() == 0 ? "SAVED" : "SAVE FAILED", "");
        } else if (k == B_REC) {
            bt_button();
        } else if (k == B_ENV) {
            if (drill.set.kind == DRILL_FLOW) {
                drill.set.flow_strict = (uint8_t)!drill.set.flow_strict;
                ui.redraw = 1;
                modal(drill.set.flow_strict ? "EXACT PITCH" : "ANY OCTAVE");
            } else {
                drill_set_t old = drill.set;
                drill.set.kb = drill.set.kb == KB_FM1 ? KB_PIANO : KB_FM1;
                drill_commit(1, &old);
                modal(drill.set.kb == KB_FM1 ? "FM-1 KEYS" : "A PIANO\'S KEYS");
            }
        } else {
            app_say("BUTTON", "");
        }
    }
    for (role = 0; role < NE; role++) {
        if ((e = plat_enc(role)) == 0)
            continue;
        if (screen == SCR_CHORD) {
            if (role == EN_K1) {
                chord_view = wrap(chord_view + e, NCHORD_VIEW);
                chord_rebuild();
                modal(CHORD_VIEW_NAME[chord_view]);
            } else if (role == EN_K2) {
                chord_spell = wrap(chord_spell + e, NSPELL);
                chord_rebuild();
                modal(CHORD_SPELL[chord_spell]);
            }
            ui.redraw = 1;
            continue;
        }
        if (screen == SCR_PRACTICE) {
            if (role == EN_SELECT)
                menu_turn(e);
        } else
            drill_turn(role, e);
        ui.redraw = 1;
    }
    ui.keys = keys;
    ui.btn = btn;                                /* (the lights are the frame's business: see app_frame) */
}

void app_input_only(void)
{
    input();
}

/* ----------------------------------------------------------------- screen --- */
/* The menu: the product's page, in three bands. The head carries the rose, the name, the version and what the product
 * is; the list carries the three exercises, one a row, a knob's turn moving the amber cursor; the foot carries the
 * three controls in the grammar the drill's screens use (the control bright, its job quiet). The head and the foot do
 * not change, so they are painted once, when the screen is entered; only the list is sent on a turn - 57.6 KB, inside
 * the panel's refresh, where every transfer the browser receives is a repaint (the owner: "every detent flashes the
 * page", fixed in 0.5.14). Three transfers on entry, one a turn. */
#define MENU_TOP 64u                          /* the head: the rose and the two words */
#define MENU_ROWS 120u                        /* the list: the one band a turn repaints */
#define MENU_FOOT (240u - MENU_TOP - MENU_ROWS)
#define MENU_MARK_X 10u
#define MENU_TEXT_X (MENU_MARK_X + MARK_W + 10)
#define MENU_MARK_Y ((MENU_TOP - MARK_H) / 2)
static uint8_t menu_clear = 1;                /* the bands outside the list are not ours to trust yet */
static uint8_t menu_writes;                   /* the panel writes the last draw of the menu asked for: 1, or 3 on
                                               * entry. A turn of a knob was 4 (a full clear and two draws) and the
                                               * clear is what flashed: the test reads this number (0.5.14). */

/* The foot's line, one size up from the drill's own: the menu has the room and a passer-by reads it once. */
static void menu_hints(int32_t y)
{
    static const struct hint H[3] = {{"SELECT", "MOVE"}, {"SEL", "IN"}, {"HOME", "BACK"}};
    int32_t w = 0, x;
    int i;
    for (i = 0; i < 3; i++)
        w += text_w(&FONT_S, H[i].k) + 5 + text_w(&FONT_S, H[i].w) + (i < 2 ? 10 : 0);
    for (i = 0, x = (240 - w) / 2; i < 3; i++) {
        x = cv_text(x, y, &FONT_S, H[i].k, C_WHITE);
        x = cv_text(x + 5, y, &FONT_S, H[i].w, C_GRAY);
        x += 10;
    }
}

static void draw_menu(void)
{
    static const char *const M[MENU_N] = {"SCALES", "ARPEGGIOS", "PROGRESSIONS", "SCALE FLOW", "CHORD ID"};
    int i, x, y;
    menu_writes = 0;
    if (menu_clear) {
        cv_begin(240, MENU_TOP, C_BLACK);                    /* the head, a pixel of rose at a time */
        for (y = 0; y < MARK_H; y++)
            for (x = 0; x < MARK_W; x++)
                cv_rect(MENU_MARK_X + x, MENU_MARK_Y + y, 1, 1, MARK_PAL[MARK_IDX[y * MARK_W + x]]);
        cv_text(MENU_TEXT_X, 6, &FONT_M, APP_NAME, C_WHITE);
        cv_text(MENU_TEXT_X, 36, &FONT_T, "PIANO PRACTICE", C_GRAY);
        cv_text(234 - text_w(&FONT_XS, "v" APP_VERSION), 34, &FONT_XS, "v" APP_VERSION, C_DIM);
        cv_blit(0, 0);
        cv_begin(240, MENU_FOOT, C_BLACK);                   /* the foot: bottom rule matching list rows + controls */
        cv_rect(8, 0, 224, 1, C_LINE);
        menu_hints(20);
        cv_blit(0, MENU_TOP + MENU_ROWS);
        menu_clear = 0;
        menu_writes = 2;
    }
    cv_begin(240, MENU_ROWS, C_BLACK);
    cv_rect(8, 0, 224, 1, C_LINE);                           /* the head's rule, over the list's own band */
    for (i = 0; i + 1 < MENU_N; i++)                         /* and the rows' rules, 24 px pitch: five rows in 120 */
        cv_rect(8, 1 + i * 24 + 23, 224, 1, C_LINE);
    for (i = 0; i < MENU_N; i++) {
        int on = i == menu_pick;
        int32_t r = 1 + i * 24;
        if (on) {
            cv_rect(0, r, 240, 23, C_LINE);
            cv_rect(0, r, 4, 23, C_HI);                      /* the amber edge is where the player is */
        }
        cv_text(24, r + 2, &FONT_M, M[i], on ? C_HI : C_GRAY);
    }
    cv_blit(0, MENU_TOP);
    menu_writes++;
}

/* The bottom two rows' left ends, below every finger number (the lowest ledger line's ends around y=213: the M3
 * review's pixel finding is why the bands came down here at all): the help level stays in its corner at the bottom
 * (y=227), where it has always been, because it is always there; and NEEDS PIANO - which only some exercises ask for -
 * sits on the row above it (y=214), where the buttons' hint band starts at x=91 and the ask ends at 58. That row's
 * band is the short one on purpose: the encoders' band would start at x=56 and leave the word two pixels of overlap
 * (0.5.25, the owner: "GUIDE and FRAME are always there; NEEDS PIANO is occasional - put it above the corner").
 *
 * NEEDS PIANO is for a hand at the panel alone, and it says what the exercise wants: an external keyboard, which is
 * half the firmware's point (a bass register after OCT-, a two-octave run, a fourth position). While a Bluetooth piano
 * of one's own is connected (REC) the word is not drawn at all - the practice is where it belongs - and while there is
 * none it blinks (0.5.24, the owner: "if no piano is connected, better let NEEDS PIANO blink so it is noticed"). A
 * word that blinks asks for something; a word that stands still is furniture. */
static int needs_piano(void)
{
    return drill.wide && drill_exact_pitch(&drill.set) && !btdev_ready();
}

static void draw_footer(void)                /* into the canvas of half 1 (its rows 120..239 are local 0..119) */
{
    static const char *const H[NHELP] = {"GUIDE", "FRAME", "ANCHOR", "BLIND"};
    cv_text(6, 227 - 120, &FONT_T, H[drill.set.help], C_GRAY);
    if (needs_piano() && blink_on())
        cv_text(6, 214 - 120, &FONT_T, "NEEDS PIANO", C_HI);
}

static int scr_half;                         /* which half of the panel this frame paints */
static uint8_t scr_pending;                  /* frames still to paint after a change (two: a half each) */
static uint8_t np_shown;                     /* the footer's NEEDS PIANO was drawn on the last paint (its blink) */
static int8_t drawn = -1;                    /* the screen last painted: a new screen must clear the panel */

/* Chord ID's screen: the held notes on the staff, their name above it, the notes' own names below it. The staff is
 * parked at the cursor (no queue on this screen), and the name is the identifier's own string, so what it says and
 * what the staff shows cannot drift apart: both are rebuilt from the same held-note bits on every key event. */
static void draw_chord(void)
{
    char names[32] = {0}, n[5];                 /* empty with no notes: never print uninitialised stack bytes */
    uint16_t seen = 0;
    int i, j, len = 0;
    hud_update();
    staff_bg(C_BLACK);
    staff_aids(0, 0, 0);
    staff_held(chord_pcs, chord_held, 1);
    scr_half ^= 1;                            /* the halves take turns, as on the drill's screen */
    staff_paint(scr_half);
    if (scr_half == 0) {
        if (ui.msg_until) {
            char t[48];
            t[0] = 0;
            text_cat(t, ui.msg[0]);
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
            cv_rect(0, 0, 240, STAFF_HUD, C_BLACK);
            cv_text(6, 4, &FONT_XS, t, C_HI);
        } else
            draw_hud();
        if (hud_r[0])
            cv_text(234 - text_w(&FONT_XS, hud_r), 4, &FONT_XS, hud_r, C_GRAY);
        if (chord.sym[0]) {
            int32_t w = text_w(&FONT_B, chord.sym);
            cv_text((240 - w) / 2, 39, &FONT_B, chord.sym, C_HI);
        } else
            cv_text((240 - text_w(&FONT_XS, "PLAY 3 NOTES")) / 2, 43, &FONT_XS, "PLAY 3 NOTES", C_DIM);
        draw_hints(0);
    } else {
        for (i = 0; i < 128; i++) {
            int pc;
            if (!(chord_held[i >> 5] & (1u << (i & 31))))
                continue;
            pc = i % 12;
            if (seen & (1u << pc))            /* the same note in two octaves is still one name here */
                continue;
            seen |= (uint16_t)(1u << pc);
            chord_pc_name(pc, chord_spell, n);
            for (j = 0; n[j] && len + j + 2 < (int)sizeof names; j++)
                names[len + j] = n[j];
            len += j;
            if (len + 2 >= (int)sizeof names)
                break;
            names[len++] = ' ';
            names[len] = 0;
        }
        cv_text(6, 196 - 120, &FONT_XS, names, C_WHITE);
        draw_hints(1);
    }
    cv_blit(0, (uint32_t)(scr_half * 120));
    if (ui.modal_until)                          /* the view and spelling boxes cross the halves, as on the drill */
        draw_modal();
}

/* One half a frame, and everything that is drawn in that half goes into the same canvas: 57.6 KB a transfer, which
 * fits the panel's 16.7 ms refresh. Both halves (115 KB, 21 ms) do not, and the FM-1 has no TE line to hide the seam -
 * that was the flashing a player saw while the queue scrolled. */
static void draw(void)
{
    if (drawn != (int8_t)screen) {               /* a new screen: the menu's block has to clear the rest of the panel */
        drawn = (int8_t)screen;
        menu_clear = 1;
    }
    if (screen == SCR_PRACTICE) {
        draw_menu();
        return;
    }
    if (screen == SCR_CHORD) {
        draw_chord();
        return;
    }
    hud_update();
    {
        uint16_t bg = beat_now() ? C_LIT : C_BLACK;    /* the beat: the canvas, one step up */
        draw_bg = bg;
        staff_bg(bg);
        staff_aids(drill.set.help <= HELP_FRAME, drill.set.help == HELP_GUIDE,
                   drill.set.help != HELP_BLIND);   /* a progression's numerals: gone at BLIND (PLAN M5) */
    }
    staff_held(drill.held, drill.held_n, drill_exact_pitch(&drill.set));   /* the cursor's chord: the notes the hand holds */
    scr_half ^= 1;                               /* the halves take turns */
    staff_paint(scr_half);
    if (scr_half == 0) {                         /* rows 0..119: the HUD, the knobs' line, a message, the modal */
        if (ui.msg_until) {
            char t[48];
            int32_t i;
            t[0] = 0;
            text_cat(t, ui.msg[0]);
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
            cv_rect(0, 0, 240, STAFF_HUD, draw_bg);   /* the message takes the HUD's place */
            cv_text(6, 4, &FONT_XS, t, C_HI);
            (void)i;
        } else
            draw_hud();
        draw_hints(0);
    } else {                                     /* rows 120..239: the footer and the bottom two lines */
        draw_footer();
        draw_hints(1);
    }
    cv_blit(0, (uint32_t)(scr_half * 120));
    if (ui.modal_until)                          /* the one band that crosses the halves: its own transfer */
        draw_modal();
}

void app_init(void)
{
    int i;
    for (i = 0; i < DRILL_KEYS; i++)
        key_pitch[i] = -1;
    voice_init();                                /* the voice's tables, before the audio interrupt can ask for one */
    set_load();
    drill.set = set.drill;
    screen = SCR_PRACTICE;
    menu_pick = MENU_SCALES;
    staff_init(&drill.score);
    drill_commit(0, 0);
    staff_goal(0);
    chord_view = set.chord_view;                 /* the live copies the store's, as the drill's settings are */
    chord_spell = set.chord_spell;
    chord_zero(chord_held, sizeof chord_held);
    chord_identify(&chord, 0, 0, chord_spell);
    chord_was_paused = 1;
    chord_was_slot = 0;
    set_dirty = 0;                               /* the first picture is the store's: SAVE has nothing to do yet */
#ifdef PLAT_HOST
    cpu_q4 = 0;                                  /* (a reboot measures the render afresh) */
#endif
}

void app_splash(void)                    /* the logo, as big as the screen allows room for */
{
    /* The picture is a 256-colour palette and one index a pixel (tools/make_splash.py): 208 x 208 of it is 43 KiB,
     * where the same picture in RGB565 would be 86. It is expanded a band of rows at a time, through the palette, into
     * one small buffer - the panel takes RGB565 in its own byte order, which the palette already holds. */
    enum { BAND = 8 };
    static uint16_t row[BAND * SPLASH_PX] PLAT_POOL;   /* (the pool: big, zeroed at boot, not the tight RAM) */
    int32_t x0 = (240 - SPLASH_PX) / 2, y0 = (240 - SPLASH_PX) / 2, y, i;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    for (y = 0; y < SPLASH_PX; y += BAND) {
        int rows = SPLASH_PX - y < BAND ? SPLASH_PX - y : BAND;
        for (i = 0; i < rows * SPLASH_PX; i++)
            row[i] = SPLASH_PAL[SPLASH_IDX[(y + i / SPLASH_PX) * SPLASH_PX + i % SPLASH_PX]];
        lcd_blit((uint32_t)x0, (uint32_t)(y0 + y), SPLASH_PX, (uint32_t)rows, row);
    }
}

void app_ui_init(void)
{
    /* The platform has already put the boot picture on the panel (APP_SPLASH), so the app does not draw it again: the
     * second blit was a visible blink, and holding it two seconds made the player wait on a logo. The picture stays for
     * exactly the boot's own time and the first frame of the practice paints over it (the owner, 2026-11-17). */
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t now = plat_ms();
    input();
    speak();
    lights();                                    /* once a frame: app_input_only runs the loop bare, and a matrix
                                                  * written per loop iteration tears against the panel's scan */
    if (screen == SCR_DRILL) {
        drill_ready(&drill, staff_settled());
        if (drill_tick(&drill, now))
            ui.redraw = 1;
        if (drill.pos != shown_pos) {               /* a note was taken: the queue goes on */
            if (drill.set.metro)
                metro_advance(now);                 /* timed to the next click */
            else if (drill.set.kind != DRILL_PROGS) /* a scale's step is a beat: the next note reaches the cursor one
                                                     * beat after the last was struck, the green's dwell included, so
                                                     * the tempo is the pace and not the dwell plus the pace */
                staff_glide(drill_slot_abs(&drill), beat_ms() > drill_dwell(&drill)
                                                        ? beat_ms() - drill_dwell(&drill) : 1u);
            else
                staff_goal(drill_slot_abs(&drill)); /* the step's own *slot*: a chord a bar travels a bar, not a beat */
            ui.redraw = 1;
            shown_pos = drill.pos;
        }
        beats(now);
        if (staff_frame(now))
            ui.redraw = 1;
    }
    bt_tick();
    if (screen == SCR_DRILL) {                   /* the footer's NEEDS PIANO blinks on its own: each turn of its
                                                  * half second is a paint, whether or not the queue is moving */
        int np = needs_piano() && blink_on();
        if (np != np_shown) {
            np_shown = (uint8_t)np;
            ui.redraw = 1;
        }
    }
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (ui.modal_until && now >= ui.modal_until) {
        ui.modal_until = 0;
        ui.redraw = 1;
    }
    if (ui.beat_until && now >= ui.beat_until) {
        ui.beat_until = 0;
        ui.redraw = 1;
    }
    if (ui.redraw) {                             /* a change is painted over two frames, a half each - the menu,
                                                  * which is one block, in a single transfer */
        ui.redraw = 0;
        scr_pending = screen == SCR_PRACTICE ? 1 : 2;
    }
    if (scr_pending) {
        scr_pending--;
        draw();
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "screen"))
        *got = screen;
    else if (!strcmp(what, "step"))
        *got = drill.pos;
    else if (!strcmp(what, "notes"))
        *got = drill.n;
    else if (!strcmp(what, "first"))                  /* the MIDI note the exercise starts on */
        *got = drill.n ? music_midi(&drill.score.step[0].note[0]) : -1;
    else if (!strcmp(what, "winfrom"))                /* (the window's edges, for a script that lands on a beat) */
        *got = (int32_t)drill.win_from;
    else if (!strcmp(what, "winto"))
        *got = (int32_t)drill.win_to;
    else if (!strcmp(what, "now"))
        *got = (int32_t)plat_ms();
    else if (!strcmp(what, "window"))                 /* 1: the metronome's window is open now */
        *got = drill.win_to && (int32_t)(plat_ms() - drill.win_from) >= 0
               && (int32_t)(drill.win_to - plat_ms()) >= 0 ? 1 : 0;
    else if (!strcmp(what, "mark"))                   /* the step at the cursor: 0 waits, 1 played, 2 wrong */
        *got = drill.score.step[drill.pos].mark;
    else if (!strcmp(what, "wrongsteps")) {           /* steps the clock has passed unplayed */
        int i, n = 0;
        for (i = 0; i < drill.n; i++)
            if (drill.score.step[i].mark == 2)
                n++;
        *got = n;
    }
    else if (!strcmp(what, "wide"))                   /* 1: the exercise reaches past the panel's 27 keys */
        *got = drill.wide;
    else if (!strcmp(what, "piano"))                  /* 1: a Bluetooth piano of one's own is connected (REC) */
        *got = btdev_ready();
    else if (!strcmp(what, "npiano"))                 /* 1: the footer asks for one (out of reach, and none here) */
        *got = needs_piano();
    else if (!strcmp(what, "sound"))                  /* 1: the FM-1 speaks; 0: silent, for a piano of one's own */
        *got = drill.set.sound;
    else if (!strcmp(what, "live")) {                 /* how many buttons glow on this screen */
        uint32_t m = live_buttons();
        int n = 0;
        while (m) {
            n += (int)(m & 1u);
            m >>= 1;
        }
        *got = n;
    }
    else if (!strcmp(what, "done"))
        *got = drill.done;
    else if (!strcmp(what, "paused"))
        *got = staff_paused();
    else if (!strcmp(what, "play"))                   /* PLAY's light: 2 lit, 1 the steady glow at rest, 0 dark */
        *got = play_light;
    else if (!strcmp(what, "heldnotes")) {            /* the cursor's chord: how many of its notes the hand holds
                                                       * (the green ones, 0.5.26) */
        const step_t *st = staff_step_at_cursor();
        int i, n = 0;
        if (st)
            for (i = 0; i < st->count; i++)
                n += staff_note_held(&st->note[i]);
        *got = n;
    }
    else if (!strcmp(what, "beat"))
        *got = beat_now();
    else if (!strcmp(what, "goal"))                   /* the slot the queue heads for (absolute, in a ring) */
        *got = staff_slot();
    else if (!strcmp(what, "settled"))
        *got = staff_settled();
    else if (!strcmp(what, "pos"))
        *got = staff_pos_milli();
    else if (!strcmp(what, "scale"))
        *got = drill.set.scale;
    else if (!strcmp(what, "chord"))
        *got = drill.set.chord;
    else if (!strcmp(what, "inv"))                    /* the arpeggio's position: 0 the root, then the inversions */
        *got = drill.set.pos;
    else if (!strcmp(what, "kind"))
        *got = drill.set.kind;
    else if (!strcmp(what, "prog"))                   /* which of the thirteen progressions */
        *got = drill.set.prog;
    else if (!strcmp(what, "bars"))                   /* the bars of the period */
        *got = drill.score.bars;
    else if (!strcmp(what, "bar"))                    /* the bar of the loop the cursor is in, 0-based */
        *got = drill_bar(&drill);
    else if (!strcmp(what, "loop"))                   /* how many periods the loop has been round */
        *got = (int)drill.loop;
    else if (!strcmp(what, "labels"))                 /* the bars' chord(degree) labels (0 at BLIND) */
        *got = staff_label_count();
    else if (!strcmp(what, "minor"))                  /* 1: MY OWN is written in a minor key */
        *got = drill.set.mine.minor;
    else if (!strcmp(what, "mine"))                   /* the bar of MY OWN being written (0..7) */
        *got = mine_bar;
    else if (!strcmp(what, "deg"))                    /* its degree (0 = the end of the progression) */
        *got = drill.set.mine.deg[mine_bar];
    else if (!strcmp(what, "finger"))                 /* the first step's printed finger: 0 = the score gives none */
        *got = drill.score.step[0].finger[0];
    else if (!strcmp(what, "root"))
        *got = drill.set.root;
    else if (!strcmp(what, "shape"))
        *got = drill.set.shape;
    else if (!strcmp(what, "hand"))
        *got = drill.set.hand;
    else if (!strcmp(what, "oct"))
        *got = drill.set.oct;
    else if (!strcmp(what, "help"))
        *got = drill.set.help;
    else if (!strcmp(what, "speed"))
        *got = drill.set.speed;
    else if (!strcmp(what, "kb"))
        *got = drill.set.kb;
    else if (!strcmp(what, "flow_pat"))
        *got = drill.set.flow_pat;
    else if (!strcmp(what, "flow_span"))
        *got = drill.set.flow_span;
    else if (!strcmp(what, "flow_strict"))
        *got = drill.set.flow_strict;
    else if (!strcmp(what, "stream_head"))
        *got = (int)drill.score.stream_head;
    else if (!strcmp(what, "menu"))
        *got = menu_pick;
    else if (!strcmp(what, "chord_type"))
        *got = chord.type;
    else if (!strcmp(what, "chord_root"))
        *got = chord.root;
    else if (!strcmp(what, "chord_bass"))
        *got = chord.bass;
    else if (!strcmp(what, "chord_extra"))
        *got = chord.extra;
    else if (!strcmp(what, "chord_notes"))
        *got = chord_notes;
    else if (!strcmp(what, "chord_view") || !strcmp(what, "chord_clef"))
        *got = chord_view;
    else if (!strcmp(what, "chord_staves"))
        *got = chord_score.staves;
    else if (!strcmp(what, "chord_spell"))
        *got = chord_spell;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "menu_writes"))            /* the panel writes the menu's last draw asked for */
        *got = menu_writes;
    else if (!strcmp(what, "modal"))                  /* the box: 0 none, 1 one line, 2 a name over its numerals */
        *got = ui.modal_until ? (ui.modal2[0] ? 2 : 1) : 0;



    else if (!strcmp(what, "tones"))                  /* how many notes the step at the cursor asks for */
        *got = drill.pos < drill.n ? drill.score.step[drill.pos].count : 0;
    else if (what[0] == 'p' && what[1] == 'i' && what[2] == 't' && what[3] == 'c' && what[4] == 'h'
             && what[5] >= '0' && what[5] <= '9' && what[6] == 0) {   /* the MIDI of a step's first note */
        int n = what[5] - '0';
        *got = n < drill.n ? music_midi(&drill.score.step[n].note[0]) : -1;
    }
    else if (!strcmp(what, "note"))                   /* the note struck last: -1 when none is down */
        *got = voice_last_note();
    else if (!strcmp(what, "voices"))                 /* the voices held: a chord is a count, not the last key */
        *got = voice_count();
    else if (!strcmp(what, "vdrop"))                  /* events the ring was too full to take: 0 is the only good number */
        *got = voice_dropped();
    else if (what[0] == 'v' && what[1] == 'o' && what[2] == 'i' && what[3] == 'c' && what[4] == 'e'
             && what[5] >= '0' && what[5] < '0' + VOICE_MAX && what[6] == 0) {
        int n[VOICE_MAX], i = what[5] - '0';       /* the held notes, ascending: voice0 is the lowest */
        voice_notes(n, VOICE_MAX);
        *got = n[i];
    }
    else if (!strcmp(what, "cpu"))                    /* the render's share of the audio's own budget (the host's) */
        *got = (int)((cpu_q4 + 8u) / 16u);
    else if (!strcmp(what, "cl"))                     /* the clef of the staff the notes are on */
        *got = drill.score.clef[drill.score.step[0].staff];
    else if (!strcmp(what, "staff"))
        *got = drill.score.staves;
    else if (!strcmp(what, "stf"))
        *got = drill.score.step[0].staff;
    else if (what[0] == 's' && what[1] == 't' && what[2] == 'f' && what[3] >= '0' && what[3] <= '9'
             && what[4] == 0) {                   /* the staff a numbered step is written on (a split period) */
        int n = what[3] - '0';
        *got = n < drill.n ? drill.score.step[n].staff : -1;
    }
    else if (!strcmp(what, "metro"))
        *got = drill.set.metro;
    else if (!strcmp(what, "selftest"))
        *got = selftest_fails;
    else
        return 0;
    return 1;
}

int app_host_fails(void)
{
    return selftest_fails;
}

/* "reboot": the platform zeroes its own BSS and calls boot(), which calls app_init() - but the app's statics are not
 * BSS to the platform, so a reboot that only ran app_init() left the screen it was on, a modal's clock, the PLAY
 * blink's start and the queue's last position as they were, and a block that said "reboot" kept reading the state of
 * the block before it. This is the app's own boot state: every static back to what the device's zeroed RAM holds, and
 * app_init() then lays the store's settings over it. */
void app_host_reboot(void)
{
    int i;
    set = (app_set_t){0};
    drill = (drill_t){0};
    screen = SCR_PRACTICE;
    menu_pick = MENU_SCALES;
    set_dirty = 0;
    hud_r[0] = 0;
    bt_scan = 0;
    selftest_fails = 0;
    cpu_q4 = 0;
    for (i = 0; i < DRILL_KEYS; i++)
        key_pitch[i] = -1;
    draw_bg = C_BLACK;
    play_t0 = 0;
    run_was = 0;
    play_light = 0;
    beat_next = 0;
    beat_n = 0;
    beat_abs = 0;
    shown_pos = 0;
    mine_bar = 0;
    menu_clear = 1;
    menu_writes = 0;
    scr_half = 0;
    scr_pending = 0;
    np_shown = 0;
    drawn = -1;                                 /* a fresh boot repaints from scratch, not from the last screen */
    chord_zero(chord_held, sizeof chord_held);
    chord_zero(&chord_score, sizeof chord_score);
    chord_pcs = 0;
    chord_notes = 0;
    chord = (chord_id_t){0};
    chord_view = CHORD_VIEW_AUTO;
    chord_spell = SPELL_BOOKS;
    chord_was_paused = 0;
    chord_was_slot = 0;
    memset(&ui, 0, sizeof ui);
}

/* the host's clock, every simulated millisecond: the audio block's load, averaged, so a check can read a number that
 * is not one block's jitter (plat_cpu_pct is the last block's share of the 5.8 ms it had; the average is what a
 * script may assert on - see "expect cpu" in app/tests/basic.txt) */
void app_host_ms(void)
{
    cpu_q4 = (cpu_q4 * 15u + plat_cpu_pct() * 16u) / 16u;
}

int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)c;
    (void)d;
    if (!strcmp(cmd, "selftest")) {
        selftest_fails = music_selftest() + staff_selftest() + drill_selftest() + prog_selftest() + voice_selftest()
                       + flow_selftest() + chord_selftest();
        return 1;
    }
    if (!strcmp(cmd, "set")) {
        /* set WHAT N: a setting by number, so a case can own the state it starts in instead of inheriting the case
         * before it (a knob's turn is relative, so a block that began with "turn K3 16" depended on the gear the last
         * block left). A rebuilt exercise stands at its first note, as any change of exercise does. */
        drill_set_t old = drill.set;
        int v = atoi(b), rebuild = 1;
        if (!strcmp(a, "chord_view") || !strcmp(a, "chord_clef") || !strcmp(a, "chord_spell")) {
            if (!strcmp(a, "chord_view") || !strcmp(a, "chord_clef"))
                chord_view = wrap(v, NCHORD_VIEW);
            else
                chord_spell = wrap(v, NSPELL);
            chord_rebuild();
            return 1;
        }
        if (!strcmp(a, "kind"))
            drill.set.kind = (uint8_t)wrap(v, NDRILL);
        else if (!strcmp(a, "root"))
            drill.set.root = (uint8_t)wrap(v, 12);
        else if (!strcmp(a, "scale"))
            drill.set.scale = (uint8_t)wrap(v, NSCALES);
        else if (!strcmp(a, "shape"))
            drill.set.shape = (uint8_t)v;
        else if (!strcmp(a, "hand"))
            drill.set.hand = (uint8_t)wrap(v, NHANDS);
        else if (!strcmp(a, "oct"))
            drill.set.oct = (int8_t)v;
        else if (!strcmp(a, "chord"))
            drill.set.chord = (uint8_t)wrap(v, NCHORDS);
        else if (!strcmp(a, "pos"))
            drill.set.pos = (uint8_t)v;
        else if (!strcmp(a, "prog"))
            drill.set.prog = (uint8_t)wrap(v, PROG_MINE + 1);
        else if (!strcmp(a, "flow_pat"))
            drill.set.flow_pat = (uint8_t)wrap(v, NFLOW_PAT);
        else if (!strcmp(a, "flow_span"))
            drill.set.flow_span = (uint8_t)wrap(v, NFLOW_SPAN);
        else if (!strcmp(a, "flow_strict"))
            drill.set.flow_strict = (uint8_t)(v != 0), rebuild = 0;
        else if (!strcmp(a, "flow_seed"))         /* the WANDER's seed by number: a case that asserts its notes
                                                   * owns the run, not plat_ms() (which a reboot does not reset) */
            drill.flow_seed = (uint32_t)atoi(b);
        else if (!strcmp(a, "help"))
            drill.set.help = (uint8_t)wrap(v, NHELP), rebuild = 0;
        else if (!strcmp(a, "speed"))
            drill.set.speed = (uint8_t)wrap(v, DRILL_SPEEDS), rebuild = 0;
        else if (!strcmp(a, "kb"))
            drill.set.kb = (uint8_t)wrap(v, NKB), rebuild = 0;
        else if (!strcmp(a, "sound"))
            drill.set.sound = (uint8_t)(v != 0), rebuild = 0;
        else if (!strcmp(a, "metro"))
            drill.set.metro = (uint8_t)(v != 0), rebuild = 0;
        else
            return 0;
        if (rebuild) {
            if (drill_commit(0, &old) != 0)           /* (the old exercise comes back, and the script sees it) */
                return 1;
        } else if (!strcmp(a, "speed")) {
            staff_speed(DRILL_SPEED[drill.set.speed]);
            ui.redraw = 1;
        } else
            ui.redraw = 1;
        return 1;
    }
    if (!strcmp(cmd, "metro") && !strcmp(a, "beat")) {    /* a beat now: the script lands its notes on it */
        beat_force();
        return 1;
    }
    if (!strcmp(cmd, "view") && !strcmp(a, "at")) {
        staff_set_view(atoi(b), atoi(c));
        ui.redraw = 1;
        return 1;
    }
    if (!strcmp(cmd, "view") && !strcmp(a, "chord")) {
        if (screen != SCR_CHORD)
            chord_enter();
        else
            chord_clear();
        return 1;
    }
    if (!strcmp(cmd, "view") && !strcmp(a, "accidentals")) {
        staff_set_score(score_accidentals());
        ui.redraw = 1;
        return 1;
    }
    if (!strcmp(cmd, "view") && !strcmp(a, "splash")) {   /* the boot picture, for a shot of it */
        app_splash();
        ui.redraw = 0;                                 /* (the next frame must not paint over it) */
        return 1;
    }
    if (!strcmp(cmd, "view") && !strcmp(a, "score")) {
        staff_set_score(score_m1());
        ui.redraw = 1;
        return 1;
    }
    return 0;
}
#endif
