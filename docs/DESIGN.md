# PERILCROSSER - design

A practice firmware for the M-VAVE FM-1, written from scratch on **fm1-base**, in **English only** for now.
The first version does one thing - the scale drill we already know works - but with **the staff on the screen** instead
of an on-screen keyboard. Arpeggios came next, then the **left hand's chord progressions** - the layer the owner actually
wants, because the aim is to comp: name a key and a progression, play it, and let the right hand move on the scale.
Pieces are deferred: this is technique, one hand at a time, not repertoire (PLAN §0, decisions 30 and 31).

**Code policy, decided:** nothing is copied from the other firmwares' code. The platform (`base/`, fm1-base plus
felucca-bsp, MPL-2.0) is what a firmware *is*, and stays as it is. Everything above it - the screens, the notation, the
practice engine, the data tables - is written here, even where it repeats something the other projects got right. Ideas
travel; code does not. That keeps this repository free of any entanglement, now and later.

The name is **PerilCrosser**: package identity `FM-1_70xxyyzz`, USB name `PERILCROSSER FM-1`.

---

## 1. What this firmware would be

A **practice coach that shows the score**: scales, arpeggios and the left hand's chord progressions, with the music on
the screen and the FM-1's keys lit as before. You sit on a bus with the FM-1 alone and learn where your hands go; at home
you plug a piano in and the same screen judges you. Short pieces are designed for (PLAN M7) and deferred: what this
firmware is for is the technique that lets the player comp.

- **Not a song player.** The goal is technique and reading, not "learn this piece for the recital" - although following
  a short piece in wait mode is one of the exercises.
- **No rhythm scoring.** The owner does not want it, and the hardware cannot do it honestly (no MIDI timestamps).
- **No synthesizer school.** THEORY-1's SYNTH section is the largest part of that firmware and the least relevant here.
- **Five languages, the same discipline**: every string in `texts.c`-style tables, every page screened for overflow.

## 2. Why a separate firmware, rather than another topic in the fork

| Reason | Detail |
|---|---|
| **The product is different** | Reading music on a screen, splitting hands, following a piece: that is a different app from a theory teaching tool with a quiz and a synth lab |
| **Flash is the real budget** | THEORY-1's image is 487 kB of a 1 MiB part. Its teaching synth and lesson screens take a large share of that and give this product nothing |
| **The screen is the new centre** | A staff view wants almost the whole 240x240; THEORY-1's every screen is built around an on-screen keyboard and a two-line footer |
| **It keeps the upstream PR small** | The THEORY-1 fork stays exactly what it is: one added topic, one engine file. That is reviewable; a half-rewritten theory app is not |
| **It does not fork the maintenance** | A new repo with three imported files is easier to keep building on than a fork where every local change risks a conflict |

What it costs: a new repository, a new site/CI (fm1-base's template already provides both), and the discipline of not
copying THEORY-1's app.c "just because it is there".

## 3. What comes with us

| Piece | From | Licence | Why |
|---|---|---|---|
| `base/` (fm1-base + felucca-bsp) | the platform | MPL-2.0 | the device: input, sound, screen, storage, build, host simulator, browser emulator, installer, releases. Not a choice - it is what a firmware sits on |
| the staff glyph shapes | Bravura (font) | SIL OFL 1.1 | a music glyph set is a font, not code: extracted by **our own** generator into **our own** table, with the font attributed |
| *ideas* | THEORY-1, fm1-piano | - | the light guide's grammar, the tempo ladder, wait mode, a hybrid piano (CC0 samples + modelled tail). Ideas only |

**Nothing else comes across.** The scale and chord tables, the note spelling, the practice engine, the notation layout,
the screens: written here. It is more work than copying, and it is the point - a file that is ours is a file we can
change without asking, and a repository with no copied code is one nobody can ask questions about later.

## 4. The screen: what actually fits, and how it moves

Measured from a staff drawn at the size this screen can hold, not estimated:

| Thing | Size |
|---|---|
| One staff (5 lines) | **32 px** at 8 px per space |
| A notehead | ~10 x 12 px |
| A grand staff (treble + bass + the gap) | **~104 px** |
| The screen | 240 x 240, drawn in two halves of 120 rows (two blits a frame) |
| One bar of 8th notes | ~15 px per note: **10-12 notes across the width** |

**The movement is decided: the music slides right to left, smoothly, at the player's pace** - the Simply Piano gesture.
A fixed cursor sits at about a third of the width; notes travel towards it and light up as they reach it. The speed is
the player's own: with the wait mode, the page only moves when the note under the cursor has been played, so the staff
creeps forward as you work, and stops while you think. The score is a ring, so there is always a next note: the page
creeps through the exercise and then through the same exercise again, indefinitely, until PLAY stops it. Only PLAY
stops it: a knob turned inside the drill - another key, another shape, the other hand - rebuilds the exercise and stands
the queue at its first note while PLAY runs on (0.5.32, decision 55), so practising a key one notch along is a turn, not
a turn and a press.

What that buys: you always see what is coming, note by note, with the two staves of a grand staff aligned - the melody
above, the left hand's chords below - and the eye does not have to jump lines. What it costs: no page context (you do not
see that the phrase repeats eight bars later), and a slow piece scrolls very slowly. Both are acceptable for practice.

**Four levels of help**, the same grammar the fork proved, moved from "how much the screen says" to "how much the score
says":

| Level | Lights | Staff |
|---|---|---|
| GUIDE | expected bright, the scale's notes and the root at the mid level | finger numbers, courtesy accidentals, the step's note name in the HUD |
| FRAME | the same | finger numbers only: no courtesy accidental, no name |
| ANCHOR | the roots only, at the mid level | the staff as written |
| BLIND | nothing | the staff alone |

The courtesy accidental is the interesting one: a note the key signature already covers gets a faded # or b while the
help is high, so the hand learns to read the signature; it disappears at FRAME and below, where the score is simply
the score.

Two staves, two colours, is the whole hand-splitting story: the treble staff's notes and the bass staff's notes, each
staff with its own clef, the note under the cursor filled, the rest outline. The keys on the FM-1 light for the note under
the cursor exactly as the scale drill does today. The two staves are one system, not one hand each: a note is written
where its register belongs - a right hand's one-octave G major runs from G3 on the bass staff to G4 on the treble, with
one ledger line in the whole period - and the hand is told by the fingering, not by the clef (0.5.32, decision 54).

```
+------------------------------------------+
| D major           e = 60                 |  24 px
+------------------------------------------+
|  #  |  o   o  o     |   o    o  o    o   |  treble, 32 px
| ----+--------------|------------------- |  (the cursor is the |
|     | o    o   o    | o   o       o      |   vertical line)
+------------------------------------------+
|  o   |  o       o   |    o      o   o    |  bass, 32 px
| -----+-------------|-------------------- |
|   o  |    o    o    |  o    o  o         |
+------------------------------------------+
|  F3 ................................  G5 |  the keys, 40 px
+------------------------------------------+
```

If 32 px of staff plus 40 px of keys proves too tight on the real screen, the key strip is what goes: the lights are on
the player's hands anyway, and the strip is a second view of what the LEDs already say.

## 5. How a piece is written down (deferred with M7)

Not MIDI files (heavy to parse, no fingerprint of the hand). A compact text format, one line per bar, parsed at build
time into C arrays, exactly as the theory tables are:

```
# twinkle.txt - one bar a line: staff, note, length in 8ths, optional finger
treble  D4 D4 A4 A4 | B4 B4 A4/4
bass    F3/2 D3/2 F3/2 D3/2 | Bb2/2 F2/2 F3/4
```

Rules: `treble` and `bass` lines are the two hands; a chord is `(D4 F4 A4)`; the bar line breaks the layout; a finger
is optional and, when absent, no finger is shown (same rule as the scales: only what is in print).

## 5b. The progressions, and the loop (M5, built)

The layer the owner actually wants is the one with the least data in it: a progression is **a degree and a quality a
bar**, eight of them in a table, and the key supplies the rest. `I IV V I` in Eb is not a list of chords, it is "the
tonic, the fourth, the fifth, the tonic" spelled by Eb major's own scale - which is why the same eight rows work in
twelve keys, why the minor keys write their V's raised seventh as the accidental it is, and why a ninth progression is a
decision rather than a commit.

The hand's part is a **search, not a table**. BLOCK takes the closest voicing to the chord before it - every inversion,
in every octave the staff holds, scored by how far the fingers travel - anchored in C3..E4, which is what an accompanist
does and what teaches the hand the *moves* rather than a printed shape. The two broken figures take the nearest octave
of each bar's root instead, because their span is the pattern's, not the hand's. The search also has to satisfy the
instrument: the FM-1's 27 keys are 26 semitones wide and start on an F, so a period is placed in the register that both
the staff and the keys hold, and the one pattern that cannot always be reached (BROKEN 2's tenth, in the keys whose
lowest root is an E) says NEEDS PIANO rather than pretending - and since 0.5.24 the word is drawn only while no
Bluetooth piano of one's own is connected, and blinks while it asks.

**The loop is a ring.** A progression is practised by playing it again, so the score holds one period and the queue's
slots are absolute: the drill reports `loop * slots + the step's slot`, the staff draws each step at the occurrence
nearest the cursor, and the bar lines come round with it. The seam is therefore not a jump to a new page but the next
bar of the same one - and the metronome keeps counting, because a click is a slot: one chord a bar in BLOCK, a note a
beat in the broken figures, and the bar's first beat accented whichever length the bar is. **Every exercise is a ring**,
not only a progression (0.5.19): a scale or an arpeggio holds its shape as the period and repeats note for note, because
a hand that is learning a scale wants the scale again, not a verdict - the score reads as one unbroken line until STOP.
The two turns are the same motion in two directions, so they strike alike: the period comes down only to the second
degree and the seam's tonic - one note, one strike - is what closes it (decision 49). A period that has been played
keeps its colours as it scrolls off behind the cursor, where the period the cursor now stands in is already clear
(0.5.31, decision 53): the seam reads as one line played, not as a loop that forgot the notes before it.

A chord is one step but not one thing: the staff colours it **note by note** (0.5.26, decision 50). A note the hand is
holding is green, the ones still owed keep the amber the step waits in, and letting a note go takes its own note back to
amber - so a wrong third is seen as a wrong third, not as a chord that failed, and the queue still waits for the set.

The tempo is a ladder of gears, not a single click: 60 to 600 notes a minute (150 in sixteenths at the top, where
conservatory students practise), and the whole drill follows it - the green dwell and the queue's travel are shares of
the beat, so a fast gear is a fast exercise rather than a fast setting.

The notation follows the same rule: **the bass staff carries the left hand**, the treble staff is drawn blank on purpose
(the right hand is the player's own, and the key's scale is one screen away), each bar's roman numeral sits above it at
GUIDE, FRAME and ANCHOR and disappears at BLIND, and no finger number is printed, because no book prints one for a
progression. An octave up is the same part twelve semitones higher, and where it outgrows one staff it crosses to the
other at middle C - the low roots of a broken figure stay on the bass staff instead of hanging under the treble's second
ledger line, which is where a player reads a bass note as a misplaced treble one (0.5.27, decision 51).

## 6. Repertoire, and why it is not a licensing problem (deferred with M7)

The owner's point is right: this is practice material, not a song service. Public-domain and CC0 sources are enough to
start and can be shipped:

| Source | What | Licence |
|---|---|---|
| Mutopia Project | engraved public-domain classical and folk, with LilyPond sources | PD / CC |
| IMSLP | public-domain scores (composer died 70+ years ago) | PD in most jurisdictions |
| OpenScore Lieder | machine-readable Lieder, transcriptions of PD works | CC0 |
| folk collections (The Session, etc.) | tunes, often explicitly free | per-collection |

First pieces: a folk tune (hands split, chords in the left hand), a Bach minuet, and a simple hymn - enough to prove the
whole path: notation, hands, wait mode, a page turning.

## 7. The sound: what we cannot take, and what we can

The FM-1 piano we like (`FartyPants/fm1-piano`) publishes **built firmware only: no source, no licence file**. Their
sound is worth copying as an idea, not as code: a **hybrid** - a few short CC0 samples for the hammer and onset, plus a
modelled tail so notes decay without storing seconds per key. Their README names the source: the Kawai grand from the
**Versilian Community Sample Library (VCSL), CC0**.

So the path is open, and it is the same path: use CC0 samples ourselves, write the player ourselves. Their package is
~500 kB including samples, against a 1 MiB part, which says the budget is there but not generous.

**Sequencing decision**: the notation work must not wait on the audio. Start with the two-operator FM piano (poor, but
present), and replace it once the screen and the judging are good.

**One correction to that sequence** (M4's first slice): the voice is *monophonic* - one `voice_note`, the last key wins -
so a chord cannot be heard at all. Polyphony (four to eight voices on the existing tone) therefore comes before the
progressions, not after them: a chord drill whose chords are silent would teach nothing. Samples can wait; the second,
third and fourth voice cannot.

**And it is built** (M4a, `app/voice.c`): eight two-operator voices, an envelope each, one mixer, a note ring from the
UI to the audio interrupt, and a soft-knee limiter above three quarters of full scale so that eight voices at once
cannot wrap the output. `app_render`'s body runs from `.ram_text`, as the platform's rule asks of audio code.

**The tone, tuned** (0.4.1, PLAN decision 46): 0.4.0 multiplied a tone whose modulator ran at *twice* the carrier,
which leaves only the odd partials - the hollow, reedy half of what an FM beep sounds like. The modulator now runs with
the carrier, so the series is a string's; the brightness falls before the level does and settles at a small residual
index; the decay is the note's own, halving an octave up; and each strike has a 50 ms low-passed knock of its own. No
velocity layers, no samples. What it all costs: 151 + 100 instructions a sample (11.6% of the audio frame at eight
voices, if an instruction takes a cycle), 1.3 KiB of flash and 1.9 KiB of RAM. What it bought: a chord is a chord, a
struck key sounds struck, and M5's left hand can be heard.

## 8. Milestones

| # | What | Sessions | State |
|---|---|---|---|
| M0 | the repository from fm1-base's template, host and browser builds green, the dev loop in `tools/dev.sh` | 1 | **done** |
| M1 | our own music tables (scales, note names), the staff renderer: clefs, noteheads, bar lines, the smooth scroll | 2 | **done** |
| M2 | the scale drill on the staff: the shell (the menu > drill, HOME/SEL), the cursor, wait mode, the keys lit, SAVE keeping the settings, REC connecting a Bluetooth keyboard | 3 | **done** |
| M3 | arpeggios on the same renderer | 1-2 | **done** |
| M3.5 | the arpeggio's positions: root, first, second (a seventh's third), on the ARP button | 1 | **done** |
| M4 | polyphony first (four to eight voices on the existing tone), then a sampled voice worth playing | 1 + 2 | **M4a done** (the samples wait) |
| M5 | the left hand's chord progressions: thirteen progressions, three patterns, the metronome as the clock | 2-3 | **done** |
| M6 | the docs, a release, the site | 1 | **on hold** (a 0.5.x when it comes) |
| M7 | pieces: the song format, two tunes, hands split | 2 | deferred (PLAN decision 31) |

Roughly **two to three weeks of evenings**. The screen is the first thing to get right: everything after it is data.

## 8b. Memory, in one paragraph

Flash is the bookcase (567.9 KiB of app slot for code and tables - 284.8 KiB used - and ~400 KiB of data area for a
future sample bank); RAM is the desk (96 KiB of variables, 20.3 KiB free - the tightest number here, and the voice's
sine table and eight voices have taken 1.5 KiB of it); the pool is the part of the desk the platform lends out (336
KiB, 244 KiB usable, where the Bluetooth stacks live and samples will). PLAN §3.5 says the same
thing with the actual numbers and the linker's authority.

## 9. Risks

| Risk | Mitigation |
|---|---|
| Flash: notation + samples + five languages in 1 MiB | start without samples; measure the image at every step; drop languages to three if it comes to that |
| Staff legibility at 8 px/space on the real unit | measured against the existing lesson screen, and the layout has a plan B (hide the key strip, three systems) |
| Sample licensing | VCSL is CC0; record the provenance file per sample as fm1-piano does |
| Scope creep (the quiz and synth trap) | the exercise set is fixed: scales, arpeggios, the left hand's progressions. Anything else needs a decision, not a commit |
| A progression the 27 keys cannot reach | its period is placed in the register the staff and the keys both hold; where none exists (BROKEN 2's tenth in a key whose lowest root is an E) the footer says NEEDS PIANO, and a piano of one's own plays it |
| Losing the improvements made in the fork | the drill engine comes across as a file; the fork stays alive until the new firmware matches it |

## 10. Settled, and still open

Settled:

0. **The aim**: comping, hands separate - scales and arpeggios for the geography, the left hand's progressions for the
   harmony, the right hand free on the scale (PLAN §0, decisions 30 and 31).
1. **Name**: PerilCrosser.
2. **Language**: English only, for now.
3. **Movement**: smooth right-to-left, the player's pace, two staves (treble + bass).
4. **Order**: the staff first, the piano voice after.
5. **Code**: from scratch, own tables and own screens; the platform and the font's licence are the only inheritances.
6. **Scope of the first version**: the scale drill, with the staff where the on-screen keyboard is today.
7. **Order after it**: arpeggios, their positions, polyphony, the progressions; pieces last and only if they come back.
   M5 is built: `app/prog.c` holds the thirteen progressions as roman numerals, the three patterns and the search for the
   register they are written in; the drill, the judge, the staff and the metronome are the ones the scales use.
8. **No score**: nothing is stored or compared (PLAN decision 29).
9. **Finger numbers** sit on the noteheads, above the treble staff and below the bass one, and fade with the help level
   (PLAN decision 10).
10. **The 27 keys** are the LEDs on the keys themselves; there is no on-screen key strip (PLAN decision 9).

Open:

1. **The THEORY-1 fork: does it still become a PR** to upstream, or is PerilCrosser "the" firmware and the fork only a
   contribution?
2. **Progressions**: settled and built (PLAN M5, §7): eight of them, one chord a bar, the loop forever, the closest
   voicing for BLOCK and the nearest root octaves for the broken figures, V major in the minor keys.
