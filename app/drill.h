/* SPDX-License-Identifier: MPL-2.0 */
/* The drill (PLAN M2 and M3): a scale or an arpeggio, the shapes, two hands, twelve roots; the wait-mode judge of
 * PLAN §2; and the score it hands the staff. Its own tables, written from theory: the roots' spellings, the shapes'
 * note counts, the octave each exercise is placed in, and the fingerings (PLAN 1.1 #8: an exercise without a printed
 * fingering is not offered - the numbers ride on the noteheads, and a combination no chart prints carries none). */
#pragma once
#include <stdint.h>
#include "music.h"
#include "prog.h"
#include "flow.h"

enum { SHAPE_1OCT, SHAPE_2OCT, SHAPE_2UP, SHAPE_RUN, NSHAPES };   /* 1 oct up and down; 2 up and down; 2 up; the climb */
enum { HAND_RH, HAND_LH, NHANDS };
enum { HELP_GUIDE, HELP_FRAME, HELP_ANCHOR, HELP_BLIND, NHELP };
enum { KB_FM1, KB_PIANO, NKB };
/* the families of exercise: M2's scales, M3's arpeggios, M5's progressions, and Scale Flow (sight-reading). */
enum { DRILL_SCALES, DRILL_ARPS, DRILL_PROGS, DRILL_FLOW, NDRILL };

#define DRILL_NM 4                          /* the note masks' words: 4 x 32 bits = MIDI 0..127 */
/* K3's ladder: one note a step, so these are notes a minute. The first six are the books' student speeds (60..120,
 * twelve apart) and keep their places, so a stored setting means the same thing; from 120 the ladder climbs in the
 * step sizes a hand can hear - 132, 144, 160, 176, 200, then 20-25 % rungs - to 600. 600 notes a minute is 150 in
 * sixteenths, the top of the band conservatory students practise at (126-152), a little under ABRSM's Grade 8 guide
 * of 176 in sixteenths (704 notes a minute); above 600 the click is ten a second and the panel is a blur, and a hand
 * that has 600 does not need the screen. */
#define DRILL_SPEEDS 17
#define DRILL_KEYS 27                                  /* the FM-1's own keys, F3..G5 */
extern const uint16_t DRILL_SPEED[DRILL_SPEEDS];       /* notes (quarter-note slots) a minute */

typedef struct {
    uint8_t kind;                     /* DRILL_SCALES, DRILL_ARPS or DRILL_PROGS */
    uint8_t scale, root, shape, hand, help, kb, speed;
    uint8_t chord;                    /* DRILL_ARPS: which of the five chords (CHORD_*, music.h) */
    uint8_t pos;                      /* DRILL_ARPS: the position - 0 the root, then the inversions (PLAN M3.5) */
    uint8_t prog;                     /* DRILL_PROGS: which of the thirteen progressions, or PROG_MINE (prog.h) */
    prog_mine_t mine;                 /* PROG_MINE: its degrees and its mode (prog.h) */
    uint8_t sound;                    /* 1: the FM-1 plays its own voice; 0: silent, for a piano of one's own (the
                                       * metronome's click is not the voice and always sounds) */
    uint8_t metro;                    /* 1: the metronome runs and a note counts only inside its beat's window */
    int8_t oct;                       /* OCT-/OCT+ on top of the placement: the exercise and the keys move together */
    uint8_t flow_pat;                 /* DRILL_FLOW: which of the 9 patterns (FLOW_*) */
    uint8_t flow_span;                /* DRILL_FLOW: 1/2/3 octaves (FLOW_SPAN_*) */
    uint8_t flow_strict;              /* DRILL_FLOW: 1 = exact MIDI pitch (default), 0 = pitch class */
} drill_set_t;
/* K2's axis, one per family: a scale's shape, an arpeggio's octave count, a progression's pattern (PAT_*, prog.h).
 * `shape` is that axis in all three, so a family change is the only place its meaning moves. */

typedef struct {
    drill_set_t set;
    score_t score;                    /* what the staff draws */
    char name[48];                    /* "C MAJOR LH", "C MAJ7 ARP RH", "C MAJOR I V vi iii IV I IV V": the reader's
                                       * words - an eight-bar progression's numerals are the longest they get */
    char nroot[6], nscale[12], nhand[4];   /* its three parts, so the HUD can draw each in its own colour */
    uint8_t n, pos;                   /* the notes, and the one the cursor asks for */
    uint16_t held, struck;            /* the player's pitch classes: down, and struck since this step began (§2) */
    uint32_t held_n[DRILL_NM];        /* and the same by note, bit midi: 0..127, so no register is outside the judge */
    uint32_t struck_n[DRILL_NM];
    uint8_t wrong;                    /* a wrong key is down: the step shows it */
    int8_t wrong_pc;
    uint32_t flash_until;
    uint32_t ok_at;                   /* the step was played right: it turns green, then the queue moves */
    uint8_t done;                     /* the round is over (a drill is a ring: the last note wraps, so never) */
    uint8_t wide;                     /* 1: a note of it is outside the 27 keys the panel has (an external one wants it) */
    uint32_t win_from, win_to;        /* the metronome's window around the beat: a note counts only inside it */
    uint32_t loop;                    /* how many periods the ring has been round (PLAN M5, and M2's scales/M3's arps) */
    uint8_t ready;                    /* 1: the queue has arrived at the step at the cursor, so it may be taken. A
                                       * progression's step is a bar of music: a chord cannot be played before the bar
                                       * has come round, or a whole loop would go green in one breath. The app sets it
                                       * from the staff (a scale's step is a beat and is not gated: M2's rule holds) */
    int8_t ko;                        /* the FM-1's keys: key k sounds 53 + 12*ko + k, its pitch classes kept */
    uint32_t flow_seed;               /* caller-supplied PRNG seed for DRILL_FLOW (0 -> deterministic default) */
    flow_gen_t flow;                  /* embedded generator state for DRILL_FLOW */
} drill_t;

void drill_defaults(drill_set_t *s);
int  drill_exact_pitch(const drill_set_t *s);   /* 1: judge exact MIDI 0..127, 0: judge pitch class 0..11 */
const note_t *drill_root(int scale, int i);   /* the tonic's spelling, i its pitch class (C = 0) in either family */
const note_t *drill_chord_root(int chord, int i);   /* an arpeggio's root, i the pitch class (C = 0) */
int  drill_root_step(const drill_set_t *s, int d);   /* K1's notch: the books' key order (PLAN 1.1 #26) */
const char *drill_scale_name(int scale);
const char *drill_shape_name(int shape);
const char *drill_k2_name(const drill_set_t *s);     /* what K2 stands on, in its family's words */
int  drill_build(drill_t *d);         /* the sequence and the score: 0 = built, -1 = does not fit the screen */
void drill_restart(drill_t *d);
int  drill_key(drill_t *d, int midi, int down, uint32_t now);   /* 1 = changed, 2 = the step is played */
int  drill_tick(drill_t *d, uint32_t now);                      /* 1 = the queue may move to pos */
uint32_t drill_dwell(const drill_t *d);   /* how long the played step keeps the cursor: one step's time, at most */
int  drill_slot_abs(const drill_t *d);
void drill_ready(drill_t *d, int on);     /* the queue has arrived at the step at the cursor */    /* where the step at the cursor stands on the time axis: a ring wraps */
int  drill_bar(const drill_t *d);         /* the bar the cursor is in (0 when the score has no bars) */
int  drill_note_key(int midi, int oct);   /* the FM-1 key of a pitch, -1 if its keys cannot reach it */
int  drill_key_midi(int key, int oct);    /* the pitch of FM-1 key k with the octave shift */
int  drill_scale_pc(int scale, int root, int degree);   /* a degree's pitch class, for the lights */
int  drill_root_pc(int scale, int root);
/* the exercise's own tones, either kind: the lights and the reader ask in the same words for both */
int  drill_root_pc_of(const drill_set_t *s);
int  drill_tone_count(const drill_t *d);  /* the tones of one octave: the scale's degrees, the chord's, the bar's */
int  drill_tone_pc(const drill_t *d, int i);
int  drill_pos_count(const drill_set_t *s);             /* the positions: 1 for a scale, a triad's 3, a seventh's 4 */
const char *drill_pos_name(int pos);                    /* "ROOT", "1ST", "2ND", "3RD" */

#ifdef PLAT_HOST
int  drill_selftest(void);            /* PLAN M3's matrix: every chord, root, shape and hand, and its fingers */
#endif
