/* SPDX-License-Identifier: MPL-2.0 */
/* The staff renderer and the scroll (staff.h). Drawing goes through gfx.c's canvas (cv_*), in two halves of 120
 * rows: on the FM-1 each blit has to fit between two panel refreshes, so the screen is sent as two transfers. */
#ifdef PLAT_HOST
#include <stdio.h>
#include <string.h>
#endif
#include "gen/glyphs.h"
#include "staff.h"

#define C_OK RGB(80, 210, 110)                    /* the step that was played right */
#define C_BAD RGB(226, 96, 50)                   /* a wrong key: deeper than amber, redder */
#define ST_X_CLEF 4                       /* the clef's pen */
#define ST_X_KEY 28                       /* the key signature column's first accidental */
#define ST_KEY_STEP 9                     /* px between two of them */
#define ST_STEM 28                        /* 3.5 spaces, Bravura's stem */
#define ST_HEAD_HALF 5                    /* the notehead is 10 px wide */

static const score_t *view;
static int32_t y_tr_top, y_tr_bot, y_bs_top, y_bs_bot;   /* the staves' outer lines */
static int32_t x_notes, x_cursor;         /* where the music starts, and the fixed cursor */
static int32_t draw_dy;                   /* screen row -> canvas row, for the half being drawn */
static int aid_fingers, aid_courtesy, aid_roman;   /* the help level: digits, faded accidentals, bar numerals */

/* The player's hands, as the app reports them each frame: the pitch classes down and the notes down, plus which of the
 * two names a note (the panel's keys name the note, a piano's its class). The cursor's own chord is coloured by this -
 * a note in the hand is green, the ones still owed amber, and letting one go takes its note back to amber (0.5.26, the
 * owner: "if I play do mi la, do and mi should be green and only sol amber, so I see where I was wrong"). */
static uint16_t held_pcs;
static uint32_t held_midi[4];
static int held_by_note;

void staff_held(uint16_t pcs, const uint32_t *midi, int by_note)
{
    int i;
    held_pcs = pcs;
    for (i = 0; i < 4; i++)
        held_midi[i] = midi[i];
    held_by_note = by_note;
}

int staff_note_held(const note_t *n)
{
    int midi = music_midi(n);
    if (midi < 0)
        return 0;
    if (held_by_note)
        return midi < 128 && (int)(held_midi[midi >> 5] >> (midi & 31) & 1u);
    return (int)(held_pcs >> (((midi % 12) + 12) % 12) & 1u);
}

static struct {
    int slot;                             /* the slot a timed glide is heading for */
    uint32_t ms;                          /* and how long it may take (the beat's remainder: it lands on the click) */
    int on;
} glide;
static struct {
    float pos;                            /* the queue, in slots */
    int slot;                             /* where the queue should stand */
    int paused;                           /* PLAY stopped it */
    int npm;                              /* the speed: quarter notes a minute */
    uint16_t bg;                          /* the canvas behind everything */
    uint32_t ms;
} sc;

/* ------------------------------------------------------------------ pixels --- */
static int32_t in_band(int32_t y0, int32_t y1)
{
    return y1 + draw_dy >= 0 && y0 + draw_dy < (int32_t)cv_h;
}

static void s_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rect(x, y + draw_dy, w, h, c);
}

static void s_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(x, y + draw_dy, f, s, c);
}

/* one pixel of a glyph over the canvas: alpha 0..15, so Bravura's edges stay smooth at 8 px a space */
static void s_px(int32_t x, int32_t y, uint16_t c, uint32_t a)
{
    uint32_t iy = (uint32_t)(y + draw_dy), bg, r, g, b;
    if ((uint32_t)x >= cv_w || iy >= cv_h)
        return;
    if (a == 15u) {
        cv_px[iy * cv_w + (uint32_t)x] = swap16(c);
        return;
    }
    bg = swap16(cv_px[iy * cv_w + (uint32_t)x]);
    r = (((c >> 11) * a + ((bg >> 11) & 31u) * (15u - a)) / 15u) << 11;
    g = ((((c >> 5) & 63u) * a + ((bg >> 5) & 63u) * (15u - a)) / 15u) << 5;
    b = (((c & 31u) * a + (bg & 31u) * (15u - a)) / 15u);
    cv_px[iy * cv_w + (uint32_t)x] = swap16(r | g | b);
}

/* a glyph at its pen position: x from the pen, y above the baseline (flip: mirrored around the ink's box, for a tie
 * above the notes; bold: one pixel thicker, which marks the step the cursor asks for) */
static void g_glyph(int gi, int32_t pen_x, int32_t pen_y, uint16_t c, int flip, int bold)
{
    const staff_glyph_t *g = &GLYPH[gi];
    int32_t x0 = pen_x + g->x, y0 = pen_y - g->y, r, i;
    if (!in_band(y0, y0 + g->h))                    /* (bold adds a row and a column) */
        return;
    for (r = 0; r < g->h; r++) {
        const uint8_t *row = g->px + r * ((g->w + 1) / 2);
        int32_t y = y0 + (flip ? g->h - 1 - r : r);
        for (i = 0; i < g->w; i++) {
            uint32_t a = (i & 1) ? (row[i / 2] & 15u) : (row[i / 2] >> 4);
            if (!a)
                continue;
            s_px(x0 + i, y, c, a);
            if (bold) {
                s_px(x0 + i + 1, y, c, a);
                s_px(x0 + i, y + 1, c, a);
            }
        }
    }
}

/* a stem: Bravura's own width, stretched to the length the note needs */
static void stem(int32_t x, int32_t y_attach, int up, uint16_t c)
{
    const staff_glyph_t *g = &GLYPH[GLYPH_STEM];
    int32_t y0 = up ? y_attach - ST_STEM : y_attach, i, y;
    if (!in_band(y0, y0 + ST_STEM - 1))
        return;
    for (i = 0; i < g->w; i++) {
        uint32_t a = (i & 1) ? (g->px[0] & 15u) : (g->px[0] >> 4);
        for (y = y0; y < y0 + ST_STEM; y++)
            s_px(x + i, y, c, a);
    }
}

/* a tie: Bravura's arc, stretched from one notehead to the next; below a stem-up note, above a stem-down one */
static void tie(int32_t x0, int32_t x1, int32_t y, int above, uint16_t c)
{
    const staff_glyph_t *g = &GLYPH[GLYPH_TIE];
    int32_t w = x1 - x0, y0 = above ? y - 10 : y + 5, i, r;
    if (w <= 0)
        return;
    for (i = 0; i < w; i++) {
        int32_t sx = i * g->w / w;
        for (r = 0; r < g->h; r++) {
            const uint8_t *row = g->px + r * ((g->w + 1) / 2);
            uint32_t a = (sx & 1) ? (row[sx / 2] & 15u) : (row[sx / 2] >> 4);
            if (a) {                              /* the arc is 5 px of mostly soft ink: lift it so a tie reads */
                a = a + (a >> 1) + 2u;
                s_px(x0 + i, y0 + r, c, a > 15u ? 15u : a);
            }
        }
    }
}

/* ---------------------------------------------------------------- the view --- */
/* middle C (step -2 in the treble clef, 10 in the bass) is the same height on both staves: that is what makes the
 * two staves one grand staff, and it is checked in staff_selftest. */
/* is this slot's staff drawn? One staff is drawn when the register moved it to the far slot. */
static int staff_present(int staff)
{
    if (view->staves >= 2)
        return 1;
    return view->count > 0 && view->step[0].staff == staff;
}

static int32_t staff_bottom(int staff)
{
    return staff ? y_bs_bot : y_tr_bot;
}

static int32_t note_y(const step_t *s, const note_t *n)
{
    return staff_bottom(s->staff) - 4 * music_step(n, view->clef[s->staff]);
}

static int32_t x_of(int slot)
{
    float d = ((float)slot - sc.pos) * STAFF_SLOT_PX;
    return x_cursor + (int32_t)(d < 0 ? d - 0.5f : d + 0.5f);
}

static void draw_clefs(void)
{
    int i;
    for (i = 0; i < 2; i++) {                   /* each drawn staff's own clef */
        int32_t bottom = staff_bottom(i);
        if (!staff_present(i))
            continue;
        if (view->clef[i] == CLEF_TREBLE)        /* the G clef's curl sits on G4 */
            g_glyph(GLYPH_CLEF_TREBLE, ST_X_CLEF, bottom - 2 * 4, C_GRAY, 0, 0);
        else                                    /* the F clef's dots sit around F3 */
            g_glyph(GLYPH_CLEF_BASS, ST_X_CLEF, bottom - 6 * 4, C_GRAY, 0, 0);
    }
}

static void draw_keys(void)
{
    int i, n = view->sig < 0 ? -view->sig : view->sig;
    for (i = 0; i < n; i++) {
        int step = key_sig_step(view->clef[0], view->sig, i);
        g_glyph(view->sig > 0 ? GLYPH_SHARP : GLYPH_FLAT, ST_X_KEY + i * ST_KEY_STEP, y_tr_bot - 4 * step, C_GRAY, 0, 0);
    }
    if (!staff_present(1))
        return;
    for (i = 0; i < n; i++) {
        int step = key_sig_step(view->clef[1], view->sig, i);
        g_glyph(view->sig > 0 ? GLYPH_SHARP : GLYPH_FLAT, ST_X_KEY + i * ST_KEY_STEP, y_bs_bot - 4 * step, C_GRAY, 0, 0);
    }
}

/* the ledger lines a note needs (none between the staff's two outer lines) */
static void draw_ledger(const step_t *s, int32_t x, int step, uint16_t c)
{
    int n = music_ledger(step), i;
    int32_t bottom = staff_bottom(s->staff);
    for (i = 1; i <= n; i++) {
        int32_t y = step < 0 ? bottom + 2 * 4 * i : bottom - (MUSIC_TOP_STEP + 2 * i) * 4;
        s_rect(x - 9, y, 18, 1, c);
    }
}

/* The period the cursor stands in, as an absolute slot (PLAN M5: a ring's staff draws the period's slots again and
 * again, so a note is on the screen whenever one of its occurrences is). 0 when the score is not a ring. */
static int ring_base(void)
{
    if (!view->ring || view->slots < 1)
        return 0;
    return (sc.slot / (int)view->slots) * (int)view->slots;
}

/* `period` says which copy of the step this is: 0 the period the cursor stands in (the drill's own marks), -1 the
 * period before it (the marks it had when it was played - a ring keeps them one period, so a note played just before
 * the seam keeps its green as it scrolls off behind the cursor), +1 the next period's, which is unplayed. The +1 copy
 * is what stops a finished loop from scrolling in green from the right. */
static void draw_step_at(const step_t *s, int slot, int period)
{
    int32_t x = x_of(slot), y, pen;
    int current = period == 0 && slot == sc.slot;
    int mark = period == 0 ? s->mark : period < 0 ? s->mark_prev : 0;
    uint16_t c = mark == 1 ? C_OK : mark == 2 ? C_BAD : current ? C_HI : C_WHITE;
    /* The step at the cursor is built note by note: each note in the hand is green while it is held, and the ones still
     * owed keep the step's colour - amber while it waits, red if its beat has passed. A chord can be seen half-formed,
     * which is what tells a player which note of it they missed (0.5.26). The queue has to have arrived (a note played
     * early for the next bar is held, but its green waits until the bar is at the cursor: nothing ahead of the cursor is
     * ever green, which is the ring's own rule). */
    int note_by_note = period == 0 && current && staff_settled() && s->mark == 0 && s->count > 1;
    int step, i, up;
    if (x < x_notes || x > 240)
        return;
    for (i = 0; i < s->count; i++) {
        const note_t *n = &s->note[i];
        uint16_t nc = note_by_note && staff_note_held(n) ? C_OK : c;
        step = music_step(n, view->clef[s->staff]);
        y = note_y(s, n);
        draw_ledger(s, x, step, C_GRAY);
        up = step < 4;                            /* below the middle line: the stem goes up */
        if (s->dur <= 2) {                        /* (a whole bar's note is a semibreve: a hollow head, no stem) */
            if (up)
                stem(x + ST_HEAD_HALF - 2, y, 1, nc);
            else
                stem(x - ST_HEAD_HALF, y, 0, nc);
        }
        g_glyph(s->dur > 1 ? GLYPH_NOTEHEAD_HALF : GLYPH_NOTEHEAD_FILLED, x - ST_HEAD_HALF, y, nc, 0, current);
        if (n->acc != key_implied(view->sig, n->letter)) {   /* an accidental the signature does not already say */
            int gi = n->acc == ACC_SHARP ? GLYPH_SHARP : n->acc == ACC_FLAT ? GLYPH_FLAT : GLYPH_NATURAL;
            pen = x - ST_HEAD_HALF - GLYPH[gi].w - 1;
            g_glyph(gi, pen, y, nc, 0, current);
        } else if (aid_courtesy && n->acc != 0) {             /* GUIDE: a faded one where the signature covers it */
            int gi = n->acc == ACC_SHARP ? GLYPH_SHARP : GLYPH_FLAT;
            pen = x - ST_HEAD_HALF - GLYPH[gi].w - 1;
            g_glyph(gi, pen, y, C_DIM, 0, 0);
        }
        if (aid_fingers && s->finger[0]) {                    /* the chart's finger, above a treble staff, below a bass:
                                                               * the bold face, a step up from the tiny one, because
                                                               * the owner read the digits as too small on the device
                                                               * (0.5.24) */
            char d[2];
            d[0] = (char)('0' + s->finger[0]);
            d[1] = 0;
            s_text(x - 4, view->clef[s->staff] == CLEF_TREBLE ? y - 17 : y + 8, &FONT_B, d, C_HI);
        }
    }
    if (s->tie) {                                  /* the tie to the next step of this staff */
        int j, tied_step = music_step(&s->note[0], view->clef[s->staff]);
        int32_t tied_y = note_y(s, &s->note[0]);
        for (j = 0; j < view->count; j++)
            if (view->step[j].staff == s->staff && view->step[j].slot > s->slot) {
                int32_t x2 = x_of(view->step[j].slot);
                int32_t y2 = note_y(&view->step[j], &view->step[j].note[0]);
                tie(x + ST_HEAD_HALF, x2 - ST_HEAD_HALF, y2 < tied_y ? y2 : tied_y, tied_step >= 4, c);
                break;
            }
    }
}

/* Each bar's roman numeral, in the gap above the left hand's staff (PLAN M5: the progression must be learned as
 * degrees, not as a row of low noteheads). It is drawn at GUIDE, FRAME and ANCHOR and gone at BLIND; the tiny face is
 * 12 px, which fits the 24 px the two staves leave and stays inside one half of the screen. */
static int32_t roman_x(int bar, int k)
{
    return x_of((int)view->slots * k + ring_base() + bar * (int)view->bar_slots);
}

/* Each bar's label: the chord as a lead sheet writes it and the degree in brackets - "C(I)", "G7(V7)", "Am(vi)" - one
 * string, because they answer one question together: what the chord is, and where it is in the key. It is drawn on the
 * far side of the two staves from the left hand's notes, so it never sits on them: a part written on the lower staff has
 * its labels above the upper one, and a part written on the upper staff (the octave up) has them below the lower one.
 * The tiny face is 12 px, which fits the room above the treble staff and the room below the bass staff alike; both
 * follow the help level, so BLIND has neither. */
static int32_t label_y(void)
{
    /* clear of the cursor too: it runs STAFF_CURSOR_OVER px past each staff, so the labels sit beyond its ends */
    if (view->count && view->step[0].staff == 0)
        return y_bs_bot + 21;                      /* the notes are up on the treble staff: the labels go below */
    return y_tr_top - 31;                          /* the left hand's own register: they go above */
}

static void label_text(int bar, char *b)
{
    const char *p;
    int i = 0;
    for (p = view->bar_chord[bar]; *p && i < 8; p++)
        b[i++] = *p;
    b[i++] = '(';
    for (p = view->bar_roman[bar]; *p && i < 12; p++)
        b[i++] = *p;
    b[i++] = ')';
    b[i] = 0;
}

static void draw_labels(void)
{
    int b, k, k0 = view->ring ? -1 : 0, k1 = view->ring ? 1 : 0;
    if (!aid_roman || !view->bars || !view->bar_slots)
        return;
    for (k = k0; k <= k1; k++)
        for (b = 0; b < view->bars && b < 8; b++) {
            int32_t x = roman_x(b, k), w;
            char t[16];
            if (!view->bar_roman[b][0] || x < x_notes - 6 || x > 232)
                continue;
            label_text(b, t);
            w = text_w(&FONT_T, t);
            s_text(x - w / 2, label_y(), &FONT_XS, t, C_WHITE);
        }
}

static void draw_music(void)
{
    int i, k, bar, k0 = view->ring ? -1 : 0, k1 = view->ring ? 1 : 0;
    int p = (int)view->slots, base = ring_base();
    int bars = view->bar_slots ? (p + view->bar_slots - 1) / view->bar_slots : 0;
    if (view->stream && view->count > 0) {
        int n = (int)view->count;
        int head_mod = (int)(view->stream_head % (uint32_t)n);
        for (i = 0; i < n; i++) {
            int abs_slot = (int)view->stream_head + (i - head_mod + n) % n;
            draw_step_at(&view->step[i], abs_slot, 0);
        }
        return;
    }
    for (k = k0; k <= k1; k++)
        for (bar = 1; bar <= bars; bar++) {        /* the bar lines, and a score's last one twice as thick: 17 px before
                                                    * the bar's first note, which keeps a flat or a sharp 3 px clear */
            int32_t x = x_of(base + k * p + bar * (int)view->bar_slots) - 17;   /* clear of the leading accidental */
            if (x < x_notes || x > 240)
                continue;
            s_rect(x, y_tr_top, (!view->ring && bar == bars) ? 2 : 1, y_bs_bot - y_tr_top + 1, C_GRAY);
        }
    {
        /* The copy in the period the cursor stands in is `k = 0` (`base` is that period's first slot), the one before
         * it `k = -1` and the one after `k = 1`. Comparing k with the *absolute* period index (sc.slot / p) matched
         * only the first loop: from the second on, no copy was "this period", so the notes the player had just played
         * were drawn white and their next-period copies - a period to the right - carried the green. */
        for (i = 0; i < view->count; i++)
            for (k = k0; k <= k1; k++)
                draw_step_at(&view->step[i], base + k * p + (int)view->step[i].slot, view->ring ? k : 0);
    }
}

static void draw_half(int32_t top)
{
    int32_t y, top_used = 0, bottom_used = 0;
    int first = staff_present(0) ? 0 : 1, last = staff_present(1) ? 1 : 0;
    cv_begin(240, 120, sc.bg);
    draw_dy = -top;
    for (y = 0; y < MUSIC_STAFF_LINES; y++) {      /* five lines for each staff that is drawn */
        if (staff_present(0))
            s_rect(0, y_tr_bot - y * STAFF_SPACE, 240, 1, C_GRAY);
        if (staff_present(1))
            s_rect(0, y_bs_bot - y * STAFF_SPACE, 240, 1, C_GRAY);
    }
    top_used = first ? y_bs_top : y_tr_top;
    bottom_used = last ? y_bs_bot : y_tr_bot;
    s_rect(x_cursor, top_used - STAFF_CURSOR_OVER, 1,
           bottom_used - top_used + 2 * STAFF_CURSOR_OVER + 1, C_HI);      /* the cursor, past the staves */
    draw_clefs();
    draw_keys();
    draw_labels();                                /* the chord and the degree, clear of the notes and over the cursor */
    draw_music();
    draw_dy = 0;
}

/* The rows of the staves and the columns of the legend, from the key signature's width. The two staff positions are
 * the frame - the upper slot and the lower slot, 24 px apart - and the score says how many of them are drawn (one when
 * the register moved its staff to the far slot, two when both are in the picture). */
static void staff_layout(void)
{
    static const int32_t block = 2 * STAFF_LEDGER_ROOM + 2 * STAFF_HEIGHT + STAFF_GAP;
    int32_t y0 = STAFF_HUD + (240 - STAFF_HUD - block) / 2;
    int32_t legend = ST_X_KEY + ST_KEY_STEP * (view->sig < 0 ? -view->sig : view->sig);
    y_tr_top = y0 + STAFF_LEDGER_ROOM;
    y_tr_bot = y_tr_top + STAFF_HEIGHT;
    y_bs_top = y_tr_bot + STAFF_GAP;
    y_bs_bot = y_bs_top + STAFF_HEIGHT;
    x_notes = legend;
    /* the cursor stands clear of the key signature by the width of a notehead's accidental (half a head, the glyph's
     * 8 px, and a pixel): a wide signature must not be written over by the cursor note's own sharp or flat */
    x_cursor = legend + 14 > STAFF_CURSOR_MIN ? legend + 14 : STAFF_CURSOR_MIN;
}

void staff_init(const score_t *score)
{
    view = score;
    staff_layout();
    glide.on = 0;                             /* a timed glide from a previous exercise is dead at init */
    glide.slot = 0;
    glide.ms = 0;
    held_pcs = 0;
    held_midi[0] = held_midi[1] = held_midi[2] = held_midi[3] = 0;
    held_by_note = 0;                          /* a held note is gone at init, like at a power-on */
    aid_fingers = aid_courtesy = aid_roman = 0;
    draw_dy = 0;
    sc.pos = -(float)STAFF_INTRO_SLOTS;
    sc.slot = 0;
    sc.paused = 0;
    sc.npm = STAFF_NPM;
    sc.bg = C_BLACK;
    sc.ms = 0;
}

int staff_frame(uint32_t now)
{
    uint32_t dt = now - sc.ms;
    sc.ms = now;
    if (glide.on) {                            /* a glide timed to the click (decision 44) */
        if (sc.paused || sc.pos >= (float)glide.slot) {
            glide.on = 0;
            return 0;
        }
        sc.pos += (float)dt / (float)(glide.ms ? glide.ms : 1u);
        if (sc.pos >= (float)glide.slot) {
            sc.pos = (float)glide.slot;
            glide.on = 0;
        }
        return 1;
    }
    if (dt > 100u)
        dt = 100u;                                /* a frame that stalled does not make the queue jump */
    if (sc.paused || sc.pos >= (float)sc.slot)
        return 0;
    sc.pos += (float)dt * (float)sc.npm / 60000.0f;   /* the speed, in slots a minute */
    if (sc.pos >= (float)sc.slot)
        sc.pos = (float)sc.slot;                  /* the frame it stops on is drawn too */
    return 1;
}

void staff_goal(int slot)
{
    sc.slot = slot < 0 ? 0 : slot;
}

void staff_restart(void)
{
    glide.on = 0;                             /* restarting stands the queue up: no old glide may drag it */
    sc.pos = -(float)STAFF_INTRO_SLOTS;
    sc.slot = 0;
    sc.paused = 0;
    sc.ms = 0;
}

void staff_speed(int npm)
{
    sc.npm = npm < 20 ? 20 : npm;
}

void staff_bg(uint16_t c)
{
    sc.bg = c;
}

void staff_aids(int fingers, int courtesy, int roman)
{
    aid_fingers = fingers;
    aid_courtesy = courtesy;
    aid_roman = roman;
}

void staff_play(void)
{
    sc.paused = !sc.paused;
}

void staff_pause(int on)
{
    sc.paused = on != 0;
}

void staff_settle(int slot)
{
    glide.on = 0;                             /* the queue is placed, not gliding: an old glide must not keep it going */
    sc.slot = slot < 0 ? 0 : slot;
    sc.pos = (float)sc.slot;
}

/* the queue where the metronome's clock says (decision 44): the notes reach the cursor on the beat, and the step the
 * cursor asks for is the one nearest to it (half a beat either side, which holds the judge's quarter-beat window) */
/* The queue to this slot in `ms` (the metronome's note: it must be on the cursor when the next click comes) */
void staff_glide(int slot, uint32_t ms)
{
    if (slot < 0)
        slot = 0;
    glide.slot = slot;
    glide.ms = ms ? ms : 1u;
    glide.on = 1;
    sc.slot = slot;
}

/* The queue placed at a position at once, its goal given (the metronome's first note starts one slot behind the cursor) */
void staff_place(float pos, int slot)
{
    glide.on = 0;
    sc.pos = pos;
    sc.slot = slot < 0 ? 0 : slot;
}

int staff_paused(void)
{
    return sc.paused;
}

/* One half of the screen into the canvas, and no blit: the app adds the band that belongs to that half (the HUD above,
 * the footer and the hints below) and sends the whole 240 x 120 in one transfer. Two transfers a frame (the two
 * halves) are 115 KB, 21 ms at the panel's rate, longer than its 16.7 ms refresh - and the FM-1 has no TE line, so
 * the seam shows. One half a frame fits, and each half carries everything that is drawn in it. */
void staff_paint(int half)
{
    draw_half((int32_t)half * 120);
}

void staff_draw(void)                        /* both halves at once: the menu's path does not need it, but a caller
                                              * that wants the old behaviour keeps it */
{
    draw_half(0);
    cv_blit(0, 0);
    draw_half(120);
    cv_blit(0, 120);
}

int staff_slot(void)
{
    return sc.slot;
}

int staff_settled(void)
{
    return sc.pos >= (float)sc.slot;
}

const step_t *staff_step_at_cursor(void)
{
    int i, p = (int)view->slots;
    if (view->stream && view->count > 0) {
        int n = (int)view->count;
        if (sc.slot >= (int)view->stream_head && sc.slot < (int)view->stream_head + n)
            return &view->step[sc.slot % n];
        return 0;
    }
    for (i = 0; i < view->count; i++) {
        int d = (int)sc.slot - (int)view->step[i].slot;
        if (view->ring ? (d >= 0 && p > 0 && d % p == 0) : d == 0)
            return &view->step[i];
    }
    return 0;
}

/* How many bar numerals the screen carries at this place and help level - the drawing's own rule, so a test that reads
 * it reads what a player would see. */
int staff_label_count(void)
{
    int b, k, n = 0, k0 = view->ring ? -1 : 0, k1 = view->ring ? 1 : 0;
    if (!aid_roman || !view->bars || !view->bar_slots)
        return 0;
    for (k = k0; k <= k1; k++)
        for (b = 0; b < view->bars && b < 8; b++) {
            int32_t x = roman_x(b, k);
            if (view->bar_roman[b][0] && x >= x_notes - 6 && x <= 232)
                n++;
        }
    return n;
}

int staff_pos_milli(void)
{
    return (int)(sc.pos * 1000.0f + (sc.pos < 0 ? -0.5f : 0.5f));
}

void staff_set_score(const score_t *score)
{
    view = score;
    staff_layout();
    glide.on = 0;                             /* a new score: the old exercise's glide is dead, wherever the queue is */
    sc.pos = -(float)STAFF_INTRO_SLOTS;
    sc.slot = 0;
}

#ifdef PLAT_HOST
void staff_set_view(int slot, int pos_milli)
{
    sc.slot = slot < 0 ? 0 : (!view->ring && !view->stream && slot >= view->slots) ? view->slots - 1 : slot;
    sc.pos = (float)pos_milli / 1000.0f;
    sc.paused = 0;
}


/* the layout's own checks: the grand staff, the width of the music, and every note of the score inside its room */
int staff_selftest(void)
{
    int fails = 0, check = 0;
    note_t middle_c = {LETTER_C, ACC_NATURAL, 4};
    int clef, i;
    for (clef = 0; clef < NCLEF; clef++) {          /* the five lines, a third apart, are steps 0..8 */
        int base = clef == CLEF_TREBLE ? LETTER_E : LETTER_G, octave = clef == CLEF_TREBLE ? 4 : 2;
        for (i = 0; i < MUSIC_STAFF_LINES; i++) {
            note_t n;
            n.letter = (int8_t)((base + 2 * i) % NLETTER);
            n.acc = ACC_NATURAL;
            n.octave = (int8_t)(octave + (base + 2 * i) / NLETTER);
            check++;
            if (music_step(&n, clef) != 2 * i)
                fails++;
        }
    }
    check += 4;
    if (view->staves >= 2) {
        if (y_bs_top - y_tr_bot != STAFF_GAP)
            fails++;                                /* the printed grand-staff distance */
        if (y_tr_bot - 4 * music_step(&middle_c, CLEF_TREBLE) != y_tr_bot + 8
            || y_bs_bot - 4 * music_step(&middle_c, CLEF_BASS) != y_bs_bot - 40)
            fails++;                                /* C4: one ledger line below the treble, one above the bass */
    } else {                                        /* one staff: its span's middle sits at the screen's middle */
        int lo = 99, hi = -99, j;
        for (i = 0; i < view->count; i++)
            for (j = 0; j < view->step[i].count; j++) {
                int st = music_step(&view->step[i].note[j], view->clef[0]);
                if (st < lo) lo = st;
                if (st > hi) hi = st;
            }
        if (lo <= hi
            && (y_tr_bot - 4 * lo + y_tr_bot - 4 * hi) / 2 != 130)
            fails++;
        if (y_tr_top < STAFF_HUD || y_tr_bot > 240)
            fails++;
    }
    if (x_notes > x_cursor)
        fails++;
    if ((240 - x_cursor) / STAFF_SLOT_PX < 4)
        fails++;                                    /* at least four slots of music ahead of the cursor */
    for (i = 0; i < view->count; i++) {              /* every note of the score is drawn within its staff's room */
        int j;
        for (j = 0; j < view->step[i].count; j++) {
            const step_t *s = &view->step[i];
            int32_t y = note_y(s, &s->note[j]);
            int32_t top = s->staff ? y_bs_top : y_tr_top;
            int32_t bottom = staff_bottom(s->staff);
            check++;
            if (!music_fits(music_step(&s->note[j], view->clef[s->staff])) || y < top - 4 * 2 * MUSIC_LEDGER_MAX
                || y > bottom + 4 * 2 * MUSIC_LEDGER_MAX)
                fails++;
        }
    }
    check += 2;
    if (y_tr_top < STAFF_HUD || (view->staves >= 2 ? y_bs_bot : y_tr_bot) > 240)
        fails++;
    /* a progression's bar numerals (PLAN M5): in the gap above the bass staff, clear of a note's stem (28 px up from
     * the highest up-stemmed note, which ends 8 px above the staff) and inside the screen's lower half, which the panel
     * paints as one canvas of 120 rows */
    check += 2;
    if (y_bs_top - 21 < 120 || y_bs_top - 21 + 12 > y_bs_top - 8)
        fails++;
    printf("staff: %d checks, %d failed\n", check, fails);
    return fails;
}
#endif
