/* SPDX-License-Identifier: MPL-2.0 */
/* The chord table and the search that names a held set of notes (chord.h). Written from the interval formulas gathered
 * in docs/CHORD_ID.md: a chord is a required set of intervals above a root, plus the tones that may colour it. The
 * fifth is optional everywhere - a seventh voiced without it is still that seventh - and the upper extensions 9, 11
 * and 13 make the lower ones optional, as a lead sheet does.
 *
 * The search is exhaustive and small: 34 types x 12 roots, a handful of bit operations each, on every key event. A
 * candidate is admitted when every required tone sounds; its score is (unexplained tones, type size, bass is root,
 * table order), so an exact match with the shortest interval set wins. That is the player's rule: C E G B is Cmaj7,
 * not a C major with something added; C E G A over A is Am, not C6; a slash is written only when the lowest note is
 * still not the root of the chord that won. Symmetric chords (aug, dim, dim7) have several roots that all fit, and
 * the bass breaks their tie the same way. */
#include "chord.h"
#ifdef PLAT_HOST
#include <string.h>
#endif

#define BIT(n) (1u << ((n) % 12))
#define SET3 (BIT(0) | BIT(3))
#define SET4 (BIT(0) | BIT(4))
#define SET5 (BIT(0) | BIT(5))
#define SET7 (BIT(0) | BIT(7))
#define THIRD_MAJ BIT(4)
#define THIRD_MIN BIT(3)
#define FIFTH BIT(7)
#define SEV_MIN BIT(10)
#define SEV_MAJ BIT(11)

typedef struct {
    const char *mark;             /* the lead-sheet suffix after the root, "" for the plain triad */
    uint16_t full;                /* every tone the type allows */
    uint16_t req;                 /* the tones that must sound (the fifth is never required) */
} chord_type_t;

/* One row per CHORD_T_*, in the same order as the enum. The interval numbers are semitones above the root; 9, 11 and
 * 13 are read modulo 12 (2, 5 and 9), which is all a set of pitch classes can say. */
static const chord_type_t TYPE[NCHORD_T] = {
    {"", 0, 0},                                                                                     /* NONE */
    {"maj", SET4 | FIFTH, SET4 | FIFTH},
    {"m", SET3 | FIFTH, SET3 | FIFTH},
    {"aug", SET4 | BIT(8), SET4 | BIT(8)},
    {"dim", SET3 | BIT(6), SET3 | BIT(6)},
    {"sus2", BIT(0) | BIT(2) | FIFTH, BIT(0) | BIT(2) | FIFTH},
    {"sus4", SET5 | FIFTH, BIT(0) | BIT(5) | FIFTH},
    {"6", SET4 | FIFTH | BIT(9), SET4 | BIT(9)},
    {"m6", SET3 | FIFTH | BIT(9), SET3 | BIT(9)},
    {"add9", SET4 | FIFTH | BIT(2), SET4 | BIT(2)},
    {"madd9", SET3 | FIFTH | BIT(2), SET3 | BIT(2)},
    {"maj7", SET4 | FIFTH | SEV_MAJ, SET4 | SEV_MAJ},
    {"7", SET4 | FIFTH | SEV_MIN, SET4 | SEV_MIN},
    {"m7", SET3 | FIFTH | SEV_MIN, SET3 | SEV_MIN},
    {"m(maj7)", SET3 | FIFTH | SEV_MAJ, SET3 | SEV_MAJ},
    {"m7b5", SET3 | BIT(6) | SEV_MIN, SET3 | BIT(6) | SEV_MIN},
    {"dim7", SET3 | BIT(6) | BIT(9), SET3 | BIT(6) | BIT(9)},
    {"7sus4", BIT(0) | BIT(5) | FIFTH | SEV_MIN, BIT(0) | BIT(5) | SEV_MIN},
    {"7b5", SET4 | BIT(6) | SEV_MIN, SET4 | BIT(6) | SEV_MIN},
    {"7#5", SET4 | BIT(8) | SEV_MIN, SET4 | BIT(8) | SEV_MIN},
    {"maj7#5", SET4 | BIT(8) | SEV_MAJ, SET4 | BIT(8) | SEV_MAJ},
    {"6/9", SET4 | FIFTH | BIT(9) | BIT(2), SET4 | BIT(9) | BIT(2)},
    {"maj9", SET4 | FIFTH | SEV_MAJ | BIT(2), SET4 | SEV_MAJ | BIT(2)},
    {"9", SET4 | FIFTH | SEV_MIN | BIT(2), SET4 | SEV_MIN | BIT(2)},
    {"m9", SET3 | FIFTH | SEV_MIN | BIT(2), SET3 | SEV_MIN | BIT(2)},
    {"7b9", SET4 | FIFTH | SEV_MIN | BIT(1), SET4 | SEV_MIN | BIT(1)},
    {"7#9", SET4 | FIFTH | SEV_MIN | BIT(3), SET4 | SEV_MIN | BIT(3)},
    {"7#11", SET4 | FIFTH | SEV_MIN | BIT(2) | BIT(6), SET4 | SEV_MIN | BIT(6)},
    {"maj11", SET4 | FIFTH | SEV_MAJ | BIT(2) | BIT(5), SET4 | SEV_MAJ | BIT(5)},
    {"11", SET4 | FIFTH | SEV_MIN | BIT(2) | BIT(5), SET4 | SEV_MIN | BIT(5)},
    {"m11", SET3 | FIFTH | SEV_MIN | BIT(2) | BIT(5), SET3 | SEV_MIN | BIT(5)},
    {"maj13", SET4 | FIFTH | SEV_MAJ | BIT(2) | BIT(5) | BIT(9), SET4 | SEV_MAJ | BIT(9)},
    {"13", SET4 | FIFTH | SEV_MIN | BIT(2) | BIT(5) | BIT(9), SET4 | SEV_MIN | BIT(9)},
    {"m13", SET3 | FIFTH | SEV_MIN | BIT(2) | BIT(5) | BIT(9), SET3 | SEV_MIN | BIT(9)},
};

/* The one table of enharmonic spelling, shared by the written name and the note on the staff. */
static const int8_t LETTER[NSPELL][12] = {
    {0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6},   /* books: C Db D Eb E F F# G Ab A Bb B */
    {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6},   /* sharps */
    {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6}    /* flats */
};
static const int8_t ACC[NSPELL][12] = {
    {0, -1, 0, -1, 0, 0, 1, 0, -1, 0, -1, 0},
    {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0},
    {0, -1, 0, -1, 0, 0, -1, 0, -1, 0, -1, 0}
};

void chord_pc_name(int pc, int spell, char *b)
{
    static const char LETTER_NAME[NLETTER] = {'C', 'D', 'E', 'F', 'G', 'A', 'B'};
    int i = 0;
    pc = (pc % 12 + 12) % 12;
    if (spell < 0 || spell >= NSPELL)
        spell = SPELL_BOOKS;
    b[i++] = LETTER_NAME[LETTER[spell][pc]];
    if (ACC[spell][pc] == ACC_SHARP)
        b[i++] = '#';
    else if (ACC[spell][pc] == ACC_FLAT)
        b[i++] = 'b';
    b[i] = 0;
}

void chord_pc_note(int pc, int spell, int octave, note_t *out)
{
    pc = (pc % 12 + 12) % 12;
    if (spell < 0 || spell >= NSPELL)
        spell = SPELL_BOOKS;
    out->letter = LETTER[spell][pc];
    out->acc = ACC[spell][pc];
    out->octave = (int8_t)octave;
}

static int bits(uint16_t v)
{
    int n = 0;
    while (v) {
        n += (int)(v & 1u);
        v >>= 1;
    }
    return n;
}

/* The notes of the held set, measured from `root` rather than from C. */
static uint16_t from_root(uint16_t pcs, int root)
{
    pcs &= 0xFFFu;
    return root == 0 ? pcs : ((pcs >> root) | (pcs << (12 - root))) & 0xFFFu;
}

/* Its inverse: the interval set of a type written with `root` as its pitch class. */
static uint16_t at_root(uint16_t base, int root)
{
    return from_root(base, (12 - root) % 12);
}

void chord_identify(chord_id_t *out, uint16_t pcs, int bass_pc, int spell)
{
    int best_type = CHORD_T_NONE, best_root = 0, best_miss = 99, best_extra = 99, best_size = 99;
    int best_bass = 2, best_order = 99;
    int root, type;
    pcs &= 0xFFFu;
    bass_pc = (bass_pc % 12 + 12) % 12;
    out->type = CHORD_T_NONE;
    out->root = 0;
    out->bass = (uint8_t)bass_pc;
    out->extra = 0;
    out->sym[0] = 0;
    if (bits(pcs) < 3)                        /* two notes are an interval, not a chord (C and G are not C major) */
        return;
    for (type = 1; type < NCHORD_T; type++) {
        int size = bits(TYPE[type].full);
        for (root = 0; root < 12; root++) {
            uint16_t rel = from_root(pcs, root);
            int miss, extra, bass;
            if (!(rel & BIT(0)))               /* a chord cannot be named from notes that omit its root */
                continue;
            miss = bits(TYPE[type].req & (uint16_t)~rel);
            extra = bits(rel & (uint16_t)~TYPE[type].full);
            bass = bass_pc == root ? 0 : 1;
            /* Nothing missing before something explained, then fewer strays, then the shortest type, then a bass
             * that is the root, then the table's own order. The last two only break ties: a smaller chord never
             * loses to a bigger one. A set that fits no type at all still gets the nearest one, marked with '?'. */
            if (miss < best_miss
                || (miss == best_miss && extra < best_extra)
                || (miss == best_miss && extra == best_extra && size < best_size)
                || (miss == best_miss && extra == best_extra && size == best_size && bass < best_bass)
                || (miss == best_miss && extra == best_extra && size == best_size && bass == best_bass
                    && type < best_order)) {
                best_type = type;
                best_root = root;
                best_miss = miss;
                best_extra = extra;
                best_size = size;
                best_bass = bass;
                best_order = type;
            }
        }
    }
    out->type = (uint8_t)best_type;
    out->root = (uint8_t)best_root;
    out->extra = (uint8_t)best_extra;
    {
        int i = 0;
        const char *p;
        char bass_name[4];
        chord_pc_name(best_root, spell, out->sym);
        while (out->sym[i] && i < CHORD_SYM_MAX - 8)
            i++;
        for (p = TYPE[best_type].mark; *p && i < CHORD_SYM_MAX - 8; p++)
            out->sym[i++] = *p;
        if (best_miss)                         /* no type really fits: the nearest one, with an opening question */
            out->sym[i++] = '?';
        if (best_extra) {
            out->sym[i++] = '+';
            out->sym[i++] = (char)('0' + (best_extra < 10 ? best_extra : 9));
        }
        if (bass_pc != best_root) {
            out->sym[i++] = '/';
            chord_pc_name(bass_pc, spell, bass_name);
            for (p = bass_name; *p && i < CHORD_SYM_MAX - 1; p++)
                out->sym[i++] = *p;
        }
        out->sym[i] = 0;
    }
}

#ifdef PLAT_HOST
/* The spec is the table itself: every type from every root must be named back, an inversion keeps its chord and
 * gains a slash, and the two-note case stays silent. Then the ambiguous sets the player will actually hit, exhaustive
 * invariants over all 4096 note sets, and the spellings. */
int chord_selftest(void)
{
    int fails = 0, checks = 0, type, root, mask, i;
    chord_id_t got;
#define CHK(cond) checks++, (void)((cond) || (fails++, printf("chord: fail line %d: %s\n", __LINE__, #cond)))

    CHK(!strcmp(TYPE[CHORD_T_MAJ].mark, "maj"));
    {
        char n[6];
        note_t nt;
        chord_pc_name(1, SPELL_BOOKS, n);
        CHK(!strcmp(n, "Db"));
        chord_pc_name(1, SPELL_SHARP, n);
        CHK(!strcmp(n, "C#"));
        chord_pc_name(10, SPELL_FLAT, n);
        CHK(!strcmp(n, "Bb"));
        chord_pc_note(6, SPELL_BOOKS, 4, &nt);
        CHK(nt.letter == LETTER_F && nt.acc == ACC_SHARP && music_midi(&nt) == 66);
        chord_pc_note(3, SPELL_FLAT, 3, &nt);
        CHK(nt.letter == LETTER_E && nt.acc == ACC_FLAT && music_midi(&nt) == 51);
    }
    /* the full set of every type, over all twelve roots, must come back as that very type and root */
    for (type = 1; type < NCHORD_T; type++) {
        for (root = 0; root < 12; root++) {
            uint16_t pcs = at_root(TYPE[type].full, root);
            chord_identify(&got, pcs, root, SPELL_BOOKS);
            CHK(got.type == type);
            CHK(got.root == root);
            CHK(got.extra == 0);
            CHK(got.sym[0] != 0);
        }
    }
    /* inversions: the bass moves to another tone. A triad usually keeps its root and gains a slash; the symmetric
     * augmented triad has three roots, and a sus chord can be read from the bass with equal right. */
    {
        static const struct {
            int bass;                             /* pitch class in the bass */
            int type, root;                       /* what the notes are named */
        } INV[] = {
            {4, CHORD_T_MAJ, 0}, {7, CHORD_T_MAJ, 0},       /* C/E, C/G */
            {3, CHORD_T_MIN, 0}, {7, CHORD_T_MIN, 0},       /* Cm/Eb, Cm/G */
            {4, CHORD_T_AUG, 4}, {8, CHORD_T_AUG, 8},       /* aug is symmetric: the bass is a root */
            {3, CHORD_T_DIM, 0}, {6, CHORD_T_DIM, 0},       /* dim is not: Cdim/Eb, Cdim/Gb */
            {2, CHORD_T_SUS2, 0}, {7, CHORD_T_SUS4, 7},     /* Csus2/D, Gsus4 */
            {5, CHORD_T_SUS2, 5}, {7, CHORD_T_SUS2, 5}      /* Fsus2, Fsus2/G */
        };
        for (i = 0; i < (int)(sizeof INV / sizeof INV[0]); i++) {
            int family = i / 2, bass = INV[i].bass;
            uint16_t pcs = 0;
            static const int TRIAD[6][3] = {
                {0, 4, 7}, {0, 3, 7}, {0, 4, 8}, {0, 3, 6}, {0, 2, 7}, {0, 5, 7}
            };
            int j;
            for (j = 0; j < 3; j++)
                pcs |= (uint16_t)BIT(TRIAD[family][j]);
            chord_identify(&got, pcs, bass, SPELL_BOOKS);
            CHK(got.type == INV[i].type);
            CHK(got.root == INV[i].root);
            CHK(got.bass == bass);
            CHK(got.sym[0] != 0);
        }
    }
    /* the exact symbols a player expects: a pair of notes says nothing; adding the third names the chord */
    {
        static const struct {
            const char *name;
            int bass;
            const char *want;
        } CASE[] = {
            {"C G", 0, ""},
            {"C E", 0, ""},
            {"C E G", 0, "Cmaj"},
            {"C Eb G", 0, "Cm"},
            {"C E G#", 0, "Caug"},
            {"C Eb Gb", 0, "Cdim"},
            {"C D G", 0, "Csus2"},
            {"C F G", 0, "Csus4"},
            {"C E G B", 0, "Cmaj7"},
            {"C E G Bb", 0, "C7"},
            {"C Eb G Bb", 0, "Cm7"},
            {"C E G Bb D", 0, "C9"},
            {"C E G B D", 0, "Cmaj9"},
            {"C E G B D F", 0, "Cmaj11"},
            {"C E G Bb D F", 0, "C11"},
            {"C E G Bb D F A", 0, "C13"},
            {"C E G A", 0, "C6"},
            {"C E A", 0, "Am/C"},            /* three tones beat C6's four: the shortest chord wins */
            {"C E A", 9, "Am"},
            {"C E G A", 0, "C6"},
            {"C E G A", 9, "Am7"},
            {"C E G", 4, "Cmaj/E"},
            {"C E G", 7, "Cmaj/G"},
            {"C E G B", 4, "Cmaj7/E"},
            {"C D E G", 0, "Cadd9"},
            {"C Eb G D", 0, "Cmadd9"},
            {"C E G A D", 0, "C6/9"},
            {"C Eb Gb Bb", 0, "Cm7b5"},
            {"C Eb Gb A", 0, "Cdim7"},
            {"C E Gb Bb", 0, "C7b5"},
            {"C E G# Bb", 0, "C7#5"},
            {"C E G Bb Db", 0, "C7b9"},
            {"C E G Bb D#", 0, "C7#9"},
            {"C E G Bb F#", 0, "C7#11"},
        };
        static const char LETTER_NAME[] = "CDEFGAB";
        static const int8_t LETTER_PC[NLETTER] = {0, 2, 4, 5, 7, 9, 11};
        for (i = 0; i < (int)(sizeof CASE / sizeof CASE[0]); i++) {
            uint16_t pcs = 0;
            const char *p = CASE[i].name;
            int pc = 0;
            for (; *p; p++) {
                if (*p >= 'A' && *p <= 'G') {
                    const char *q = strchr(LETTER_NAME, *p);
                    pc = q ? LETTER_PC[q - LETTER_NAME] : 0;
                    pcs |= (uint16_t)BIT(pc);
                } else if (*p == '#')
                    pcs = (uint16_t)((pcs & (uint16_t)~BIT(pc)) | BIT(pc + 1));
                else if (*p == 'b') {
                    pc = (pc + 11) % 12;
                    pcs = (uint16_t)((pcs & (uint16_t)~BIT(pc + 1)) | BIT(pc));
                } else if (*p == ' ')
                    ;
                else
                    CHK(0);                     /* a typo in the test table is not a pass */
            }
            chord_identify(&got, pcs, CASE[i].bass, SPELL_BOOKS);
            if (strcmp(got.sym, CASE[i].want))
                printf("chord: case '%s' -> got '%s' (pcs %03x, type %d, root %d, extra %d)\n",
                       CASE[i].name, got.sym, pcs, got.type, got.root, got.extra);
            CHK(!strcmp(got.sym, CASE[i].want));
        }
    }
    /* An unexplained tone is reported, not silently swallowed. C E G B Db is Cmaj7 with one stray; C E G B F# is
     * Gmaj13 instead, because a note can make a different, complete chord and that chord wins. */
    {
        uint16_t pcs = (uint16_t)(BIT(0) | BIT(4) | BIT(7) | BIT(11) | BIT(1));
        chord_identify(&got, pcs, 0, SPELL_BOOKS);
        CHK(got.type == CHORD_T_MAJ7 && got.extra == 1 && !strcmp(got.sym, "Cmaj7+1"));
        pcs = (uint16_t)(BIT(0) | BIT(4) | BIT(7) | BIT(11) | BIT(6));
        chord_identify(&got, pcs, 0, SPELL_BOOKS);
        CHK(!strcmp(got.sym, "Gmaj13/C"));
    }
    /* invariants over every note set: a set of three or more always names something, and the root it names is a
     * note of the set. A silent or rootless result here would let the screen lie without the table cases catching it. */
    for (mask = 0; mask < 4096; mask++) {
        if (bits((uint16_t)mask) < 3)
            continue;
        chord_identify(&got, (uint16_t)mask, 0, SPELL_BOOKS);
        CHK(got.type > CHORD_T_NONE && got.type < NCHORD_T);
        CHK(got.sym[0] != 0);
        CHK((mask & BIT(got.root)) != 0);
        CHK(got.extra < 13);
    }
    printf("chord: %d checks, %d failed\n", checks, fails);
    return fails;
#undef CHK
}
#endif
