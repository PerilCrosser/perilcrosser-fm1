# The manual

PERILCROSSER turns the M-VAVE FM-1 into a piano practice keyboard: scales, arpeggios and the left
hand's chord progressions, written as a score on the little screen, with the keys under your hand
lit and every note judged as you play it. One hand at a time — that is the whole design.

![The five-page menu: SCALES, ARPEGGIOS, PROGRESSIONS, SCALE FLOW, CHORD ID](img/front.png "The five-page menu")

---

## Contents

1. Install
2. The five pages
3. The four levels of help
4. The judge — what green, red and amber mean
5. The metronome and the tempo ladder
6. MY OWN — your own progression
7. Scale flow
8. Chord ID
9. The sound, GLO, REC and SAVE
10. Troubleshooting

---

## 1. Install

**Try it first:** [the emulator](https://emu.perilcrosser.com/) runs the same code in the browser,
with sound, played with the mouse, a touch screen or the computer keyboard.

**Install from the browser:** in Chrome or Edge, connect the FM-1 by USB, open the
[installer](install/) and press Install. The browser asks once to allow MIDI: allow it. Do not
unplug the cable while it writes.

**Install from a terminal:** download the `.fwsc` from the site's `firmware/` directory, then
`python3 base/tools/fm1_install.py perilcrosser-1.1.0.fwsc`.

**Back to the stock firmware:** the installer's last section writes M-VAVE's official V16 back.
Both FM-1 flash chips (older `0x856014`, newer `0xB36014`) are supported. An FM-1 that does not
start can be recovered — its bootloader is in ROM.

---

## 2. The five pages

The leftmost encoder chooses the page; **PLAY** runs the exercise, **STOP** stops it.

| Page | What it is |
| --- | --- |
| **Scales** | major, natural, harmonic and melodic minor, major and minor pentatonic — all twelve keys, four shapes (one octave, two octaves, two up, the four-octave climb), either hand. The four diatonic scales print their fingering on the noteheads. |
| **Arpeggios** | major, minor, maj7, dom7 and min7 — twelve roots, the root position and every inversion, one or two octaves, with the charts' fingers. |
| **Progressions** | eight standard left-hand turns (`I IV V I` … the canon, the Andalusian cadence, the circle of fifths) in three patterns: BLOCK (the chord struck), BROKEN 1 (`1-3-5-8`), BROKEN 2 (`1-5-8-10-8-5`). Each bar is labelled with its chord and degree — `Cmaj(I)`, `G7(V7)`. |
| **Scale flow** | a sight-reading stream that never runs out: nine patterns (`WANDER`, `FLOW`, `SEQ 3`, `SEQ 4`, `3RDS`, `TRIADS`, `7THS`, `INV 1538`, `BRK 8VE`) dealt one note at a time from the key you name, either hand, over a window of one, two or three octaves (see 7). |
| **Chord ID** | a page that listens instead of teaching (see 8). |

Every drill is a **ring**: the score holds one period and the staff draws it again and again, so
the exercise runs until you press STOP — turn the key, the shape, the hand or the register while
it runs and the new exercise starts from its first note with PLAY still on.

---

## 3. The four levels of help

The same exercise, taken away piece by piece as your hand learns it.

| Level | The lights | The staff |
| --- | --- | --- |
| **GUIDE** | the expected note bright, the exercise's notes dim, the tonic in its colour | the fingering where the exercise has a chart, and a courtesy accidental where the key signature already implies it |
| **FRAME** | the same | the same fingering, and nothing else |
| **ANCHOR** | the tonic only | the staff as written |
| **BLIND** | nothing | the staff alone |

The progression labels (`Cmaj(I)`) are gone at BLIND.

---

## 4. The judge — what green, red and amber mean

- The step turns **green** when it is played.
- It turns **red** while a wrong key is down.
- The queue **never moves on a wrong note**: fix it and the exercise goes on.
- A chord counts as a set and is coloured **note by note**: notes your hand holds are green,
  notes still owed stay **amber** — a chord you played wrong shows exactly which note is missing,
  and letting a note go takes its note back to amber.
- A note two chords share may stay down.
- A progression's chord waits for its bar: played early it is held, not counted, so a loop cannot
  be cleared in one breath.

![The step just played is green, the wrong key's note is red](img/judge.png "The judge at work")

---

## 5. The metronome and the tempo ladder

The metronome is 4/4 with the bar's first beat accented. Notes count only inside the beat's
window; a missed beat is shown and the click carries on.

The tempo is a ladder of **seventeen gears from 60 to 600 notes a minute**. The upper end is 150
in sixteenths — the top of the band conservatory students practise at (ABRSM's Grade 8 guide is
176). The green dwell and the queue's travel shrink with the beat, so a fast gear is a fast
exercise, not a fast number.

---

## 6. MY OWN — your own progression

On the SELECT list, past the eight standard turns, is **MY OWN**: a grid of eight bars.

- **PRESET** walks them; the HUD reads `MINE 3/8`.
- **ALGORITHM** writes the bar's degree 1..7; **ARP** is the mode for it, major or minor.
- The score redraws as you write: `1452`, `1563` — whatever the tune in your head is, in the key
  you named.
- Write a degree at the first empty bar to extend the grid; set a bar back to empty to trim it.

**OCT−/OCT+** move a whole progression an octave: down to C2 for the left hand low, up across the
two staves at middle C when it outgrows one.

---

## 7. Scale flow

No exercise is written out here: the firmware deals the notes as you play them, so the line runs on
for as long as PLAY is on and never deals the same line twice.

- **K1** is the key, **K3** the tempo (the same ladder as every other page), **K4** the help level.
- **K2 (MODE)** is the pattern: `WANDER` (steps this way and that), `FLOW` (a line that rises and
  falls), `SEQ 3` and `SEQ 4` (running notes in three and four), `3RDS`, `TRIADS`, `7THS`,
  `INV 1538` and `BRK 8VE`. `SEQ 3` and `TRIADS` are felt in three, the rest in four.
- **SELECT** chooses the scale, **ALGO** the hand, **PRESET** the span: one, two or three octaves.
  The window keeps the stream inside B1..D6, the two staves' own reach, so no note ever needs a
  third ledger line.
- **ENV** is how strictly a note counts: `EXACT PITCH` takes only the written octave, `ANY OCTAVE`
  takes the right note anywhere in the window — for a hand that has not learned the shifts yet.
- **SEQ** is the metronome and **GLO** the sound, as on the other pages.

![SCALE FLOW: SEQ 3 dealt across the two staves, the notes already played in green](img/flow.png "Scale flow, three-note patterns running")

---

## 8. Chord ID

A fifth page that listens to your hands instead of teaching them. Hold C and G and it waits; add
E and it says `Cmaj`; move E to the bass and it says `Cmaj/E`; add B and D and it says `Cmaj9`.
Every press and release re-names the notes on the staff — triads, sevenths, extensions and slash
chords. The naming rules are in [`docs/CHORD_ID.md`](https://github.com/perilcrosser/perilcrosser-fm1/blob/main/docs/CHORD_ID.md).

![CHORD ID: three notes down, Cmaj on the staff, C E G spelled under them](img/chord.png "Chord ID names the notes your hands hold")

---

## 9. The sound, GLO, REC and SAVE

The practice tone has a piano's shape — a harmonic modulator, brightness falling before loudness,
a decay the note owns, a knock on every strike. Eight voices, each note with its own envelope,
under a soft limiter. No samples.

- **GLO** hands the playing to a digital piano over Bluetooth or USB: the drill goes on judging in
  silence, and the metronome's click is never muted. Practice at midnight.
- **REC** finds and connects a Bluetooth MIDI keyboard; the one you used last comes first.
- **SAVE** keeps your key, shape or pattern, tempo, help level and octave. It never keeps a
  score, because there is no score.

---

## 10. Troubleshooting

**No sound:** check the volume and whether GLO has handed the sound to another instrument.

**The installer doesn't find the FM-1:** use Chrome or Edge, allow MIDI when asked, and close
other programs using the FM-1's MIDI port.

**The FM-1 doesn't start after an install:** after two failed starts it waits in the chip's update
mode. Put the stock firmware back with the installer's stock section or the Firmware Hub's rescue
tool, then install again.

**A save disappeared after a firmware change:** make sure the firmware you installed accepts both
flash chips (`0x856014` and `0xB36014`); PERILCROSSER does.

---

Installing this firmware is at your own risk; the FM-1's bootloader is in ROM and the official
firmware can always be put back.
