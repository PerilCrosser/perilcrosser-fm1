/* SPDX-License-Identifier: MPL-2.0 */
/* The left hand's chord progressions (prog.h, PLAN M5): the thirteen progressions as roman numerals, the three patterns,
 * and the score one period of them makes in a key. Our own tables, written from theory: a progression is a degree and a
 * quality a bar, and the key is the drill's - nothing here holds a root, an octave or a note of its own. */
#include "prog.h"

/* ------------------------------------------------------------------ the list --- */
/* The progressions of PLAN M5, a bar a line: the scale degree of the bar's chord (1 = the tonic) and the chord's
 * quality (music.h's CHORD_*). The first eight were settled after the stage review: no two of them are a rotation of
 * one another, the minor has two, and the blues is a blues. Then the owner asked for the rest of the names the books
 * print - the canon, the Andalusian cadence, the royal road, the long turnaround and the circle of fifths - and every
 * one of the eight earned its place, so the list grew to thirteen. The sevenths of the turnaround, the cadence, the
 * blues and the minor cadence's V, and the circle's leading-tone triad, are the departures from the key's own triads. */
enum { MAJ = CHORD_MAJOR, MIN = CHORD_MINOR, DOM = CHORD_DOM7 };

static const uint8_t PROG_BARS[NPROGS] = {4, 4, 4, 4, 4, 8, 4, 4, 8, 4, 4, 4, 8};
/* The player's own: the key's own triads, a major key's - I ii iii IV V vi. There is no seventh tone because its triad is
 * diminished, which no practice chart prints and this chord set does not hold. */
/* The diminished triad is the seventh degree's own chord, and only a progression ever asks for one: the arpeggio family
 * offers the five qualities a chart prints a fingering for (decision 8), so this one lives here and not in music.h. */
#define QUAL_DIM 5
/* the player's own progression, in either mode: the key's own triads, a degree a column */
static const uint8_t MINE_MAJOR[7] = {CHORD_MAJOR, CHORD_MINOR, CHORD_MINOR, CHORD_MAJOR, CHORD_MAJOR, CHORD_MINOR,
                                     QUAL_DIM};
static const uint8_t MINE_MINOR[7] = {CHORD_MINOR, QUAL_DIM, CHORD_MAJOR, CHORD_MINOR, CHORD_MAJOR, CHORD_MAJOR,
                                     CHORD_MAJOR};
static const uint8_t PROG_MINOR[NPROGS] = {0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0};
static const uint8_t PROG_DEG[NPROGS][PROG_BARS_MAX] = {
    {1, 4, 5, 1},                      /* I IV V I: the first thing every method book prints */
    {1, 6, 4, 5},                      /* I vi IV V: the "50s" turn */
    {1, 5, 6, 4},                      /* I V vi IV: the pop turn */
    {1, 6, 2, 5},                      /* Imaj7 vi7 ii7 V7: the turnaround, in sevenths */
    {2, 5, 1, 1},                      /* ii7 V7 Imaj7 Imaj7: the cadence, padded to a bar of tonic */
    {1, 1, 4, 1, 5, 4, 1, 5},          /* I7 I7 IV7 I7 V7 IV7 I7 V7: the eight-bar blues, every bar a seventh */
    {1, 4, 5, 1},                      /* i iv V7 i: the minor cadence, V a dominant seventh (the raised seventh, an accidental) */
    {1, 6, 3, 7},                      /* i VI III VII: the natural-minor loop */
    {1, 5, 6, 3, 4, 1, 4, 5},          /* I V vi iii IV I IV V: the canon (Pachelbel), eight bars */
    {1, 7, 6, 5},                      /* i VII VI V: the Andalusian (Phrygian) cadence, V major */
    {4, 5, 3, 6},                      /* IV V iii vi: the royal road (the J-pop turn) */
    {3, 6, 2, 5},                      /* iii vi ii V: the long turnaround */
    {1, 4, 7, 3, 6, 2, 5, 1},          /* I IV vii iii vi ii V I: the circle of fifths, eight bars */
};
static const uint8_t PROG_QUAL[NPROGS][PROG_BARS_MAX] = {
    {MAJ, MAJ, MAJ, MAJ},
    {MAJ, MIN, MAJ, MAJ},
    {MAJ, MAJ, MIN, MAJ},
    {CHORD_MAJ7, CHORD_MIN7, CHORD_MIN7, CHORD_DOM7},    /* the turnaround: Imaj7 vi7 ii7 V7 */
    {CHORD_MIN7, CHORD_DOM7, CHORD_MAJ7, CHORD_MAJ7},    /* the cadence: ii7 V7 Imaj7 Imaj7 */
    {DOM, DOM, DOM, DOM, DOM, DOM, DOM, DOM},            /* the blues: eight bars of dominant sevenths */
    {MIN, MIN, CHORD_DOM7, MIN},                         /* the minor cadence: i iv V7 i */
    {MIN, MAJ, MAJ, MAJ},
    {MAJ, MAJ, MIN, MIN, MAJ, MAJ, MAJ, MAJ},   /* the canon: I V vi iii IV I IV V */
    {MIN, MAJ, MAJ, MAJ},                      /* the Andalusian: i VII VI V, the V the harmonic minor's */
    {MAJ, MAJ, MIN, MIN},                      /* the royal road: IV V iii vi */
    {MIN, MIN, MIN, MAJ},                      /* the long turnaround: iii vi ii V */
    {MAJ, MAJ, QUAL_DIM, MIN, MIN, MIN, MAJ, MAJ},   /* the circle: vii is the key's own diminished triad */
};

/* What each one is called, for the box a turn of SELECT answers with. The books name some of them and not others, so a
 * progression with a name says it and the rest say what they are; nothing here is invented. */
static const char *const PROG_NAME[NPROGS] = {
    "THREE CHORDS",      /* I IV V I: the primary triads, every method book's first page */
    "DOO-WOP",           /* I vi IV V: the "50s" progression */
    "POP",               /* I V vi IV: the four-chord song */
    "TURNAROUND",        /* Imaj7 vi7 ii7 V7 */
    "CADENCE",           /* ii7 V7 Imaj7 Imaj7: the jazz cadence */
    "BLUES",             /* the eight-bar blues, every bar a dominant seventh */
    "MINOR CADENCE",     /* i iv V7 i */
    "MINOR LOOP",        /* i VI III VII */
    "CANON",             /* the canon (Pachelbel): I V vi iii IV I IV V */
    "ANDALUSIAN",        /* the Andalusian (Phrygian) cadence: i VII VI V */
    "ROYAL ROAD",        /* the royal road (the J-pop turn): IV V iii vi */
    "LONG TURNAROUND",   /* iii vi ii V */
    "CIRCLE OF FIFTHS",  /* I IV vii iii vi ii V I */
};

const char *prog_name(int prog)
{
    return prog >= 0 && prog < NPROGS ? PROG_NAME[prog] : "";
}

/* ------------------------------------------------------------------- the room --- */
/* The left hand is written on the lower staff, in the bass clef, and every note of every progression is placed inside
 * the staff and its two ledger lines: the room is Bb1 up to F#4, because the second ledger line above the bass staff is
 * C4 and the space by it is D4, E4 and F4 - one more line would be a third (PLAN M1's invariant). A note's *letter*
 * decides its step, so the bound is spelled out in semitones here and the fit itself is checked note by note below. One
 * clef holds every pattern of every progression in every key, and the treble staff stays free for the right hand the
 * player brings (it is drawn blank on purpose). */
#define ROOM_LO PROG_ROOM_LO
#define ROOM_HI PROG_ROOM_HI
/* the seam of an octave-up period that outgrows one staff: below middle C the bass staff, from it up the treble */
#define PROG_MIDDLE_C 60
/* BLOCK's anchor: PLAN M5's C3..E4, as far as that room holds it. A close voicing three or four notes wide whose lowest
 * note is in this band reaches at most a seventh above it, so it too stays inside the room. */
#define ANCHOR_LO 48
#define ANCHOR_HI 64
/* Where the eye expects the broken patterns: C3's octave for BROKEN 1, C2's for BROKEN 2. The roots are searched among
 * the octaves the staff holds (place_roots), and the register nearest this one wins where the panel's keys allow it. */
#define B1_HOME 48                                    /* C3's octave */
#define B2_HOME 36                                    /* C2's */

int prog_bars(int prog, const prog_mine_t *mine)
{
    int i;
    if (prog == PROG_MINE) {                       /* the bars before the first empty one, and at least one */
        for (i = 0; i < PROG_MINE_BARS && mine; i++)
            if (mine->deg[i] < 1)
                break;
        return i ? i : 1;
    }
    return prog >= 0 && prog < NPROGS ? PROG_BARS[prog] : 0;
}

int prog_minor(int prog, const prog_mine_t *mine)
{
    if (prog == PROG_MINE)
        return mine ? mine->minor : 0;
    return prog >= 0 && prog < NPROGS ? PROG_MINOR[prog] : 0;
}

int prog_degree(int prog, int bar, const prog_mine_t *mine)
{
    if (bar < 0 || bar >= prog_bars(prog, mine))
        return 0;
    if (prog == PROG_MINE)
        return mine ? mine->deg[bar] : 0;
    return prog >= 0 && prog < NPROGS ? PROG_DEG[prog][bar] : 0;
}

int prog_quality(int prog, int bar, const prog_mine_t *mine)
{
    int deg = prog_degree(prog, bar, mine);
    if (deg < 1)
        return CHORD_MAJOR;
    if (prog == PROG_MINE)
        return deg <= 7 ? (mine && mine->minor ? MINE_MINOR[deg - 1] : MINE_MAJOR[deg - 1]) : CHORD_MAJOR;
    return prog >= 0 && prog < NPROGS ? PROG_QUAL[prog][bar] : CHORD_MAJOR;
}

int prog_signature(int prog, const note_t *tonic, const prog_mine_t *mine)
{
    return prog_minor(prog, mine) ? key_signature_minor(tonic) : key_signature_of(tonic);
}

/* the numeral as the staff writes it: a degree in capitals for a major chord, in lower case for a minor one, and the
 * seventh's mark - "I", "vi", "ii", "V7", "Imaj7", "i". A major seventh says maj7, so it is never read as a dominant
 * seventh's I7; the other sevenths say 7. */
void prog_roman(int prog, int bar, const prog_mine_t *mine, char *b)
{
    static const char *const R[7] = {"I", "II", "III", "IV", "V", "VI", "VII"};
    int deg = prog_degree(prog, bar, mine), qual = prog_quality(prog, bar, mine), i = 0;
    const char *p;
    if (deg < 1 || deg > 7) {
        b[0] = 0;
        return;
    }
    for (p = R[deg - 1]; *p; p++)
        b[i++] = (char)(qual == CHORD_MINOR || qual == CHORD_MIN7 || qual == QUAL_DIM ? *p - 'A' + 'a' : *p);
    if (qual == CHORD_MAJ7) {
        b[i++] = 'm';
        b[i++] = 'a';
        b[i++] = 'j';
        b[i++] = '7';
    } else if (qual == CHORD_MIN7 || qual == CHORD_DOM7)
        b[i++] = '7';
    b[i] = 0;
}

/* ----------------------------------------------------------------- --- the patterns --- */
/* K2's axis here (PLAN M5). BLOCK is the chord itself, a bar long. BROKEN 1 is one octave with the third in it -
 * 1-3-5-8 for a triad, 1-5-3-5 for a chord with a seventh (the octave's own note would leave the seventh out, which is
 * the one tone a V7 is for) - and BROKEN 2 is the travelling one, 1-5-8-10-8-5, the tenth on top. A bar lasts as many
 * beats as its pattern has notes, so every note of every pattern falls on a click of the metronome (decision 24), and
 * BLOCK keeps the bar of four. */
static const uint8_t PAT_STEPS[NPATTERNS] = {1, 4, 6};
static const uint8_t PAT_BEATS[NPATTERNS] = {4, 4, 6};
static const char *const PAT_NAME[NPATTERNS] = {"BLOCK", "BROKEN 1", "BROKEN 2"};

int prog_patterns(void)
{
    return NPATTERNS;
}

const char *prog_pattern_name(int pattern)
{
    return PAT_NAME[pattern >= 0 && pattern < NPATTERNS ? pattern : 0];
}

int prog_pattern_steps(int pattern)
{
    return PAT_STEPS[pattern >= 0 && pattern < NPATTERNS ? pattern : 0];
}

int prog_pattern_beats(int pattern)
{
    return PAT_BEATS[pattern >= 0 && pattern < NPATTERNS ? pattern : 0];
}

/* The notes of a bar's pattern, as indices into the chord's tones with an octave every chord_len of them (tone index
 * `len` is the root an octave up). BLOCK fills its step with the whole chord instead. */
static void pat_index(int pattern, int len, int *t)
{
    if (pattern == PAT_BROKEN2) {                   /* 1-5-8-10-8-5 */
        t[0] = 0;
        t[1] = 2;
        t[2] = len;
        t[3] = len + 1;                            /* the tenth: the third, an octave up */
        t[4] = len;
        t[5] = 2;
    } else if (len == 3) {                         /* a triad: 1-3-5-8 */
        t[0] = 0;
        t[1] = 1;
        t[2] = 2;
        t[3] = 3;
    } else {                                       /* a seventh: 1-5-3-5 */
        t[0] = 0;
        t[1] = 2;
        t[2] = 1;
        t[3] = 2;
    }
}

/* a progression's chord: the five of music.h and the diminished triad, which only this family uses */
static int q_len(int quality)
{
    return quality == QUAL_DIM ? 3 : chord_len(quality);
}

static int q_note(const note_t *root, int quality, int i, note_t *out)
{
    static const int8_t DIM_SEMI[3] = {0, 3, 6}, DIM_LETTER[3] = {0, 2, 4};
    static const int8_t SEMI[NLETTER] = {0, 2, 4, 5, 7, 9, 11};
    int midi, letter, octave;
    if (quality != QUAL_DIM)
        return chord_note(root, quality, i, out);
    if (i < 0 || i >= 3)
        return -1;
    midi = music_midi(root) + DIM_SEMI[i];
    letter = root->letter + DIM_LETTER[i];
    octave = root->octave + letter / NLETTER;
    letter %= NLETTER;
    out->letter = (int8_t)letter;
    out->octave = (int8_t)octave;
    out->acc = (int8_t)(midi - ((octave + 1) * 12 + SEMI[letter]));
    return out->acc < -2 || out->acc > 2 ? -1 : 0;
}

/* the note of a pattern index: the chord's own spelling, an octave up at every chord_len of them */
static int pat_note(const note_t *root, int quality, int t, note_t *out)
{
    int len = q_len(quality);
    if (q_note(root, quality, t % len, out) != 0)
        return -1;
    out->octave = (int8_t)(out->octave + t / len);
    return 0;
}

/* ------------------------------------------------------------------ the chords --- */
/* A bar's chord root: the key's degree, spelled by the key's own scale (the natural minor for the two minor
 * progressions - the raised seventh of `i iv V7 i` is the V's third, and the score writes it as the accidental it is). */
static int chord_at(int prog, int bar, const note_t *tonic, const prog_mine_t *mine, note_t *root, int *qual)
{
    note_t t = *tonic;
    int scale = prog_minor(prog, mine) ? SCALE_MINOR_NATURAL : SCALE_MAJOR;
    int deg = prog_degree(prog, bar, mine);
    t.octave = 4;                                  /* a home octave: the voicing below moves it by whole octaves */
    if (deg < 1 || scale_note(&t, scale, deg - 1, root) != 0)
        return -1;
    *qual = prog_quality(prog, bar, mine);
    return 0;
}

/* The bar's chord as a lead sheet writes it - the root's spelling from the key's degree, then the quality's mark. The
 * staff draws it above the treble staff, where a chord symbol goes, so the player can see the chord *and* the degree:
 * "C", "Am", "F", "G7", "Cmaj7", "Dm7". */
int prog_chord_name(int prog, int bar, const note_t *tonic, const prog_mine_t *mine, char *b)
{
    /* Every mark, the major triad's included: a learner reading "Ab" over a C minor progression cannot tell whether
     * the sixth is major or minor, so the quality is always written - "Cmaj", "Cm", "Cmaj7", "C7", "Cm7". */
    static const char *const MARK[QUAL_DIM + 1] = {"maj", "m", "maj7", "7", "m7", "dim"};
    char nm[8];
    note_t root;
    int qual, i = 0;
    if (chord_at(prog, bar, tonic, mine, &root, &qual) != 0)
        return -1;
    music_name(&root, nm);
    for (; nm[i] && nm[i + 1]; i++)                /* the name alone: "C", "F#", "Bb" (no octave) */
        b[i] = nm[i];
    b[i] = 0;
    {
        const char *p;
        for (p = MARK[qual <= QUAL_DIM ? qual : 0]; *p && i < 9; p++)
            b[i++] = *p;
    }
    b[i] = 0;
    return 0;
}

/* Is this bar's figure inside the staff and its two ledger lines? Checked note by note, because the room is a
 * *diatonic* one: a Gb a tenth above the staff is a third ledger line where an F# at the same pitch is the space by the
 * second. */
static int bar_fits(const note_t *base, int quality, int pattern)
{
    int t[PROG_TONES_MAX], steps = PAT_STEPS[pattern], i;
    pat_index(pattern, q_len(quality), t);
    for (i = 0; i < steps; i++) {
        note_t n;
        if (pat_note(base, quality, t[i], &n) != 0 || !music_fits(music_step(&n, CLEF_BASS)))
            return 0;
    }
    return 1;
}

/* Can the FM-1's 27 keys play a period whose notes run from `lo` to `hi`? Its keys start on an F and there are 27 of
 * them, so there are five windows a note of this range can sit in; the period fits one of them or the panel cannot
 * reach it (the footer then says NEEDS PIANO, and a piano of one's own plays it). */
static int keys_fit(int lo, int hi)
{
    int k;
    for (k = -4; k <= 3; k++)
        if (lo >= PROG_KEY_LO + 12 * k && hi <= PROG_KEY_LO + PROG_KEYS - 1 + 12 * k)
            return 1;
    return 0;
}

/* The broken patterns' roots, one per bar. Each bar's chord root has two or three octaves the staff holds; the period
 * is the one whose roots the left hand reaches with the least travel, and - before that - the one the FM-1's 27 keys can
 * play, whose window is 26 semitones wide and starts on an F. A greedy walk is not enough there: it can wander a
 * semitone out of the window, so the few candidates a bar has are searched. */
static int place_roots(int pattern, int bars, const note_t *chord, const int *quals, note_t *base)
{
    int home = pattern == PAT_BROKEN2 ? B2_HOME : B1_HOME;   /* where the eye expects the pattern */
    note_t cand[PROG_BARS_MAX][3];
    int lo[PROG_BARS_MAX][3], hi[PROG_BARS_MAX][3], n[PROG_BARS_MAX];
    int pick[PROG_BARS_MAX], best[PROG_BARS_MAX];
    int b, k, have = 0, bestfit = 0, bestcost = 0, bestnear = 0;
    for (b = 0; b < bars; b++) {
        int m0 = music_midi(&chord[b]), pc = ((m0 % 12) + 12) % 12, v;
        n[b] = 0;
        for (v = pc; v <= ROOM_HI; v += 12) {
            note_t c = chord[b];
            int t2[PROG_TONES_MAX], steps = PAT_STEPS[pattern], j;
            if (v < ROOM_LO)
                continue;
            c.octave = (int8_t)(c.octave + (v - m0) / 12);
            if (!bar_fits(&c, quals[b], pattern))
                continue;
            pat_index(pattern, q_len(quals[b]), t2);
            lo[b][n[b]] = v;
            hi[b][n[b]] = v;
            for (j = 0; j < steps; j++) {
                note_t nn;
                int m2;
                if (pat_note(&c, quals[b], t2[j], &nn) != 0)
                    continue;
                m2 = music_midi(&nn);
                if (m2 > hi[b][n[b]]) hi[b][n[b]] = m2;
            }
            cand[b][n[b]++] = c;
        }
        if (!n[b])
            return -1;
    }
    for (b = 0; b < bars; b++)                     /* the search: an odometer over the bars' few octaves */
        pick[b] = 0;
    for (;;) {
        int l = 999, h = -999, cost = 0, fit;
        for (b = 0; b < bars; b++) {
            if (lo[b][pick[b]] < l) l = lo[b][pick[b]];
            if (hi[b][pick[b]] > h) h = hi[b][pick[b]];
        }
        fit = keys_fit(l, h);
        for (b = 0; b < bars; b++) {               /* the hand's travel, the seam of the loop included */
            int a = lo[b][pick[b]];
            int p = lo[b ? b - 1 : bars - 1][pick[b ? b - 1 : bars - 1]];
            int d = a - p;
            cost += d < 0 ? -d : d;
        }
        /* the register nearest the eye's own first, then the hand's least travel (PLAN M5: the left hand travels a
         * step or two), and the panel's keys before both - a period it cannot reach is the drill's NEEDS PIANO */
        {
            int near = l - home;
            if (near < 0) near = -near;
            if (!have || fit > bestfit || (fit == bestfit && near < bestnear)
                || (fit == bestfit && near == bestnear && cost < bestcost)) {
                have = 1;
                bestfit = fit;
                bestnear = near;
                bestcost = cost;
                for (b = 0; b < bars; b++)
                    best[b] = pick[b];
            }
        }
        for (b = 0, k = 0; b < bars; b++) {         /* the odometer */
            if (++pick[b] < n[b])
                break;
            pick[b] = 0;
            k = 1;
        }
        if (b >= bars && k)
            break;
    }
    for (b = 0; b < bars; b++)
        base[b] = cand[b][best[b]];
    return 0;
}

/* ------------------------------------------------------------------ the voicing --- */
/* one close-position voicing: `inv` names the chord tone that is the lowest, `oct` shifts the whole shape an octave */
static int voice_of(const note_t *root, int quality, int inv, int oct, note_t *v)
{
    int len = q_len(quality), j;
    for (j = 0; j < len; j++) {
        int t = inv + j;
        if (q_note(root, quality, t % len, &v[j]) != 0)
            return -1;
        v[j].octave = (int8_t)(v[j].octave + oct + t / len);
    }
    return 0;
}

static void voice_span(const note_t *v, int n, int *lo, int *hi)
{
    int i;
    *lo = 999;
    *hi = -999;
    for (i = 0; i < n; i++) {
        int m = music_midi(&v[i]);
        if (m < *lo) *lo = m;
        if (m > *hi) *hi = m;
    }
}

/* How far the hand moves to this voicing: every note's distance to the nearest note it replaces, plus the bass's own -
 * a note in common costs nothing, which is what makes the hand travel a step or two instead of leaping. */
static int move_cost(const note_t *v, int n, const note_t *prev, int pn)
{
    int i, j, cost = 0, lo, hi, d;
    voice_span(v, n, &lo, &hi);
    for (i = 0; i < n; i++) {
        int m = music_midi(&v[i]), best = 999;
        for (j = 0; j < pn; j++) {
            d = music_midi(&prev[j]) - m;
            if (d < 0) d = -d;
            if (d < best) best = d;
        }
        cost += best;
    }
    d = music_midi(&prev[0]) - lo;                 /* (a voicing is written ascending: prev[0] is the bass) */
    return cost + (d < 0 ? -d : d);
}

/* The closest voicing (PLAN M5): every inversion, in every octave the lower staff holds, of which the one nearest the
 * chord before it wins. The first bar has nothing before it: it takes the lowest voicing the anchor allows, which is
 * the chord in root position wherever the room holds it and an inversion where the root's own octave does not fit. */
static int block_voice(const note_t *root, int quality, const note_t *prev, int pn, int first, note_t *out)
{
    const int room_lo = ROOM_LO, room_hi = ROOM_HI, anchor_lo = ANCHOR_LO, anchor_hi = ANCHOR_HI;
    note_t v[PROG_TONES_MAX];
    int len = q_len(quality), inv, oct, best = 0, bestcost = 0, found = 0;
    for (oct = -3; oct <= 3; oct++)
        for (inv = 0; inv < len; inv++) {
            int lo, hi, cost;
            if (voice_of(root, quality, inv, oct, v) != 0)
                continue;
            voice_span(v, len, &lo, &hi);
            if (lo < room_lo || hi > room_hi || lo < anchor_lo || lo > anchor_hi)
                continue;
            cost = first ? lo : move_cost(v, len, prev, pn);
            if (!found || cost < bestcost || (cost == bestcost && lo < best)) {
                int i;
                for (i = 0; i < len; i++)
                    out[i] = v[i];
                best = lo;
                bestcost = cost;
                found = 1;
            }
        }
    return found ? 0 : -1;
}

/* -------------------------------------------------------------------- the score --- */
/* One period of a progression in a key: every bar its chord, in the pattern asked for, the bars' numerals above the
 * staff, and the ring (the period is the whole score: the staff draws its slots modulo `slots`, and the drill wraps). */
static int prog_layout(int prog, int pattern, const note_t *tonic, const prog_mine_t *mine, score_t *sc)
{
    const int room_lo = ROOM_LO, room_hi = ROOM_HI, clef = CLEF_BASS;
    int bars = prog_bars(prog, mine), beats = PAT_BEATS[pattern], steps = PAT_STEPS[pattern];
    int b, i, n = 0, qual, vn = 0;
    int quals[PROG_BARS_MAX];
    note_t chord[PROG_BARS_MAX], voice[PROG_BARS_MAX][PROG_TONES_MAX];
    note_t base[PROG_BARS_MAX];
    if (bars < 1)
        return -1;
    for (i = 0; i < (int)sizeof *sc; i++)          /* (the device's libc has no header to declare memset) */
        ((unsigned char *)sc)[i] = 0;
    sc->sig = (int8_t)prog_signature(prog, tonic, mine);
    sc->staves = 2;                                /* the lower staff is the left hand's, the upper the right's */
    sc->clef[0] = CLEF_TREBLE;
    sc->clef[1] = (uint8_t)clef;
    sc->bar_slots = (uint8_t)beats;
    sc->slots = (uint8_t)(bars * beats);
    sc->ring = 1;
    sc->bars = (uint8_t)bars;
    for (b = 0; b < bars; b++) {
        prog_roman(prog, b, mine, sc->bar_roman[b]);
        prog_chord_name(prog, b, tonic, mine, sc->bar_chord[b]);
        if (chord_at(prog, b, tonic, mine, &chord[b], &qual) != 0)
            return -1;
        quals[b] = qual;
        if (pattern == PAT_BLOCK) {
            if (block_voice(&chord[b], qual, b ? voice[b - 1] : 0, b ? vn : 0, b == 0, voice[b]) != 0)
                return -1;
            vn = q_len(qual);
        }
    }
    if (pattern != PAT_BLOCK && place_roots(pattern, bars, chord, quals, base) != 0)
        return -1;
    for (b = 0; b < bars; b++) {                   /* the steps, a bar at a time */
        int q = prog_quality(prog, b, mine);
        if (pattern == PAT_BLOCK) {
            step_t *s = &sc->step[n++];
            s->staff = 1;                          /* the lower staff: the left hand's */
            s->slot = (uint8_t)(b * beats);
            s->dur = (uint8_t)beats;               /* held to the next bar's first beat */
            s->count = (uint8_t)q_len(q);
            for (i = 0; i < s->count; i++)
                s->note[i] = voice[b][i];
        } else {
            for (i = 0; i < steps; i++) {
                int t[PROG_TONES_MAX];
                step_t *s = &sc->step[n];
                pat_index(pattern, q_len(q), t);
                s->staff = 1;
                s->slot = (uint8_t)(b * beats + i);
                s->dur = 1;
                s->count = 1;
                s->finger[0] = 0;                  /* no book prints a fingering for a progression (decision 8) */
                if (pat_note(&base[b], q, t[i], &s->note[0]) != 0)
                    return -1;
                n++;
            }
        }
    }
    sc->count = (uint8_t)n;
    for (i = 0; i < n; i++) {
        step_t *s = &sc->step[i];
        step_fill(s, 0);
        /* BLOCK only: a note the chord before it already had is held, not struck again (§2's common tone). The bar's
         * first step is the loop's attack and asks for all of its notes. */
        if (pattern == PAT_BLOCK && i > 0)
            s->retrigger = (uint16_t)(s->pitch_set & ~sc->step[i - 1].pitch_set);
        {
            int j;
            for (j = 0; j < s->count; j++)
                if (music_midi(&s->note[j]) < room_lo || music_midi(&s->note[j]) > room_hi
                    || !music_fits(music_step(&s->note[j], clef)))
                    return -1;                     /* a note outside the room would want a third ledger line */
        }
    }
    return 0;
}

/* Every note of the period moved by `oct` octaves, if the staff's room holds them: the octave is the *same music* one
 * octave away, not a new search, so a player who presses OCT+ gets exactly what they heard, twelve semitones higher.
 * A note's letter decides its step, so the fit is checked note by note (a spelling can be a ledger line more). This is
 * the one-staff placement; transpose_split writes a period that outgrows one staff. */
static int transpose_oct(score_t *sc, int oct, int room_lo, int room_hi, int clef, int staff)
{
    int i, j;
    score_t t = *sc;
    for (i = 0; i < t.count; i++)
        for (j = 0; j < t.step[i].count; j++) {
            note_t *n = &t.step[i].note[j];
            int m = music_midi(n) + 12 * oct;
            n->octave = (int8_t)(n->octave + oct);
            if (m < room_lo || m > room_hi || !music_fits(music_step(n, clef)))
                return 0;
        }
    /* The two staves keep their clefs - treble above, bass below - and the music goes to the staff that holds it: an
     * octave up is written on the upper staff, where the treble clef already is, and the lower staff is left to the
     * left hand's own register (nothing is redrawn with another clef on the same staff). */
    t.clef[0] = CLEF_TREBLE;
    t.clef[1] = CLEF_BASS;
    for (i = 0; i < t.count; i++)
        t.step[i].staff = (uint8_t)staff;
    *sc = t;
    return 1;
}

/* An octave up whose period no longer fits one staff is written across the two, where a score writes it: below middle C
 * on the lower staff (the bass clef), from middle C up on the upper one (the treble clef). A low root of a broken figure
 * - G3, A3 - otherwise hangs under the treble staff's second ledger line, which is exactly where a player reads a note
 * that belongs to the bass staff and asks why it is not written there (the owner, 2026-11-17). A step is written on one
 * staff, so a chord must fit one of them; the broken figures have one note a step and cross middle C note by note,
 * as the left hand's broken chords do in print. */
static int transpose_split(score_t *sc, int oct)
{
    score_t t = *sc;
    int i, j;
    if (oct <= 0)
        return 0;
    for (i = 0; i < t.count; i++)
        for (j = 0; j < t.step[i].count; j++)
            t.step[i].note[j].octave = (int8_t)(t.step[i].note[j].octave + oct);
    t.clef[0] = CLEF_TREBLE;
    t.clef[1] = CLEF_BASS;
    for (i = 0; i < t.count; i++) {
        step_t *s = &t.step[i];
        int treble = 1, bass = 1, all_treble = 1, all_bass = 1;
        for (j = 0; j < s->count; j++) {
            const note_t *n = &s->note[j];
            int m = music_midi(n), fits_t = music_fits(music_step(n, CLEF_TREBLE)),
                fits_b = music_fits(music_step(n, CLEF_BASS));
            if (m < PROG_MIDDLE_C || !fits_t)
                treble = 0;
            if (m >= PROG_MIDDLE_C || !fits_b)
                bass = 0;
            if (!fits_t)
                all_treble = 0;
            if (!fits_b)
                all_bass = 0;
        }
        if (treble)
            s->staff = 0;
        else if (bass)
            s->staff = 1;
        else if (all_treble)                       /* a chord that straddles middle C: one staff must hold it whole */
            s->staff = 0;
        else if (all_bass)
            s->staff = 1;
        else
            return 0;
    }
    *sc = t;
    return 1;
}

/* One period at the register the player asked for, or -1 when the staff cannot hold it. The two ledger lines hold fixed
 * pitches, so an octave down is the bass staff an octave lower (same clef) and an octave up is the bass staff's room
 * where it holds it, else the two staves with their seam at middle C (PLAN decision 16) - the left hand's own part,
 * read and practised by the right. A pattern whose period the staff cannot hold an octave down (BROKEN 1's lowest note
 * is G2, whose lower octave needs a third ledger line) is refused: the drill says NOT ENOUGH ROOM rather than a knob
 * that quietly does nothing. */
int prog_score(int prog, int pattern, const note_t *tonic, int oct, const prog_mine_t *mine, score_t *sc)
{
    score_t nat;
    if (prog < 0 || prog > PROG_MINE || pattern < 0 || pattern >= NPATTERNS || oct < -1 || oct > 1)
        return -1;
    if (prog_layout(prog, pattern, tonic, mine, &nat) != 0)
        return -1;                                 /* (the home placement: the left hand where it belongs) */
    if (!oct) {
        *sc = nat;
        return 0;
    }
    {
        score_t t = nat;
        /* the bass staff first: an octave up can still be low enough for one staff, which keeps the whole part there */
        if (transpose_oct(&t, oct, ROOM_LO, ROOM_HI, CLEF_BASS, 1)) {
            *sc = t;
            return 0;
        }
        /* otherwise (an octave up) the two staves, split at middle C */
        t = nat;
        if (transpose_split(&t, oct)) {
            *sc = t;
            return 0;
        }
    }
    return -1;
}

#ifdef PLAT_HOST
#include <stdio.h>
#include <string.h>

/* PLAN M5's matrix: every progression, every pattern, every key - the chords its numerals name, the voicings, the
 * patterns' intervals, the room they are written in, and the masks §2 judges them by. */
static int pg_checks, pg_fails;

/* the interval of a chord's tone, written out here as well so the matrix reads the score against a *table* rather than
 * against the code that built it (the diminished triad is the one chord music.h does not hold) */
static int q_semi(int quality, int i)
{
    static const int8_t DIM[3] = {0, 3, 6};
    return quality == QUAL_DIM ? DIM[i] : chord_semitones(quality, i);
}


static void pg(int ok, const char *what)
{
    pg_checks++;
    if (!ok) {
        pg_fails++;
        printf("prog: FAIL %s\n", what);
    }
}

/* the key's tonic, as the drill spells it (drill.c's tables): the tonic's pitch class in either family, the minor
 * keys in the minor books' spelling. The test spells its own, so a drift in the drill's table fails here too. */
static const note_t PG_MAJOR[12] = {{LETTER_C, 0, 4}, {LETTER_D, -1, 4}, {LETTER_D, 0, 4}, {LETTER_E, -1, 4},
                                    {LETTER_E, 0, 4}, {LETTER_F, 0, 4}, {LETTER_F, 1, 4}, {LETTER_G, 0, 4},
                                    {LETTER_A, -1, 4}, {LETTER_A, 0, 4}, {LETTER_B, -1, 4}, {LETTER_B, 0, 4}};
static const note_t PG_MINOR[12] = {{LETTER_C, 0, 4}, {LETTER_C, 1, 4}, {LETTER_D, 0, 4}, {LETTER_E, -1, 4},
                                    {LETTER_E, 0, 4}, {LETTER_F, 0, 4}, {LETTER_F, 1, 4}, {LETTER_G, 0, 4},
                                    {LETTER_A, -1, 4}, {LETTER_A, 0, 4}, {LETTER_B, -1, 4}, {LETTER_B, 0, 4}};

/* the two broken patterns' intervals above the bar's root, written out from PLAN M5's figures */
static void pg_matrix(void)
{
    int prog, pattern, root, i, b, playable[NPATTERNS] = {0, 0, 0};
    for (prog = 0; prog < NPROGS; prog++)
        for (pattern = 0; pattern < NPATTERNS; pattern++)
            for (root = 0; root < 12; root++) {
                const note_t *tonic = prog_minor(prog, 0) ? &PG_MINOR[root] : &PG_MAJOR[root];
                int bars = prog_bars(prog, 0), beats = prog_pattern_beats(pattern), steps = prog_pattern_steps(pattern);
                score_t sc;
                note_t chain[PROG_BARS_MAX];
                int lo = 999, hi = -999, q = 0;
                if (prog_score(prog, pattern, tonic, 0, 0, &sc) != 0) {
                    pg(0, "a progression builds in every key");
                    continue;
                }
                pg(sc.ring == 1, "the period is a ring");
                pg(sc.bars == bars, "a bar a label");
                pg(sc.bar_slots == beats && sc.slots == bars * beats, "the period's slots");
                pg(sc.count == bars * steps, "a step for every note of the pattern");
                pg(sc.staves == 2 && sc.clef[1] == CLEF_BASS && sc.clef[0] == CLEF_TREBLE,
                   "the left hand on the lower staff, in the bass clef");
                pg(sc.sig == (prog_minor(prog, 0) ? key_signature_minor(tonic) : key_signature_of(tonic)),
                   "the key's own signature");
                for (b = 0; b < bars; b++) {
                    char rom[8];
                    note_t cr;
                    int q = prog_quality(prog, b, 0);
                    prog_roman(prog, b, 0, rom);
                    pg(rom[0] != 0, "every bar carries a numeral");
                    pg(strlen(sc.bar_roman[b]) == strlen(rom) && !strcmp(sc.bar_roman[b], rom),
                       "the score's numeral is the bar's");
                    pg(chord_at(prog, b, tonic, 0, &cr, &q) == 0, "the bar's chord is spelled");
                    /* the numeral's case is its quality's, and the seventh's 7 is its own */
                    pg((q == CHORD_MINOR || q == CHORD_MIN7 || q == QUAL_DIM) == (rom[0] >= 'a' && rom[0] <= 'z'),
                       "a minor or diminished chord's numeral is lower case");
                    pg(q_len(prog_quality(prog, b, 0)) == 4 ? rom[strlen(rom) - 1] == '7' : rom[strlen(rom) - 1] != '7',
                       "a seventh says 7");
                }
                /* the broken patterns' roots: one the staff holds, and the period the panel can reach wherever that is
                 * possible (PLAN M5's "the tenth's ledger lines fit") */
                if (pattern != PAT_BLOCK) {
                    int quals[PROG_BARS_MAX], j;
                    note_t cr;
                    for (b = 0; b < bars; b++) {
                        pg(chord_at(prog, b, tonic, 0, &cr, &quals[b]) == 0, "the bar's chord");
                        chain[b] = cr;
                    }
                    pg(place_roots(pattern, bars, chain, quals, chain) == 0, "the roots find a register");
                    for (b = 0; b < bars; b++) {
                        pg(music_midi(&sc.step[b * steps].note[0]) == music_midi(&chain[b]),
                           "the bar's root is the octave the search chose");
                        for (j = 0; j < steps; j++)
                            pg(music_fits(music_step(&sc.step[b * steps + j].note[0], CLEF_BASS)),
                               "every note of the figure is inside the staff's two ledger lines");
                    }
                }
                for (i = 0; i < sc.count; i++) {
                    const step_t *s = &sc.step[i];
                    int j;
                    pg(s->staff == 1, "every step is on the left hand's staff");
                    pg(s->finger[0] == 0, "no finger numbers (decision 8)");
                    pg(s->tie == 0, "no ties in a progression");
                    for (j = 0; j < s->count; j++) {
                        int m = music_midi(&s->note[j]);
                        pg(m >= ROOM_LO && m <= ROOM_HI, "inside the bass staff and its two ledger lines");
                        pg(music_fits(music_step(&s->note[j], CLEF_BASS)), "and inside the clef's room");
                        pg(s->note[j].acc >= -1 && s->note[j].acc <= 1, "no double accidental to draw");
                        if (m < lo) lo = m;
                        if (m > hi) hi = m;
                    }
                    if (pattern == PAT_BLOCK) {
                        pg(s->count == (uint8_t)q_len(prog_quality(prog, i, 0)), "BLOCK is the whole chord");
                        pg(s->dur == (uint8_t)beats, "held a bar");
                        pg(s->slot == (uint8_t)(i * beats), "a chord a bar, on its first beat");
                        pg(s->retrigger == (i == 0 ? s->pitch_set
                                                   : (uint16_t)(s->pitch_set & ~sc.step[i - 1].pitch_set)),
                           "only the notes the chord before it did not have are struck again (§2)");
                    } else {
                        int bar = i / steps, k = i % steps, t[PROG_TONES_MAX], idx;
                        note_t wantnote;
                        const note_t *cr = &chain[bar];
                        pg(s->slot == (uint8_t)(bar * beats + k), "one note a beat, in its bar");
                        q = prog_quality(prog, bar, 0);
                        pat_index(pattern, q_len(q), t);
                        idx = t[k];
                        pg(music_midi(&s->note[0])
                           == music_midi(cr) + q_semi(q, idx % q_len(q)) + 12 * (idx / q_len(q)),
                           "the pattern's note is the chord's own tone, at its octave");
                        /* the third is the third the chord says: a major third or a minor one, at its octave */
                        if (pattern == PAT_BROKEN2 && k == 3) {
                            pg(music_midi(&s->note[0]) - music_midi(cr) == 12 + q_semi(q, 1),
                               "the tenth is the chord's own third, an octave up");
                            pg(q_note(cr, q, 1, &wantnote) == 0
                               && music_midi(&wantnote) + 12 == music_midi(&s->note[0]),
                               "spelled as the third above it");
                        }
                        if (pattern == PAT_BROKEN1 && q_len(q) == 3 && k == 1) {
                            pg(music_midi(&s->note[0]) - music_midi(cr) == q_semi(q, 1),
                               "BROKEN 1's second note is the chord's own third");
                        }
                        if (pattern == PAT_BROKEN1 && q_len(q) == 4 && k == 2) {
                            pg(music_midi(&s->note[0]) - music_midi(cr) == q_semi(q, 1),
                               "1-5-3-5's third is the chord's third");
                        }
                    }
                }
                if (keys_fit(lo, hi))
                    playable[pattern]++;
                /* The key signature says every note of a progression - except the sanctioned sevenths: the minor
                 * cadence's V, whose third is the leading tone (the natural minor's seventh raised by one, drawn as
                 * the accidental it is, PLAN M5's "the harmonic minor's raised seventh"), and the blues' I7 and
                 * IV7, whose sevenths are the scale's notes lowered by one. A third departure would be a
                 * mis-spelling. */
                {
                    int bad = 0;
                    for (i = 0; i < sc.count; i++) {
                        const step_t *s = &sc.step[i];
                        int j, sbar = pattern == PAT_BLOCK ? i : i / steps;
                        for (j = 0; j < s->count; j++) {
                            const note_t *nt = &s->note[j];
                            int imp = key_implied(sc.sig, nt->letter);
                            if (nt->acc == imp)
                                continue;
                            /* A minor key's major V - or its dominant seventh - raises the leading tone: the
                             * natural minor's seventh, up one, drawn as the accidental it is (PLAN M5). And the
                             * blues is sevenths on its I and IV: their sevenths are the scale's notes lowered by
                             * one (Bb over C, Eb over F), drawn as the accidentals they are. Any other departure
                             * is a mis-spelling. */
                            if (prog_minor(prog, 0) && prog_degree(prog, sbar, 0) == 5
                                && (prog_quality(prog, sbar, 0) == CHORD_MAJOR
                                    || prog_quality(prog, sbar, 0) == CHORD_DOM7)
                                && nt->acc == imp + 1)
                                continue;
                            if (prog == PROG_BLUES && !prog_minor(prog, 0)
                                && (prog_degree(prog, sbar, 0) == 1 || prog_degree(prog, sbar, 0) == 4)
                                && prog_quality(prog, sbar, 0) == CHORD_DOM7 && nt->acc == imp - 1)
                                continue;
                            bad++;
                        }
                    }
                    pg(bad == 0, "the signature writes every note; only a minor key's V raises one and the blues' I7 and IV7 lower one");
                }
                /* BLOCK's voicings are the closest there are: no other one admissible costs less */
                if (pattern == PAT_BLOCK) {
                    note_t prev[PROG_TONES_MAX], v[PROG_TONES_MAX];
                    int pn = 0;
                    for (b = 0; b < bars; b++) {
                        note_t cr;
                        int q, len, inv, oct, mine = 1;
                        pg(chord_at(prog, b, tonic, 0, &cr, &q) == 0, "the bar's chord");
                        len = q_len(q);
                        if (block_voice(&cr, q, prev, pn, b == 0, v) != 0) {
                            pg(0, "a voicing");
                            break;
                        }
                        for (i = 0; i < len; i++)
                            pg(music_midi(&sc.step[b].note[i]) == music_midi(&v[i]),
                               "the score's voicing is the closest one");
                        for (oct = -3; oct <= 3 && mine; oct++)
                            for (inv = 0; inv < len && mine; inv++) {
                                note_t w[PROG_TONES_MAX];
                                int wlo, whi;
                                if (voice_of(&cr, q, inv, oct, w) != 0)
                                    continue;
                                voice_span(w, len, &wlo, &whi);
                                if (wlo < ROOM_LO || whi > ROOM_HI || wlo < ANCHOR_LO || wlo > ANCHOR_HI)
                                    continue;
                                if ((b == 0 ? wlo : move_cost(w, len, prev, pn))
                                    < (b == 0 ? music_midi(&v[0]) : move_cost(v, len, prev, pn)))
                                    mine = 0;      /* another voicing is closer: the rule is not the one written */
                            }
                        pg(mine, "no other voicing is closer");
                        for (i = 0; i < len; i++)
                            prev[i] = v[i];
                        pn = len;
                    }
                }
            }
    /* The design's floor: BLOCK and BROKEN 1 are on the panel's keys in every key; BROKEN 2's tenth puts the period's
     * lowest note on a chord's root and the panel's 27 keys start on an F, so a period whose lowest root is an E or an
     * Eb cannot be reached - six keys of the twelve are, and the ones that are not say NEEDS PIANO. */
    pg(playable[PAT_BLOCK] == NPROGS * 12, "BLOCK is on the panel's keys in every key");
    pg(playable[PAT_BROKEN1] == NPROGS * 12, "and so is BROKEN 1");
    pg(playable[PAT_BROKEN2] >= NPROGS * 4, "BROKEN 2 reaches at least four keys of every progression's twelve");
}

/* the thirteen progressions, the three patterns, and the table's own claims */
static void pg_table(void)
{
    static const char *const WANT[NPROGS] = {"I IV V I", "I vi IV V", "I V vi IV", "Imaj7 vi7 ii7 V7",
                                             "ii7 V7 Imaj7 Imaj7", "I7 I7 IV7 I7 V7 IV7 I7 V7", "i iv V7 i",
                                             "i VI III VII",
                                             "I V vi iii IV I IV V", "i VII VI V", "IV V iii vi", "iii vi ii V",
                                             "I IV vii iii vi ii V I"};
    static const char *const NAMES[NPROGS] = {"THREE CHORDS", "DOO-WOP", "POP", "TURNAROUND", "CADENCE", "BLUES",
                                              "MINOR CADENCE", "MINOR LOOP", "CANON", "ANDALUSIAN", "ROYAL ROAD",
                                              "LONG TURNAROUND", "CIRCLE OF FIFTHS"};
    int prog, bar;
    pg(NPROGS == 13, "thirteen progressions, and that is the list");
    pg(!strcmp(prog_name(PROG_CANON), "CANON") && !strcmp(prog_name(PROG_CIRCLE), "CIRCLE OF FIFTHS"),
       "the names SELECT's box writes");
    pg(NPATTERNS == 3, "three patterns");
    for (prog = 0; prog < NPROGS; prog++) {
        char t[48];
        int q;
        t[0] = 0;
        for (bar = 0; bar < prog_bars(prog, 0); bar++) {
            char rom[8];
            prog_roman(prog, bar, 0, rom);
            if (bar) strcat(t, " ");
            strcat(t, rom);
        }
        pg(!strcmp(t, WANT[prog]), "the progression's numerals, bar by bar");
        pg(!strcmp(prog_name(prog), NAMES[prog]), "and its name, for the box");
        pg(prog_bars(prog, 0) == (prog == PROG_BLUES || prog == PROG_CANON || prog == PROG_CIRCLE ? 8 : 4),
           "four bars, or eight for the blues, the canon and the circle");
        pg(prog_minor(prog, 0) == (prog == PROG_MIN_CAD || prog == PROG_MIN_LOOP || prog == PROG_ANDALUS ? 1 : 0),
           "three are in a minor key, and only those");
        {                                          /* the blues is sevenths in all eight bars, not two of them */
            int b8, dom = 1;
            for (b8 = 0; b8 < prog_bars(PROG_BLUES, 0); b8++)
                if (prog_quality(PROG_BLUES, b8, 0) != CHORD_DOM7)
                    dom = 0;
            pg(dom, "the blues is dominant sevenths in all eight bars");
        }
        for (bar = 0; bar < prog_bars(prog, 0); bar++) {
            q = prog_quality(prog, bar, 0);
            pg(prog_degree(prog, bar, 0) >= 1 && prog_degree(prog, bar, 0) <= 7, "a degree of the key");
            pg(q == CHORD_MAJOR || q == CHORD_MINOR || q == QUAL_DIM || q == CHORD_MAJ7 || q == CHORD_MIN7
                   || q == CHORD_DOM7,
               "a triad, a seventh, or the circle's leading-tone triad");
        }
    }
    /* the two patterns' shapes, in C */
    {
        score_t sc;
        note_t tonic = PG_MAJOR[0];
        int i;
        static const int B1[4] = {0, 4, 7, 12};           /* 1-3-5-8 above the root */
        static const int B2[6] = {0, 7, 12, 16, 12, 7};   /* 1-5-8-10-8-5 */
        pg(prog_score(PROG_1451, PAT_BROKEN1, &tonic, 0, 0, &sc) == 0, "C, I IV V I, broken 1");
        for (i = 0; i < 4; i++)
            pg(music_midi(&sc.step[i].note[0]) - music_midi(&sc.step[0].note[0]) == B1[i],
               "BROKEN 1 on C: 1 3 5 8");
        {
            int rc = prog_score(PROG_1451, PAT_BROKEN2, &tonic, 0, 0, &sc);
            pg(rc == 0, "C, I IV V I, broken 2");
            if (rc != 0) printf("B2 failed rc %d\n", rc);
        }
        for (i = 0; i < 6; i++)
            pg(music_midi(&sc.step[i].note[0]) - music_midi(&sc.step[0].note[0]) == B2[i],
               "BROKEN 2 on C: 1 5 8 10 8 5");
        /* the tenth's ledger lines: E3 is a space above the bass staff's top line, and this is the highest tenth */
        pg(music_ledger(music_step(&sc.step[3].note[0], CLEF_BASS)) <= MUSIC_LEDGER_MAX, "the tenth fits the staff");
        /* F# major: its IV's third is B natural and its vi's is A, both inside the signature; nothing doubles */
        pg(prog_score(PROG_1451, PAT_BLOCK, &PG_MAJOR[6], 0, 0, &sc) == 0, "F#, I IV V I, block");
        pg(sc.sig == 6, "F# major's six sharps");
        /* Eb minor (six flats) and its V's third: G natural, one accidental */
        pg(prog_score(PROG_MIN_CAD, PAT_BLOCK, &PG_MINOR[3], 0, 0, &sc) == 0, "Eb minor, i iv V7 i");
        pg(sc.sig == -6, "Eb minor's six flats");
        /* the common tone: C E G -> F A C holds the C */
        pg(prog_score(PROG_1451, PAT_BLOCK, &tonic, 0, 0, &sc) == 0, "C, I IV V I, block");
        pg((sc.step[1].retrigger & (1u << 0)) == 0, "the C is held across I -> IV, not struck again");
        pg((sc.step[1].retrigger & (1u << 5)) != 0 && (sc.step[1].retrigger & (1u << 9)) != 0,
           "F and A are struck");
        pg((sc.step[1].pitch_set & sc.step[0].pitch_set) == (1u << 0), "and C is the only note they share");
        pg(sc.step[0].retrigger == sc.step[0].pitch_set, "the loop's first bar is an attack, all of it");
    }
    /* the chords as a lead sheet writes them, a progression a line, in C (and in A minor for the two minor ones) */
    {
        static const char *const CHORDS[NPROGS] = {"Cmaj Fmaj Gmaj Cmaj", "Cmaj Am Fmaj Gmaj",
                                                   "Cmaj Gmaj Am Fmaj", "Cmaj7 Am7 Dm7 G7",
                                                   "Dm7 G7 Cmaj7 Cmaj7", "C7 C7 F7 C7 G7 F7 C7 G7",
                                                   "Am Dm E7 Am", "Am Fmaj Cmaj Gmaj",
                                                   "Cmaj Gmaj Am Em Fmaj Cmaj Fmaj Gmaj",
                                                   "Am Gmaj Fmaj Emaj", "Fmaj Gmaj Em Am", "Em Am Dm Gmaj",
                                                   "Cmaj Fmaj Bdim Em Am Dm Gmaj Cmaj"};
        score_t sc;
        int i2;
        for (prog = 0; prog < NPROGS; prog++) {
            note_t tn = prog_minor(prog, 0) ? PG_MINOR[9] : PG_MAJOR[0];    /* A minor, or C major */
            char t[48] = {0};
            if (prog_score(prog, PAT_BLOCK, &tn, 0, 0, &sc) != 0) {
                pg(0, "the progression builds for its chord names");
                continue;
            }
            for (i2 = 0; i2 < sc.bars; i2++) {
                if (i2) strcat(t, " ");
                strcat(t, sc.bar_chord[i2]);
            }
            pg(!strcmp(t, CHORDS[prog]), "the chords as a lead sheet writes them");
        }
    }
    /* the octave (M5's second pass): the same period twelve semitones away, and only where the staff holds it */
    {
        score_t sc, up, dn;
        note_t tn = PG_MAJOR[0];
        int i2, ok = 0;
        sc.count = 0;
        pg(prog_score(PROG_1451, PAT_BLOCK, &tn, 0, 0, &sc) == 0, "C, BLOCK, at home");
        pg(prog_score(PROG_1451, PAT_BLOCK, &tn, 1, 0, &up) == 0, "and an octave up");
        pg(prog_score(PROG_1451, PAT_BLOCK, &tn, -1, 0, &dn) == 0, "and an octave down");
        pg(up.step[0].staff == 0 && dn.step[0].staff == 1 && up.clef[1] == CLEF_BASS && dn.clef[1] == CLEF_BASS,
           "the octave up is written on the upper staff and the octave down on the lower one, each staff keeping its clef");
        ok = sc.count > 0 && up.count == sc.count && dn.count == sc.count;
        for (i2 = 0; ok && i2 < sc.count; i2++) {
            int j;
            for (j = 0; j < sc.step[i2].count; j++) {
                int m = music_midi(&sc.step[i2].note[j]);
                if (music_midi(&up.step[i2].note[j]) != m + 12 || music_midi(&dn.step[i2].note[j]) != m - 12)
                    ok = 0;
            }
        }
        pg(ok, "every note of every bar is twelve semitones away, up and down");
        /* a period an octave up that crosses middle C is written across the two staves: below C4 on the bass staff,
         * from it up on the treble. A low root must not hang under the treble staff's second ledger line, where a
         * player reads it as a note that belongs to the bass staff (the owner, 2026-11-17; decision 51). */
        {
            score_t b0;
            memset(&b0, 0, sizeof b0);
            pg(prog_score(PROG_1451, PAT_BROKEN1, &tn, 0, 0, &b0) == 0, "C, I IV V I, broken 1 at home");
            pg(prog_score(PROG_1451, PAT_BROKEN1, &tn, 1, 0, &up) == 0
               && up.step[0].staff == 0 && up.step[8].staff == 1
               && music_midi(&up.step[8].note[0]) == music_midi(&b0.step[8].note[0]) + 12,
               "BROKEN 1 an octave up: its low root on the bass staff and the rest on the treble");
            pg(prog_score(PROG_CANON, PAT_BROKEN1, &tn, 1, 0, &up) == 0
               && up.step[4].staff == 1 && music_midi(&up.step[4].note[0]) == 55
               && up.step[0].staff == 0 && up.step[2].staff == 0,
               "the canon's BROKEN 1 an octave up: G3 stays on the bass staff, C4 and up on the treble");
            pg(prog_score(PROG_1451, PAT_BROKEN2, &tn, 1, 0, &up) == 0
               && up.step[6].staff == 1 && music_midi(&up.step[6].note[0]) == 53
               && up.step[12].staff == 1 && music_midi(&up.step[12].note[0]) == 55
               && up.step[0].staff == 0,
               "BROKEN 2 an octave up too: the split holds its low roots rather than refusing the octave");
        }
    }
    /* a pattern name and its bar's beats, for the HUD and the metronome */
    pg(!strcmp(prog_pattern_name(PAT_BLOCK), "BLOCK"), "the patterns' names");
    pg(!strcmp(prog_pattern_name(PAT_BROKEN1), "BROKEN 1"), "and the second's");
    pg(!strcmp(prog_pattern_name(PAT_BROKEN2), "BROKEN 2"), "and the third's");
    pg(prog_pattern_beats(PAT_BLOCK) == 4 && prog_pattern_steps(PAT_BLOCK) == 1, "BLOCK: one chord, four beats");
    pg(prog_pattern_beats(PAT_BROKEN1) == 4 && prog_pattern_steps(PAT_BROKEN1) == 4, "BROKEN 1: four notes");
    pg(prog_pattern_beats(PAT_BROKEN2) == 6 && prog_pattern_steps(PAT_BROKEN2) == 6, "BROKEN 2: six, a bar of six");
}

int prog_selftest(void)
{
    pg_checks = pg_fails = 0;
    pg_table();
    pg_matrix();
    printf("prog: %d checks, %d failed\n", pg_checks, pg_fails);
    return pg_fails;
}
#endif
