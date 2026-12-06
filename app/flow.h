/* SPDX-License-Identifier: MPL-2.0 */
/* Scale Flow: infinite streaming scale & sight-reading drills (NiceChord practical methods adapted to FM-1). */
#pragma once
#include <stdint.h>
#include "music.h"

enum {
    FLOW_WANDER,
    FLOW_IMPROV,
    FLOW_SEQ3,
    FLOW_SEQ4,
    FLOW_3RDS,
    FLOW_TRIADS,
    FLOW_7THS,
    FLOW_INV1538,
    FLOW_BRK8VE,
    NFLOW_PAT
};

enum { FLOW_SPAN_1, FLOW_SPAN_2, FLOW_SPAN_3, NFLOW_SPAN };

typedef struct {
    note_t base;        /* lowest tonic note in valid range */
    note_t chord_base;  /* lowest tonic note for chord inversions */
    uint8_t scale;      /* SCALE_* */
    uint8_t pat;        /* FLOW_* */
    uint8_t hand;       /* HAND_RH / HAND_LH */
    uint8_t len;        /* scale_len(scale): 5 or 7 */
    uint8_t count;      /* valid scale degrees [0..count-1] in [B1..D6] */
    uint8_t chord_id;   /* CHORD_MAJOR or CHORD_MINOR */
    uint8_t chord_count;/* valid chord tones [0..chord_count-1] in [B1..D6] */
    int8_t lo_midi;     /* lowest MIDI in active span */
    int8_t hi_midi;     /* highest MIDI in active span */
    uint32_t rng;       /* deterministic xorshift32 state */
    int16_t idx;        /* current scale index for WANDER / IMPROV */
    int8_t dir;         /* +1 or -1 for WANDER */
    uint8_t run_len;    /* steps taken in current direction */
    uint8_t turn_after; /* steps before probabilistic reversal */
    int16_t seq_i;      /* anchor index for sequence / inversion / broken octave */
    int8_t seq_sub;     /* position within group */
    int8_t seq_dir;     /* +1 ascending sweep, -1 descending sweep */
    int8_t last_staff;  /* 0 treble, 1 bass (hysteresis state) */
} flow_gen_t;

const char *flow_pat_name(int pat);
const char *flow_span_name(int span);
int flow_accent_beats(int pat);
void flow_oct_bounds(int scale, int root, int pat, int hand, int span, int *omin, int *omax);
int flow_init(flow_gen_t *g, int scale, int root, int pat, int hand, int oct, int span, uint32_t seed,
              int8_t *sig, int *lo_midi, int *hi_midi);
void flow_fill_step(flow_gen_t *g, step_t *s, uint8_t slot);

#ifdef PLAT_HOST
int flow_selftest(void);
#endif
