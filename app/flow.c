/* SPDX-License-Identifier: MPL-2.0 */
/* Scale Flow generator (flow.h): real-time infinite scale & sight-reading stream across the grand staff
 * (C2..C5 default, clamped to B1..D6 so no note ever needs a third ledger line). */
#include "flow.h"

#define FLOW_DIA_LO 13   /* B1: step -5 on bass clef, 2 ledger lines */
#define FLOW_DIA_HI 43   /* D6: step 13 on treble clef, 2 ledger lines */

static const char *const FLOW_PAT_NAME[NFLOW_PAT] = {
    "WANDER", "FLOW", "SEQ 3", "SEQ 4", "3RDS", "TRIADS", "7THS", "INV 1538", "BRK 8VE"
};

static const char *const FLOW_SPAN_NAME[NFLOW_SPAN] = {
    "1 OCT", "2 OCT", "3 OCT"
};

const char *flow_pat_name(int pat)
{
    return (pat >= 0 && pat < NFLOW_PAT) ? FLOW_PAT_NAME[pat] : "";
}

const char *flow_span_name(int span)
{
    return (span >= 0 && span < NFLOW_SPAN) ? FLOW_SPAN_NAME[span] : "";
}

int flow_accent_beats(int pat)
{
    return (pat == FLOW_SEQ3 || pat == FLOW_TRIADS) ? 3 : 4;
}

static uint32_t flow_rand(flow_gen_t *g)
{
    uint32_t x = g->rng ? g->rng : 0x6D2B79F5u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng = x;
    return x;
}

static int flow_minor(int scale)
{
    return scale == SCALE_MINOR_NATURAL || scale == SCALE_MINOR_HARMONIC ||
           scale == SCALE_MINOR_MELODIC || scale == SCALE_PENTATONIC_MINOR ||
           scale == SCALE_DORIAN || scale == SCALE_PHRYGIAN || scale == SCALE_LOCRIAN ||
           scale == SCALE_BLUES || scale == SCALE_ALTERED ||
           scale == SCALE_DIMINISHED_HW || scale == SCALE_DIMINISHED_WH ||
           scale == SCALE_HUNGARIAN_MINOR || scale == SCALE_HIRAJOSHI ||
           scale == SCALE_IN_SEN;
}

static int flow_scale_note(int scale, const note_t *tonic, int di, int down, note_t *out)
{
    int len = scale_len(scale), oct = di / len, d = di % len;
    int s = (down && scale == SCALE_MINOR_MELODIC) ? SCALE_MINOR_NATURAL : scale;
    if (scale_note(tonic, s, d, out) != 0)
        return -1;
    out->octave = (int8_t)(out->octave + oct);
    return 0;
}

static int flow_chord_note(int chord, const note_t *root, int di, note_t *out)
{
    int len = chord_len(chord);
    if (chord_note(root, chord, di % len, out) != 0)
        return -1;
    out->octave = (int8_t)(out->octave + di / len);
    return 0;
}

static int flow_min_scale_notes(int pat, int len)
{
    switch (pat) {
    case FLOW_SEQ4:   return 6;
    case FLOW_TRIADS: return 7;
    case FLOW_7THS:   return 9;
    case FLOW_BRK8VE: return len + 2;
    default:          return len + 1;
    }
}

static int flow_pick_staff(flow_gen_t *g, const note_t *n)
{
    int d = music_diatonic(n);
    int st = g->last_staff;
    if (d >= 30)
        st = CLEF_TREBLE;
    else if (d <= 26)
        st = CLEF_BASS;
    else if (st < 0)
        st = (g->hand == HAND_RH && d >= 27) || d >= 28 ? CLEF_TREBLE : CLEF_BASS;
    if (!music_fits(music_step(n, st)))
        st = st == CLEF_TREBLE ? CLEF_BASS : CLEF_TREBLE;
    g->last_staff = (int8_t)st;
    return st;
}

static int count_scale_range(int scale, const note_t *tonic, int max_deg, int *lo_m, int *hi_m)
{
    int i, cnt = 0, lo = 127, hi = 0;
    for (i = 0; i <= max_deg; i++) {
        note_t n;
        int d, m;
        if (flow_scale_note(scale, tonic, i, 0, &n) != 0)
            break;
        d = music_diatonic(&n);
        if (d < FLOW_DIA_LO)
            continue;
        if (d > FLOW_DIA_HI)
            break;
        if (scale == SCALE_MINOR_MELODIC) {
            note_t nd;
            if (flow_scale_note(scale, tonic, i, 1, &nd) != 0)
                break;
        }
        m = music_midi(&n);
        if (m < lo) lo = m;
        if (m > hi) hi = m;
        cnt++;
    }
    *lo_m = lo;
    *hi_m = hi;
    return cnt;
}

static int count_chord_range(int chord, const note_t *root, int max_deg, int *lo_m, int *hi_m)
{
    int i, cnt = 0, lo = 127, hi = 0;
    for (i = 0; i <= max_deg; i++) {
        note_t n;
        int d, m;
        if (flow_chord_note(chord, root, i, &n) != 0)
            break;
        d = music_diatonic(&n);
        if (d < FLOW_DIA_LO)
            continue;
        if (d > FLOW_DIA_HI)
            break;
        m = music_midi(&n);
        if (m < lo) lo = m;
        if (m > hi) hi = m;
        cnt++;
    }
    *lo_m = lo;
    *hi_m = hi;
    return cnt;
}

static int flow_eff_octs(int pat, int len, int span)
{
    int octs = span + 1;
    if (octs < 1) octs = 1;
    if (octs > 3) octs = 3;
    if ((pat == FLOW_7THS || pat == FLOW_INV1538 || pat == FLOW_BRK8VE ||
         (pat == FLOW_TRIADS && len == 5)) && octs < 2)
        octs = 2;
    return octs;
}

static int flow_base_oct(int scale, int root, int hand, int octs)
{
    const note_t *tonic = drill_root(scale, root);
    int low_oct = 2, i;
    note_t t = *tonic;
    for (i = 1; i <= 4; i++) {
        t.octave = (int8_t)i;
        if (music_diatonic(&t) >= FLOW_DIA_LO) {
            low_oct = i;
            break;
        }
    }
    if (hand == HAND_RH) {
        if (octs <= 2)
            return 4;
        return low_oct + 1;
    }
    if (octs == 1)
        return low_oct + 1;
    return low_oct;
}

static int flow_fits_start(int scale, int root, int pat, int octs, int start_oct,
                           int *cnt_out, int *lo_m, int *hi_m)
{
    const note_t *tonic = drill_root(scale, root);
    int len = scale_len(scale);
    note_t t = *tonic;
    if (octs >= 2 && start_oct > 4)
        return 0;
    t.octave = (int8_t)start_oct;
    if (music_diatonic(&t) < FLOW_DIA_LO || music_diatonic(&t) > FLOW_DIA_HI)
        return 0;
    if (pat == FLOW_INV1538) {
        int cid = flow_minor(scale) ? CHORD_MINOR : CHORD_MAJOR;
        int cnt = count_chord_range(cid, &t, octs * 3, lo_m, hi_m);
        if (cnt < 5)
            return 0;
        *cnt_out = cnt;
        return 1;
    } else {
        int min_m = flow_min_scale_notes(pat, len);
        int cnt = count_scale_range(scale, &t, octs * len, lo_m, hi_m);
        if (cnt < min_m)
            return 0;
        *cnt_out = cnt;
        return 1;
    }
}

void flow_oct_bounds(int scale, int root, int pat, int hand, int span, int *omin, int *omax)
{
    int len = scale_len(scale);
    int octs = flow_eff_octs(pat, len, span);
    int base = flow_base_oct(scale, root, hand, octs);
    int o, lo, hi, cnt, mn = 99, mx = -99;
    for (o = -3; o <= 3; o++) {
        if (flow_fits_start(scale, root, pat, octs, base + o, &cnt, &lo, &hi)) {
            if (o < mn) mn = o;
            if (o > mx) mx = o;
        }
    }
    if (mn > mx) {
        mn = 0;
        mx = 0;
    }
    *omin = mn;
    *omax = mx;
}

int flow_init(flow_gen_t *g, int scale, int root, int pat, int hand, int oct, int span, uint32_t seed,
              int8_t *sig, int *lo_midi, int *hi_midi)
{
    const note_t *tonic = drill_root(scale, root);
    int len = scale_len(scale);
    int octs = flow_eff_octs(pat, len, span);
    int base = flow_base_oct(scale, root, hand, octs);
    int omin = 0, omax = 0, start_oct, cnt = 0, lo_r = 0, hi_r = 0;
    int lo_m = 60, hi_m = 60;
    note_t t;

    if (scale < 0 || scale >= NSCALES || pat < 0 || pat >= NFLOW_PAT)
        return -1;

    flow_oct_bounds(scale, root, pat, hand, span, &omin, &omax);
    if (oct < omin) oct = omin;
    if (oct > omax) oct = omax;
    start_oct = base + oct;
    if (!flow_fits_start(scale, root, pat, octs, start_oct, &cnt, &lo_m, &hi_m))
        return -1;

    t = *tonic;
    t.octave = (int8_t)start_oct;
    g->scale = (uint8_t)scale;
    g->pat = (uint8_t)pat;
    g->hand = (uint8_t)hand;
    g->len = (uint8_t)len;
    if (pat == FLOW_INV1538) {
        g->chord_base = t;
        g->chord_id = (uint8_t)(flow_minor(scale) ? CHORD_MINOR : CHORD_MAJOR);
        g->chord_count = (uint8_t)cnt;
        g->base = t;
        g->count = (uint8_t)count_scale_range(scale, &t, octs * len, &lo_r, &hi_r);
    } else {
        g->base = t;
        g->count = (uint8_t)cnt;
        g->chord_base = t;
        g->chord_id = (uint8_t)(flow_minor(scale) ? CHORD_MINOR : CHORD_MAJOR);
        g->chord_count = 0;
    }
    g->lo_midi = (int8_t)lo_m;
    g->hi_midi = (int8_t)hi_m;
    g->rng = seed ? seed : 0x6D2B79F5u;
    g->idx = (int16_t)(pat == FLOW_IMPROV ? g->count / 2 : 0);
    g->dir = 1;
    g->run_len = 0;
    g->turn_after = (uint8_t)(3u + (flow_rand(g) % 4u));
    g->seq_i = 0;
    g->seq_sub = 0;
    g->seq_dir = 1;
    if (music_diatonic(&t) >= 28)
        g->last_staff = CLEF_TREBLE;
    else if (hi_m <= 62)
        g->last_staff = CLEF_BASS;
    else
        g->last_staff = (int8_t)(hand == HAND_RH ? CLEF_TREBLE : CLEF_BASS);

    *sig = (int8_t)key_signature_scale(tonic, scale);
    *lo_midi = lo_m;
    *hi_midi = hi_m;
    return 0;
}

static void flow_next_note(flow_gen_t *g, note_t *out)
{
    int down = 0;
    if (g->pat == FLOW_INV1538) {
        static const int8_t OFF_UP[4] = {0, 2, 1, 3};
        static const int8_t OFF_DN[4] = {3, 1, 2, 0};
        int cidx = g->seq_i + (g->seq_dir > 0 ? OFF_UP[g->seq_sub] : OFF_DN[g->seq_sub]);
        if (cidx < 0) cidx = 0;
        if (cidx >= g->chord_count) cidx = g->chord_count - 1;
        flow_chord_note(g->chord_id, &g->chord_base, cidx, out);
        g->seq_sub++;
        if (g->seq_sub >= 4) {
            g->seq_sub = 0;
            g->seq_i += g->seq_dir;
            if (g->seq_dir > 0 && g->seq_i > g->chord_count - 4) {
                g->seq_dir = -1;
                g->seq_i = (int16_t)(g->chord_count - 5);
                if (g->seq_i < 0) g->seq_i = 0;
            } else if (g->seq_dir < 0 && g->seq_i < 1) {
                g->seq_dir = 1;
                g->seq_i = 0;
            }
        }
        return;
    }

    if (g->pat == FLOW_WANDER) {
        int out_idx = g->idx;
        int deg = out_idx % g->len;
        down = g->dir < 0;
        flow_scale_note(g->scale, &g->base, out_idx, down, out);
        if ((g->dir > 0 && g->idx >= g->count - 1) || (g->dir < 0 && g->idx <= 0)) {
            g->dir = (int8_t)-g->dir;
            g->run_len = 0;
            g->turn_after = (uint8_t)(3u + (flow_rand(g) % 4u));
        } else if (g->run_len >= g->turn_after) {
            /* the melodic-minor midline holds in both directions: on the way up the raised sixth and seventh
             * carry the run past its usual turn, and on the way down it descends through them - b7, b6 - to the
             * fifth before it may turn back (the design's 1 -> b7 -> b6 -> 5 descent, 2026-11-19) */
            int mel_mid = g->scale == SCALE_MINOR_MELODIC && (deg == 5 || deg == 6);
            if (!mel_mid) {
                g->dir = (int8_t)-g->dir;
                g->run_len = 0;
                g->turn_after = (uint8_t)(2u + (flow_rand(g) % 5u));
            }
        }
        g->idx = (int16_t)(g->idx + g->dir);
        if (g->idx < 0) g->idx = 0;
        if (g->idx >= g->count) g->idx = (int16_t)(g->count - 1);
        g->run_len++;
        return;
    }

    if (g->pat == FLOW_IMPROV) {
        uint32_t r = flow_rand(g) % 100u;
        int mag = r < 65u ? 1 : r < 90u ? 2 : r < 97u ? 3 : 4;
        int up_bias = g->idx < 3 ? 85 : g->idx > g->count - 4 ? 15 : 50;
        int sgn = ((int)(flow_rand(g) % 100u) < up_bias) ? 1 : -1;
        int nxt = g->idx + sgn * mag;
        if (nxt < 0) nxt = g->idx + mag;
        if (nxt >= g->count) nxt = g->idx - mag;
        if (nxt < 0) nxt = 0;
        if (nxt >= g->count) nxt = g->count - 1;
        if (nxt == g->idx && g->count > 1)
            nxt = (g->idx + 1 < g->count) ? g->idx + 1 : g->idx - 1;
        g->idx = (int16_t)nxt;
        flow_scale_note(g->scale, &g->base, nxt, 0, out);
        return;
    }

    if (g->pat == FLOW_BRK8VE) {
        int L = g->len;
        int idx = (g->seq_dir > 0)
            ? (g->seq_sub == 0 ? g->seq_i : g->seq_i + L)
            : (g->seq_sub == 0 ? g->seq_i + L : g->seq_i);
        down = g->seq_dir < 0;
        if (idx < 0) idx = 0;
        if (idx >= g->count) idx = g->count - 1;
        flow_scale_note(g->scale, &g->base, idx, down, out);
        g->seq_sub++;
        if (g->seq_sub >= 2) {
            g->seq_sub = 0;
            g->seq_i += g->seq_dir;
            if (g->seq_dir > 0 && g->seq_i > g->count - 1 - L) {
                g->seq_dir = -1;
                g->seq_i = (int16_t)(g->count - 2 - L);
                if (g->seq_i < 1) g->seq_i = 1;
            } else if (g->seq_dir < 0 && g->seq_i < 1) {
                g->seq_dir = 1;
                g->seq_i = 0;
            }
        }
        return;
    }

    {
        int stride = (g->pat == FLOW_TRIADS || g->pat == FLOW_7THS || g->pat == FLOW_3RDS) ? 2 : 1;
        int glen = (g->pat == FLOW_3RDS) ? 2 : (g->pat == FLOW_SEQ3 || g->pat == FLOW_TRIADS) ? 3 : 4;
        int w = (g->pat == FLOW_3RDS) ? 2 : stride * (glen - 1);
        int idx = g->seq_i + g->seq_dir * g->seq_sub * stride;
        down = g->seq_dir < 0;
        if (idx < 0) idx = 0;
        if (idx >= g->count) idx = g->count - 1;
        flow_scale_note(g->scale, &g->base, idx, down, out);
        g->seq_sub++;
        if (g->seq_sub >= glen) {
            g->seq_sub = 0;
            g->seq_i += g->seq_dir;
            if (g->seq_dir > 0 && g->seq_i > g->count - 1 - w) {
                g->seq_dir = -1;
                g->seq_i = (int16_t)(g->count - 2);
            } else if (g->seq_dir < 0 && g->seq_i < w + 1) {
                g->seq_dir = 1;
                g->seq_i = 0;
            }
        }
    }
}

void flow_fill_step(flow_gen_t *g, step_t *s, uint8_t slot)
{
    note_t n;
    int st;
    flow_next_note(g, &n);
    st = flow_pick_staff(g, &n);
    s->finger[0] = 0;
    s->staff = (uint8_t)st;
    s->slot = slot;
    s->dur = 1;
    s->count = 1;
    s->tie = 0;
    s->mark = 0;
    s->mark_prev = 0;
    s->note[0] = n;
    step_fill(s, 0);
}

#ifdef PLAT_HOST
#include <stdio.h>

int flow_selftest(void)
{
    int checks = 0, fails = 0;
    int sc, rt, pat, oct, sp, hd, k;
    for (sc = 0; sc < NSCALES; sc++) {
        for (rt = 0; rt < 12; rt++) {
            for (pat = 0; pat < NFLOW_PAT; pat++) {
                for (sp = 0; sp < NFLOW_SPAN; sp++) {
                    for (hd = 0; hd < NHANDS; hd++) {
                        int omin = 0, omax = 0;
                        flow_oct_bounds(sc, rt, pat, hd, sp, &omin, &omax);
                        checks++;
                        if (omin < -3 || omax > 3) /* the bounds the set loader validates against: the two must not drift */
                            fails++;
                        for (oct = omin; oct <= omax; oct++) {
                            flow_gen_t g;
                            int8_t sig = 0;
                            int lo = 0, hi = 0;
                            checks++;
                            if (flow_init(&g, sc, rt, pat, hd, oct, sp, 0x12345678u, &sig, &lo, &hi) != 0) {
                                fails++;
                                continue;
                            }
                            for (k = 0; k < 200; k++) {
                                step_t s;
                                int step_pos, m;
                                flow_fill_step(&g, &s, (uint8_t)(k % SCORE_STEPS_MAX));
                                step_pos = music_step(&s.note[0], s.staff == 0 ? CLEF_TREBLE : CLEF_BASS);
                                m = music_midi(&s.note[0]);
                                checks += 3;
                                if (!music_fits(step_pos))
                                    fails++;
                                if (s.note[0].acc < -1 || s.note[0].acc > 1)
                                    fails++;
                                if (m < lo || m > hi)
                                    fails++;
                            }
                        }
                    }
                }
            }
        }
    }
    printf("flow: %d checks, %d failed\n", checks, fails);
    return fails;
}
#endif
