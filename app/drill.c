/* SPDX-License-Identifier: MPL-2.0 */
/* The drill (drill.h): the sequence of a scale or an arpeggio in a shape, the wait-mode judge of PLAN §2, and the
 * octave that keeps every note inside the staff and its two ledger lines. No platform call here, so the host simulator
 * tests it. The two families differ in one place: the tones they are made of (tone_note below), everything else - the
 * shapes, the placement, the two staves, the fingers, the judge - is the same machine (PLAN M3). */
#include "drill.h"
#include "prog.h"
#include "flow.h"

static void zero(void *p, unsigned n)             /* the device's libc has no header to declare memset */
{
    unsigned char *d = p;
    while (n--)
        *d++ = 0;
}

const uint16_t DRILL_SPEED[DRILL_SPEEDS] = {60, 72, 84, 96, 108, 120, 132, 144, 160, 176, 200, 240, 280, 320, 400, 480, 600};

/* The twelve keys' spellings, by the tonic's pitch class in both families, as the practice books write them: no key
 * needs a double accidental. A minor tonic takes the minor books' spelling, which is the circle of fifths' own (C#,
 * Eb, F#, Ab, Bb) - Ab minor rather than G# minor, so the cadence's V is Eb major and never F double-sharp. The root
 * is the key itself, so a change of scale keeps it: F major's next scale is F minor, not F major's relative D minor. */
static const note_t ROOT_MAJOR[12] = {{LETTER_C, 0, 4}, {LETTER_D, -1, 4}, {LETTER_D, 0, 4}, {LETTER_E, -1, 4},
                                      {LETTER_E, 0, 4}, {LETTER_F, 0, 4}, {LETTER_F, 1, 4}, {LETTER_G, 0, 4},
                                      {LETTER_A, -1, 4}, {LETTER_A, 0, 4}, {LETTER_B, -1, 4}, {LETTER_B, 0, 4}};
static const note_t ROOT_MINOR[12] = {{LETTER_C, 0, 4}, {LETTER_C, 1, 4}, {LETTER_D, 0, 4}, {LETTER_E, -1, 4},
                                      {LETTER_E, 0, 4}, {LETTER_F, 0, 4}, {LETTER_F, 1, 4}, {LETTER_G, 0, 4},
                                      {LETTER_A, -1, 4}, {LETTER_A, 0, 4}, {LETTER_B, -1, 4}, {LETTER_B, 0, 4}};
/* Two church modes need one enharmonic respelling so no degree doubles an
 * accidental: G# phrygian is E major's rotation, and D#/G# locrian are E and A
 * major's. The pitch classes are unchanged, so the key circles and the judge
 * do not move; only the spelling the staff prints does. */
static const note_t ROOT_PHRYGIAN[12] = {{LETTER_C, 0, 4}, {LETTER_C, 1, 4}, {LETTER_D, 0, 4}, {LETTER_E, -1, 4},
                                         {LETTER_E, 0, 4}, {LETTER_F, 0, 4}, {LETTER_F, 1, 4}, {LETTER_G, 0, 4},
                                         {LETTER_G, 1, 4}, {LETTER_A, 0, 4}, {LETTER_B, -1, 4}, {LETTER_B, 0, 4}};
static const note_t ROOT_LOCRIAN[12] = {{LETTER_C, 0, 4}, {LETTER_C, 1, 4}, {LETTER_D, 0, 4}, {LETTER_D, 1, 4},
                                        {LETTER_E, 0, 4}, {LETTER_F, 0, 4}, {LETTER_F, 1, 4}, {LETTER_G, 0, 4},
                                        {LETTER_G, 1, 4}, {LETTER_A, 0, 4}, {LETTER_B, -1, 4}, {LETTER_B, 0, 4}};
/* The scales' charts (PLAN 1.1 #34), thumb 1 to little 5: eight digits for one octave - the seven degrees from the
 * tonic, then the tonic an octave up - by mode (the major, the minor of the same tonic, and the melodic minor, whose
 * climb raises the sixth and seventh) and by pitch class (C C#/Db D Eb E F F#/Gb G Ab A Bb/B), right hand then left.
 *
 * The rows are one teacher's charts, and they are the two-octave ones read back, because that is how a scale is
 * practised: one octave and a continuous two-octave run must be the same hand. He ruled on every cell where the printed
 * sheets disagree (the owner's piano teacher, 2026-11-17 and -18; Twedt's "Scale and Arpeggio Fingering Sheet" and the
 * Bellingham Music Teachers Association's chart are the sheets they were compared with):
 *
 *   "黑键起手的调，右手一律从 2 或者 3 起手、拇指不上黑键" - a black-key tonic's right hand starts on 2 (or 3) and a
 *   thumb is never put on a black key. So all five black-key majors start on 2 in the right hand, and so do C#, Eb, F#
 *   and Ab minor: Db 2 3 1 2 3 4 1 2, Eb 2 1 2 3 4 1 2 3, F# 2 3 4 1 2 3 1 2, Ab 2 3 1 2 3 1 2 3, Bb 2 1 2 3 1 2 3 4
 *   - where Twedt and Bellingham print Eb and Ab from 3 (3 1 2 3 4 1 2 3 and 3 4 1 2 3 1 2 3) and Bb from 4.
 *   Gb major left hand 4 3 2 1 3 2 1 2 - "最高音改用2指": the octave note on 4, only the run's last note on 2.
 *   C# minor right hand 2 3 1 2 3 1 2 3; its left hand keeps 3 2 1 4 3 2 1 3. F# minor right hand 2 3 1 2 3 1 2 3.
 *   Ab (his G#) minor right hand 2 3 1 2 3 1 2 3, left hand 3 2 1 4 3 2 1 3 - the one cell whose thumb lands on a black
 *   key (the seventh degree, F#/Gb in G#/Ab spelling); the books print 3 2 1 3 2 1 4 3 there, which keeps it white, and
 *   the selftest marks the exception so a teacher's correction is one cell.
 *   Bb minor right hand 2 1 2 3 1 2 3 4, its major's.
 *   the melodic minor is the third mode: C# and F# 2 3 1 2 3 4 1 2 (the climb's raised sixth and seventh are F# major's
 *   own keys), Eb 2 1 2 3 4 1 2 3 and Ab 2 3 1 2 3 1 2 3 their minors', every other key the natural minor's; the left
 *   hand the natural minor's everywhere, its raised notes being right-hand keys.
 * A minor key's row is the natural minor's, which is the harmonic minor's too ("和声，自然，同指法"), and a melodic minor
 * climbs on its own row and comes back on the natural minor's notes ("上行升高六七级，下行还原") - one chart of digits
 * serves both, which is what his two strings give: 2 3 1 2 3 4 1 2 up and the same fingers back. The arpeggios' second
 * inversion stays 1 2 4 ("123和124都可以，大部分用124").
 *
 * The octave note is not a degree and the two shapes read it differently, so the drill derives both digits from the
 * chart above (fing_oct): a chart that starts on the thumb lets the thumb take the octave, the hand re-anchoring there -
 * C major two octaves right hand reads 1 2 3 1 2 3 4 [1] 2 3 1 2 3 4 [5] - and a chart that starts on 2, 3 or 4 keeps
 * its closing digit there, the position carrying on - Db 2 3 1 2 3 4 1 [2] 3 1 2 3 4 1 [2] and Bb 2 1 2 3 1 2 3 [4] 1
 * 2 3 1 2 3 [4]. The second octave then continues on the chart's own tail (fing_tail), with one rule in it: where the
 * digit after the crossing would repeat the one the crossing used, it moves up one (2 3 1 ... crosses on 3 and goes on
 * 4 1 2 3 ...) - one finger cannot play two notes in a row. Four invariants hold every row to them, all tested: a thumb
 * is never on a black key (his rule, with the one Ab-minor left-hand cell above); a run never asks one finger for two
 * notes in a row; the two-octave chart that comes out is the one he wrote (selftest's the_two_octave_charts, 36 runs);
 * and a melodic minor's climb is raised while its way down is natural (the_melodic_minors_climb). A teacher corrects a
 * cell here, not the code. Pentatonic scales carry no numbers: there is no one printed chart for them. */
/* The two digits an octave note takes: the chart's own reading - the thumb where the chart starts on the thumb (the
 * hand re-anchoring there), the chart's closing digit where the position carries on - and, where the teacher read it
 * another way, his. Gb major's left hand is the one such cell: 4 3 2 1 3 2 1 [4] 3 2 1 3 2 1 [2], the octave note on 4
 * and only the run's last note on 2 (the teacher, 2026-11-17). */
static void fing_oct(int mode, int pc, int hand, const uint8_t *row, int *cross, int *top)
{
    *cross = row[0] == 1 ? 1 : row[7];
    *top = row[7];
    if (mode == 0 && pc == 6 && hand == HAND_LH) {
        *cross = 4;
        *top = 2;
    }
}

/* The digits a run takes after a crossing: the chart's own tail (its degrees 1..6) wherever the second octave is the
 * first one carried on - which is every row but one. F# minor's right hand is that one: its chart starts 2 3 and closes
 * on 3, so the G# after an octave crossing cannot be 3 again (one finger cannot play two notes in a row); the sheet and
 * the teacher both read the second octave 4 1 2 3 1 2 there, i.e. the chart's digits from the second note on. */
static void fing_tail(int cross, const uint8_t *row, uint8_t *tail)
{
    int i;
    for (i = 0; i < 6; i++)
        tail[i] = row[i + 1];
    if (tail[0] == cross)                          /* one finger cannot play two notes in a row: the next note up */
        tail[0] = (uint8_t)(tail[0] + 1);
}

static const uint8_t FING_R[3][12][8] = {
    /* the major: C Db D Eb E F F# G Ab A Bb B. Bb's right hand starts on 2 and B's left on 4 - the teacher's own
     * answers (2026-11-17), and the books': a thumb is not put on a black key, so the flat keys start on 2, 3 or 4 */
    {{1, 2, 3, 1, 2, 3, 4, 5}, {2, 3, 1, 2, 3, 4, 1, 2}, {1, 2, 3, 1, 2, 3, 4, 5},
     {2, 1, 2, 3, 4, 1, 2, 3}, {1, 2, 3, 1, 2, 3, 4, 5}, {1, 2, 3, 4, 1, 2, 3, 4},
     {2, 3, 4, 1, 2, 3, 1, 2}, {1, 2, 3, 1, 2, 3, 4, 5}, {2, 3, 1, 2, 3, 1, 2, 3},
     {1, 2, 3, 1, 2, 3, 4, 5}, {2, 1, 2, 3, 1, 2, 3, 4}, {1, 2, 3, 1, 2, 3, 4, 5}},
    /* the natural minor of that tonic, which is also the harmonic minor's (the teacher: "和声，自然，同指法"): the
     * minor's own row where the chart differs (C# 3 4 1 2 3 1 2 3, Eb and Ab 3 1 2 3 4 1 2 3 and 3 4 1 2 3 1 2 3,
     * F# 2 3 1 2 3 1 2 3, Bb 2 1 2 3 1 2 3 4) */
    {{1, 2, 3, 1, 2, 3, 4, 5}, {2, 3, 1, 2, 3, 1, 2, 3}, {1, 2, 3, 1, 2, 3, 4, 5},
     {2, 1, 2, 3, 4, 1, 2, 3}, {1, 2, 3, 1, 2, 3, 4, 5}, {1, 2, 3, 4, 1, 2, 3, 4},
     {2, 3, 1, 2, 3, 1, 2, 3}, {1, 2, 3, 1, 2, 3, 4, 5}, {2, 3, 1, 2, 3, 1, 2, 3},
     {1, 2, 3, 1, 2, 3, 4, 5}, {2, 1, 2, 3, 1, 2, 3, 4}, {1, 2, 3, 1, 2, 3, 4, 5}},
    /* the melodic minor, whose climb raises the sixth and seventh: those two keys are F# major's own hand, so C#
     * and F# read 2 3 1 2 3 4 1 2 (the teacher's answer, and Twedt's) where the other keys keep the natural minor's */
    {{1, 2, 3, 1, 2, 3, 4, 5}, {2, 3, 1, 2, 3, 4, 1, 2}, {1, 2, 3, 1, 2, 3, 4, 5},
     {2, 1, 2, 3, 4, 1, 2, 3}, {1, 2, 3, 1, 2, 3, 4, 5}, {1, 2, 3, 4, 1, 2, 3, 4},
     {2, 3, 1, 2, 3, 4, 1, 2}, {1, 2, 3, 1, 2, 3, 4, 5}, {2, 3, 1, 2, 3, 1, 2, 3},
     {1, 2, 3, 1, 2, 3, 4, 5}, {2, 1, 2, 3, 1, 2, 3, 4}, {1, 2, 3, 1, 2, 3, 4, 5}},
};
static const uint8_t FING_L[3][12][8] = {
    /* the major: the left hand is the right hand's mirror; B starts on 4 (5 would put the thumb on F#), and Gb's
     * top note is the teacher's 2 - 4 3 2 1 3 2 1 2, where Twedt and the Bellingham chart print 4 */
    {{5, 4, 3, 2, 1, 3, 2, 1}, {3, 2, 1, 4, 3, 2, 1, 3}, {5, 4, 3, 2, 1, 3, 2, 1},
     {3, 2, 1, 4, 3, 2, 1, 3}, {5, 4, 3, 2, 1, 3, 2, 1}, {5, 4, 3, 2, 1, 3, 2, 1},
     {4, 3, 2, 1, 3, 2, 1, 2}, {5, 4, 3, 2, 1, 3, 2, 1}, {3, 2, 1, 4, 3, 2, 1, 3},
     {5, 4, 3, 2, 1, 3, 2, 1}, {3, 2, 1, 4, 3, 2, 1, 3}, {4, 3, 2, 1, 4, 3, 2, 1}},
    /* the minor: Bb's left hand starts on 2 (2 1 3 2 1 4 3 2), Eb's on 2 (2 1 4 3 2 1 3 2), Ab's 4th finger takes
     * the sixth degree (3 2 1 3 2 1 4 3), and B's starts on 4 as its major's does */
    {{5, 4, 3, 2, 1, 3, 2, 1}, {3, 2, 1, 4, 3, 2, 1, 3}, {5, 4, 3, 2, 1, 3, 2, 1},
     {2, 1, 4, 3, 2, 1, 3, 2}, {5, 4, 3, 2, 1, 3, 2, 1}, {5, 4, 3, 2, 1, 3, 2, 1},
     {4, 3, 2, 1, 3, 2, 1, 4}, {5, 4, 3, 2, 1, 3, 2, 1}, {3, 2, 1, 4, 3, 2, 1, 3},
     {5, 4, 3, 2, 1, 3, 2, 1}, {2, 1, 3, 2, 1, 4, 3, 2}, {4, 3, 2, 1, 4, 3, 2, 1}},
    /* the melodic minor: the left hand the natural minor's on every key (the raised sixth and seventh are right-hand
     * black keys here, so the left hand's chart does not move) */
    {{5, 4, 3, 2, 1, 3, 2, 1}, {3, 2, 1, 4, 3, 2, 1, 3}, {5, 4, 3, 2, 1, 3, 2, 1},
     {2, 1, 4, 3, 2, 1, 3, 2}, {5, 4, 3, 2, 1, 3, 2, 1}, {5, 4, 3, 2, 1, 3, 2, 1},
     {4, 3, 2, 1, 3, 2, 1, 4}, {5, 4, 3, 2, 1, 3, 2, 1}, {3, 2, 1, 4, 3, 2, 1, 3},
     {5, 4, 3, 2, 1, 3, 2, 1}, {2, 1, 3, 2, 1, 4, 3, 2}, {4, 3, 2, 1, 4, 3, 2, 1}},
};

/* The arpeggios' printed charts (M3, PLAN 1.1 #27), the finger of each tone of the chord - root, third, fifth,
 * seventh - by pitch class and by hand, beside the scales' table above. Six numbers a row: the four tones (a triad
 * uses three), then the finger of the root where a new octave starts inside a two-octave run, then the finger of the
 * root that ends it. A zero in those last two is the drill's own rule - the thumb where a new octave starts, 5 right
 * / 1 left on the top note - which is how the white-key charts write their two octaves: C major, right hand, reads
 * 1 2 3 1 2 3 5 up and 3 2 1 3 2 1 down, its left hand 5 4 2 1 4 2 1 up. The black-key charts print a different
 * position for ONE octave - Db right hand 2 1 2 4, its octave taken by the 4th finger - and the same group carries
 * on up: the octave's digit returns at every octave boundary, so the two-octave run reads 2 1 2 4 1 2 4. Both of
 * those are why the last two columns exist. The charts give the root's position, not the third's size: a minor triad
 * is fingered as the major of its root. The sevenths are one position on every root (the root, a third, a third, a
 * second: four fingers over a seventh, which no 2-1-2-4 position can hold), so their rows are the same twelve times.
 * A teacher corrects a row here. */
static const uint8_t ARP_R[NCHORDS][12][6] = {
    /* major triad: 1 2 3 on the white keys (C, D, E, F, F#, G, A, B); 2 1 2 4 from Db, with 4 at the octave */
    {{1, 2, 3, 0, 0, 0}, {2, 1, 2, 0, 4, 4}, {1, 2, 3, 0, 0, 0}, {2, 1, 2, 0, 4, 4},
     {1, 2, 3, 0, 0, 0}, {1, 2, 3, 0, 0, 0}, {1, 2, 3, 0, 0, 0}, {1, 2, 3, 0, 0, 0},
     {2, 1, 2, 0, 4, 4}, {1, 2, 3, 0, 0, 0}, {2, 1, 4, 0, 2, 2}, {1, 2, 3, 0, 0, 0}},
    /* minor triad: the same hand's position */
    {{1, 2, 3, 0, 0, 0}, {2, 1, 2, 0, 4, 4}, {1, 2, 3, 0, 0, 0}, {2, 1, 2, 0, 4, 4},
     {1, 2, 3, 0, 0, 0}, {1, 2, 3, 0, 0, 0}, {1, 2, 3, 0, 0, 0}, {1, 2, 3, 0, 0, 0},
     {2, 1, 2, 0, 4, 4}, {1, 2, 3, 0, 0, 0}, {2, 1, 4, 0, 2, 2}, {1, 2, 3, 0, 0, 0}},
    /* the sevenths: 1 2 3 4 up, the thumb under at the new octave, 5 on the top */
    {{1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0},
     {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0},
     {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}},   /* maj7 */
    {{1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0},
     {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0},
     {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}},   /* dom7 */
    {{1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0},
     {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0},
     {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}},   /* min7 */
};
static const uint8_t ARP_L[NCHORDS][12][6] = {
    /* major triad: 5 4 2, or 5 3 2 where the printed chart takes the third with 3 (D, E, A, B); from Db 2 1 4 2,
     * from Eb and Ab 3 1 4 2, from Bb 3 2 1 3, each repeating its octave's digit */
    {{5, 4, 2, 0, 0, 0}, {2, 1, 4, 0, 2, 2}, {5, 3, 2, 0, 0, 0}, {3, 1, 4, 0, 2, 2},
     {5, 3, 2, 0, 0, 0}, {5, 4, 2, 0, 0, 0}, {5, 4, 2, 0, 0, 0}, {5, 4, 2, 0, 0, 0},
     {3, 1, 4, 0, 2, 2}, {5, 3, 2, 0, 0, 0}, {3, 2, 1, 0, 3, 3}, {5, 3, 2, 0, 0, 0}},
    /* minor triad: the same position */
    {{5, 4, 2, 0, 0, 0}, {2, 1, 4, 0, 2, 2}, {5, 3, 2, 0, 0, 0}, {3, 1, 4, 0, 2, 2},
     {5, 3, 2, 0, 0, 0}, {5, 4, 2, 0, 0, 0}, {5, 4, 2, 0, 0, 0}, {5, 4, 2, 0, 0, 0},
     {3, 1, 4, 0, 2, 2}, {5, 3, 2, 0, 0, 0}, {3, 2, 1, 0, 3, 3}, {5, 3, 2, 0, 0, 0}},
    /* the sevenths: 5 + 4 3 2 1, the thumb at the new octave and on the top (Baylor: "5 + 4321 + 4321") */
    {{5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0},
     {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0},
     {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}},   /* maj7 */
    {{5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0},
     {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0},
     {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}},   /* dom7 */
    {{5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0},
     {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0},
     {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}},   /* min7 */
};

/* The inverted positions (PLAN M3.5): one chart per chord quality and hand, not one per key - that is how the books
 * print them, "the same in every key" - so these rows carry no pitch class. The 1st inversion's right hand is the
 * books' 1 2 4 (E G C for a C triad), its left 5 4 2; the 2nd inversion's right hand is 1 2 4 in the American books
 * (Alfred: F major's second inversion reads 1 2 4) and 1 2 3 in the ABRSM-aligned sheets - one row to change if a
 * teacher prefers the other - its left 5 3 2. The sevenths keep the four-finger group of their root position in every
 * inversion: the group is still four tones, only the tone it starts on moves. Six numbers a row as above. */
static const uint8_t ARP_INV_R[NCHORDS][4][6] = {
    {{0}, {1, 2, 4, 0, 0, 0}, {1, 2, 4, 0, 0, 0}, {0}},                  /* major triad */
    {{0}, {1, 2, 4, 0, 0, 0}, {1, 2, 4, 0, 0, 0}, {0}},                  /* minor triad */
    {{0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}},   /* maj7 */
    {{0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}},   /* dom7 */
    {{0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 2, 3, 4, 0, 0}},   /* min7 */
};
static const uint8_t ARP_INV_L[NCHORDS][4][6] = {
    {{0}, {5, 4, 2, 0, 0, 0}, {5, 3, 2, 0, 0, 0}, {0}},                  /* major triad */
    {{0}, {5, 4, 2, 0, 0, 0}, {5, 3, 2, 0, 0, 0}, {0}},                  /* minor triad */
    {{0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}},   /* maj7 */
    {{0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}},   /* dom7 */
    {{0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}, {5, 4, 3, 2, 0, 0}},   /* min7 */
};

static const char *const SCALE_SHORT[NSCALES] = {"MAJOR", "MINOR", "HARM MIN", "MEL MIN", "PENT MAJ", "PENT MIN",
                                                 "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYDIAN", "LOCRIAN",
                                                 "BLUES", "MAJ BLUES", "BEBOP DOM", "BEBOP MAJ", "LYDIAN DOM",
                                                 "ALTERED", "WHOLE TONE", "DIM H-W", "DIM W-H", "PHRYG DOM",
                                                 "DOUBLE HARM", "HUNG MIN", "HIRAJOSHI", "IN SEN", "EGYPTIAN",
                                                 "CHINESE ZHI"};

/* The scales whose tonics take the major books' spelling. Every other scale
 * takes the minor books' spelling, with the two church modes whose parent major
 * forces an enharmonic respelling kept separate (phrygian and locrian). The
 * synthetic scales need no extra table: scale_note() respells any degree that
 * would otherwise print a double accidental. */
static int major_root_scale(int scale)
{
    return scale == SCALE_MAJOR || scale == SCALE_PENTATONIC_MAJOR
           || scale == SCALE_LYDIAN || scale == SCALE_MIXOLYDIAN
           || scale == SCALE_MAJOR_BLUES || scale == SCALE_BEBOP_DOMINANT
           || scale == SCALE_BEBOP_MAJOR || scale == SCALE_LYDIAN_DOMINANT
           || scale == SCALE_WHOLE_TONE || scale == SCALE_PHRYGIAN_DOMINANT
           || scale == SCALE_DOUBLE_HARMONIC || scale == SCALE_EGYPTIAN
           || scale == SCALE_CHINESE_ZHI;
}

/* the key's tonic: `i` is its pitch class in both families, so the 27 scales and the five chords of one key all
 * stand on the same root */
const note_t *drill_root(int scale, int i)
{
    if (major_root_scale(scale))
        return &ROOT_MAJOR[i % 12];
    if (scale == SCALE_PHRYGIAN)
        return &ROOT_PHRYGIAN[i % 12];
    if (scale == SCALE_LOCRIAN)
        return &ROOT_LOCRIAN[i % 12];
    return &ROOT_MINOR[i % 12];
}

/* The keys in the order the practice books take them (PLAN 1.1 #26): up the sharp side of the circle of fifths, then
 * down the flat side. A major key, an arpeggio's root (which is a pitch class, as a major key's is) and the major
 * pentatonic go C G D A E B F# Db Ab Eb Bb F - one accidental more each time, then one flat more each time. A minor
 * key starts its own circle on A (A E B F# C#), and its flat side is entered from D (D G C F Bb Eb Ab), so a pupil
 * learns the four sharps' worth of minor keys, then the flats'. Both orders hold pitch classes, because the stored
 * root is the tonic itself in every family: K1 walks these twelve slots, and a change of scale never moves the key. */
static const int8_t ORDER_MAJOR[12] = {0, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10, 5};
static const int8_t ORDER_MINOR[12] = {9, 4, 11, 6, 1, 2, 7, 0, 5, 10, 3, 8};

static int minor_scale(int scale)
{
    return scale == SCALE_MINOR_NATURAL || scale == SCALE_MINOR_HARMONIC || scale == SCALE_MINOR_MELODIC
           || scale == SCALE_PENTATONIC_MINOR
           || scale == SCALE_DORIAN || scale == SCALE_PHRYGIAN || scale == SCALE_LOCRIAN
           || scale == SCALE_BLUES || scale == SCALE_ALTERED
           || scale == SCALE_DIMINISHED_HW || scale == SCALE_DIMINISHED_WH
           || scale == SCALE_HUNGARIAN_MINOR || scale == SCALE_HIRAJOSHI
           || scale == SCALE_IN_SEN;
}

/* K1: a notch along the books' order, from whichever key it stands on now. An arpeggio's root is a pitch class, as a
 * major key's is; a progression's key is its own, so a minor progression walks the minor keys' circle. */
int drill_root_step(const drill_set_t *s, int d)
{
    int minor = s->kind == DRILL_PROGS ? prog_minor(s->prog, &s->mine)
                                       : s->kind != DRILL_ARPS && minor_scale(s->scale);
    const int8_t *order = (s->kind == DRILL_ARPS || !minor) ? ORDER_MAJOR : ORDER_MINOR;
    int i, slot = 0;
    for (i = 0; i < 12; i++)
        if (order[i] == s->root % 12)
            slot = i;
    slot = ((slot + d) % 12 + 12) % 12;
    return order[slot];
}

/* The twelve minor chord roots, by pitch class, in the spelling a *chord's* chart is printed in: C# minor rather than
 * Db minor (which would need Fb, eight flats), and G# rather than Ab, whose V would be F double-sharp. A scale takes
 * the key's own spelling above (Ab minor); a chord takes this one (decision 33). */
static const note_t ROOT_CHORD_MINOR[12] = {{LETTER_C, 0, 4}, {LETTER_C, 1, 4}, {LETTER_D, 0, 4}, {LETTER_E, -1, 4},
                                             {LETTER_E, 0, 4}, {LETTER_F, 0, 4}, {LETTER_F, 1, 4}, {LETTER_G, 0, 4},
                                             {LETTER_G, 1, 4}, {LETTER_A, 0, 4}, {LETTER_B, -1, 4}, {LETTER_B, 0, 4}};

/* An arpeggio's root: its pitch class in the spelling its quality lives in - the major table's for a major triad or
 * a major/dominant seventh (Db, Eb, Ab, Bb, F#), the minor chord table's for a minor triad or a min7 (C#, Eb, F#, G#,
 * Bb), so that no chord needs more than seven accidentals and its signature can be printed (decision 33). */
const note_t *drill_chord_root(int chord, int i)
{
    if (chord == CHORD_MINOR || chord == CHORD_MIN7)
        return &ROOT_CHORD_MINOR[i % 12];
    return &ROOT_MAJOR[i % 12];
}

const char *drill_scale_name(int scale)
{
    return SCALE_SHORT[scale % NSCALES];
}

const char *drill_shape_name(int shape)
{
    static const char *const N[NSHAPES] = {"1 OCT", "2 OCT", "2 UP", "RUN UP"};
    return N[shape % NSHAPES];
}

/* K2's axis in this family's words: a shape, an octave count, a pattern (PLAN M5), or a Scale Flow mode */
const char *drill_k2_name(const drill_set_t *s)
{
    if (s->kind == DRILL_PROGS)
        return prog_pattern_name(s->shape % NPATTERNS);
    if (s->kind == DRILL_FLOW)
        return flow_pat_name(s->flow_pat);
    return drill_shape_name(s->shape);
}

/* the position's word, for the HUD's middle and the reader */
const char *drill_pos_name(int pos)
{
    static const char *const N[4] = {"ROOT", "1ST", "2ND", "3RD"};
    return N[pos < 0 ? 0 : pos > 3 ? 3 : pos];
}

int drill_pos_count(const drill_set_t *s)
{
    if (s->kind != DRILL_ARPS)
        return 1;                                  /* a scale has one position */
    return chord_len(s->chord);                    /* a triad three (root, 1st, 2nd), a seventh four */
}

int drill_root_pc(int scale, int root)
{
    note_t n = *drill_root(scale, root);
    n.octave = 4;                                 /* the pitch class does not care which octave */
    return music_midi(&n) % 12;
}

int drill_scale_pc(int scale, int root, int degree)
{
    return (drill_root_pc(scale, root) + scale_semitones(scale, degree % scale_len(scale))) % 12;
}

int drill_root_pc_of(const drill_set_t *s)
{
    note_t n;
    if (s->kind == DRILL_PROGS) {
        n = *drill_root(prog_minor(s->prog, &s->mine) ? SCALE_MINOR_NATURAL : SCALE_MAJOR, s->root);
        n.octave = 4;
        return music_midi(&n) % 12;
    }
    if (s->kind != DRILL_ARPS)
        return drill_root_pc(s->scale, s->root);
    n = *drill_chord_root(s->chord, s->root);
    n.octave = 4;
    return music_midi(&n) % 12;
}

/* The shapes that come back down (shape_degrees' rule): only those play a melodic minor's natural sixth and seventh.
 * A climb-only shape raises the pair and never returns, so its lights carry the raised seven alone. */
static int shape_turns(int shape)
{
    return shape != SHAPE_2UP && shape != SHAPE_RUN;
}

/* The tones the lights call the exercise's own: a scale's degrees, a chord's tones - and, for a progression, the
 * chord of the bar the cursor is in, because that is the shape the left hand is looking for. */
int drill_tone_count(const drill_t *d)
{
    const drill_set_t *s = &d->set;
    if (s->kind == DRILL_PROGS) {
        int q = prog_quality(s->prog, drill_bar(d), &s->mine);
        return chord_len(q);
    }
    if (s->kind == DRILL_ARPS)
        return chord_len(s->chord);
    if (s->kind == DRILL_FLOW) {
        if (s->scale == SCALE_MINOR_MELODIC && s->flow_pat != FLOW_IMPROV)
            return scale_len(s->scale) + 2;
        return scale_len(s->scale);
    }
    /* a melodic minor climbs on its raised sixth and seventh and comes back on the natural ones, so both are the
     * exercise's own notes and both are lit - where the shape turns round. A climb-only shape never plays the
     * natural pair, so lighting it would name two keys the exercise never asks for (the owner's finding, 2026-11-17:
     * F# 2 UP lit D and E). */
    if (s->scale == SCALE_MINOR_MELODIC)
        return scale_len(s->scale) + (shape_turns(s->shape) ? 2 : 0);
    return scale_len(s->scale);
}

int drill_tone_pc(const drill_t *d, int i)
{
    const drill_set_t *s = &d->set;
    if (s->kind == DRILL_PROGS) {
        int bar = drill_bar(d), q = prog_quality(s->prog, bar, &s->mine);
        note_t t = *drill_root(prog_minor(s->prog, &s->mine) ? SCALE_MINOR_NATURAL : SCALE_MAJOR, s->root), r;
        t.octave = 4;
        if (scale_note(&t, prog_minor(s->prog, &s->mine) ? SCALE_MINOR_NATURAL : SCALE_MAJOR,
                       prog_degree(s->prog, bar, &s->mine) - 1, &r) != 0)
            return 0;
        return (music_midi(&r) % 12 + chord_semitones(q, i % chord_len(q))) % 12;
    }
    if (s->kind == DRILL_ARPS)
        return (drill_root_pc_of(s) + chord_semitones(s->chord, i % chord_len(s->chord))) % 12;
    if (s->kind == DRILL_FLOW && s->scale == SCALE_MINOR_MELODIC) {
        int len = scale_len(s->scale);
        if (s->flow_pat == FLOW_IMPROV)
            return drill_scale_pc(SCALE_MINOR_MELODIC, s->root, i);
        if (i >= len)
            return drill_scale_pc(SCALE_MINOR_MELODIC, s->root, i - len + 5);
        return drill_scale_pc(SCALE_MINOR_NATURAL, s->root, i);
    }
    if (s->scale == SCALE_MINOR_MELODIC) {        /* the natural minor's degrees, then the climb's raised pair */
        int len = scale_len(s->scale);
        if (i >= len)
            return drill_scale_pc(SCALE_MINOR_MELODIC, s->root, i - len + 5);
        /* a climb-only shape has no way down: its seven degrees are the raised scale's own */
        return drill_scale_pc(shape_turns(s->shape) ? SCALE_MINOR_NATURAL : SCALE_MINOR_MELODIC, s->root, i);
    }
    return drill_scale_pc(s->scale, s->root, i);
}

int drill_key_midi(int key, int oct)
{
    return 53 + key + 12 * oct;                   /* key 0 is F3, as the FM-1's keys are wired */
}

int drill_note_key(int midi, int oct)
{
    int k = midi - 12 * oct - 53;
    return k >= 0 && k < DRILL_KEYS ? k : -1;
}

void drill_defaults(drill_set_t *s)
{
    int i;
    s->kind = DRILL_SCALES;
    s->scale = SCALE_MAJOR;
    s->chord = CHORD_MAJOR;
    s->pos = 0;                                   /* the root position: a scale has only that one */
    s->prog = PROG_1451;                          /* I IV V I: the first thing every method book prints */
    s->mine.deg[0] = 1;                           /* the player's own starts as that one, and waits to be edited */
    s->mine.deg[1] = 4;
    s->mine.deg[2] = 5;
    s->mine.deg[3] = 1;
    for (i = 4; i < PROG_MINE_BARS; i++)
        s->mine.deg[i] = 0;
    s->mine.minor = 0;                            /* a major key's until ARP says otherwise */
    s->root = 0;                                  /* C */
    s->shape = SHAPE_1OCT;
    s->hand = HAND_RH;
    s->help = HELP_GUIDE;
    s->kb = KB_FM1;
    s->speed = 0;                                 /* 60 a minute */
    s->oct = 0;
    s->sound = 1;                                 /* the instrument speaks until it is asked not to */
    s->metro = 0;
    s->flow_pat = FLOW_WANDER;
    s->flow_span = FLOW_SPAN_3;                   /* default C2..C5 3-octave grand-staff range */
    s->flow_strict = 1;                           /* default exact MIDI pitch matching */
}

int drill_exact_pitch(const drill_set_t *s)
{
    return s->kind == DRILL_FLOW ? s->flow_strict != 0 : s->kb == KB_FM1;
}

/* the degrees a shape climbs (octs octaves), then the ones it comes down; RUN climbs only, as far as it is asked.
 *
 * A shape that turns round comes back only as far as the *second* degree: the tonic is where the period begins, and
 * a ring's period is followed by itself, so the bottom tonic is struck once at the seam - the same single strike the
 * top one gets at the turn. The written scale runs tonic-to-tonic and back to the tonic, which is right for one
 * reading of it and wrong for a loop: read as a loop, that line doubles the bottom and not the top, and the two turns
 * - which are the same motion in two directions - no longer practise the same thing. The two-octave charts are the
 * books' own 15-digit runs and their descent is "the ascent read back without its top note"; the same reading applies
 * at the bottom note of the period (the owner's ruling, 2026-11-17, after hearing the thumb twice). */
static int shape_degrees(int shape, int len, int octs, int *deg)
{
    int i, n = 0, top = shape == SHAPE_1OCT ? len : 2 * len;
    if (shape == SHAPE_RUN)
        top = octs * len;
    for (i = 0; i <= top; i++)
        deg[n++] = i;
    if (shape != SHAPE_2UP && shape != SHAPE_RUN)
        for (i = top - 1; i >= 1; i--)
            deg[n++] = i;
    return n;
}

static const int8_t DRILL_SEMI[NLETTER] = {0, 2, 4, 5, 7, 9, 11};

/* ------------------------------------------------------- the tones --- */
/* What a drill is made of (PLAN M3): a scale's degrees, or a chord's tones. Everything downstream - the shapes, the
 * octave's placement, the two staves, the fingers, the judge - asks tone_note() and never knows which it got. */
enum { TONE_SCALE, TONE_CHORD };

static int tone_len(int kind, int id)
{
    return kind == TONE_CHORD ? chord_len(id) : scale_len(id);
}

/* the note of a degree index: the scale's degree, its letters and octave added. `down` is 1 for the steps of the way
 * back: a melodic minor's climb raises the sixth and seventh and its descent is the natural minor, so the same degree
 * index is a semitone lower on the way down (the letters do not move: D# down to D, E# down to E). scale_note() owns
 * the letter and accidental, including the single-accidental respelling of a synthetic degree. */
static int scale_tone(int scale, const note_t *tonic, int di, int down, note_t *out)
{
    int len = scale_len(scale), oct = di / len, d = di % len;
    if (down && scale == SCALE_MINOR_MELODIC)
        scale = SCALE_MINOR_NATURAL;              /* (the same letters, the natural sixth and seventh) */
    if (scale_note(tonic, scale, d, out) != 0)
        return -1;
    out->octave = (int8_t)(out->octave + oct);
    return 0;
}

/* the note of a triad's or seventh's tone index: the chord's own spelling, an octave up every chord_len of them */
static int chord_tone(int chord, const note_t *root, int di, note_t *out)
{
    int len = chord_len(chord);
    if (chord_note(root, chord, di % len, out) != 0)
        return -1;
    out->octave = (int8_t)(out->octave + di / len);
    return 0;
}

/* The exercise's tone at this index. `pos` is the position (PLAN M3.5): where the run starts - the root for the root
 * position, then the third, the fifth and the seventh - so the group's first tone is the chord's pos-th and every
 * chord_len of them an octave up. A scale has one position, 0. */
static int tone_note(int kind, int id, int pos, const note_t *base, int di, int down, note_t *out)
{
    return kind == TONE_CHORD ? chord_tone(id, base, di + pos, out) : scale_tone(id, base, di, down, out);
}

/* the exercise at this octave: its lowest and highest MIDI note */
static int range_at(int kind, int id, int pos, const note_t *base, const int *deg, int n, int oct, int *lo, int *hi)
{
    note_t t = *base;
    int i, l = 999, h = -999;
    t.octave = (int8_t)oct;
    for (i = 0; i < n; i++) {
        note_t note;
        if (tone_note(kind, id, pos, &t, deg[i], 0, &note) != 0)
            return -1;
        if (music_midi(&note) < l) l = music_midi(&note);
        if (music_midi(&note) > h) h = music_midi(&note);
    }
    *lo = l;
    *hi = h;
    return 0;
}

static int ledgers_at(int kind, int id, int pos, const note_t *base, const int *deg, int n, int oct, int clef)
{
    note_t t = *base;
    int i, worst = 0;
    t.octave = (int8_t)oct;
    for (i = 0; i < n; i++) {
        note_t note;
        int led;
        if (tone_note(kind, id, pos, &t, deg[i], 0, &note) != 0)
            return -1;
        led = music_ledger(music_step(&note, clef));
        if (led > MUSIC_LEDGER_MAX)
            return -1;
        if (led > worst)
            worst = led;
    }
    return worst;
}

/* The ledgers a period needs when it is written across the two staves, the way a score writes a part through the
 * middle of the grand staff: below middle C on the bass staff, from it up on the treble (decision 51). -1 when a note
 * does not fit its own staff, 0 for a period that needs no ledger line at all. */
static int split_ledgers(int kind, int id, int pos, const note_t *base, const int *deg, int n, int oct)
{
    note_t t = *base;
    int i, worst = 0;
    t.octave = (int8_t)oct;
    for (i = 0; i < n; i++) {
        note_t note;
        int led;
        if (tone_note(kind, id, pos, &t, deg[i], 0, &note) != 0)
            return -1;
        led = music_ledger(music_step(&note, music_midi(&note) >= 60 ? CLEF_TREBLE : CLEF_BASS));
        if (led > MUSIC_LEDGER_MAX)
            return -1;
        if (led > worst)
            worst = led;
    }
    return worst;
}

/* The two staff positions are the frame, always: the upper slot and the lower slot, 24 px apart. What the register
 * does: C4's exercise sits on the upper staff (treble clef above, bass below, as the base picture); C3's on the lower
 * (bass); low enough (C2), the bass clef moves up to the upper slot and the lower half is the room for its ledger
 * lines; high enough (C5 and above), the treble clef moves down to the lower slot and the upper half is the room. The
 * hand is not part of this: it is the fingering.
 *
 * The placement with the fewest ledger lines takes the period, and a single staff takes it on a tie (one line in one
 * clef reads better than a line that changes staff). The two staves are one system, so a period that straddles middle
 * C is also tried across them - below it on the bass, from it up on the treble - and taken when that costs less ink
 * than hanging it under one clef: G major's one octave is G3..G4, whose G3 is drawn under the treble staff's second
 * ledger line while the bass staff, drawn and empty, would carry G3 A3 B3 with no ledger line at all and only C4 with
 * one (the owner, 2026-11-18: "why not write it on the bass staff, which has nothing in it at all?"). */
static int place(int kind, int id, int pos, const note_t *base, const int *deg, int n, int oct, int *staves, int *staff,
                 int *clef, int *split, int *lo, int *hi)
{
    int a, b, c;
    *staves = 2;
    *split = 0;
    *staff = 0;
    *clef = CLEF_TREBLE;
    if (range_at(kind, id, pos, base, deg, n, oct, lo, hi) != 0)
        return -1;
    a = ledgers_at(kind, id, pos, base, deg, n, oct, CLEF_TREBLE);
    b = ledgers_at(kind, id, pos, base, deg, n, oct, CLEF_BASS);
    c = split_ledgers(kind, id, pos, base, deg, n, oct);
    if (a < 0)
        a = 99;                               /* (99: this placement does not hold the period) */
    if (b < 0)
        b = 99;
    if (c < 0)
        c = 99;
    if (a <= b && a <= c && a < 99) {
        *staff = 0;
        *clef = CLEF_TREBLE;
    } else if (b <= c && b < 99) {
        *staff = 1;
        *clef = CLEF_BASS;
    } else if (c < 99) {
        *split = 1;
    } else {
        return -1;                            /* no placement holds it: NOT ENOUGH ROOM */
    }
    return 0;
}

/* A run that crosses middle C is written on both staves - below middle C on the bass, from it up on the treble -
 * so the check the split case needs is per note, against its own staff's clef. */
static int split_fits(int kind, int id, int pos, const note_t *base, const int *deg, int n, int oct)
{
    note_t t = *base;
    int i;
    t.octave = (int8_t)oct;
    for (i = 0; i < n; i++) {
        note_t note;
        int st;
        if (tone_note(kind, id, pos, &t, deg[i], 0, &note) != 0)
            return 0;
        st = music_midi(&note) >= 60 ? 0 : 1;
        if (!music_fits(music_step(&note, st ? CLEF_BASS : CLEF_TREBLE)))
            return 0;
    }
    return 1;
}

/* the sequence at this octave and where it goes on the frame: 0 = it fits (a run-up tries the octaves its climb
 * can span, from four down) */
static int build_at(int kind, int id, int pos, const note_t *base, int shape, int len, int oct, int *deg, int *n,
                    int *staves, int *staff, int *clef, int *split, int *lo, int *hi)
{
    if (oct < 0 || oct > 8)
        return -1;
    if (shape == SHAPE_RUN) {                        /* the climb: as many octaves as the frame holds */
        int octs, ok = 0;
        for (octs = 4; octs >= 1 && !ok; octs--) {
            *n = shape_degrees(SHAPE_RUN, len, octs, deg);
            if (*n > SCORE_STEPS_MAX || range_at(kind, id, pos, base, deg, *n, oct, lo, hi) != 0)
                continue;
            if (*hi > 84)                            /* C6 is the top the frame holds */
                continue;
            if (place(kind, id, pos, base, deg, *n, oct, staves, staff, clef, split, lo, hi) == 0
                && (!*split || split_fits(kind, id, pos, base, deg, *n, oct)))
                ok = 1;
        }
        return ok ? 0 : -1;
    }
    *n = shape_degrees(shape, len, 0, deg);
    if (*n > SCORE_STEPS_MAX)
        return -1;
    if (place(kind, id, pos, base, deg, *n, oct, staves, staff, clef, split, lo, hi) != 0)
        return -1;
    return !*split || split_fits(kind, id, pos, base, deg, *n, oct) ? 0 : -1;
}

/* The FM-1's keys follow the exercise, their pitch classes kept - key k sounds F3 + 12*ko + k - and `wide` says
 * whether a note of it is past the 27 keys the panel has (the footer then says NEEDS PIANO; the drill still draws and
 * judges it for a piano of one's own). A chord counts note by note: a triad whose top is off the keys is as wide as a
 * scale that climbs off them. */
static void keys_follow(drill_t *d, int lo, int hi)
{
    int i, j;
    d->ko = 0;
    for (i = 0; i <= 6; i++) {
        int ko = (i + 1) / 2 * (i & 1 ? -1 : 1);       /* 0, -1, 1, -2, 2, -3, 3 */
        if (lo >= 53 + 12 * ko && hi <= 79 + 12 * ko) {
            d->ko = (int8_t)ko;
            break;
        }
    }
    if (lo < 53 + 12 * d->ko)
        d->ko = (int8_t)((lo - 53 >= 0) ? (lo - 53) / 12 : -((53 - lo + 11) / 12));
    d->wide = 0;
    if (d->set.kind == DRILL_FLOW) {
        if (drill_note_key(lo, d->ko) < 0 || drill_note_key(hi, d->ko) < 0)
            d->wide = 1;
        return;
    }
    for (i = 0; i < d->n; i++)
        for (j = 0; j < d->score.step[i].count; j++)
            if (drill_note_key(music_midi(&d->score.step[i].note[j]), d->ko) < 0)
                d->wide = 1;
}

/* The third family (PLAN M5): a progression's period in a key - the chords its numerals name, in the pattern K2 stands
 * on. The score is the left hand's alone, so every step is on the lower staff, and the voicing rule has already put
 * every note inside that staff's room (prog.c).
 *
 * The register is the drill's, not the player's: a period whose notes do not fit the FM-1's 27 keys (a minor key's
 * broken tenths are the widest) is placed an octave lower or higher, and the first that fits both the staff and the
 * keys is the one drawn. A period that fits neither is still built (the footer says NEEDS PIANO): the drill judges it
 * for a piano of one's own. */
/* The reader's words are added to `name` one part at a time, and a part that would run past the buffer is cut: the
 * eight-bar progressions' numerals are the longest name this table makes, and a name that overran `name` wrote into the
 * HUD's three parts - the canon read "IVV MAJOR" because its name was 26 bytes in a 24-byte buffer (0.5.13). */
static void nm_add(char *b, int *k, const char *s)
{
    while (*s && *k < (int)sizeof(((drill_t *)0)->name) - 1)
        b[(*k)++] = *s++;
    b[*k] = 0;
}

static int build_prog(drill_t *d)
{
    int minor = prog_minor(d->set.prog, &d->set.mine), i, j, k = 0, lo = 999, hi = -999;
    const note_t *tonic = drill_root(minor ? SCALE_MINOR_NATURAL : SCALE_MAJOR, d->set.root);
    const char *p;
    char nm[8];
    d->set.shape = (uint8_t)(d->set.shape % NPATTERNS);   /* K2's axis is a pattern here, whatever a scale left it */
    if (prog_score(d->set.prog, d->set.shape, tonic, d->set.oct, &d->set.mine, &d->score) != 0)
        return -1;
    d->n = d->score.count;
    for (i = 0; i < d->n; i++)
        for (j = 0; j < d->score.step[i].count; j++) {
            int m = music_midi(&d->score.step[i].note[j]);
            if (m < lo) lo = m;
            if (m > hi) hi = m;
        }
    keys_follow(d, lo, hi);
    d->score.name = d->name;
    music_name(tonic, nm);
    for (i = 0; nm[i] && nm[i + 1]; i++)              /* the key's name alone: "C", "F#", "Bb" (no octave) */
        d->nroot[i] = nm[i];
    d->nroot[i] = 0;
    for (p = minor ? "MINOR" : "MAJOR", i = 0; *p; p++)
        d->nscale[i++] = *p;
    d->nscale[i] = 0;
    d->nhand[0] = 0;                                   /* one hand, and it is the left: the HUD needs no word for it */
    nm_add(d->name, &k, d->nroot);
    nm_add(d->name, &k, " ");
    nm_add(d->name, &k, d->nscale);
    for (i = 0; i < d->score.bars; i++) {              /* the progression, as the numerals read it */
        nm_add(d->name, &k, " ");
        nm_add(d->name, &k, d->score.bar_roman[i]);
    }
    return 0;
}

static int build_flow(drill_t *d)
{
    int lo = 0, hi = 0, i, j = 0, omin = 0, omax = 0;
    const note_t *base = drill_root(d->set.scale, d->set.root);
    const char *p;
    char t[8];
    int8_t sig = 0;
    uint32_t seed = d->flow_seed ? d->flow_seed
        : (0xA5A55A5Au ^ (uint32_t)(d->set.root * 131 + d->set.scale * 17 + d->set.flow_pat * 31));
    flow_oct_bounds(d->set.scale, d->set.root, d->set.flow_pat, d->set.hand, d->set.flow_span, &omin, &omax);
    if (d->set.oct < omin) d->set.oct = (int8_t)omin;
    if (d->set.oct > omax) d->set.oct = (int8_t)omax;
    zero(&d->score, sizeof d->score);
    if (flow_init(&d->flow, d->set.scale, d->set.root, d->set.flow_pat, d->set.hand,
                  d->set.oct, d->set.flow_span, seed, &sig, &lo, &hi) != 0)
        return -1;
    d->score.name = d->name;
    d->score.sig = sig;
    d->score.staves = 2;
    d->score.clef[0] = CLEF_TREBLE;
    d->score.clef[1] = CLEF_BASS;
    d->score.slots = SCORE_STEPS_MAX;
    d->score.bar_slots = 0;
    d->score.count = SCORE_STEPS_MAX;
    d->score.ring = 0;
    d->score.stream = 1;
    d->score.stream_head = 0;
    for (i = 0; i < SCORE_STEPS_MAX; i++)
        flow_fill_step(&d->flow, &d->score.step[i], (uint8_t)i);
    d->n = SCORE_STEPS_MAX;
    keys_follow(d, lo, hi);
    music_name(base, t);
    for (i = 0; t[i] && t[i + 1]; i++)
        d->nroot[i] = t[i];
    d->nroot[i] = 0;
    for (p = drill_scale_name(d->set.scale), i = 0; *p; p++)
        d->nscale[i++] = *p;
    d->nscale[i] = 0;
    d->nhand[0] = d->set.hand == HAND_RH ? 'R' : 'L';
    d->nhand[1] = 'H';
    d->nhand[2] = 0;
    nm_add(d->name, &j, d->nroot);
    nm_add(d->name, &j, " ");
    nm_add(d->name, &j, d->nscale);
    nm_add(d->name, &j, " ");
    nm_add(d->name, &j, flow_pat_name(d->set.flow_pat));
    nm_add(d->name, &j, " ");
    nm_add(d->name, &j, d->nhand);
    return 0;
}

int drill_build(drill_t *d)
{
    int arp = d->set.kind == DRILL_ARPS;
    int kind = arp ? TONE_CHORD : TONE_SCALE;
    int id = arp ? d->set.chord : d->set.scale;
    int pos = arp ? d->set.pos % chord_len(d->set.chord) : 0;   /* the position: 0 the root, then the inversions */
    const note_t *base = arp ? drill_chord_root(d->set.chord, d->set.root) : drill_root(d->set.scale, d->set.root);
    int len = tone_len(kind, id), deg[SCORE_STEPS_MAX], n = 0;
    int oct, best = 3, best0 = 3, bestd = 999, lo = 0, hi = 0, i;
    int staves = 2, staff = 0, clef = CLEF_TREBLE, split = 0;
    if (d->set.kind == DRILL_PROGS)
        return build_prog(d);
    if (d->set.kind == DRILL_FLOW)
        return build_flow(d);
    if (arp && d->set.shape > SHAPE_2OCT)
        return -1;                                   /* an arpeggio ends on its root: 2 UP and RUN UP have no meaning */
    d->set.pos = (uint8_t)pos;                       /* a chord change can leave a position behind: land on 0 */
    for (oct = 2; oct <= 6; oct++) {                 /* the tonic nearest middle C */
        note_t t = *base;
        int dd;
        t.octave = (int8_t)oct;
        dd = music_midi(&t) - 60;
        if (dd < 0)
            dd = -dd;
        if (dd < bestd) {
            bestd = dd;
            best = oct;
        }
    }
    best0 = best;                                    /* the tonic nearest middle C */
    if (arp) {
        /* An arpeggio is placed where the frame holds it: the tonic nearest middle C first, then the octaves below it,
         * because a high position (a seventh's third inversion starts a seventh above the tonic) and a two-octave run
         * need the room, and a player asked for the exercise, not for an octave. OCT- / OCT+ still move it. */
        int o, ok = 0;
        for (o = 0; o >= -2 && !ok; o--) {
            best = best0 + d->set.oct + o;
            ok = build_at(kind, id, pos, base, d->set.shape, len, best, deg, &n, &staves, &staff, &clef, &split,
                          &lo, &hi) == 0;
        }
        if (!ok)
            return -1;
    } else {
        best = best0 + d->set.oct;                   /* OCT-/OCT+ from the tonic nearest middle C */
        if (build_at(kind, id, pos, base, d->set.shape, len, best, deg, &n, &staves, &staff, &clef, &split,
                     &lo, &hi) != 0)
            return -1;
    }
    zero(&d->score, sizeof d->score);
    d->score.name = d->name;
    /* the signature of the key this exercise is spelled in (Eb minor: six flats, not six sharps - decision 33; a
     * church mode: its parent major's, so the natural mode needs no written accidental) */
    d->score.sig = (int8_t)(arp ? ((d->set.chord == CHORD_MINOR || d->set.chord == CHORD_MIN7)
                                  ? key_signature_minor(base) : key_signature_of(base))
                                : key_signature_scale(base, d->set.scale));
    d->score.staves = (uint8_t)staves;
    if (split) {                                      /* the grand staff: treble above, bass below */
        d->score.clef[0] = CLEF_TREBLE;
        d->score.clef[1] = CLEF_BASS;
    } else {
        d->score.clef[0] = (uint8_t)(staff == 0 ? clef : CLEF_TREBLE);   /* the base picture where the staff is spare */
        d->score.clef[1] = (uint8_t)(staff == 1 ? clef : CLEF_BASS);
    }
    d->score.slots = (uint8_t)n;
    d->score.bar_slots = 0;                            /* a scale has no bars, and neither has an arpeggio */
    d->score.count = (uint8_t)n;
    /* A drill never ends (the owner: PLAY should play until STOP). The period is the whole exercise, and the staff
     * draws it again and again, so the score reads as one unbroken line: a one- or two-octave shape turns at its top
     * tonic once and comes back only to the second degree, so the bottom tonic is struck once too - on the far side of
     * the seam, as the period's first note - and a climb turns back to the bottom when its period is done. */
    d->score.ring = 1;
    {
        note_t t = *base;
        const uint8_t *fing = 0, *tail = 0;
        uint8_t tail_buf[6];
        int f_cross = 0, f_top = 0, pc0 = drill_root_pc_of(&d->set), top = 0;
        if (arp) {                                     /* the printed arpeggio chart, right or left hand */
            const uint8_t *row;
            if (pos)                                   /* an inverted position: one chart per quality */
                row = (d->set.hand == HAND_RH ? ARP_INV_R : ARP_INV_L)[d->set.chord][pos];
            else                                       /* the root position: the chart of this key */
                row = (d->set.hand == HAND_RH ? ARP_R : ARP_L)[d->set.chord % NCHORDS][pc0];
            if (row[0]) {
                fing = row;
                f_cross = row[4];                      /* a black-key chart carries its own octave finger */
                f_top = row[5];
            }
        } else if (d->set.scale <= SCALE_MINOR_MELODIC) {   /* the printed chart of this key and mode, right or left
                                                            * hand: only the scales that have a printed chart carry
                                                            * digits, never the pentatonics or the church modes */
            int mode = d->set.scale == SCALE_MINOR_MELODIC ? 2 : minor_scale(d->set.scale) ? 1 : 0;
            const uint8_t *row = d->set.hand == HAND_RH ? FING_R[mode][pc0] : FING_L[mode][pc0];
            fing = row;
            fing_oct(mode, pc0, d->set.hand, row, &f_cross, &f_top);   /* the octave note's two digits */
            fing_tail(f_cross, row, tail_buf);                        /* and the second octave's degrees */
            tail = tail_buf;
        }
        for (i = 0; i < n; i++)                        /* the top of the climb: its note ends the exercise */
            if (deg[i] > top)
                top = deg[i];
        t.octave = (int8_t)best;
        for (i = 0; i < n; i++) {
            step_t *s = &d->score.step[i];
            s->staff = (uint8_t)staff;
            /* the chart for the tones; an octave note is either the top of the climb or a crossing inside a longer
             * run, and both take the two digits the chart above gives them (f_cross, f_top); the drill's own rule -
             * the little finger up, the thumb down - is left for a chart that names neither, which is a chart no key
             * of this table gives, so a scale never reaches it */
            if (!fing)
                s->finger[0] = 0;
            else if (deg[i] % len == 0 && deg[i] != 0)
                s->finger[0] = deg[i] == top ? (uint8_t)(f_top ? f_top : (d->set.hand == HAND_RH ? 5 : 1))
                                             : (uint8_t)(f_cross ? f_cross : (d->set.hand == HAND_RH ? fing[0] : 1));
            else if (deg[i] < len || !tail)
                s->finger[0] = fing[deg[i] % len];
            else                                       /* the second octave on: the chart's own continuation */
                s->finger[0] = tail[deg[i] % len - 1];
            s->slot = (uint8_t)i;
            s->dur = 1;
            s->count = 1;
            s->tie = 0;
            s->mark = 0;
            if (tone_note(kind, id, pos, &t, deg[i], i > top, &s->note[0]) != 0)
                return -1;
            if (split) {                               /* below middle C on the bass staff, from it on the treble */
                int st = music_midi(&s->note[0]) >= 60 ? 0 : 1;
                s->staff = (uint8_t)st;
                if (!music_fits(music_step(&s->note[0], d->score.clef[st])))
                    return -1;
            }
            step_fill(s, 0);
        }
    }
    d->n = (uint8_t)n;
    keys_follow(d, lo, hi);
    {
        char t[8];
        const char *p;
        int j = 0;
        note_t r = *base;
        music_name(&r, t);
        for (i = 0; t[i] && t[i + 1]; i++)             /* the note's name alone: "C", "F#", "Bb" (no octave) */
            d->nroot[i] = t[i];
        d->nroot[i] = 0;
        if (arp) {                                     /* "MAJ7 ARP": the chord and what it is being played as */
            for (p = chord_name(d->set.chord), i = 0; *p; p++)
                d->nscale[i++] = *p;
            d->nscale[i++] = ' ';
            d->nscale[i++] = 'A';
            d->nscale[i++] = 'R';
            d->nscale[i++] = 'P';
        } else {
            for (p = drill_scale_name(d->set.scale), i = 0; *p; p++)
                d->nscale[i++] = *p;
        }
        d->nscale[i] = 0;
        d->nhand[0] = d->set.hand == HAND_RH ? 'R' : 'L';
        d->nhand[1] = 'H';
        d->nhand[2] = 0;
        nm_add(d->name, &j, d->nroot);
        nm_add(d->name, &j, " ");
        nm_add(d->name, &j, d->nscale);
        if (pos) {                                     /* "1ST": the position, where it is not the root's */
            nm_add(d->name, &j, " ");
            nm_add(d->name, &j, drill_pos_name(pos));
        }
        nm_add(d->name, &j, " ");
        nm_add(d->name, &j, d->nhand);
    }
    return 0;
}

/* One bit per MIDI note, 0..127: the FM-1's own keys are judged by the note rather than the pitch class (its 27 keys
 * carry two of each class), and a note outside those 27 keys is still a note - an external keyboard's, a low register
 * after OCT-, a chord's. A mask that silently dropped them would let a step pass with nothing played (the M3 review's
 * finding: the old `midi - 53` dropped everything below F3). */
static void nm_zero(uint32_t *m)
{
    int i;
    for (i = 0; i < DRILL_NM; i++)
        m[i] = 0;
}

static void nm_set(uint32_t *m, int midi)
{
    if (midi >= 0 && midi < 128)
        m[midi >> 5] |= 1u << (midi & 31);
}

static void nm_clr(uint32_t *m, int midi)
{
    if (midi >= 0 && midi < 128)
        m[midi >> 5] &= ~(1u << (midi & 31));
}

/* The pitch-class masks are derived from the note masks, never cleared bit by bit: the panel's 27 keys carry two of
 * every class, so letting one octave's F go must not take the bit a still-held F an octave up owns (the keydex port:
 * a release used to clear the class whole, and step_met failed on the note the hand never left). */
static void held_recompute(drill_t *d)
{
    uint16_t held = 0;
    int midi;
    for (midi = 0; midi < 128; midi++)
        if (d->held_n[midi >> 5] & (1u << (midi & 31)))
            held |= (uint16_t)(1u << (midi % 12));
    d->held = held;
}

/* the same shape for the struck mask: the step the cursor leaves keeps nothing struck, and nothing else loses its
 * bit - a note struck early for the next step keeps its class even where the two steps share it across octaves
 * (a climb's seam: C6 into the next period's C4). */
static void struck_recompute(drill_t *d)
{
    uint16_t struck = 0;
    int midi;
    for (midi = 0; midi < 128; midi++)
        if (d->struck_n[midi >> 5] & (1u << (midi & 31)))
            struck |= (uint16_t)(1u << (midi % 12));
    d->struck = struck;
}

/* the step's notes as bits; a retriggered pitch only, for the part of §2 that must be struck again */
static void nm_step(uint32_t *out, const step_t *s, int only_retrigger)
{
    int i;
    nm_zero(out);
    for (i = 0; i < s->count; i++) {
        int pc = step_pitch_class(&s->note[i]);
        if (!only_retrigger || step_retriggered(s, pc))
            nm_set(out, music_midi(&s->note[i]));
    }
}

/* §2's condition, in one place: every pitch of the step held, and every pitch it names in its retrigger mask struck */
static int step_met(const drill_t *d, const step_t *s)
{
    uint32_t want[DRILL_NM], again[DRILL_NM];
    int i, ok = 1;
    if (!drill_exact_pitch(&d->set))
        return (d->held & s->pitch_set) == s->pitch_set && (d->struck & s->retrigger) == s->retrigger;
    nm_step(want, s, 0);
    nm_step(again, s, 1);
    for (i = 0; i < DRILL_NM; i++)
        if ((d->held_n[i] & want[i]) != want[i] || (d->struck_n[i] & again[i]) != again[i])
            ok = 0;
    return ok;
}

/* A progression's *chord* is a bar of music, so it waits for its bar: the queue has to arrive at it before the chord
 * can be taken (else four chords played in a breath would all go green while the score was still travelling). A
 * progression's broken figure (BROKEN 1, BROKEN 2) is one note a beat, and a scale's step keeps M2's rule - the playing
 * is the clock - so those are taken as they come, and the queue follows. Gating them on the queue's arrival (as this
 * did) dropped every note played inside the second the queue was travelling, and marked the *next* figure's note, which
 * a player reaches well before the queue settles, red. The metronome's window is the clock when it is on. */
static int step_may_go(const drill_t *d)
{
    if (d->set.kind != DRILL_PROGS || d->set.metro)
        return 1;
    return d->set.shape % NPATTERNS != PAT_BLOCK || d->ready;
}

/* the metronome's window (no window: wait mode, everything counts) */
static int in_window(const drill_t *d, uint32_t now)
{
    if (!d->win_to)
        return 1;
    return (int32_t)(now - d->win_from) >= 0 && (int32_t)(d->win_to - now) >= 0;
}

/* the app's word: the queue stands at the step, so the step may be taken */
void drill_ready(drill_t *d, int on)
{
    d->ready = (uint8_t)(on ? 1 : 0);
}

void drill_restart(drill_t *d)
{
    int i;
    /* FLOW only: re-seed the generator, the published band and the reserve, so a restart cannot resume a stream
     * that never restarted - the window the slide left behind still carries the old stream's notes, and build_flow
     * publishes the seed's again (the restart stands on its own, as stream_head below does). */
    if (d->score.stream)
        (void)build_flow(d);
    d->pos = 0;
    d->held = d->struck = 0;
    nm_zero(d->held_n);
    nm_zero(d->struck_n);
    d->wrong = 0;
    d->wrong_pc = -1;
    d->flash_until = 0;
    d->ok_at = 0;
    d->done = 0;
    d->loop = 0;
    d->score.stream_head = 0;                      /* the stream's window starts at its first note again (build set it,
                                                   * but a restart must stand on its own, not on a build having run first) */
    d->ready = 1;                                  /* (a restart settles the queue on the first step) */
    d->win_from = d->win_to = 0;
    for (i = 0; i < d->n; i++) {
        d->score.step[i].mark = 0;
        d->score.step[i].mark_prev = 0;
    }
}

static int step_has(const drill_t *d, const step_t *s, int midi, int pc)
{
    int i;
    for (i = 0; i < s->count; i++) {
        int n = music_midi(&s->note[i]);
        if (drill_exact_pitch(&d->set) ? n == midi : ((n % 12) + 12) % 12 == pc)
            return 1;
    }
    return 0;
}

/* PLAN §2: a pitch of the next step played early is held, not an error. A ring's next step after the last is the
 * first of the next period (a scale of one or two octaves has already come back to its second degree there, so the
 * tonic the period begins on is the seam's single strike; a climb jumps back to the bottom): a note struck there early
 * is held for it, as anywhere else. */
static int wants_next(const drill_t *d, int midi, int pc)
{
    int next = d->pos + 1;
    if (next >= d->n) {
        if ((!d->score.ring && !d->score.stream) || !d->n)
            return 0;
        next = 0;
    }
    return step_has(d, &d->score.step[next], midi, pc);
}

/* the cursor on, one step: the step just played keeps nothing struck; the next step's notes, if they were struck
 * early, keep theirs, so a legato run is not swallowed (§2: a pitch played early satisfies the step it belongs to) */
static int advance_step(drill_t *d)
{
    const step_t *s = &d->score.step[d->pos];
    int i;
    for (i = 0; i < s->count; i++)
        nm_clr(d->struck_n, music_midi(&s->note[i]));
    struck_recompute(d);                              /* the step just played keeps nothing struck - and a note struck
                                                       * early for the next keeps its class, same octave or no */
    d->pos++;
    if (d->pos >= d->n) {
        if (d->score.stream) {                    /* sliding window: keep played marks untouched behind cursor */
            d->pos = 0;
            d->loop++;
        } else if (d->score.ring) {               /* the loop (PLAN M5): round again, and the period just played hands
                                                   * its marks to the copy behind the cursor before they are cleared, so
                                                   * a note played just before the seam keeps its green as it scrolls
                                                   * off (0.5.31: Mi and Re went white the instant the ring turned) */
            d->pos = 0;
            d->loop++;
            for (i = 0; i < d->n; i++) {
                d->score.step[i].mark_prev = d->score.step[i].mark;
                d->score.step[i].mark = 0;
            }
        } else {
            d->pos = d->n ? (uint8_t)(d->n - 1) : 0;
            d->done = 1;
        }
    }
    if (d->score.stream && d->n > 0) {
        uint32_t abs_pos = (uint32_t)drill_slot_abs(d);
        while (abs_pos > d->score.stream_head + 8u) {
            uint32_t old_idx = d->score.stream_head % (uint32_t)d->n;
            flow_fill_step(&d->flow, &d->score.step[old_idx], (uint8_t)old_idx);
            d->score.stream_head++;
        }
    }
    d->ok_at = 0;
    return 1;
}

/* Where the step at the cursor stands on the time axis. A ring's position keeps growing - period after period - so the
 * staff can draw the loop without a seam: its slots are the period's, drawn modulo it (PLAN M5). */
int drill_slot_abs(const drill_t *d)
{
    if (d->pos >= d->n)
        return 0;
    return (int)(d->loop * (uint32_t)d->score.slots) + d->score.step[d->pos].slot;
}

/* The bar the cursor is in: the score's own bar lines, or 0 where it has none (a scale). */
int drill_bar(const drill_t *d)
{
    if (!d->score.bar_slots || d->pos >= d->n)
        return 0;
    return d->score.step[d->pos].slot / d->score.bar_slots;
}

/* How long the step that was played keeps the cursor before the queue may move: a share of its own beat, so the green
 * is seen at a walking pace and cannot hold a fast one back. Without this the old flat 300 ms was a ceiling on the whole
 * drill - a note a step means 200 notes a minute at most, however far K3 was turned. Half the beat, never under 60 ms
 * (a frame's worth, and still longer than the strike itself) and never over the old 300. */
uint32_t drill_dwell(const drill_t *d)
{
    uint32_t beat = 60000u / DRILL_SPEED[d->set.speed];
    beat /= 2;
    return beat < 60u ? 60u : beat > 300u ? 300u : beat;
}

/* the step is taken: green, and the cursor moves - at once when the metronome keeps the row (there the queue must
 * reach the next note on the next click), after the green dwell in wait mode */
static int take_step(drill_t *d, step_t *s, uint32_t now)
{
    s->mark = 1;
    d->wrong = 0;
    if (d->set.metro)
        return advance_step(d) ? 2 : 1;
    d->ok_at = now + drill_dwell(d);                /* the note turns green, then the queue moves */
    return 2;
}

int drill_key(drill_t *d, int midi, int down, uint32_t now)
{
    int pc = ((midi % 12) + 12) % 12;
    step_t *s;
    if (d->done || d->pos >= d->n)
        return 0;
    s = &d->score.step[d->pos];
    if (!down) {
        nm_clr(d->held_n, midi);
        held_recompute(d);                            /* the mask follows the notes: a same-class key still down keeps its bit */
        if (pc == d->wrong_pc) {
            d->wrong = 0;
            d->wrong_pc = -1;
        }
        return 1;
    }
    d->held |= (uint16_t)(1u << pc);                   /* the key is down, wherever the beat stands */
    nm_set(d->held_n, midi);
    if (!step_has(d, s, midi, pc) && !wants_next(d, midi, pc)) {
        d->wrong = 1;
        d->wrong_pc = (int8_t)pc;
        d->flash_until = now + 400u;
        if (s->count < 2)                          /* a chord is built note by note: the ones held are green and the
                                                    * one still owed keeps the step's colour, so a wrong key holds the
                                                    * queue without painting the whole chord red (0.5.26). A single
                                                    * note has no such picture: its step turns red, as M2's judge
                                                    * always did. */
            s->mark = 2;
        return 1;
    }
    d->struck |= (uint16_t)(1u << pc);
    nm_set(d->struck_n, midi);
    if (!in_window(d, now))
        return 1;                                  /* early for the beat: held, and drill_tick takes it when the beat
                                                    * comes (a note must not be lost at the window's edge) */
    if (!step_may_go(d))
        return 1;                                  /* the bar has not come round yet: held, neither right nor wrong */
    if (step_met(d, s))
        return take_step(d, s, now);                /* the step is played */
    return 1;
}

int drill_tick(drill_t *d, uint32_t now)
{
    step_t *s;
    if (d->pos >= d->n)
        return 0;
    s = &d->score.step[d->pos];
    /* a note held while the beat arrives counts then: the window decides when, not the key's edge */
    if (!d->ok_at && s->mark != 1 && in_window(d, now) && step_may_go(d) && step_met(d, s))
        return take_step(d, s, now) ? 1 : 0;
    if (!d->ok_at || (int32_t)(now - d->ok_at) < 0)
        return 0;
    return advance_step(d);
}

#ifdef PLAT_HOST
#include <stdio.h>
#include <string.h>

/* PLAN M3's matrix: every chord, root, shape and hand built and looked at note by note - the pitches, the letters,
 * the fingers, the shape of the line - and the scale drill still what M2 left it. */
static int st_checks, st_fails;

static const char *st_case;              /* the case the matrix is on, for its messages */

static void st(int ok, const char *what)
{
    st_checks++;
    if (!ok) {
        st_fails++;
        if (st_case)
            printf("drill: FAIL %s: %s\n", st_case, what);
        else
            printf("drill: FAIL %s\n", what);
    }
}

static void set_case(drill_t *d, int kind, int type, int root, int shape, int hand)
{
    drill_defaults(&d->set);
    d->set.kind = (uint8_t)kind;
    if (kind == DRILL_ARPS)
        d->set.chord = (uint8_t)type;
    else
        d->set.scale = (uint8_t)type;
    d->set.root = (uint8_t)root;
    d->set.shape = (uint8_t)shape;
    d->set.hand = (uint8_t)hand;
}

/* the exercise's fingers as a string, a character a step ("0" where the score gives none) */
static void fing_str(const drill_t *d, char *b)
{
    int i;
    for (i = 0; i < d->n; i++)
        b[i] = d->score.step[i].finger[0] ? (char)('0' + d->score.step[i].finger[0]) : '0';
    b[d->n] = 0;
}

static void strf(const drill_t *d, const char *want, const char *what)
{
    char b[64];
    fing_str(d, b);
    if (strcmp(b, want))
        printf("drill: %s: %s, wanted %s\n", what, b, want);
    st(!strcmp(b, want), what);
}

static void the_chord_matrix(void)
{
    static const int SH[2] = {SHAPE_1OCT, SHAPE_2OCT};
    int chord, pos, root, hand, s, i;
    for (chord = 0; chord < NCHORDS; chord++)
      for (pos = 0; pos < chord_len(chord); pos++)
        for (root = 0; root < 12; root++)
            for (hand = 0; hand < NHANDS; hand++)
                for (s = 0; s < 2; s++) {
                    drill_t d;
                    int len = chord_len(chord), octs = SH[s] == SHAPE_1OCT ? 1 : 2, top = octs * len, built;
                    char what[64];
                    set_case(&d, DRILL_ARPS, chord, root, SH[s], hand);
                    d.set.pos = (uint8_t)pos;
                    snprintf(what, sizeof what, "%s root %d, %s, %s, %s", chord_name(chord), root,
                             drill_pos_name(pos), SH[s] == SHAPE_1OCT ? "one octave" : "two octaves",
                             hand == HAND_RH ? "right hand" : "left hand");
                    st_case = what;
                    built = drill_build(&d) == 0;
                    st(built, "builds: an arpeggio is placed where the frame holds it");
                    if (!built)
                        continue;
                    st(d.n == 2 * top, "the note count: up to the top and back to the second degree");
                    for (i = 1; i <= top; i++)
                        st(music_midi(&d.score.step[i].note[0]) > music_midi(&d.score.step[i - 1].note[0]),
                           "the line rises to the top");
                    for (i = top + 1; i < d.n; i++)
                        st(music_midi(&d.score.step[i].note[0]) < music_midi(&d.score.step[i - 1].note[0]),
                           "and comes back down");
                    /* the way down is the way up read back without its top note and without the root: the root is the
                     * period's first note, and the ring is what brings it round a second time (the seam's one strike) */
                    for (i = top + 1; i < d.n; i++)
                        st(music_midi(&d.score.step[i].note[0])
                           == music_midi(&d.score.step[2 * top - i].note[0]), "the same notes come back");
                    st(music_midi(&d.score.step[d.n - 1].note[0])
                       == music_midi(&d.score.step[1].note[0]), "the period stops on the run's second tone, not its first");
                    st(music_midi(&d.score.step[top].note[0])
                       == music_midi(&d.score.step[0].note[0]) + 12 * octs, "the top is the run's first tone, octaves up");
                    /* every step is a tone of the chord, spelled as the chord spells it, inside its staff */
                    {
                        int deg[2 * 8 + 1];
                        int nd = shape_degrees(SH[s], len, 0, deg);
                        st(nd == d.n, "the shape's degrees are the steps");
                        for (i = 0; i < d.n && i < nd; i++) {
                            note_t want;
                            int t = deg[i] + pos;
                            int ok = chord_note(drill_chord_root(chord, root), chord, t % len, &want) == 0;
                            const step_t *p = &d.score.step[i];
                            if (ok)
                                ok = music_midi(&want) % 12 == music_midi(&p->note[0]) % 12
                                     && want.letter == p->note[0].letter && want.acc == p->note[0].acc;
                            st(ok, "a chord tone's pitch and letter, note by note");
                            st(music_midi(&p->note[0]) == music_midi(&d.score.step[0].note[0])
                               + chord_semitones(chord, t % len) - chord_semitones(chord, pos) + 12 * (t / len),
                               "its pitch: the interval above the run's first tone, octaves and all");
                            st(music_fits(music_step(&p->note[0], d.score.clef[p->staff])),
                               "inside the staff and its two ledger lines");
                            st(p->count == 1 && p->tie == 0, "one note a step, no tie");
                            st(step_wants(p, step_pitch_class(&p->note[0])), "the step wants its own note");
                        }
                    }
                    /* the fingers: every row is printed now, so every note carries one */
                    for (i = 0; i < d.n; i++)
                        st(d.score.step[i].finger[0] >= 1 && d.score.step[i].finger[0] <= 5,
                           "a finger on every note");
                }
    st_case = 0;
}

static void the_arp_fingers(void)
{
    drill_t d;
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "123532", "C major triad, one octave, right hand: 1 2 3 5 and back");
    st(!strcmp(d.name, "C MAJOR ARP RH"), "its name");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_1OCT, HAND_LH);
    drill_build(&d);
    strf(&d, "542124", "C major triad, one octave, left hand: 5 4 2 1 and back");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_2OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "123123532132", "C major triad, two octaves, right hand: the charts' 1 2 3 + 1 2 3 + 5");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_2OCT, HAND_LH);
    drill_build(&d);
    strf(&d, "542142124124", "C major triad, two octaves, left hand: 5 4 2 + 1 4 2 + 1");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 2, SHAPE_1OCT, HAND_LH);
    drill_build(&d);
    strf(&d, "532123", "D major triad, left hand: the chart takes the third with 3");
    set_case(&d, DRILL_ARPS, CHORD_MINOR, 0, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "123532", "C minor triad: fingered as its major's position");
    /* the black-key charts: the octave taken by 4 (or 2), and that digit back at every octave */
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 1, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "212421", "Db major triad, one octave, right hand: 2 1 2 4 and back");
    st(!strcmp(d.name, "Db MAJOR ARP RH"), "a flat root's name");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 1, SHAPE_2OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "212412421421", "Db major triad, two octaves, right hand: 2 1 2 4 1 2 4");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 3, SHAPE_1OCT, HAND_LH);
    drill_build(&d);
    strf(&d, "314241", "Eb major triad, one octave, left hand: 3 1 4 2 and back");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 10, SHAPE_2OCT, HAND_LH);
    drill_build(&d);
    strf(&d, "321321312312", "Bb major triad, two octaves, left hand: 3 2 1 3, then 2 1 3");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 10, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "214241", "Bb major triad, one octave, right hand: 2 1 4 2 and back");
    /* the sevenths: one position on every root, the root's colour no part of it */
    set_case(&d, DRILL_ARPS, CHORD_DOM7, 0, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "12345432", "C dom7, right hand: 1 2 3 4 5");
    st(!strcmp(d.name, "C DOM7 ARP RH"), "a seventh's name");
    set_case(&d, DRILL_ARPS, CHORD_DOM7, 0, SHAPE_2OCT, HAND_LH);
    drill_build(&d);
    strf(&d, "5432143212341234", "C dom7, two octaves, left hand: 5 + 4 3 2 1 up, and back down");
    set_case(&d, DRILL_ARPS, CHORD_MAJ7, 0, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "12345432", "C maj7: the seventh's position, as its span asks");
    st(!strcmp(d.name, "C MAJ7 ARP RH"), "a major seventh's name");
    set_case(&d, DRILL_ARPS, CHORD_MAJ7, 1, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "12345432", "Db maj7, right hand: the same position on a black root");
    set_case(&d, DRILL_ARPS, CHORD_MIN7, 1, SHAPE_1OCT, HAND_LH);
    drill_build(&d);
    strf(&d, "54321234", "Db min7, left hand: 5 4 3 2 1 and back");
    st(!strcmp(d.name, "C# MIN7 ARP LH"), "a minor seventh's name, spelled as the minor key");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 6, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    st(!strcmp(d.name, "F# MAJOR ARP RH"), "a sharp root's name");
    strf(&d, "123532", "F# major triad, right hand: the printed white-key position");
    /* an arpeggio ends on its root: the two shapes that would not */
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_2UP, HAND_RH);
    st(drill_build(&d) != 0, "2 UP has no arpeggio");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_RUN, HAND_RH);
    st(drill_build(&d) != 0, "RUN UP has no arpeggio");
}

/* every row of the two charts is filled, and every digit is a finger */
static void the_arp_table(void)
{
    int chord, root, i;
    for (chord = 0; chord < NCHORDS; chord++)
        for (root = 0; root < 12; root++) {
            const uint8_t *r = ARP_R[chord][root], *l = ARP_L[chord][root];
            st(r[0] && l[0], "no root of any chord is left without its chart");
            for (i = 0; i < chord_len(chord); i++)
                st(r[i] >= 1 && r[i] <= 5 && l[i] >= 1 && l[i] <= 5, "a tone's finger");
            for (i = 4; i < 6; i++)                   /* the octave's two digits: the chart's, or the drill's rule */
                st(r[i] <= 5 && l[i] <= 5, "an octave's finger is a finger or a zero");
        }
}

/* K1 walks the keys the way a practice book does (PLAN 1.1 #26), not up the chromatic ladder */
static void the_key_order(void)
{
    static const int MAJOR_ORDER[12] = {0, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10, 5};
    static const int MINOR_ORDER[12] = {9, 4, 11, 6, 1, 2, 7, 0, 5, 10, 3, 8};
    drill_set_t s;
    int i;
    drill_defaults(&s);                            /* C major */
    for (i = 0; i < 12; i++) {
        st(s.root == MAJOR_ORDER[i], "a major key: C G D A E B F# Db Ab Eb Bb F");
        s.root = (uint8_t)drill_root_step(&s, 1);
    }
    st(s.root == 0, "and back to C after twelve");
    st(drill_root_step(&s, -1) == 5, "a notch back from C is F, the last of the circle");
    drill_defaults(&s);
    s.kind = DRILL_ARPS;                           /* an arpeggio's root is a pitch class, as a major key's */
    for (i = 0; i < 12; i++) {
        st(s.root == MAJOR_ORDER[i], "an arpeggio's root: the same order");
        s.root = (uint8_t)drill_root_step(&s, 1);
    }
    drill_defaults(&s);
    s.scale = SCALE_MINOR_NATURAL;                 /* a minor key counts from A */
    s.root = 9;                                    /* A: the minor circle's first key */
    for (i = 0; i < 12; i++) {
        st(s.root == MINOR_ORDER[i], "a minor key: A E B F# C# D G C F Bb Eb Ab");
        s.root = (uint8_t)drill_root_step(&s, 1);
    }
    st(s.root == 9, "and wraps to A");
    st(drill_root_step(&s, -1) == 8, "a notch back from A is Ab");
    /* the mode is SELECT's, the key is K1's: the six scales all stand on A */
    for (i = 0; i < NSCALES; i++) {
        drill_defaults(&s);
        s.root = 9;
        s.scale = (uint8_t)i;
        st(drill_root_pc_of(&s) == 9 && drill_root(s.scale, s.root)->letter == LETTER_A,
           "a change of scale keeps the key: A major, A minor, A harmonic minor, all of them");
    }
    drill_defaults(&s);
    s.scale = SCALE_PENTATONIC_MINOR;
    s.root = 9;
    st(drill_root_step(&s, 1) == 4, "the minor pentatonic keeps the minors' order: E after A");
}

/* the three positions (PLAN M3.5): the run starts on the chord's pos-th tone, its own chart fingers it, and the top
 * is that tone an octave up */
static void the_positions(void)
{
    drill_t d;
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_1OCT, HAND_RH);
    d.set.pos = 1;
    drill_build(&d);
    st(d.n == 6, "a first-inversion triad is six notes");
    st(music_midi(&d.score.step[0].note[0]) == 64 && music_midi(&d.score.step[3].note[0]) == 76,
       "it starts on E4 and turns round on E5");
    strf(&d, "124542", "C major, first inversion, right hand: 1 2 4 5 and back");
    st(!strcmp(d.name, "C MAJOR ARP 1ST RH"), "the first inversion's name");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_1OCT, HAND_LH);
    d.set.pos = 1;
    drill_build(&d);
    strf(&d, "542124", "C major, first inversion, left hand: 5 4 2 1 and back");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_1OCT, HAND_RH);
    d.set.pos = 2;
    drill_build(&d);
    strf(&d, "124542", "C major, second inversion, right hand: 1 2 4 5");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_1OCT, HAND_LH);
    d.set.pos = 2;
    drill_build(&d);
    strf(&d, "532123", "C major, second inversion, left hand: 5 3 2 1");
    set_case(&d, DRILL_ARPS, CHORD_DOM7, 0, SHAPE_1OCT, HAND_RH);
    d.set.pos = 3;
    drill_build(&d);
    strf(&d, "12345432", "C dom7, third inversion, right hand: the four-finger group, from Bb");
    st(!strcmp(d.name, "C DOM7 ARP 3RD RH"), "the third inversion's name");
    st(music_midi(&d.score.step[0].note[0]) == 70, "its first note is Bb4");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 1, SHAPE_2OCT, HAND_RH);     /* a black root keeps the inversion's chart */
    d.set.pos = 1;
    drill_build(&d);
    strf(&d, "124124542142", "Db major, first inversion, two octaves, right hand");
    /* the numbers of positions each chord has */
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_1OCT, HAND_RH);
    st(drill_pos_count(&d.set) == 3, "a triad has three positions");
    d.set.chord = CHORD_DOM7;
    st(drill_pos_count(&d.set) == 4, "a seventh has four");
    d.set.kind = DRILL_SCALES;
    st(drill_pos_count(&d.set) == 1, "a scale has one");
    /* a chord change keeps the position; a position the chord cannot hold lands on the root */
    set_case(&d, DRILL_ARPS, CHORD_DOM7, 0, SHAPE_1OCT, HAND_RH);
    d.set.pos = 3;
    drill_build(&d);
    st(d.set.pos == 3 && music_midi(&d.score.step[0].note[0]) == 70, "the third inversion stands");
    d.set.chord = CHORD_MAJOR;
    drill_build(&d);
    st(d.set.pos == 0, "a triad puts a seventh's third inversion back on the root");
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_1OCT, HAND_RH);
    d.set.pos = 2;
    drill_build(&d);
    d.set.kind = DRILL_SCALES;
    d.set.scale = SCALE_MAJOR;
    drill_build(&d);
    st(d.set.pos == 0 && !strcmp(d.name, "C MAJOR RH"), "a scale is the root position and says nothing of it");
}

/* The signature is the key's own, from its spelling (decision 33), and a natural scale never departs from it */
static void the_signatures(void)
{
    drill_t d;
    int r, i, bad = 0;
    for (i = 0; i < 2; i++)                        /* the major scale and the natural minor, every root */
        for (r = 0; r < 12; r++) {
            int k, off = 0;
            drill_defaults(&d.set);
            d.set.scale = (uint8_t)(i ? SCALE_MINOR_NATURAL : SCALE_MAJOR);
            d.set.root = (uint8_t)r;
            if (drill_build(&d) != 0)
                continue;
            for (k = 0; k < d.n; k++) {
                const note_t *n = &d.score.step[k].note[0];
                if (n->acc != key_implied(d.score.sig, n->letter))
                    off++;
            }
            st(off == 0, "a natural scale's notes are the key signature's, all of them");
            if (off)
                bad++;
        }
    st(bad == 0, "no natural scale needs a written accidental");
    /* the flat keys' signatures are flats, which the pitch-class form could not say */
    drill_defaults(&d.set); d.set.scale = SCALE_MINOR_NATURAL; d.set.root = 3;   /* Eb minor */
    drill_build(&d);
    st(d.score.sig == -6 && !strcmp(d.name, "Eb MINOR RH"), "Eb minor writes six flats");
    drill_defaults(&d.set); d.set.scale = SCALE_MINOR_NATURAL; d.set.root = 8;   /* Ab minor */
    drill_build(&d);
    st(d.score.sig == -7, "Ab minor writes seven flats");
    drill_defaults(&d.set); d.set.scale = SCALE_MAJOR; d.set.root = 1;          /* Db major */
    drill_build(&d);
    st(d.score.sig == -5, "Db major writes five flats");
    drill_defaults(&d.set); d.set.scale = SCALE_MAJOR; d.set.root = 6;          /* F# major */
    drill_build(&d);
    st(d.score.sig == 6, "F# major writes six sharps");
    /* a minor chord is spelled as the minor key of its pitch class, and takes that key's signature */
    set_case(&d, DRILL_ARPS, CHORD_MIN7, 1, SHAPE_1OCT, HAND_RH);               /* C# min7, not Db min7 */
    drill_build(&d);
    st(!strcmp(d.name, "C# MIN7 ARP RH") && d.score.sig == 4, "a min7 on pitch class 1 is C# minor's: four sharps");
    set_case(&d, DRILL_ARPS, CHORD_MINOR, 8, SHAPE_1OCT, HAND_RH);              /* G# minor, not Ab minor */
    drill_build(&d);
    st(!strcmp(d.name, "G# MINOR ARP RH") && d.score.sig == 5, "and on pitch class 8, G# minor's: five sharps");
}

/* the printed fingers of the scales: the seven white-key tonics, and nothing where no chart is in hand (decision 8) */
static void the_scale_fingers(void)
{
    drill_t d;
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 5, SHAPE_1OCT, HAND_RH);   /* F major */
    drill_build(&d);
    strf(&d, "12341234321432", "F major, right hand: the top note is 4, not 5");
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 0, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "12312345432132", "C major, right hand, unchanged");
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 0, SHAPE_2OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "1231234123123454321321432132", "C major, two octaves: the thumb at every octave, 5 at the top");
    set_case(&d, DRILL_SCALES, SCALE_MINOR_NATURAL, 9, SHAPE_1OCT, HAND_LH);   /* A minor */
    drill_build(&d);
    strf(&d, "54321321231234", "A minor, left hand: the same chart as its major");
    /* the black-key group: its own charts, a number on every note - F# major is the report that found it had none */
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 6, SHAPE_1OCT, HAND_RH);   /* F# major */
    drill_build(&d);
    strf(&d, "23412312132143", "F# major, right hand: 2 3 4 1 2 3 1 2 and back");
    st(!strcmp(d.name, "F# MAJOR RH"), "a sharp key's name");
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 6, SHAPE_2OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "2341231234123121321432132143", "F# major, two octaves: 2 at each octave, 2 at the top");
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 6, SHAPE_1OCT, HAND_LH);
    drill_build(&d);
    strf(&d, "43213212123123", "F#/Gb major, left hand: 4 3 2 1 3 2 1 2 - the teacher's top note on 2");
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 11, SHAPE_1OCT, HAND_LH);  /* B major */
    drill_build(&d);
    strf(&d, "43214321234123", "B major, left hand: 4 3 2 1 4 3 2 1 - the thumb on E and B, never on F#");
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 11, SHAPE_2OCT, HAND_LH);
    drill_build(&d);
    strf(&d, "4321432132143212341231234123", "B major, two octaves: the sheet's 4 3 2 1 4 3 2 1 3 2 1 4 3 2 1");
    set_case(&d, DRILL_SCALES, SCALE_MINOR_NATURAL, 11, SHAPE_1OCT, HAND_LH);  /* B minor */
    drill_build(&d);
    strf(&d, "43214321234123", "B minor, left hand: its major's left hand, as the books print it");
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 1, SHAPE_1OCT, HAND_RH);   /* Db major */
    drill_build(&d);
    strf(&d, "23123412143213", "Db major, right hand: the printed 2 3 1 2 3 4 1 2");
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 1, SHAPE_2OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "2312341231234121432132143213", "Db major, two octaves: 2 at each octave, as the chart prints it");
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 10, SHAPE_1OCT, HAND_RH);  /* Bb major */
    drill_build(&d);
    strf(&d, "21231234321321", "Bb major, right hand: the teacher's 2 1 2 3 1 2 3 4");
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 10, SHAPE_2OCT, HAND_RH);
    drill_build(&d);
    strf(&d, "2123123412312343213214321321", "Bb major, two octaves: 2 at the start, 4 at each octave");
    /* the mode is a dimension of the table: a minor key of a black-key tonic is not its major's row */
    set_case(&d, DRILL_SCALES, SCALE_MINOR_NATURAL, 1, SHAPE_1OCT, HAND_RH);   /* C# minor */
    drill_build(&d);
    strf(&d, "23123123213213", "C# minor, right hand: the teacher's 2 3 1 2 3 1 2 3");
    st(!strcmp(d.name, "C# MINOR RH"), "a minor key is spelled as the minor books spell it");
    set_case(&d, DRILL_SCALES, SCALE_MINOR_NATURAL, 10, SHAPE_1OCT, HAND_RH);  /* Bb minor */
    drill_build(&d);
    strf(&d, "21231234321321", "Bb minor, right hand: its major's 2 1 2 3 1 2 3 4, as the minor books print it");
    set_case(&d, DRILL_SCALES, SCALE_MINOR_NATURAL, 10, SHAPE_1OCT, HAND_LH);  /* Bb minor */
    drill_build(&d);
    strf(&d, "21321432341231", "Bb minor, left hand: 2 1 3 2 1 4 3 2, where Bb major's is 3 2 1 4 3 2 1 3");
    set_case(&d, DRILL_SCALES, SCALE_MINOR_NATURAL, 3, SHAPE_1OCT, HAND_LH);   /* Eb minor */
    drill_build(&d);
    strf(&d, "21432132312341", "Eb minor, left hand: 2 1 4 3 2 1 3 2");
    set_case(&d, DRILL_SCALES, SCALE_MINOR_HARMONIC, 6, SHAPE_1OCT, HAND_RH);  /* F# harmonic minor */
    drill_build(&d);
    strf(&d, "23123123213213", "F# harmonic minor: the natural minor's 2 3 1 2 3 1 2 3, as the teacher gives it");
    set_case(&d, DRILL_SCALES, SCALE_PENTATONIC_MAJOR, 0, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    st(d.score.step[0].finger[0] == 0, "a pentatonic scale still carries none");
}

/* every key and mode prints a chart, note by note, and no run asks one finger for two notes in a row - which is how a
 * chart that cannot carry on past its own octave gives itself away (PLAN 1.1 #34) */
static void the_scale_charts(void)
{
    static const int SH[4] = {SHAPE_1OCT, SHAPE_2OCT, SHAPE_2UP, SHAPE_RUN};
    int scale, root, hand, s, i;
    for (scale = 0; scale < SCALE_PENTATONIC_MAJOR; scale++)
        for (root = 0; root < 12; root++)
            for (hand = 0; hand < NHANDS; hand++)
                for (s = 0; s < 4; s++) {
                    drill_t d;
                    char what[64];
                    set_case(&d, DRILL_SCALES, scale, root, SH[s], hand);
                    snprintf(what, sizeof what, "%s %d, %s, %s", drill_scale_name(scale), root,
                             drill_shape_name(SH[s]), hand == HAND_RH ? "right hand" : "left hand");
                    st_case = what;
                    if (drill_build(&d) != 0) {          /* wider than the frame at oct 0: it still has to build
                                                          * where the register can hold it */
                        int o, ok = 0;
                        for (o = 1; o <= 2 && !ok; o++) {
                            d.set.oct = (int8_t)-o;
                            ok = drill_build(&d) == 0;
                            if (!ok) {
                                d.set.oct = (int8_t)o;
                                ok = drill_build(&d) == 0;
                            }
                        }
                        st(ok, "every key, mode, shape and hand has a register that holds it");
                        if (!ok)
                            continue;
                    }
                    for (i = 0; i < d.n; i++) {
                        st(d.score.step[i].finger[0] >= 1 && d.score.step[i].finger[0] <= 5,
                           "a finger on every note of every key");
                        if (i)
                            st(d.score.step[i].finger[0] != d.score.step[i - 1].finger[0],
                               "two notes in a row do not take one finger");
                    }
                }
    st_case = 0;
}

/* The two-octave charts as the fingering sheets print them, key by pitch class, the major then the minor of the same
 * tonic, right hand then left: the run from the tonic to the second octave's tonic, fifteen digits (Chad Twedt's
 * "Scale and Arpeggio Fingering Sheet", 2011; the Bellingham Music Teachers Association's chart agrees on every cell
 * that its sheet prints). This is the chart a player actually practises when the exercise climbs two octaves, so a row
 * of the table is only right if the run it derives is right - and the descent is the ascent read back without its top
 * note, which is what the books print too. */
static const char *const SHEET_R[3][12] = {
    {"123123412312345", "231234123123412", "123123412312345", "212341231234123",
     "123123412312345", "123412312341234", "234123123412312", "123123412312345",
     "231231234123123", "123123412312345", "212312341231234", "123123412312345"},
    {"123123412312345", "231231234123123", "123123412312345", "212341231234123",
     "123123412312345", "123412312341234", "231231234123123", "123123412312345",
     "231231234123123", "123123412312345", "212312341231234", "123123412312345"},
    {"123123412312345", "231234123123412", "123123412312345", "212341231234123",
     "123123412312345", "123412312341234", "231234123123412", "123123412312345",
     "231231234123123", "123123412312345", "212312341231234", "123123412312345"},
};
static const char *const SHEET_L[3][12] = {
    {"543213214321321", "321432132143213", "543213214321321", "321432132143213",
     "543213214321321", "543213214321321", "432132143213212", "543213214321321",
     "321432132143213", "543213214321321", "321432132143213", "432143213214321"},
    {"543213214321321", "321432132143213", "543213214321321", "214321321432132",
     "543213214321321", "543213214321321", "432132143213214", "543213214321321",
     "321432132143213", "543213214321321", "213214321321432", "432143213214321"},
    {"543213214321321", "321432132143213", "543213214321321", "214321321432132",
     "543213214321321", "543213214321321", "432132143213214", "543213214321321",
     "321432132143213", "543213214321321", "213214321321432", "432143213214321"},
};

static void the_two_octave_charts(void)
{
    drill_t d;
    char b[64], want[64];
    static const int SC[3] = {SCALE_MAJOR, SCALE_MINOR_NATURAL, SCALE_MINOR_MELODIC};
    int mode, pc, hand, i;
    for (mode = 0; mode < 3; mode++)
        for (pc = 0; pc < 12; pc++)
            for (hand = 0; hand < NHANDS; hand++) {
                const char *sheet = (hand == HAND_RH ? SHEET_R : SHEET_L)[mode][pc];
                char what[64];
                snprintf(what, sizeof what, "%s %d, %s, two octaves", drill_scale_name(SC[mode]), pc,
                         hand == HAND_RH ? "right hand" : "left hand");
                st_case = what;
                set_case(&d, DRILL_SCALES, SC[mode], pc, SHAPE_2OCT, hand);
                if (drill_build(&d) != 0) {             /* the same register search as the chart matrix */
                    int o, ok = 0;
                    for (o = 1; o <= 2 && !ok; o++) {
                        d.set.oct = (int8_t)-o;
                        ok = drill_build(&d) == 0;
                        if (!ok) {
                            d.set.oct = (int8_t)o;
                            ok = drill_build(&d) == 0;
                        }
                    }
                    st(ok, "every key, mode and hand has a register that holds two octaves");
                    if (!ok)
                        continue;
                }
                fing_str(&d, b);
                st(d.n == 28 && strlen(b) == 28, "fifteen notes up and thirteen back");
                for (i = 0; i < 15 && sheet[i]; i++)    /* the sheet's own run, note by note */
                    want[i] = sheet[i];
                want[15] = 0;
                st(!strncmp(b, want, 15), "the sheet's run up to the second octave's tonic");
                for (i = 0; i < 13; i++)                /* and back down: the ascent without its top, nor the tonic
                                                         * the seam will strike */
                    want[i] = b[13 - i];
                want[13] = 0;
                st(!strcmp(b + 15, want), "the same fingers back down");
            }
    st_case = 0;
}

/* The teacher's rule for every row (2026-11-17): "黑键都不能用拇指" - the thumb is never put on a black key. It holds
 * over the whole table, both shapes, every key and mode: a thumb on a sharp or flat is the mark of a chart read wrong. */
static void the_thumb_stays_on_the_white_keys(void)
{
    static const int SH[2] = {SHAPE_1OCT, SHAPE_2OCT};
    int scale, root, hand, s, i;
    for (scale = 0; scale < SCALE_PENTATONIC_MAJOR; scale++)
        for (root = 0; root < 12; root++)
            for (hand = 0; hand < NHANDS; hand++)
                for (s = 0; s < 2; s++) {
                    drill_t d;
                    char what[64];
                    set_case(&d, DRILL_SCALES, scale, root, SH[s], hand);
                    snprintf(what, sizeof what, "%s %d, %s, %s", drill_scale_name(scale), root,
                             drill_shape_name(SH[s]), hand == HAND_RH ? "right hand" : "left hand");
                    st_case = what;
                    if (drill_build(&d) != 0)
                        continue;
                    for (i = 0; i < d.n; i++) {
                        int pc = music_midi(&d.score.step[i].note[0]) % 12, k, white = 0;
                        for (k = 0; k < NLETTER; k++)     /* the seven white keys, by pitch class */
                            if (DRILL_SEMI[k] == pc)
                                white = 1;
                        /* the teacher's rule, with the one cell his own chart reads against it: G#/Ab minor's left
                         * hand ends its octave 4 3 2 1 3, so the seventh degree (F#/Gb) takes the thumb - his sheet,
                         * confirmed 2026-11-18, and a cell he may yet correct (a book that prints 3 2 1 3 2 1 4 3
                         * keeps the thumb on the white keys) */
                        if (d.score.step[i].finger[0] == 1)
                            st(white || ((scale == SCALE_MINOR_NATURAL || scale == SCALE_MINOR_MELODIC) && root == 8
                                         && hand == HAND_LH
                                         && music_midi(&d.score.step[i].note[0]) % 12 == 6),
                               "a thumb is on a white key");
                    }
                }
    st_case = 0;
}

/* A melodic minor climbs on its raised sixth and seventh and comes back on the natural ones (the teacher: "上行升高六七
 * 级，下行还原"), so the same degree index is two different keys in the two directions - and the chart of the climb
 * serves both, its digits read back on the way down. */
static void the_melodic_minors_climb(void)
{
    drill_t d;
    static const int UP[7] = {6, 8, 9, 11, 1, 3, 5}, DOWN[6] = {4, 2, 1, 11, 9, 8};
    int i;
    set_case(&d, DRILL_SCALES, SCALE_MINOR_MELODIC, 6, SHAPE_1OCT, HAND_RH);   /* F# melodic minor */
    drill_build(&d);
    st(!strcmp(d.name, "F# MEL MIN RH"), "a melodic minor's name");
    for (i = 0; i < 7; i++)
        st(music_midi(&d.score.step[i].note[0]) % 12 == UP[i], "the climb raises the sixth and the seventh");
    for (i = 0; i < 6; i++)                        /* down to the second degree: the tonic is the seam's */
        st(music_midi(&d.score.step[8 + i].note[0]) % 12 == DOWN[i], "and the way down is the natural minor");
    strf(&d, "23123412143213", "F# melodic minor: 2 3 1 2 3 4 1 2 up, the same fingers back");
    /* the lights carry both forms: the natural sixth and seventh and the raised pair */
    st(drill_tone_count(&d) == scale_len(SCALE_MINOR_MELODIC) + 2, "nine keys are the exercise's own");
    {
        int seen_d = 0, seen_ds = 0;
        for (i = 0; i < drill_tone_count(&d); i++) {
            if (drill_tone_pc(&d, i) == 2)
                seen_d = 1;
            if (drill_tone_pc(&d, i) == 3)
                seen_ds = 1;
        }
        st(seen_d && seen_ds, "both the natural D and the raised D# are lit");
    }
    /* a climb-only shape never plays the natural sixth and seventh, so they are not lit */
    set_case(&d, DRILL_SCALES, SCALE_MINOR_MELODIC, 6, SHAPE_RUN, HAND_RH);   /* F# melodic minor, the climb */
    drill_build(&d);
    st(drill_tone_count(&d) == scale_len(SCALE_MINOR_MELODIC), "a climb lights the raised seven only");
    {
        int seen_d = 0, seen_ds = 0;
        for (i = 0; i < drill_tone_count(&d); i++) {
            if (drill_tone_pc(&d, i) == 2)
                seen_d = 1;
            if (drill_tone_pc(&d, i) == 3)
                seen_ds = 1;
        }
        st(seen_ds && !seen_d, "the raised D# is lit and the natural D is not");
    }
    set_case(&d, DRILL_SCALES, SCALE_MINOR_MELODIC, 6, SHAPE_2UP, HAND_LH);   /* (and the other climb-only shape) */
    drill_build(&d);
    st(drill_tone_count(&d) == scale_len(SCALE_MINOR_MELODIC), "two up lights it the same way");
    set_case(&d, DRILL_SCALES, SCALE_MINOR_MELODIC, 1, SHAPE_1OCT, HAND_RH);   /* C# melodic minor */
    drill_build(&d);
    strf(&d, "23123412143213", "C# melodic minor: F# major's hand, as the climb's black keys ask");
}

/* The judge's edges (the M3 review's findings): a low register is still judged by note, a legato run is not swallowed
 * by the green dwell, and a note held while the beat arrives counts then. */
static void the_judge(void)
{
    drill_t d;
    int i, low = 0;

    /* every exercise of every register: the step at the cursor cannot be taken by the next step's note */
    for (i = 0; i < 2 * 12 * NSHAPES; i++) {
        int kind = (i / (12 * NSHAPES)) & 1, root = (i / NSHAPES) % 12, shape = i % NSHAPES;
        int o;
        for (o = 0; o >= -2; o--) {
            drill_defaults(&d.set);
            d.set.kind = (uint8_t)(kind ? DRILL_ARPS : DRILL_SCALES);
            d.set.root = (uint8_t)root;
            d.set.shape = (uint8_t)shape;
            d.set.oct = (int8_t)o;
            if (drill_build(&d) != 0 || d.n < 2)
                continue;
            drill_restart(&d);
            low++;
            drill_key(&d, music_midi(&d.score.step[1].note[0]), 1, 0);
            st(!step_met(&d, &d.score.step[0]), "the next step's note does not take the step before it");
            st(d.score.step[0].mark != 1, "and it is not marked played");
        }
    }
    st(low > 0, "the register sweep found exercises");

    /* legato: the next note struck during the green is not swallowed */
    drill_defaults(&d.set);
    d.set.scale = SCALE_MAJOR;
    drill_build(&d);
    drill_restart(&d);
    st(drill_key(&d, 60, 1, 0) == 2, "C4 takes the first step");
    st(drill_key(&d, 62, 1, 50) == 2, "and D4 struck 50 ms later is a chord tone of the second, early");
    drill_tick(&d, 400);
    st(d.pos == 1, "the queue moves once");
    st(step_met(&d, &d.score.step[1]), "and the second step is taken by the D still held - no re-strike");

    /* the metronome's window: a right note pressed early counts when the beat comes */
    drill_defaults(&d.set);
    d.set.scale = SCALE_MAJOR;
    drill_build(&d);
    drill_restart(&d);
    d.win_from = 1000;
    d.win_to = 1200;
    st(drill_key(&d, 60, 1, 900) == 1, "a note outside the window is held, not counted");
    st(d.score.step[0].mark == 0, "and nothing is marked");
    st(drill_tick(&d, 1100) == 1, "the beat arrives: the held note takes the step");
    st(d.score.step[0].mark == 1 && d.ok_at, "the step is green and the queue will move");
    drill_tick(&d, 1500);
    st(d.pos == 1 && d.done == 0, "and it moves");
}

/* the judge is the scale drill's, unchanged: a whole arpeggio played through, and the ring it comes round in */
static void the_arp_round(void)
{
    drill_t d;
    int i;
    set_case(&d, DRILL_ARPS, CHORD_MAJOR, 0, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    drill_restart(&d);
    st(d.n == 6 && !d.done, "a one-octave triad is six notes");
    st(d.score.ring == 1, "and its score is a ring");
    st(drill_key(&d, 62, 1, 0) == 1, "a wrong key is an error");   /* D4, not a tone of C major */
    st(d.score.step[0].mark == 2 && d.pos == 0, "and the step stays red at the cursor");
    drill_key(&d, 62, 0, 0);
    drill_restart(&d);
    for (i = 0; i < d.n; i++) {
        int midi = music_midi(&d.score.step[i].note[0]);
        st(drill_key(&d, midi, 1, 0) == 2, "every tone takes the step");
        drill_key(&d, midi, 0, 0);
        drill_tick(&d, 1000);
    }
    st(!d.done && d.pos == 0 && d.loop == 1, "the arpeggio's round wraps to its first note instead of ending");
    st(drill_slot_abs(&d) == d.n, "and the cursor's slot keeps growing, period after period");
}

/* A scale is a ring too (the owner: PLAY plays until STOP), and K3's ladder reaches the speed a hand is trained to */
static void the_scale_ring(void)
{
    static const int SH[4] = {SHAPE_1OCT, SHAPE_2OCT, SHAPE_2UP, SHAPE_RUN};
    drill_t d;
    int i, sh;
    for (sh = 0; sh < 4; sh++) {
        set_case(&d, DRILL_SCALES, SCALE_MAJOR, 0, SH[sh], HAND_RH);
        if (drill_build(&d) != 0)                   /* a shape the frame does not hold at this octave: nothing to read */
            continue;
        drill_restart(&d);
        st(d.score.ring == 1, "a scale's score is a ring");
        for (i = 0; i < d.n; i++) {
            int midi = music_midi(&d.score.step[i].note[0]);
            st(drill_key(&d, midi, 1, 0) == 2, "every degree takes its step");
            drill_key(&d, midi, 0, 0);
            drill_tick(&d, 1000);
        }
        st(!d.done && d.pos == 0 && d.loop == 1, "the last note wraps the scale to its first: it does not end");
        st(drill_slot_abs(&d) == d.n, "and the next period's first note is a period on");
    }
    for (i = 1; i < DRILL_SPEEDS; i++)
        st(DRILL_SPEED[i] > DRILL_SPEED[i - 1], "K3's ladder only climbs");
    st(DRILL_SPEED[5] == 120, "the books' sixth gear is still 120");
    st(DRILL_SPEED[DRILL_SPEEDS - 1] == 600, "and the top is 600 a minute: 150 in sixteenths, the training ceiling");
    /* the green dwell shrinks with the beat, so a fast step is not held back by the slow one's 300 ms */
    d.set.speed = 0;
    st(drill_dwell(&d) == 300, "at 60 the green keeps the old 300 ms");
    d.set.speed = (uint8_t)(DRILL_SPEEDS - 1);
    st(drill_dwell(&d) == 60, "at 600 it is a frame's worth, and the queue keeps up");
}

/* FLOW's restart stands on its own: it re-seeds the stream, so the notes behind the cursor are the seed's first
 * notes again and not the tail the slid window left there. (The app's SEL re-seeds with its own clock before it
 * rebuilds, so this contract lives here, where drill_restart is called directly - the host case flow-restart-reseed
 * gates on it through "expect selftest 0".) */
static void the_flow_restart(void)
{
    drill_t d, fresh;
    int i, k;
    for (k = 0; k < 2; k++) {
        drill_t *w = k ? &fresh : &d;
        drill_defaults(&w->set);
        w->set.kind = DRILL_FLOW;
        w->set.scale = SCALE_MAJOR;
        w->set.root = 0;
        w->set.hand = HAND_RH;
        w->set.oct = 0;
        w->set.flow_pat = FLOW_WANDER;
        w->set.flow_strict = 1;
        w->set.speed = (uint8_t)(DRILL_SPEEDS - 1);     /* the 60 ms dwell: the tick moves the queue within the step */
        w->flow_seed = 0x51DEu;
    }
    st(drill_build(&d) == 0 && drill_build(&fresh) == 0, "FLOW builds from its seed");
    drill_restart(&d);                                   /* (as everywhere: the restart settles the queue on the first step) */
    st(d.score.stream == 1 && d.score.stream_head == 0, "the stream starts at its head");
    /* play the window forward: past eight steps the slide refills the steps behind the cursor with the stream's
     * next notes, and the seed's first notes are gone from the score */
    for (i = 0; i < 12; i++) {
        int midi = music_midi(&d.score.step[d.pos].note[0]);
        st(drill_key(&d, midi, 1, 1000u + (uint32_t)i * 200u) != 0, "the step's own note takes it");
        drill_key(&d, midi, 0, 1000u + (uint32_t)i * 200u);
        drill_tick(&d, 1100u + (uint32_t)i * 200u);
    }
    st(d.score.stream_head > 0, "the window slid: the stream travelled on");
    drill_restart(&d);
    st(d.score.stream_head == 0 && d.pos == 0 && !d.done, "the restart brings the queue back to its head");
    for (i = 0; i < 4; i++)
        st(music_midi(&d.score.step[i].note[0]) == music_midi(&fresh.score.step[i].note[0]),
           "and the restart re-seeds: the seed's stream begins again, not the old stream's tail");
}

/* PLAN M5: the third family - a progression in a key, its ring, and the judge taking a chord as a set */
static void set_prog_case(drill_t *d, int prog, int root, int pattern)
{
    drill_defaults(&d->set);
    d->set.kind = DRILL_PROGS;
    d->set.prog = (uint8_t)prog;
    d->set.root = (uint8_t)root;
    d->set.shape = (uint8_t)pattern;
}

/* press a step's notes in turn; 2 when the set is taken, and the tick after the green dwell moves the queue on */
static int play_chord(drill_t *d, uint32_t t)
{
    int i, r = 0;
    const step_t *s = &d->score.step[d->pos];
    for (i = 0; i < s->count; i++)
        r = drill_key(d, music_midi(&s->note[i]), 1, t);
    for (i = 0; i < s->count; i++)
        drill_key(d, music_midi(&s->note[i]), 0, t);
    drill_tick(d, t + 400u);
    return r;
}

static void the_progressions(void)
{
    drill_t d;
    int i;

    /* C major, I IV V I, block: a chord a bar, the closest voicing to the one before it */
    set_prog_case(&d, PROG_1451, 0, PAT_BLOCK);
    st(drill_build(&d) == 0, "C major's I IV V I builds");
    st(d.n == 4, "four bars, four chords");
    drill_restart(&d);
    st(!d.done, "and the loop is not a round that ends");
    st(!strcmp(d.name, "C MAJOR I IV V I"), "the name the reader says");
    st(!strcmp(d.nroot, "C") && !strcmp(d.nscale, "MAJOR") && !d.nhand[0], "the HUD's three parts");
    /* The longest names this table makes: an eight-bar progression's numerals. They overran the 24-byte name buffer
     * onto the HUD's three parts - the canon read "IVV MAJOR" - so both are read here, whole (0.5.13). */
    set_prog_case(&d, PROG_CANON, 0, PAT_BLOCK);
    st(drill_build(&d) == 0 && d.n == 8, "C major's canon builds: eight bars");
    st(!strcmp(d.name, "C MAJOR I V vi iii IV I IV V"), "the canon's name, whole");
    st(!strcmp(d.nroot, "C") && !strcmp(d.nscale, "MAJOR"), "and the HUD still reads C MAJOR");
    set_prog_case(&d, PROG_CIRCLE, 0, PAT_BLOCK);
    st(drill_build(&d) == 0, "C major's circle of fifths builds");
    st(!strcmp(d.name, "C MAJOR I IV vii iii vi ii V I"), "the circle's name, whole");
    st(!strcmp(d.nroot, "C") && !strcmp(d.nscale, "MAJOR"), "and its HUD too");
    set_prog_case(&d, PROG_1451, 0, PAT_BLOCK);
    st(drill_build(&d) == 0, "back to I IV V I for the judge's cases");
    st(!strcmp(drill_k2_name(&d.set), "BLOCK"), "K2 stands on the pattern's name");
    st(d.score.ring == 1 && d.score.step[0].slot == 0 && d.score.step[1].slot == 4, "one chord a bar");
    st(music_midi(&d.score.step[0].note[0]) == 48 && d.score.step[0].count == 3, "C3 E3 G3");
    st(drill_slot_abs(&d) == 0 && drill_bar(&d) == 0, "the first bar, the first beat");
    st(drill_tone_count(&d) == 3 && drill_tone_pc(&d, 0) == 0 && drill_tone_pc(&d, 1) == 4
       && drill_tone_pc(&d, 2) == 7, "the lights name the bar's chord");

    /* the judge: a chord is a set, and a note the chord before it already had is held, not struck again (§2) */
    drill_restart(&d);
    st(drill_key(&d, 48, 1, 0) == 1, "one note of the chord is not the chord");
    st(drill_key(&d, 52, 1, 0) == 1, "nor are two");
    st(drill_key(&d, 55, 1, 0) == 2, "three are: the step is taken as a set, not by the last key");
    drill_key(&d, 52, 0, 0);
    drill_key(&d, 55, 0, 0);
    drill_tick(&d, 400);
    st(d.pos == 1, "and the queue moves on");
    st(drill_tone_pc(&d, 0) == 5 && drill_tone_pc(&d, 1) == 9, "the second bar is F and A over the held C");
    st(drill_key(&d, 53, 1, 500) == 1, "F struck while C is still down: the chord is not complete");
    st(drill_key(&d, 57, 1, 500) == 2, "A completes it, with the C still held - the common tone stays down");
    drill_key(&d, 48, 0, 500);
    drill_key(&d, 53, 0, 500);
    drill_key(&d, 57, 0, 500);
    drill_tick(&d, 900);
    st(d.pos == 2, "and the second bar is taken");
    /* a wrong key holds the queue, and a chord is not painted whole: its held notes are green in the renderer, and the
     * one it still owes keeps the step's amber (0.5.26) */
    st(drill_key(&d, 61, 1, 1000) == 1, "a key outside the chord is an error");
    st(d.score.step[2].mark == 0 && d.pos == 2, "but the chord stays amber where it is unplayed, not red");
    drill_key(&d, 61, 0, 1000);

    /* the ring: the period wraps, the loop counts, and nothing is done */
    drill_restart(&d);
    for (i = 0; i < 4; i++)
        play_chord(&d, (uint32_t)(1000 * (i + 1)));
    st(d.pos == 0 && d.loop == 1 && !d.done, "the fourth bar wraps to the first: the loop does not end");
    st(drill_slot_abs(&d) == 16, "the cursor's slot keeps growing: period after period");
    st(d.score.step[3].mark == 0, "the new period's marks are clear");
    st(d.score.step[3].mark_prev == 1, "and the bar just played keeps its green in the copy behind the cursor");
    st(d.score.step[0].mark_prev == 1, "as does the loop's first bar");
    play_chord(&d, 9000);
    st(d.pos == 1 && d.loop == 1, "and the next chord takes its own step");

    /* the broken patterns: one note a step, one note a beat, the third in the figure */
    set_prog_case(&d, PROG_1451, 0, PAT_BROKEN1);
    st(drill_build(&d) == 0 && d.n == 16, "C major, broken 1: four notes a bar");
    st(music_midi(&d.score.step[0].note[0]) == 48 && music_midi(&d.score.step[1].note[0]) == 52
       && music_midi(&d.score.step[2].note[0]) == 55 && music_midi(&d.score.step[3].note[0]) == 60,
       "1 3 5 8: C3 E3 G3 C4");
    st(d.score.step[5].slot == 5, "the fifth note is on the second bar's second beat");
    drill_restart(&d);
    st(drill_bar(&d) == 0 && drill_slot_abs(&d) == 0, "and it starts on the first");
    drill_restart(&d);
    for (i = 0; i < 16; i++)
        play_chord(&d, (uint32_t)(1000 * (i + 1)));
    st(d.pos == 0 && d.loop == 1 && !d.done, "sixteen notes wrap the period too");
    st(drill_slot_abs(&d) == 16, "onto the next period's first beat");

    set_prog_case(&d, PROG_1451, 0, PAT_BROKEN2);
    st(drill_build(&d) == 0 && d.n == 24 && d.score.bar_slots == 6, "broken 2: six notes, a bar of six beats");
    st(music_midi(&d.score.step[3].note[0]) - music_midi(&d.score.step[0].note[0]) == 16,
       "the tenth on top, sixteen semitones above the root");
    st(music_ledger(music_step(&d.score.step[3].note[0], CLEF_BASS)) <= MUSIC_LEDGER_MAX,
       "and the tenth's ledger lines fit");

    /* the blues: eight bars, and its broken-two period is the longest score the firmware holds */
    set_prog_case(&d, PROG_BLUES, 0, PAT_BROKEN2);
    st(drill_build(&d) == 0 && d.n == 48 && d.score.slots == 48, "the blues, broken 2: forty-eight notes, a period");
    set_prog_case(&d, PROG_BLUES, 0, PAT_BLOCK);
    st(drill_build(&d) == 0 && d.n == 8 && d.score.step[4].count == 4,
       "the blues, block: eight chords, every one a dominant seventh of four notes");
    st(drill_tone_count(&d) == 4, "the lights name the first bar's I7");
    d.pos = 4;
    st(drill_tone_count(&d) == 4 && drill_tone_pc(&d, 3) == 5, "and the fifth bar's seventh is F, over a G7");
    d.pos = 0;

    /* a minor key: A minor's i iv V7 i, the V a dominant seventh and its raised seventh drawn as an accidental */
    set_prog_case(&d, PROG_MIN_CAD, 9, PAT_BLOCK);      /* root 9 is A */
    st(drill_build(&d) == 0, "A minor's i iv V7 i builds");
    st(!strcmp(d.name, "A MINOR i iv V7 i"), "the minor key's name and lower-case numerals");
    st(d.score.sig == 0, "A minor writes no accidentals");
    st(d.score.step[2].note[0].letter == LETTER_D && music_midi(&d.score.step[2].note[0]) == 50,
       "the V comes round with its seventh in the bass: D3, the closest voicing to the Dm before it");
    st(d.score.step[2].count == 4, "and the V is a seventh now: D E G# B, four notes");
    {
        int j, third = 0;
        for (j = 0; j < d.score.step[2].count; j++)
            if (music_midi(&d.score.step[2].note[j]) == 56)      /* G#3 */
                third = 1;
        st(third, "and its third is G#, the raised seventh, outside the signature");
    }
    st(drill_root_pc_of(&d.set) == 9, "the key's root is the light");
    /* K1 walks the minor keys' own circle, from the key it stands on */
    st(drill_root_step(&d.set, 1) == 4, "a notch up from A is E");
    set_prog_case(&d, PROG_1451, 0, PAT_BLOCK);
    st(drill_root_step(&d.set, 1) == 7, "and from C, in a major progression, G");
    /* MY OWN (M5's second pass): degrees a bar, a major key's own triads, and an empty bar ending it */
    set_prog_case(&d, PROG_MINE, 0, PAT_BLOCK);
    st(drill_build(&d) == 0 && d.n == 4, "MY OWN starts as I IV V I");
    st(!strcmp(d.name, "C MAJOR I IV V I"), "and reads as its numerals do");
    d.set.mine.deg[0] = 1;
    d.set.mine.deg[1] = 5;
    d.set.mine.deg[2] = 6;
    d.set.mine.deg[3] = 3;
    st(drill_build(&d) == 0 && d.n == 4, "1563 builds");
    st(!strcmp(d.name, "C MAJOR I V vi iii"), "as I V vi iii");
    st(!strcmp(d.score.bar_chord[0], "Cmaj") && !strcmp(d.score.bar_chord[1], "Gmaj")
       && !strcmp(d.score.bar_chord[2], "Am") && !strcmp(d.score.bar_chord[3], "Em"),
       "and its chords are the key's own triads, their quality written: Cmaj, Gmaj, Am, Em");
    st(music_midi(&d.score.step[0].note[0]) == 48, "an E minor chord is D3 G3 B3's neighbour: the hand stays put");
    d.set.mine.deg[0] = 1;
    d.set.mine.deg[1] = 5;
    d.set.mine.deg[2] = 6;
    d.set.mine.deg[3] = 7;                          /* the seventh degree: the key's own diminished triad */
    st(drill_build(&d) == 0 && !strcmp(d.name, "C MAJOR I V vi vii")
       && !strcmp(d.score.bar_chord[3], "Bdim"),
       "degree 7 is the key's own diminished triad: B D F, written Bdim(vii)");
    d.set.mine.deg[1] = 0;                          /* an empty bar ends the progression */
    st(drill_build(&d) == 0 && d.n == 1, "an empty bar ends it");
    st(d.score.step[0].count == 3 && music_midi(&d.score.step[0].note[0]) == 48, "and the bar before it still stands");
    d.set.mine.deg[0] = 1;
    d.set.mine.deg[1] = 4;
    d.set.mine.deg[2] = 5;
    d.set.mine.deg[3] = 1;
    st(drill_build(&d) == 0 && d.n == 4, "and refilling the bars brings them back");

    /* the mode of the player's own progression: ARP toggles it, and the key's own triads follow - i ii° III iv V VI VII
     * in minor, and the tonic's spelling and signature change with it */
    set_prog_case(&d, PROG_MINE, 0, PAT_BLOCK);
    d.set.mine.minor = 1;
    st(drill_build(&d) == 0 && !strcmp(d.name, "C MINOR i iv V i"), "MY OWN in C minor: i iv V i");
    st(!strcmp(d.score.bar_chord[0], "Cm") && !strcmp(d.score.bar_chord[1], "Fm")
       && !strcmp(d.score.bar_chord[2], "Gmaj") && !strcmp(d.score.bar_chord[3], "Cm"),
       "with the key's own triads: Cm, Fm, Gmaj (its V is major)");
    st(d.score.sig == -3, "and C minor's three flats");
    st(!strcmp(d.score.bar_roman[0], "i") && !strcmp(d.score.bar_roman[2], "V"),
       "the numerals' case follows the chords");
    d.set.mine.deg[1] = 2;
    st(drill_build(&d) == 0 && !strcmp(d.score.bar_chord[1], "Ddim"),
       "degree 2 in a minor key is its own diminished triad, Ddim");
    d.set.mine.deg[1] = 7;
    st(drill_build(&d) == 0 && !strcmp(d.score.bar_chord[1], "Bbmaj"),
       "and degree 7 is the natural minor's major seventh, Bbmaj");
    d.set.mine.deg[1] = 4;
    d.set.mine.deg[2] = 5;
    d.set.mine.deg[3] = 1;
    st(drill_build(&d) == 0 && drill_root_step(&d.set, 1) == 5,
       "K1 walks the minor keys' order from C: F (the flat side enters from D, PLAN 1.1 #26)");
    d.set.mine.minor = 0;
    st(drill_build(&d) == 0 && !strcmp(d.name, "C MAJOR I IV V I"), "and MAJOR brings the major triads back");

    /* the panel's window, as prog.c names it for its own search, is the one this file wires */
    st(PROG_KEY_LO == drill_key_midi(0, 0) && PROG_KEY_LO + PROG_KEYS - 1 == drill_key_midi(DRILL_KEYS - 1, 0),
       "the progression's key window is the FM-1's own 27 keys, low and high");

    /* the longest name a progression can carry still fits the buffer */
    set_prog_case(&d, PROG_MIN_LOOP, 1, PAT_BLOCK);     /* root 1 is C#: "C# MINOR i VI III VII" */
    st(drill_build(&d) == 0, "C# minor's i VI III VII builds");
    st(strlen(d.name) < sizeof d.name, "its name fits");
    st(!strcmp(d.name, "C# MINOR i VI III VII"), "and reads as the numerals do");

    /* every progression in every key and pattern builds, and never reaches past the panel's keys */
    {
        int prog, pat, root, n = 0, wide2 = 0;
        for (prog = 0; prog < NPROGS; prog++)
            for (pat = 0; pat < NPATTERNS; pat++)
                for (root = 0; root < 12; root++) {
                    set_prog_case(&d, prog, root, pat);
                    st(drill_build(&d) == 0, "every progression in every key and pattern builds");
                    if (pat != PAT_BROKEN2)
                        st(d.wide == 0, "BLOCK and BROKEN 1 are on the panel's keys in every key");
                    else if (d.wide)
                        wide2++;
                    n++;
                }
        st(n == NPROGS * NPATTERNS * 12, "the whole matrix");
        /* BROKEN 2's tenth leaves the period's lowest note on a chord's root, and the panel's keys start on an F: about
         * four keys of every progression's twelve are out of its reach, and those say NEEDS PIANO. */
        st(wide2 <= NPROGS * 12 - NPROGS * 4, "BROKEN 2 reaches at least four keys of every progression's twelve");
    }
    /* OCT moves a progression by the octave: 0 is the left hand's own register, -1 an octave lower on the same staff,
     * +1 an octave up, on one staff where it holds the period and otherwise across the two at middle C (decisions 16
     * and 51) - the left hand's part for the right hand to read and practise. Outside those, it is past the room. */
    set_prog_case(&d, PROG_1451, 0, PAT_BLOCK);
    st(drill_build(&d) == 0 && music_midi(&d.score.step[0].note[0]) == 48, "OCT 0: the left hand where it belongs");
    st(d.score.clef[1] == CLEF_BASS, "on the bass staff");
    d.set.oct = 1;
    st(drill_build(&d) == 0 && music_midi(&d.score.step[0].note[0]) == 60, "OCT+ takes it an octave up");
    st(d.score.step[0].staff == 0 && d.score.clef[1] == CLEF_BASS,
       "written on the upper staff, where the treble clef already is, and the lower staff keeps its own");
    drill_restart(&d);
    st(drill_bar(&d) == 0 && drill_slot_abs(&d) == 0, "and the loop starts where it did");
    d.set.oct = -1;
    st(drill_build(&d) == 0 && music_midi(&d.score.step[0].note[0]) == 36, "OCT- takes it an octave down");
    st(d.score.step[0].staff == 1 && d.score.clef[1] == CLEF_BASS, "still on the lower staff, in its own clef");
    d.set.oct = 2;
    st(drill_build(&d) != 0, "two octaves up is past the staff's room");
    d.set.oct = 0;
    set_prog_case(&d, PROG_1451, 0, PAT_BROKEN2);
    /* BROKEN 2's roots already fill the bass staff's room (a root's tenth is sixteen semitones above it), so an octave
     * down is past its two ledger lines; an octave up outgrows one staff and is written across the two, its low roots on
     * the bass staff (decision 51). */
    d.set.oct = -1;
    st(drill_build(&d) != 0, "BROKEN 2 has no octave down to give");
    d.set.oct = 1;
    st(drill_build(&d) == 0 && d.score.step[0].staff == 0 && d.score.step[12].staff == 1
       && music_midi(&d.score.step[12].note[0]) == 55 && d.score.clef[1] == CLEF_BASS,
       "an octave up is written across the two staves: C4 on the treble, G3 on the bass");
    d.set.oct = 0;
    st(drill_build(&d) == 0 && d.score.clef[1] == CLEF_BASS, "at home it is the bass staff's");
    /* BROKEN 1 has room both ways */
    set_prog_case(&d, PROG_1451, 0, PAT_BROKEN1);
    d.set.oct = 1;
    st(drill_build(&d) == 0 && d.score.step[0].staff == 0
       && music_midi(&d.score.step[0].note[0]) == 60, "BROKEN 1 an octave up is the upper staff's, and it is C4");
    /* BROKEN 1's lowest note is G2 already, and the octave below it wants a third ledger line: the bass staff's room
     * ends at Bb1, so the octave down is refused rather than played where it was. */
    d.set.oct = -1;
    st(drill_build(&d) != 0, "an octave down is past the bass staff's two ledger lines");
    d.set.oct = 0;
}

/* M2 does not move: the scale drill's own numbers */
static void the_scales_stand(void)
{
    drill_t d;
    char b[32];
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 0, SHAPE_1OCT, HAND_RH);
    st(drill_build(&d) == 0, "C major builds");
    st(d.n == 14, "C major, one octave, is fourteen notes: the two turns strike once each");
    st(!strcmp(d.name, "C MAJOR RH"), "the scale drill's name");
    fing_str(&d, b);
    st(!strcmp(b, "12312345" "432132"), "C major, right hand: 1 2 3 1 2 3 4 5 and back to D, whose C is the seam");
    st(music_midi(&d.score.step[0].note[0]) == 60 && music_midi(&d.score.step[7].note[0]) == 72,
       "C4 up to C5");
    st(music_midi(&d.score.step[d.n - 1].note[0]) == 62
       && music_midi(&d.score.step[0].note[0]) == 60,
       "and the period ends a step above the tonic it began on: the ring strikes the bottom C once");
    set_case(&d, DRILL_SCALES, SCALE_PENTATONIC_MAJOR, 0, SHAPE_1OCT, HAND_LH);
    drill_build(&d);
    st(d.score.step[0].finger[0] == 0, "a pentatonic scale carries no numbers");
    /* The placement: the fewest ledger lines, and the two staves are one system (decision 54). G major's one octave is
     * G3..G4: on the treble staff its G3 hangs under the second ledger line while the bass staff, drawn and empty,
     * would hold it with no ledger line at all - so the period is written across the two staves, G3 A3 B3 on the bass
     * and C4 up on the treble. */
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 7, SHAPE_1OCT, HAND_RH);
    st(drill_build(&d) == 0, "G major, one octave, builds");
    st(music_midi(&d.score.step[0].note[0]) == 55, "it is G3..G4");
    st(d.score.step[0].staff == 1 && d.score.step[1].staff == 1 && d.score.step[2].staff == 1,
       "G3 A3 B3 are on the bass staff, where they need no ledger line");
    st(d.score.step[3].staff == 0 && music_midi(&d.score.step[3].note[0]) == 60,
       "and C4, from middle C up, on the treble");
    st(music_ledger(music_step(&d.score.step[0].note[0], CLEF_BASS)) == 0
       && music_ledger(music_step(&d.score.step[3].note[0], CLEF_TREBLE)) == 1,
       "the whole period needs one ledger line, at C4");
    /* and a period that one staff already holds with as few ledgers stays on that staff */
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 0, SHAPE_1OCT, HAND_RH);
    drill_build(&d);
    st(d.score.step[0].staff == 0 && d.score.clef[d.score.step[0].staff] == CLEF_TREBLE,
       "C major, one octave, stays whole on the treble staff");
    d.set.oct = -1;
    st(drill_build(&d) == 0 && d.score.step[0].staff == 1 && d.score.clef[d.score.step[0].staff] == CLEF_BASS,
       "and its octave down is whole on the bass staff");
    set_case(&d, DRILL_SCALES, SCALE_MAJOR, 0, SHAPE_RUN, HAND_RH);
    st(drill_build(&d) == 0 && music_midi(&d.score.step[d.n - 1].note[0]) == 84,
       "RUN UP still climbs to C6");
}

int drill_selftest(void)
{
    st_checks = st_fails = 0;
    the_chord_matrix();
    the_arp_table();
    the_arp_fingers();
    the_positions();
    the_judge();
    the_signatures();
    the_scale_fingers();
    the_scale_charts();
    the_two_octave_charts();
    the_thumb_stays_on_the_white_keys();
    the_melodic_minors_climb();
    the_arp_round();
    the_scale_ring();
    the_flow_restart();
    the_progressions();
    the_key_order();
    the_scales_stand();
    printf("drill: %d checks, %d failed\n", st_checks, st_fails);
    return st_fails;
}
#endif
