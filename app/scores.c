/* SPDX-License-Identifier: MPL-2.0 */
/* M1's hard-coded exercise: two bars of 4/4 in C major, the right hand's melody on the treble staff and a bass line
 * of half notes under it. The last melody note of bar 1 is tied across the bar line: the second F is held, not struck
 * again (PLAN §2's common tone, and the glyph of M1). */
#include "music.h"

#define TREBLE(slot_, letter_, octave_, tied_) \
    { .staff = CLEF_TREBLE, .slot = (slot_), .dur = 1, .count = 1, .tie = (tied_), \
      .note = {{(letter_), ACC_NATURAL, (octave_)}} }
#define TREBLE_ACC(slot_, letter_, acc_, octave_) \
    { .staff = CLEF_TREBLE, .slot = (slot_), .dur = 1, .count = 1, .note = {{(letter_), (acc_), (octave_)}} }
#define BASS(slot_, letter_, octave_) \
    { .staff = CLEF_BASS, .slot = (slot_), .dur = 2, .count = 1, .note = {{(letter_), ACC_NATURAL, (octave_)}} }

static const score_t M1 = {
    .name = "C MAJOR",
    .sig = 0,
    .slots = 8,
    .bar_slots = 4,
    .clef = {CLEF_TREBLE, CLEF_BASS},
    .staves = 2,
    .count = 12,
    .step = {
        TREBLE(0, LETTER_C, 4, 0),
        BASS(0, LETTER_C, 3),
        TREBLE(1, LETTER_E, 4, 0),
        TREBLE(2, LETTER_G, 4, 0),
        BASS(2, LETTER_G, 3),
        TREBLE(3, LETTER_F, 4, 1),          /* tied over the bar line */
        TREBLE(4, LETTER_F, 4, 0),
        BASS(4, LETTER_F, 3),
        TREBLE(5, LETTER_A, 4, 0),
        TREBLE(6, LETTER_C, 5, 0),
        BASS(6, LETTER_C, 3),
        TREBLE(7, LETTER_G, 4, 0),
    },
};

const score_t *score_m1(void)
{
    return &M1;
}

#ifdef PLAT_HOST
/* The glyph sheet, for a host screenshot: G major (an F sharp in the signature) with an F natural, a C sharp and a
 * B flat on it, so all three accidentals and the signature's own F sharp are drawn. Not part of the device's UI. */
static const score_t GLYPHS = {
    .name = "GLYPHS",
    .sig = 1,
    .slots = 4,
    .bar_slots = 4,
    .clef = {CLEF_TREBLE, CLEF_BASS},
    .staves = 2,
    .count = 4,
    .step = {
        TREBLE_ACC(0, LETTER_F, ACC_NATURAL, 4),   /* F natural: the signature's F sharp is cancelled */
        TREBLE_ACC(1, LETTER_C, ACC_SHARP, 5),     /* C sharp: a sharp the signature does not cover */
        TREBLE_ACC(2, LETTER_B, ACC_FLAT, 4),      /* B flat */
        TREBLE_ACC(3, LETTER_F, ACC_SHARP, 5),     /* F sharp: the signature already says so, nothing drawn */
    },
};

const score_t *score_accidentals(void)
{
    return &GLYPHS;
}
#endif
