/* SPDX-License-Identifier: MPL-2.0 */
/* Chord ID: name the set of notes a player is holding. Pitch classes in (plus the lowest note in), a lead-sheet
 * symbol out - "Cmaj", "Am/E", "Cmaj9", "C7#11". The interval table is written from the chord-formula sources in
 * docs/CHORD_ID.md; the search is a deterministic scan of roots and types, simplest exact match first, with the bass
 * as the tie-break. No audio, no screen, no platform calls: this file is also the host's unit-test target. */
#pragma once
#include <stdint.h>
#include "music.h"

/* The spelling of a written name. BOOKS is the practice books' circle-of-fifths spelling (Db Eb F# Ab Bb);
 * SHARP and FLAT force the two enharmonic readings for a chord a book does not name. */
enum { SPELL_BOOKS, SPELL_SHARP, SPELL_FLAT, NSPELL };

/* The chord types, in the order the search prefers them (shortest interval first). A type's number is its index. */
enum {
    CHORD_T_NONE = 0,
    CHORD_T_MAJ, CHORD_T_MIN, CHORD_T_AUG, CHORD_T_DIM, CHORD_T_SUS2, CHORD_T_SUS4,
    CHORD_T_6, CHORD_T_M6, CHORD_T_ADD9, CHORD_T_MADD9,
    CHORD_T_MAJ7, CHORD_T_7, CHORD_T_M7, CHORD_T_MMAJ7, CHORD_T_M7B5, CHORD_T_DIM7,
    CHORD_T_7SUS4, CHORD_T_7B5, CHORD_T_7A5, CHORD_T_MAJ7A5,
    CHORD_T_6_9, CHORD_T_MAJ9, CHORD_T_9, CHORD_T_M9, CHORD_T_7B9, CHORD_T_7S9, CHORD_T_7S11,
    CHORD_T_MAJ11, CHORD_T_11, CHORD_T_M11, CHORD_T_MAJ13, CHORD_T_13, CHORD_T_M13,
    NCHORD_T
};

#define CHORD_SYM_MAX 24
typedef struct {
    uint8_t type;                  /* CHORD_T_*, or NONE when fewer than three pitch classes are held */
    uint8_t root;                  /* root pitch class, 0..11 */
    uint8_t bass;                  /* lowest held pitch class */
    uint8_t extra;                 /* pitch classes the winning type does not explain; 0 for an exact match */
    char sym[CHORD_SYM_MAX];       /* "Cmaj", "Am/E", "Cmaj9", "C7#11", "Cmaj7+2/E" */
} chord_id_t;

/* Identify a held set. `pcs` has a bit per pitch class; `bass_pc` is the lowest note actually held (0..11);
 * `spell` is a SPELL_*. With fewer than three pitch classes the result is NONE and `sym` is empty. */
void chord_identify(chord_id_t *out, uint16_t pcs, int bass_pc, int spell);
/* A pitch class as a written note, with or without its octave. `b` needs 5 bytes for a name, 6 with an octave. */
void chord_pc_name(int pc, int spell, char *b);
void chord_pc_note(int pc, int spell, int octave, note_t *out);

#ifdef PLAT_HOST
int chord_selftest(void);         /* every type, every root, the inversions, the ambiguous sets, the extras */
#endif
