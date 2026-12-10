/* SPDX-License-Identifier: MPL-2.0 */
/* The staff screen: two five-line staves, the clefs and the key signature in a fixed column at the left, the notes
 * moving right to left to a fixed cursor, and the wait gate that holds a step at the cursor until a key is struck.
 *
 * Layout (PLAN M1's vertical budget, in px): HUD 20, two ledger lines above the treble staff 16, the staff 32, the gap
 * between the staves 40, the bass staff 32, two ledger lines below 16 - 136 px of block, centred in what is left of the
 * 240 px after the HUD. The 40 px gap is the printed grand-staff distance (five spaces between the facing lines); the
 * two staves are separate pitch grids, as in a score: C4 by the treble staff and C4 by the bass staff are drawn one
 * ledger line below and one above their own staff, not at one height. */
#pragma once
#include <stdint.h>
#include "music.h"

#define STAFF_SPACE 8                       /* px between two staff lines (PLAN M1) */
#define STAFF_HEIGHT (4 * STAFF_SPACE)      /* five lines: 32 px */
#define STAFF_GAP 24                        /* between the staves' facing lines: 3 spaces, compact on 240 px */
#define STAFF_LEDGER_ROOM 16                /* two ledger lines, above and below */
#define STAFF_HUD 20                        /* the strip at the top: key, state, tempo */
#define STAFF_CURSOR_MIN 80                 /* the cursor at about a third of the width */
#define STAFF_CURSOR_OVER 16                /* how far the cursor runs past the staves, above and below */
#define STAFF_SLOT_PX 22                    /* a quarter note's width on the time axis */
#define STAFF_NPM 60                        /* the queue's speed, in quarter notes a minute */
#define STAFF_INTRO_SLOTS 3                 /* at the start the queue glides in from this far right */

void staff_init(const score_t *score);       /* the score (a copy) and the layout */
int staff_frame(uint32_t now);               /* move the queue: 1 = the screen changed */
void staff_draw(void);                       /* the whole screen at once: two halves, two blits */
void staff_paint(int half);                  /* half 0 (rows 0..119) or 1 (rows 120..239) into the canvas, no blit:
                                              * the app draws that half's band in it and sends one transfer */
void staff_goal(int slot);                   /* where the queue should stand (the drill's step) */
void staff_restart(void);                    /* in from the right, to the first step */
void staff_speed(int npm);                   /* quarter notes a minute on the time axis */
void staff_bg(uint16_t c);                   /* the canvas behind everything: black, or lifted on the beat */
void staff_aids(int fingers, int courtesy, int roman);   /* the help level's aids: the chart's digits, the faded
                                                          * accidentals, and a progression's bar numerals (M5) */
/* the player's hands, for the cursor's own chord: the pitch classes down, the notes down (four words of 32 bits:
 * MIDI 0..127), and which of the two names the note (the panel's keys a note, a piano's a pitch class) */
void staff_held(uint16_t pcs, const uint32_t *midi, int by_note);
int staff_note_held(const note_t *n);         /* 1: this note of the cursor's step is in the player's hand */
int staff_label_count(void);                 /* the bar labels - chord and degree - the screen shows here */
void staff_set_score(const score_t *score);   /* another score to draw (the drill's) */
void staff_play(void);                       /* PLAY: stop and go on */
void staff_pause(int on);
void staff_settle(int slot);                 /* put the queue there at once, without a glide */
void staff_glide(int slot, uint32_t ms);     /* the queue to that slot in that time (the click's remainder) */
void staff_place(float pos, int slot);       /* the queue at that position at once, its goal given */
int staff_paused(void);
int staff_slot(void);                        /* the slot that belongs at the cursor */
int staff_settled(void);                     /* the queue is standing at its slot */
int staff_pos_milli(void);                   /* where the queue is, in slot thousandths */
const step_t *staff_step_at_cursor(void);    /* the step the cursor asks for, or 0 (the screen reader's words) */

#ifdef PLAT_HOST
void staff_set_view(int slot, int pos_milli);   /* a frame at a chosen place, for a screenshot or a check */
int staff_selftest(void);                       /* the layout's own checks: failures */
#endif
