/* SPDX-License-Identifier: MPL-2.0 */
/* The music tables of music.h: note spelling, the six scales, the staff grid of each clef, key signatures and the
 * step. Every number here is theory, written down once, with the reasoning beside it. */
#include "music.h"

/* a natural letter's semitone above C in the same octave */
static const int8_t LETTER_SEMI[NLETTER] = {0, 2, 4, 5, 7, 9, 11};

/* the clef's bottom line: E4 for the treble staff, G2 for the bass staff */
static const int8_t CLEF_BOTTOM[NCLEF] = {4 * 7 + LETTER_E, 2 * 7 + LETTER_G};

int music_midi(const note_t *n)
{
    return (n->octave + 1) * 12 + LETTER_SEMI[n->letter] + n->acc;
}

int music_diatonic(const note_t *n)
{
    return n->octave * 7 + n->letter;
}

int music_step(const note_t *n, int clef)
{
    return music_diatonic(n) - CLEF_BOTTOM[clef];
}

/* A ledger line sits on every even step outside the staff: -2 and -4 below, 10 and 12 above. A note in the space
 * beside a line needs the line itself, not another one (G3, step -5, is drawn under the second ledger line, and a
 * third would be the note below it). */
int music_ledger(int step)
{
    if (step < 0)
        return (-step) / 2;
    if (step > MUSIC_TOP_STEP)
        return (step - MUSIC_TOP_STEP) / 2;
    return 0;
}

int music_on_line(int step)
{
    return (step & 1) == 0;
}

int music_fits(int step)
{
    return music_ledger(step) <= MUSIC_LEDGER_MAX;
}

void music_name(const note_t *n, char *b)
{
    static const char LETTER[] = "CDEFGAB";
    int i = 0;
    b[i++] = LETTER[n->letter];
    if (n->acc == ACC_SHARP)
        b[i++] = '#';
    else if (n->acc == ACC_FLAT)
        b[i++] = 'b';
    if (n->octave < 0) {
        b[i++] = '-';
        b[i++] = (char)('0' - n->octave);
    } else
        b[i++] = (char)('0' + n->octave);
    b[i] = 0;
}

/* ---------------------------------------------------------------- scales --- */
/* The intervals of the scales: the six original scales of PLAN 1.1, the five
 * remaining diatonic church modes, then the improvisation and world scales.
 * A pentatonic or hexatonic scale skips letters of the diatonic
 * ladder; the eight-note bebop and diminished scales repeat one letter, because
 * two adjacent degrees share it (C D E F G A Bb B). */
static const int8_t SCALE_LEN[NSCALES] = {7, 7, 7, 7, 5, 5, 7, 7, 7, 7, 7,
                                          6, 6, 8, 8, 7, 7, 6, 8, 8, 7, 7, 7, 5, 5, 5, 5};
static const int8_t SCALE_SEMI[NSCALES][8] = {
    {0, 2, 4, 5, 7, 9, 11, 0},       /* major: the ionian ladder */
    {0, 2, 3, 5, 7, 8, 10, 0},       /* natural minor: flat 3, 6, 7 */
    {0, 2, 3, 5, 7, 8, 11, 0},       /* harmonic minor: natural minor with a raised 7 */
    {0, 2, 3, 5, 7, 9, 11, 0},       /* melodic minor, ascending: flat 3 only */
    {0, 2, 4, 7, 9, 0, 0, 0},        /* major pentatonic: major without its 4 and 7 */
    {0, 3, 5, 7, 10, 0, 0, 0},       /* minor pentatonic: minor without its 2 and 6 */
    {0, 2, 3, 5, 7, 9, 10, 0},       /* dorian: natural minor with a natural 6 */
    {0, 1, 3, 5, 7, 8, 10, 0},       /* phrygian: flat 2, 3, 6, 7 */
    {0, 2, 4, 6, 7, 9, 11, 0},       /* lydian: major with a raised 4 */
    {0, 2, 4, 5, 7, 9, 10, 0},       /* mixolydian: major with a flat 7 */
    {0, 1, 3, 5, 6, 8, 10, 0},       /* locrian: flat 2, 3, 5, 6, 7 */
    {0, 3, 5, 6, 7, 10, 0, 0},       /* minor blues: 1 b3 4 #4 5 b7 */
    {0, 2, 3, 4, 7, 9, 0, 0},        /* major blues: 1 2 b3 3 5 6 */
    {0, 2, 4, 5, 7, 9, 10, 11},      /* bebop dominant: mixolydian plus the major 7 */
    {0, 2, 4, 5, 7, 8, 9, 11},       /* bebop major: major plus the raised 5 */
    {0, 2, 4, 6, 7, 9, 10, 0},       /* lydian dominant: lydian with a flat 7 */
    {0, 1, 3, 4, 6, 8, 10, 0},       /* altered: super locrian */
    {0, 2, 4, 6, 8, 10, 0, 0},       /* whole tone: six equal steps */
    {0, 1, 3, 4, 6, 7, 9, 10},       /* diminished half-whole */
    {0, 2, 3, 5, 6, 8, 9, 11},       /* diminished whole-half */
    {0, 1, 4, 5, 7, 8, 10, 0},       /* phrygian dominant: the fifth mode of harmonic minor */
    {0, 1, 4, 5, 7, 8, 11, 0},       /* double harmonic: two augmented seconds */
    {0, 2, 3, 6, 7, 8, 11, 0},       /* hungarian minor: harmonic minor with a raised 4 */
    {0, 2, 3, 7, 8, 0, 0, 0},        /* hirajoshi: Japanese pentatonic */
    {0, 1, 5, 7, 10, 0, 0, 0},       /* in sen: Japanese pentatonic */
    {0, 2, 5, 7, 10, 0, 0, 0},       /* egyptian: suspended pentatonic */
    {0, 2, 5, 7, 9, 0, 0, 0},        /* chinese zhi: the zhi rotation of the gong pentatonic */
};
static const int8_t SCALE_LETTER[NSCALES][8] = {
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 4, 5, 0, 0, 0},        /* C D E G A */
    {0, 2, 3, 4, 6, 0, 0, 0},        /* C D Eb G Bb: a minor third down to the next letter */
    {0, 1, 2, 3, 4, 5, 6, 0},        /* the church modes are diatonic: one letter a degree */
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 2, 3, 3, 4, 6, 0, 0},        /* the blue note repeats F: F and F# */
    {0, 1, 2, 2, 4, 5, 0, 0},        /* Eb and E share the E letter */
    {0, 1, 2, 3, 4, 5, 6, 6},        /* Bb and B share the B letter */
    {0, 1, 2, 3, 4, 4, 5, 6},        /* G and G# share the G letter */
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 3, 4, 5, 0, 0},
    {0, 1, 2, 2, 3, 4, 5, 6},        /* E and E# share the E letter */
    {0, 1, 2, 3, 4, 5, 5, 6},        /* Ab and A share the A letter */
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 3, 4, 5, 6, 0},
    {0, 1, 2, 4, 5, 0, 0, 0},
    {0, 1, 3, 4, 6, 0, 0, 0},
    {0, 1, 3, 4, 6, 0, 0, 0},
    {0, 1, 3, 4, 5, 0, 0, 0},
};
static const char *const SCALE_NAME[NSCALES] = {"MAJOR", "MINOR", "HARMONIC MINOR", "MELODIC MINOR",
                                                "MAJOR PENTATONIC", "MINOR PENTATONIC",
                                                "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYDIAN",
                                                "LOCRIAN",
                                                "BLUES", "MAJOR BLUES",
                                                "BEBOP DOMINANT", "BEBOP MAJOR", "LYDIAN DOMINANT",
                                                "ALTERED", "WHOLE TONE", "DIMINISHED H-W",
                                                "DIMINISHED W-H", "PHRYGIAN DOMINANT",
                                                "DOUBLE HARMONIC", "HUNGARIAN MINOR",
                                                "HIRAJOSHI", "IN SEN", "EGYPTIAN", "CHINESE ZHI"};

int scale_len(int scale)
{
    return SCALE_LEN[scale];
}

int scale_semitones(int scale, int degree)
{
    return SCALE_SEMI[scale][degree];
}

int scale_letters(int scale, int degree)
{
    return SCALE_LETTER[scale][degree];
}

const char *scale_name(int scale)
{
    return SCALE_NAME[scale];
}

/* One degree's spelling, with at most one accidental. A synthetic scale or an
 * augmented second can ask a letter for a double sharp or double flat (G#
 * harmonic minor's F##, F harmonic minor's Db and so on). The drill only ever
 * prints one accidental, so respell that degree with its enharmonic neighbour;
 * the pitch class is unchanged and the staff stays readable. The search walks
 * the seven letters outward from the requested one, so a normal degree keeps
 * its written letter and only the exceptional degree moves. */
static int spell_one_accidental(int midi, int letter, int octave, note_t *out)
{
    static const int8_t STEP[NLETTER] = {0, 1, -1, 2, -2, 3, -3};
    int i;
    for (i = 0; i < NLETTER; i++) {
        int l = letter + STEP[i], o = octave, natural, acc;
        while (l < 0) {
            l += NLETTER;
            o--;
        }
        while (l >= NLETTER) {
            l -= NLETTER;
            o++;
        }
        natural = (o + 1) * 12 + LETTER_SEMI[l];
        acc = midi - natural;
        if (acc >= -1 && acc <= 1) {
            out->letter = (int8_t)l;
            out->octave = (int8_t)o;
            out->acc = (int8_t)acc;
            return 0;
        }
    }
    out->letter = (int8_t)((letter % NLETTER + NLETTER) % NLETTER);
    out->octave = (int8_t)octave;
    out->acc = (int8_t)(midi - ((octave + 1) * 12 + LETTER_SEMI[out->letter]));
    return -1;
}

/* The degree's spelling: the tonic's letter advanced by the scale's letters, then the accidental the semitone needs
 * (which is how a key with sharps or flats writes its scale: no degree is invented, only the ladder is moved). */
int scale_note(const note_t *tonic, int scale, int degree, note_t *out)
{
    int midi, letter, octave;
    if (degree < 0 || degree >= scale_len(scale))
        return -1;
    midi = music_midi(tonic) + scale_semitones(scale, degree);
    letter = tonic->letter + scale_letters(scale, degree);
    octave = tonic->octave;
    while (letter < 0) {
        letter += NLETTER;
        octave--;
    }
    while (letter >= NLETTER) {
        letter -= NLETTER;
        octave++;
    }
    return spell_one_accidental(midi, letter, octave, out);
}

/* ---------------------------------------------------------------- chords --- */
static const int8_t CHORD_LEN[NCHORDS] = {3, 3, 4, 4, 4};
static const int8_t CHORD_SEMI[NCHORDS][4] = {
    {0, 4, 7, 0},                    /* major: the third and the fifth above the root */
    {0, 3, 7, 0},                    /* minor: a flat third */
    {0, 4, 7, 11},                   /* maj7: a major seventh on top */
    {0, 4, 7, 10},                   /* dom7: a flat seventh */
    {0, 3, 7, 10},                   /* min7: the minor triad with a flat seventh */
};
static const int8_t CHORD_LETTER[NCHORDS][4] = {
    {0, 2, 4, 0}, {0, 2, 4, 0}, {0, 2, 4, 6}, {0, 2, 4, 6}, {0, 2, 4, 6},   /* root, third, fifth, seventh */
};
static const char *const CHORD_NAME[NCHORDS] = {"MAJOR", "MINOR", "MAJ7", "DOM7", "MIN7"};

int chord_len(int chord)
{
    return CHORD_LEN[chord % NCHORDS];
}

const char *chord_name(int chord)
{
    return CHORD_NAME[chord % NCHORDS];
}

int chord_semitones(int chord, int i)
{
    return CHORD_SEMI[chord % NCHORDS][i];
}

int chord_letters(int chord, int i)
{
    return CHORD_LETTER[chord % NCHORDS][i];
}

/* the tone's spelling: the root's letter up by a third (a seventh), its accidental from the interval */
int chord_note(const note_t *root, int chord, int i, note_t *out)
{
    int midi, letter, octave;
    if (i < 0 || i >= chord_len(chord))
        return -1;
    midi = music_midi(root) + chord_semitones(chord, i);
    letter = root->letter + chord_letters(chord, i);
    octave = root->octave + letter / NLETTER;
    letter %= NLETTER;
    out->letter = (int8_t)letter;
    out->octave = (int8_t)octave;
    out->acc = (int8_t)(midi - ((octave + 1) * 12 + LETTER_SEMI[letter]));
    return out->acc < -2 || out->acc > 2 ? -1 : 0;
}

/* ------------------------------------------------------- key signatures --- */
/* The order the accidentals are written in: sharps rise by a fifth (F C G D A E B), flats the same way down. */
static const int8_t SIG_LETTER_SHARP[7] = {LETTER_F, LETTER_C, LETTER_G, LETTER_D, LETTER_A, LETTER_E, LETTER_B};
static const int8_t SIG_LETTER_FLAT[7] = {LETTER_B, LETTER_E, LETTER_A, LETTER_D, LETTER_G, LETTER_C, LETTER_F};
/* where they sit on each staff: the engravers' zigzag - the treble clef's F5 on the top line, C5 in the third space,
 * G5 just above the staff, D5 on the fourth line, A4 in the second space, E5 in the fourth space, B4 on the middle
 * line; the bass staff carries the same zigzag two staff steps lower (F3 on the fourth line, and so on). */
static const int8_t SIG_STEP_SHARP[NCLEF][7] = {{8, 5, 9, 6, 3, 7, 4}, {6, 3, 7, 4, 1, 5, 2}};
static const int8_t SIG_STEP_FLAT[NCLEF][7] = {{4, 7, 3, 6, 2, 5, 1}, {2, 5, 1, 4, 0, 3, -1}};

/* A major key a fifth above the last adds a sharp, and one more lap than six sharps is written with flats instead:
 * the tonic's place on the circle of fifths is its pitch class times seven (a fifth is seven semitones). */
int key_signature(int pitch_class)
{
    int s = (pitch_class * 7) % 12;
    return s > 6 ? s - 12 : s;
}

/* where a major key's tonic sits on the circle of fifths, by its *letter*: C 0, G 1, D 2, A 3, E 4, B 5, F -1; the
 * tonic's accidental then adds or removes seven. This is what makes Eb minor's relative major Gb (six flats) rather
 * than F# (six sharps), and what a pupil's ear and eye expect from the spelling. */
static const int8_t LETTER_FIFTHS[NLETTER] = {0, 2, 4, -1, 1, 3, 5};

int key_signature_of(const note_t *major_tonic)
{
    int sig = LETTER_FIFTHS[major_tonic->letter] + 7 * major_tonic->acc;
    if (sig < -7 || sig > 7)                       /* Fb major and the like: no signature, so the enharmonic key's */
        return key_signature(((music_midi(major_tonic) % 12) + 12) % 12);
    return sig;
}

int key_signature_minor(const note_t *minor_tonic)
{
    int midi = music_midi(minor_tonic) + 3;        /* the relative major, a minor third up */
    int letters = minor_tonic->letter + 2, natural;
    note_t rel;
    rel.letter = (int8_t)(letters % NLETTER);
    rel.octave = (int8_t)(minor_tonic->octave + letters / NLETTER);
    natural = (rel.octave + 1) * 12 + LETTER_SEMI[rel.letter];
    rel.acc = (int8_t)(midi - natural);
    if (rel.acc < -2 || rel.acc > 2)               /* not spellable as a relative major: the pitch class' own key */
        return key_signature(((midi % 12) + 12) % 12);
    return key_signature_of(&rel);
}

/* A church mode is a rotation of a major scale, so its signature is the parent
 * major's. The parent's tonic lies one mode-degree below the tonic: dorian's
 * parent is a second below (one letter, two semitones), phrygian's a third
 * (two letters, four semitones), lydian's a fourth, mixolydian's a fifth and
 * locrian's a seventh. Spelling the parent from the tonic's own letter keeps
 * flat keys flat (Ab dorian takes Gb major's six flats, not F#'s six sharps). */
static void mode_parent_major(const note_t *tonic, int scale, note_t *out)
{
    int degree, semis, letter, octave, midi, natural;
    switch (scale) {
    case SCALE_DORIAN:      degree = 1; semis = 2;  break;
    case SCALE_PHRYGIAN:    degree = 2; semis = 4;  break;
    case SCALE_LYDIAN:      degree = 3; semis = 5;  break;
    case SCALE_MIXOLYDIAN:  degree = 4; semis = 7;  break;
    case SCALE_LOCRIAN:     degree = 6; semis = 11; break;
    default:                degree = 0; semis = 0;  break;
    }
    midi = music_midi(tonic) - semis;
    letter = tonic->letter - degree;
    octave = tonic->octave;
    while (letter < 0) {
        letter += NLETTER;
        octave--;
    }
    out->letter = (int8_t)letter;
    out->octave = (int8_t)octave;
    natural = (octave + 1) * 12 + LETTER_SEMI[letter];
    out->acc = (int8_t)(midi - natural);
}

int key_signature_scale(const note_t *tonic, int scale)
{
    note_t parent;
    /* A synthetic, symmetric or augmented-second scale has no single written
     * signature that its degrees obey: the blues mixes major and minor thirds,
     * the diminished scales alternate two spellings, and the double harmonic
     * writes both a flat second and a sharp seventh. They are written with no
     * signature and their accidentals on the degrees themselves, so
     * no signature can ever exceed seven accidentals. */
    if (scale >= SCALE_BLUES && scale < NSCALES)
        return 0;
    if (scale == SCALE_DORIAN || scale == SCALE_PHRYGIAN || scale == SCALE_LYDIAN
        || scale == SCALE_MIXOLYDIAN || scale == SCALE_LOCRIAN) {
        mode_parent_major(tonic, scale, &parent);
        return key_signature_of(&parent);
    }
    if (scale == SCALE_MINOR_NATURAL || scale == SCALE_MINOR_HARMONIC
        || scale == SCALE_MINOR_MELODIC || scale == SCALE_PENTATONIC_MINOR)
        return key_signature_minor(tonic);
    return key_signature_of(tonic);
}

int key_sig_letter(int sig, int i)
{
    if (i < 0 || i >= (sig < 0 ? -sig : sig))
        return -1;
    return sig > 0 ? SIG_LETTER_SHARP[i] : SIG_LETTER_FLAT[i];
}

int key_sig_step(int clef, int sig, int i)
{
    if (i < 0 || i >= (sig < 0 ? -sig : sig))
        return 0;
    return sig > 0 ? SIG_STEP_SHARP[clef][i] : SIG_STEP_FLAT[clef][i];
}

int key_implied(int sig, int letter)
{
    int i, n = sig < 0 ? -sig : sig;
    for (i = 0; i < n; i++)
        if (key_sig_letter(sig, i) == letter)
            return sig > 0 ? ACC_SHARP : ACC_FLAT;
    return ACC_NATURAL;
}

/* ---------------------------------------------------------------- steps --- */
int step_pitch_class(const note_t *n)
{
    int pc = music_midi(n) % 12;
    return pc < 0 ? pc + 12 : pc;
}

void step_fill(step_t *s, int tied_from_previous)
{
    uint16_t set = 0;
    int i;
    for (i = 0; i < s->count; i++)
        set |= (uint16_t)(1u << step_pitch_class(&s->note[i]));
    s->pitch_set = set;
    s->retrigger = tied_from_previous ? 0 : set;   /* a tie leaves the note held: it is not struck again */
}

int step_wants(const step_t *s, int pitch_class)
{
    return (s->pitch_set >> pitch_class) & 1u;
}

int step_retriggered(const step_t *s, int pitch_class)
{
    return (s->retrigger >> pitch_class) & 1u;
}

/* a copy in RAM with the masks filled: a tie is the previous step of the same staff saying so */
void score_load(score_t *dst, const score_t *src)
{
    int i, j;
    *dst = *src;
    for (i = 0; i < src->count; i++) {
        int tied = 0;
        for (j = i - 1; j >= 0; j--)
            if (src->step[j].staff == src->step[i].staff) {
                tied = src->step[j].tie;
                break;
            }
        step_fill(&dst->step[i], tied);
    }
}

#ifdef PLAT_HOST
#include <stdio.h>
#include <string.h>

/* The unit test of PLAN M1: every note of every scale in every octave, on the staff the drill would draw it on,
 * and never a third ledger line. The anchors are written out from theory, so a table that drifted fails here. */
static int st_checks, st_fails, st_skipped;

static void check(int ok, const char *what)
{
    st_checks++;
    if (!ok) {
        st_fails++;
        printf("music: FAIL %s\n", what);
    }
}

static note_t spell_from_midi(int midi)
{
    static const int8_t PC_LETTER[12] = {LETTER_C, LETTER_C, LETTER_D, LETTER_D, LETTER_E, LETTER_F,
                                         LETTER_F, LETTER_G, LETTER_G, LETTER_A, LETTER_A, LETTER_B};
    static const int8_t PC_ACC[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
    note_t n;
    n.letter = PC_LETTER[midi % 12];
    n.acc = PC_ACC[midi % 12];
    n.octave = (int8_t)(midi / 12 - 1);
    return n;
}

static int every_scale(void)
{
    /* the printed keys of the practice books: twelve tonics each, spelled so no scale needs a double accidental */
    static const note_t MAJOR_TONIC[12] = {{LETTER_C, 0, 0}, {LETTER_D, -1, 0}, {LETTER_D, 0, 0}, {LETTER_E, -1, 0},
                                           {LETTER_E, 0, 0}, {LETTER_F, 0, 0}, {LETTER_F, 1, 0}, {LETTER_G, 0, 0},
                                           {LETTER_A, -1, 0}, {LETTER_A, 0, 0}, {LETTER_B, -1, 0}, {LETTER_B, 0, 0}};
    static const note_t MINOR_TONIC[12] = {{LETTER_A, 0, 0}, {LETTER_B, -1, 0}, {LETTER_B, 0, 0}, {LETTER_C, 0, 0},
                                           {LETTER_C, 1, 0}, {LETTER_D, 0, 0}, {LETTER_E, -1, 0}, {LETTER_E, 0, 0},
                                           {LETTER_F, 0, 0}, {LETTER_F, 1, 0}, {LETTER_G, 0, 0}, {LETTER_A, -1, 0}};
    /* Two church modes need one enharmonic respelling so no degree doubles an
     * accidental: G# phrygian (E major) and D#/G# locrian (E/A major). */
    static const note_t PHRYGIAN_TONIC[12] = {{LETTER_A, 0, 0}, {LETTER_B, -1, 0}, {LETTER_B, 0, 0}, {LETTER_C, 0, 0},
                                              {LETTER_C, 1, 0}, {LETTER_D, 0, 0}, {LETTER_E, -1, 0}, {LETTER_E, 0, 0},
                                              {LETTER_F, 0, 0}, {LETTER_F, 1, 0}, {LETTER_G, 0, 0}, {LETTER_G, 1, 0}};
    static const note_t LOCRIAN_TONIC[12] = {{LETTER_A, 0, 0}, {LETTER_B, -1, 0}, {LETTER_B, 0, 0}, {LETTER_C, 0, 0},
                                             {LETTER_C, 1, 0}, {LETTER_D, 0, 0}, {LETTER_D, 1, 0}, {LETTER_E, 0, 0},
                                             {LETTER_F, 0, 0}, {LETTER_F, 1, 0}, {LETTER_G, 0, 0}, {LETTER_G, 1, 0}};
    int scale, k, oct;
    for (scale = 0; scale < NSCALES; scale++) {
        const note_t *list;
        if (scale == SCALE_PHRYGIAN)
            list = PHRYGIAN_TONIC;
        else if (scale == SCALE_LOCRIAN)
            list = LOCRIAN_TONIC;
        else if (scale == SCALE_MAJOR || scale == SCALE_PENTATONIC_MAJOR
                 || scale == SCALE_LYDIAN || scale == SCALE_MIXOLYDIAN)
            list = MAJOR_TONIC;
        else
            list = MINOR_TONIC;
        int len = scale_len(scale);
        for (k = 0; k < 12; k++) {
            for (oct = 2; oct <= 5; oct++) {
                note_t tonic = list[k], n[9];
                int i, root, lo = 99, hi = -99, led_treb = 0, led_bass = 0, best;
                tonic.octave = (int8_t)oct;
                root = music_midi(&tonic);
                for (i = 0; i <= len; i++) {
                    int ok;
                    if (i == len) {                 /* the octave above: the tonic again, one octave up */
                        n[i] = tonic;
                        n[i].octave = (int8_t)(tonic.octave + 1);
                        ok = 1;
                    } else
                        ok = scale_note(&tonic, scale, i, &n[i]) == 0;
                    if (!ok) {
                        check(0, "a scale degree spelled with a double accidental");
                        continue;
                    }
                    check(music_midi(&n[i]) == root + (i == len ? 12 : scale_semitones(scale, i)), "a degree's pitch");
                    check(i == 0 || music_midi(&n[i]) > music_midi(&n[i - 1]), "a scale rises");
                    if (music_midi(&n[i]) < lo) lo = music_midi(&n[i]);
                    if (music_midi(&n[i]) > hi) hi = music_midi(&n[i]);
                    if (music_ledger(music_step(&n[i], CLEF_TREBLE)) > led_treb)
                        led_treb = music_ledger(music_step(&n[i], CLEF_TREBLE));
                    if (music_ledger(music_step(&n[i], CLEF_BASS)) > led_bass)
                        led_bass = music_ledger(music_step(&n[i], CLEF_BASS));
                }
                if (lo < 36 || hi > 84 || (led_treb > MUSIC_LEDGER_MAX && led_bass > MUSIC_LEDGER_MAX)) {
                    st_skipped++;                   /* the drill chooses the octave it draws: outside, it is not drawn */
                    continue;
                }
                best = led_treb <= led_bass ? CLEF_TREBLE : CLEF_BASS;
                for (i = 0; i <= len; i++) {
                    char what[48];
                    int step = music_step(&n[i], best);
                    snprintf(what, sizeof what, "%s on %s, %d: step %d", scale_name(scale),
                             best == CLEF_TREBLE ? "treble" : "bass", music_midi(&n[i]), step);
                    check(music_fits(step), what);
                }
            }
        }
    }
    return 0;
}

static int every_note(void)
{
    int midi;
    for (midi = 36; midi <= 84; midi++) {
        note_t n = spell_from_midi(midi);
        int clef = midi >= 60 ? CLEF_TREBLE : CLEF_BASS;
        check(music_midi(&n) == midi, "spelling");
        check(music_fits(music_step(&n, clef)), "ledger lines in C2..C6");
    }
    return 0;
}

static int the_anchors(void)
{
    static const struct {
        int8_t letter, acc, octave, clef, step;
    } A[] = {
        {LETTER_E, 0, 4, CLEF_TREBLE, 0}, {LETTER_G, 0, 4, CLEF_TREBLE, 2}, {LETTER_B, 0, 4, CLEF_TREBLE, 4},
        {LETTER_D, 0, 5, CLEF_TREBLE, 6}, {LETTER_F, 0, 5, CLEF_TREBLE, 8},
        {LETTER_G, 0, 2, CLEF_BASS, 0}, {LETTER_B, 0, 2, CLEF_BASS, 2}, {LETTER_D, 0, 3, CLEF_BASS, 4},
        {LETTER_F, 0, 3, CLEF_BASS, 6}, {LETTER_A, 0, 3, CLEF_BASS, 8},
        {LETTER_C, 0, 4, CLEF_TREBLE, -2}, {LETTER_C, 0, 4, CLEF_BASS, 10},     /* middle C, one line below and above */
        {LETTER_A, 0, 3, CLEF_TREBLE, -4}, {LETTER_G, 0, 3, CLEF_TREBLE, -5},   /* two ledger lines, and the space by the
                                                                                 * second, are still readable */
        {LETTER_C, 0, 6, CLEF_TREBLE, 12}, {LETTER_D, 0, 6, CLEF_TREBLE, 13},
        {LETTER_C, 0, 2, CLEF_BASS, -4}, {LETTER_F, 0, 2, CLEF_BASS, -1},
        {LETTER_F, 1, 4, CLEF_TREBLE, 1}, {LETTER_B, -1, 4, CLEF_TREBLE, 4},    /* the accidental does not move it */
        {LETTER_C, 1, 5, CLEF_TREBLE, 5}, {LETTER_A, 0, 5, CLEF_TREBLE, 10},
    };
    unsigned i;
    for (i = 0; i < sizeof A / sizeof A[0]; i++) {
        note_t n = {A[i].letter, A[i].acc, A[i].octave};
        check(music_step(&n, A[i].clef) == A[i].step, "anchor");
    }
    return 0;
}

static int the_shapes(void)
{
    int i;
    const int8_t MAJOR[7] = {2, 2, 1, 2, 2, 2, 1}, NATURAL[7] = {2, 1, 2, 2, 1, 2, 2};
    for (i = 0; i < 7; i++) {                       /* the ladders, as intervals between degrees */
        int next = (i + 1) % 7, up = i == 6 ? 12 : 0;
        check(scale_semitones(SCALE_MAJOR, next) + up - scale_semitones(SCALE_MAJOR, i) == MAJOR[i], "major shape");
        check(scale_semitones(SCALE_MINOR_NATURAL, next) + up - scale_semitones(SCALE_MINOR_NATURAL, i) == NATURAL[i],
              "minor shape");
    }
    check(scale_semitones(SCALE_MINOR_HARMONIC, 6) == scale_semitones(SCALE_MINOR_NATURAL, 6) + 1, "raised 7");
    check(scale_semitones(SCALE_MINOR_MELODIC, 5) == scale_semitones(SCALE_MINOR_NATURAL, 5) + 1, "raised 6");
    check(scale_semitones(SCALE_MINOR_MELODIC, 6) == scale_semitones(SCALE_MINOR_NATURAL, 6) + 1, "raised 7");
    {
        static const int8_t PENT_MAJOR_DEG[5] = {0, 1, 2, 4, 5}, PENT_MINOR_DEG[5] = {0, 2, 3, 4, 6};
        for (i = 0; i < 5; i++) {                   /* the major without its 4 and 7 */
            check(scale_semitones(SCALE_PENTATONIC_MAJOR, i)
                  == scale_semitones(SCALE_MAJOR, PENT_MAJOR_DEG[i]), "major pent");
            check(scale_semitones(SCALE_PENTATONIC_MINOR, i)
                  == scale_semitones(SCALE_MINOR_NATURAL, PENT_MINOR_DEG[i]), "minor pent");
        }
    }
    return 0;
}

static int the_keys(void)
{
    static const note_t TONIC[12] = {{LETTER_C, 0, 0}, {LETTER_D, -1, 0}, {LETTER_D, 0, 0}, {LETTER_E, -1, 0},
                                     {LETTER_E, 0, 0}, {LETTER_F, 0, 0}, {LETTER_F, 1, 0}, {LETTER_G, 0, 0},
                                     {LETTER_A, -1, 0}, {LETTER_A, 0, 0}, {LETTER_B, -1, 0}, {LETTER_B, 0, 0}};
    int pc, i, clef;
    static const int8_t SHARP[NCLEF][7] = {{8, 5, 9, 6, 3, 7, 4}, {6, 3, 7, 4, 1, 5, 2}};
    static const int8_t FLAT[NCLEF][7] = {{4, 7, 3, 6, 2, 5, 1}, {2, 5, 1, 4, 0, 3, -1}};
    for (pc = 0; pc < 12; pc++) {
        int sig = key_signature(pc), n = sig < 0 ? -sig : sig;
        check(n <= 7, "signature size");
        for (i = 0; i < n; i++)                     /* each letter once, in the order of fifths */
            check(key_sig_letter(sig, i) == (sig > 0 ? SIG_LETTER_SHARP[i] : SIG_LETTER_FLAT[i]), "signature letters");
        for (clef = 0; clef < NCLEF; clef++)
            for (i = 0; i < n; i++) {
                int j;
                int step = key_sig_step(clef, sig, i);
                check(step == (sig > 0 ? SHARP : FLAT)[clef][i], "signature in the engravers' place");
                check(step >= -1 && step <= 13, "signature inside its column");
                for (j = 0; j < i; j++)
                    check(key_sig_step(clef, sig, j) != step, "no two accidentals on one line");
            }
    }
    for (pc = 0; pc < 12; pc++) {                   /* the major scale's accidentals are the signature's */
        note_t tonic = TONIC[pc], n;
        int sig = key_signature(music_midi(&tonic) % 12), deg;
        for (deg = 0; deg < 7; deg++) {
            check(scale_note(&tonic, SCALE_MAJOR, deg, &n) == 0, "major spelling");
            check(key_implied(sig, n.letter) == n.acc, "signature says the scale's accidentals");
        }
    }
    return 0;
}

static int the_chords(void)
{
    static const note_t ROOT[12] = {{LETTER_C, 0, 4}, {LETTER_D, -1, 4}, {LETTER_D, 0, 4}, {LETTER_E, -1, 4},
                                    {LETTER_E, 0, 4}, {LETTER_F, 0, 4}, {LETTER_F, 1, 4}, {LETTER_G, 0, 4},
                                    {LETTER_A, -1, 4}, {LETTER_A, 0, 4}, {LETTER_B, -1, 4}, {LETTER_B, 0, 4}};
    int c, r, i;
    for (c = 0; c < NCHORDS; c++)
        for (r = 0; r < 12; r++)
            for (i = 0; i < chord_len(c); i++) {
                note_t n;
                check(chord_note(&ROOT[r], c, i, &n) == 0, "a chord tone's spelling");
                check(music_midi(&n) == music_midi(&ROOT[r]) + chord_semitones(c, i), "a chord tone's pitch");
                check(n.letter == (ROOT[r].letter + chord_letters(c, i)) % NLETTER, "a chord tone's letter");
            }
    check(chord_len(CHORD_MAJOR) == 3 && chord_len(CHORD_MIN7) == 4, "triads and sevenths");
    return 0;
}

static int the_names(void)
{
    char b[8];
    note_t n = {LETTER_C, ACC_NATURAL, 4};
    music_name(&n, b);
    check(!strcmp(b, "C4"), "C4's name");
    n.letter = LETTER_F, n.acc = ACC_SHARP, n.octave = 5;
    music_name(&n, b);
    check(!strcmp(b, "F#5"), "F#5's name");
    n.letter = LETTER_B, n.acc = ACC_FLAT, n.octave = 3;
    music_name(&n, b);
    check(!strcmp(b, "Bb3"), "Bb3's name");
    return 0;
}

static int the_score(void)
{
    const score_t *s = score_m1();
    score_t copy;
    int i, ties = 0;
    score_load(&copy, s);
    check(s->count == 12 && s->slots == 8 && s->bar_slots == 4, "M1 is two bars of 4/4");
    for (i = 0; i < s->count; i++) {
        step_t *a = &copy.step[i];
        check(a->count == 1, "M1 has one note a step");
        check(a->pitch_set == (uint16_t)(1u << step_pitch_class(&a->note[0])), "the step's pitch set");
        check(music_fits(music_step(&a->note[0], a->staff)), "the step is inside its staff");
        if (a->tie) {
            int j;
            ties++;
            for (j = 0; j < s->count; j++)
                if (copy.step[j].staff == a->staff && copy.step[j].slot > a->slot) {
                    check(music_midi(&copy.step[j].note[0]) == music_midi(&a->note[0]), "a tie joins one pitch");
                    check(copy.step[j].retrigger == 0, "the tied note is held, not struck again");
                    break;
                }
        }
    }
    check(ties == 1, "one tie in M1");
    for (i = 1; i < s->count; i++)                  /* the slots never go backwards */
        check(copy.step[i].slot >= copy.step[i - 1].slot, "steps in time order");
    check(step_wants(&copy.step[5], 5) && !step_wants(&copy.step[5], 0), "F is wanted at the tie");
    check(step_retriggered(&copy.step[5], 5) && !step_retriggered(&copy.step[6], 5), "the tie's retrigger mask");
    return 0;
}

int music_selftest(void)
{
    st_checks = st_fails = st_skipped = 0;
    the_anchors();
    every_note();
    every_scale();
    the_shapes();
    the_keys();
    the_names();
    the_chords();
    the_score();
    printf("music: %d checks, %d skipped, %d failed\n", st_checks, st_skipped, st_fails);
    return st_fails;
}
#endif
