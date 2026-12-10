/* SPDX-License-Identifier: MPL-2.0 */
/* Our own music tables: notes, the six scales, the staff grid of each clef, key signatures, and the step the
 * exercise is made of (PLAN.md §2). Written from music theory, not derived from another firmware's tables.
 *
 * The staff is measured in "steps": one step is half a staff space, so a line to the next line is two steps. Step 0
 * is the bottom line of the clef's staff (E4 in the treble clef, G2 in the bass clef); step 8 is its top line. A
 * note's y on the screen is bottom_line_y - 4 px per step. */
#pragma once
#include <stdint.h>

enum { LETTER_C, LETTER_D, LETTER_E, LETTER_F, LETTER_G, LETTER_A, LETTER_B, NLETTER };
enum { CLEF_TREBLE, CLEF_BASS, NCLEF };
enum { ACC_FLAT = -1, ACC_NATURAL = 0, ACC_SHARP = 1 };

typedef struct {
    int8_t letter;                   /* LETTER_* */
    int8_t acc;                      /* ACC_* (a written accidental; the natural is 0) */
    int8_t octave;                   /* scientific pitch: C4 = middle C = MIDI 60 */
} note_t;

#define MUSIC_STAFF_LINES 5
#define MUSIC_STAFF_SPACES (MUSIC_STAFF_LINES - 1)   /* 4 spaces = 8 steps from the bottom line to the top */
#define MUSIC_TOP_STEP (2 * MUSIC_STAFF_SPACES)      /* 8 */
#define MUSIC_LEDGER_MAX 2                           /* PLAN M1: two ledger lines, never a third */

int music_midi(const note_t *n);                     /* MIDI number (C4 = 60) */
int music_diatonic(const note_t *n);                 /* octave * 7 + letter: the staff's vertical grid */
int music_step(const note_t *n, int clef);           /* steps above the clef's bottom line (may be negative) */
int music_ledger(int step);                          /* ledger lines that position needs (0 with no line drawn) */
int music_on_line(int step);                         /* 1: the note sits on a line, 0: in a space */
int music_fits(int step);                            /* 1: within the staff and its two ledger lines */
void music_name(const note_t *n, char *b);           /* "C4", "F#4", "Bb3" (b: 5 bytes at least) */

/* The scales of PLAN 1.1: the six original scales, then the five remaining
 * diatonic church modes, then the improvisation and world scales.
 * The first six indices are persisted in settings and must never move; every
 * later scale is appended, so a stored scale index keeps its meaning and
 * SET_VER need not change. */
enum { SCALE_MAJOR, SCALE_MINOR_NATURAL, SCALE_MINOR_HARMONIC, SCALE_MINOR_MELODIC,
       SCALE_PENTATONIC_MAJOR, SCALE_PENTATONIC_MINOR,
       SCALE_DORIAN, SCALE_PHRYGIAN, SCALE_LYDIAN, SCALE_MIXOLYDIAN, SCALE_LOCRIAN,
       SCALE_BLUES, SCALE_MAJOR_BLUES,
       SCALE_BEBOP_DOMINANT, SCALE_BEBOP_MAJOR, SCALE_LYDIAN_DOMINANT, SCALE_ALTERED,
       SCALE_WHOLE_TONE, SCALE_DIMINISHED_HW, SCALE_DIMINISHED_WH,
       SCALE_PHRYGIAN_DOMINANT, SCALE_DOUBLE_HARMONIC, SCALE_HUNGARIAN_MINOR,
       SCALE_HIRAJOSHI, SCALE_IN_SEN, SCALE_EGYPTIAN, SCALE_CHINESE_ZHI,
       NSCALES };
int scale_len(int scale);                            /* degrees, without the octave */
int scale_semitones(int scale, int degree);
int scale_letters(int scale, int degree);             /* diatonic letters above the tonic */
int scale_note(const note_t *tonic, int scale, int degree, note_t *out);   /* 0 = ok, -1 = a double accidental */
const char *scale_name(int scale);

/* the blocks an arpeggio (M3) is made of: triad and seventh, by semitones and by letters above the root */
enum { CHORD_MAJOR, CHORD_MINOR, CHORD_MAJ7, CHORD_DOM7, CHORD_MIN7, NCHORDS };
int chord_len(int chord);                            /* 3 or 4 tones */
int chord_semitones(int chord, int i);
int chord_letters(int chord, int i);
int chord_note(const note_t *root, int chord, int i, note_t *out);   /* 0 = ok */
const char *chord_name(int chord);                   /* "MAJOR", "MAJ7", "DOM7", the HUD's short word */

/* key signatures (PLAN 1.2, decision 11): derived from the tonic's pitch class along the circle of fifths */
int key_signature(int pitch_class);                  /* sharps positive, flats negative, -7..+7 */
/* the same, from the key's *spelling* rather than its pitch class: Eb minor's relative major is Gb (6 flats), not F#
 * (6 sharps). A theoretical spelling falls back to the pitch class (decision 33). */
int key_signature_of(const note_t *major_tonic);
int key_signature_minor(const note_t *minor_tonic);
/* The signature of any scale in the table above. The church modes take their
 * parent major's signature, so a natural modal scale needs no written
 * accidental; the minor and pentatonic minor scales keep the relative major's. */
int key_signature_scale(const note_t *tonic, int scale);
int key_sig_letter(int sig, int i);                  /* the letter of accidental i (sharps F C G D A E B; flats the
                                                      * other way round), i < |sig| */
int key_sig_step(int clef, int sig, int i);          /* its step on that clef's staff */
int key_implied(int sig, int letter);                /* what the signature says about this letter: -1, 0, +1 */

/* A step is PLAN §2's: a set of pitches, a retrigger mask, the fingers and the staff it is drawn on. M1 fills one
 * note a step; the masks are still computed, so M2's judge has the data it needs and nothing else. */
#define STEP_NOTES_MAX 6
typedef struct {
    uint16_t pitch_set;              /* bit per pitch class: what must sound */
    uint16_t retrigger;              /* of those, which must be struck again (a tie leaves its note held) */
    uint8_t finger[STEP_NOTES_MAX];  /* 0 when the score gives none */
    uint8_t staff;                   /* CLEF_*: the staff the step is drawn on */
    uint8_t slot;                    /* the quarter-note slot on the time axis */
    uint8_t dur;                     /* its length in slots: 1 a quarter (filled head), 2 a half (hollow) */
    uint8_t count;                   /* notes in this step, 1..6 */
    uint8_t tie;                     /* 1: tied to the next step of the same staff */
    uint8_t mark;                    /* the drill's state for the step: 0 none, 1 played right, 2 wrong */
    uint8_t mark_prev;               /* the same, for the period before the cursor's: a ring's copy of the step that
                                      * scrolls off behind the cursor keeps its colour (see drill.c's advance_step) */
    note_t note[STEP_NOTES_MAX];
} step_t;

void step_fill(step_t *s, int tied_from_previous);   /* pitch_set and retrigger from the notes */
int step_pitch_class(const note_t *n);               /* 0..11 */

/* A score holds one period of an exercise: a scale's notes, an arpeggio's, or M5's period of bars - the longest is the
 * blues in a broken pattern, eight bars of six notes. A progression's period is a ring (score_t.ring): it repeats
 * rather than ending, and the staff draws its slots modulo `slots`. */
#define SCORE_STEPS_MAX 48

typedef struct {
    const char *name;                /* "C MAJOR", "F MAJOR LH" */
    int8_t sig;                       /* key signature: sharps positive, flats negative */
    uint8_t slots;                    /* quarter-note slots: the whole exercise, or a ring's period */
    uint8_t bar_slots;                /* per bar; 0: no bar lines (a scale) */
    uint8_t clef[2];                  /* the clef each staff carries: CLEF_TREBLE or CLEF_BASS */
    uint8_t staves;                   /* 1: one hand's staff, placed by its register; 2: the grand staff */
    uint8_t count;
    uint8_t ring;                     /* 1: the period repeats (M5): a slot is drawn modulo `slots` */
    uint8_t stream;                   /* 1: sliding window of SCORE_STEPS_MAX slots from `stream_head` */
    uint8_t bars;                     /* the labels the staff draws for each bar, if any (M5) */
    uint32_t stream_head;             /* absolute slot index of the oldest retained slot in the stream */
    char bar_roman[8][7];             /* the roman numeral above the bass staff: "I", "vi", "V7", "Imaj7" */
    char bar_chord[8][10];            /* the chord, with its quality always written: "Cmaj", "Amin", "G7", "Cmaj7" */
    step_t step[SCORE_STEPS_MAX];
} score_t;

/* the judge of PLAN §2 is M2's. Its input is the step and the player's held and struck pitch classes; M1 only
 * guarantees these two helpers, which are exactly what that rule is written in terms of. */
int step_wants(const step_t *s, int pitch_class);     /* the pitch class is part of the step's set */
int step_retriggered(const step_t *s, int pitch_class);   /* it must be struck again rather than held */

/* M1's score: two bars of C major, the treble melody and a bass line (scores.c) */
const score_t *score_m1(void);
/* a copy in RAM with the masks of every step filled (step_fill), the ties taken from the step before it */
void score_load(score_t *dst, const score_t *src);

#ifdef PLAT_HOST
int music_selftest(void);        /* PLAN M1's unit test: every scale, every octave, its staff position */
#endif
