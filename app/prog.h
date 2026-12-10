/* SPDX-License-Identifier: MPL-2.0 */
/* The left hand's chord progressions (PLAN M5): the thirteen progressions, the three patterns an accompanist's left hand
 * plays them in, and the score one period of them makes in a key. A third source of tones beside a scale's degrees and
 * an arpeggio's chord - the drill, the judge of PLAN §2, the staff and the metronome are the same machine (drill.c).
 *
 * The progression is written as roman numerals (a scale degree and a quality), so the drill chooses a key and gets the
 * chords of it: nothing here holds a note, an octave or a root of its own. */
#pragma once
#include <stdint.h>
#include "music.h"

/* a bar's pattern, K2's axis in this family (PLAN M5): the chord struck, or the two broken figures */
enum { PAT_BLOCK, PAT_BROKEN1, PAT_BROKEN2, NPATTERNS };
/* the thirteen progressions, in PLAN M5's order: the method book's, the pop turns, the jazz cadences, the blues, the
 * minor key's two, and then the named ones the owner asked for - the canon, the Andalusian cadence, the royal road, the
 * long turnaround and the circle of fifths */
enum { PROG_1451, PROG_1645, PROG_1564, PROG_1625, PROG_2511, PROG_BLUES, PROG_MIN_CAD, PROG_MIN_LOOP,
       PROG_CANON, PROG_ANDALUS, PROG_ROYAL, PROG_LONG, PROG_CIRCLE, NPROGS };
/* the player's own progression: degrees a bar, typed in on the drill's screen (ALGORITHM walks the bar, ARP the degree,
 * 0 ending it). It is a major key's, so its chords are the key's own triads - I ii iii IV V vi - and K1 walks the major
 * circle. The named thirteen keep the minor keys. */
#define PROG_MINE NPROGS
#define PROG_MINE_BARS 8

/* The player's own progression: its degrees, and the mode it is written in (ARP toggles it on the drill's screen).
 * Major reads I ii iii IV V vi vii°, minor i ii° III iv V VI VII - the key's own triads either way. */
typedef struct {
    uint8_t deg[PROG_MINE_BARS];      /* 1..7 above the tonic; 0 ends the progression */
    uint8_t minor;                    /* 1: a minor key's triads and signature, and K1 walks the minor circle */
} prog_mine_t;

/* The room the left hand is written in: the bass staff and its two ledger lines, Bb1..F#4. Every note of every pattern
 * in every key is placed inside it (prog.c checks each one), so one clef holds the whole family. */
#define PROG_ROOM_LO 34
#define PROG_ROOM_HI 66
/* The FM-1's own keys, as the drill wires them (drill_key_midi): 27 from F3 up. A period the panel is to play must sit
 * inside one such window, and the windows start on an F, so the search for the broken patterns' register places the
 * period where one of them holds it. drill_selftest asserts these two numbers against DRILL_KEYS and drill_key_midi. */
#define PROG_KEY_LO 53
#define PROG_KEYS 27
/* An octave up that no longer fits one staff is written across the two, where a score writes it: the bass staff below
 * middle C, the treble from it up (prog.c's transpose_split). Its seam is midi 60; each side is checked against its own
 * clef's two ledger lines, so the low roots of a broken figure stay on the bass staff instead of hanging under the
 * treble. */
#define PROG_BARS_MAX 8                    /* the blues */
#define PROG_STEPS_MAX 48                  /* and its broken pattern: eight bars of six notes */
#define PROG_TONES_MAX 6

int  prog_bars(int prog, const prog_mine_t *mine);   /* 4, 8 for the blues, or as many as the player's own has */
int  prog_minor(int prog, const prog_mine_t *mine);  /* 1: the key is minor - the last two, or the player's own */
int  prog_degree(int prog, int bar, const prog_mine_t *mine);    /* the bar's chord root, 1..7 above the tonic */
int  prog_quality(int prog, int bar, const prog_mine_t *mine);   /* and its quality: a CHORD_* of music.h */
/* its numeral, as the staff writes it: "I", "vi", "V7", "Imaj7", "i" (b: 7) */
void prog_roman(int prog, int bar, const prog_mine_t *mine, char *b);
/* What the progression is called, for the box SELECT's turn answers with: "CANON", "ANDALUSIAN", "CIRCLE OF FIFTHS" -
 * the name where the books have one, a plain description where they do not. "" for a progression with neither. */
const char *prog_name(int prog);
int  prog_patterns(void);                  /* three, and that is the list (PLAN M5) */
const char *prog_pattern_name(int pattern);     /* "BLOCK", "BROKEN 1", "BROKEN 2" */
int  prog_pattern_steps(int pattern);      /* the notes a bar holds: 1, 4 or 6 */
int  prog_pattern_beats(int pattern);      /* and the beats a bar lasts: 4, 4 or 6 (one note a beat, on the click) */
int  prog_signature(int prog, const note_t *tonic, const prog_mine_t *mine);   /* from the key's own spelling */
/* The whole period in the score: the steps, their slots, the bars' labels, the ring - or -1 when the pattern does not
 * fit the staff's room at that octave. `oct` is the register the player asked for: 0 is the bass staff's own (the left
 * hand where it belongs), -1 an octave lower on the same staff, and +1 an octave up - one staff where it holds the whole
 * period, else both of them split at middle C (the bass below it, the treble from it up) - the left hand's part, read
 * and practised by the right. Within an octave the register is the score's own: BLOCK hangs from its anchor, and the
 * broken patterns take the octaves of their roots that the left hand reaches with the least travel, the panel's keys
 * first. */
int  prog_score(int prog, int pattern, const note_t *tonic, int oct, const prog_mine_t *mine, score_t *sc);
#ifdef PLAT_HOST
int  prog_selftest(void);                  /* every progression, pattern and key, read note by note */
#endif
