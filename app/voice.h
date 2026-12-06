/* SPDX-License-Identifier: MPL-2.0 */
/* PERILCROSSER's voice (PLAN M4a): eight two-operator FM voices behind one mixer, so a chord sounds as a chord. The
 * platform's audio interrupt calls app_render (app.h) - it lives in app/voice.c, in .ram_text - and the UI only hands
 * notes over: nothing here reads the drill or the screen, and nothing there runs in the interrupt. */
#pragma once
#include <stdint.h>

#define VOICE_MAX 8                   /* the voices at once: two chords' worth, so overwritten common tones,
                                       * a key held from the bar before and a stray thumb all have room */

void voice_init(void);                   /* the tables, at boot (app_init) */
void voice_on(int note, int velocity);      /* 0..127, from the UI's side of the ring */
void voice_off(int note);
void voice_all_off(void);                /* every voice released at once (GLO: the instrument is silent) */
void voice_panic(void);                  /* silence now, no ramp: the flash is about to be rewritten */
void voice_beat(float level, float hz);  /* the metronome's tick, at the next sample the interrupt plays */

#ifdef PLAT_HOST
int  voice_count(void);                 /* how many voices are held (the host's checks) */
void voice_notes(int *out, int max);     /* their notes, ascending (-1 past the last) */
int  voice_dropped(void);                /* events the ring could not take: 0 in any play a player can make */
int32_t voice_last_note(void);           /* the note struck last, -1 when none is down */
int  voice_selftest(void);               /* the table against the polynomial, and the limiter (M4a) */
#endif
