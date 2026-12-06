# Chord ID — naming the notes a player holds

A fifth exercise on the menu, beside SCALES, ARPEGGIOS, PROGRESSIONS and SCALE FLOW. It is not a drill: it has no
queue, no judge and no score to learn. It shows the notes the hand is holding on a staff and their lead-sheet name
above it, and it re-thinks both on every key press and release. C and G say nothing; adding E says `Cmaj`; lifting C
and putting E in the bass says `Cmaj/E`; adding B and D says `Cmaj9`.

## What the chord symbols mean (research, 2026-11-27)

A chord symbol is read left to right: **root, quality, extensions, optional bass after a slash**. The sources agree
on that grammar and on the interval formulas below:

- [Songscription, *How to read chord symbols (Cmaj7, G/B, sus4, and more)*](https://www.songscription.ai/blog/how-to-read-chord-symbols), 2026-06-30 —
  bare letter = major, `m`/`min` = minor, `dim`, `aug`; `maj7` vs `7` is the major vs minor seventh; **9, 11 and 13
  imply the seventh below them**, `6` merely adds the sixth; `sus` *replaces* the third, `add9` adds the ninth
  without a seventh; alterations `b5 #5 b9 #9 #11`; a slash names the bass note.
- [FaChords, *Chord Symbols and Interval Notation*](https://www.fachords.com/guitar-chords-notation/) — the full
  formula chart: `maj 1 3 5`, `m 1 b3 5`, `aug 1 3 #5`, `dim 1 b3 b5`, `6`, `m6`, `add9`, `maj7`, `7`, `m7`,
  `m(maj7)`, `m7b5`, `dim7`, `7sus4`, `7b5`, `7(#5)`, `7(b9)`, `7(#9)`, `7(#11)`, `9`, `11`, `13`, the minor
  extensions, and the slash-chord notation.
- [University of Puget Sound, *Analyzing Chords*](https://musictheory.pugetsound.edu/mt21c/AnalyzingChords.html) —
  identify root, quality and bass; a chord is *inverted* when a note other than the root is lowest. In a symbol that
  inversion is written as a slash chord.
- [Hackaday, *The Maths Behind A Chord Recognition Engine*](https://hackaday.com/2026/05/22/the-maths-behind-a-chord-recognition-engine/),
  2026-05-22, reporting [WhatChord's scoring method](https://whatchord.earthmanmuons.com/articles/under-the-hood) —
  required tones add weight, tones that should not be there subtract it, and unexplained tones are penalised. Its
  comments make the central ambiguity explicit: `Am7` and `Cmaj/A` are the same notes; only context decides.
- [musicpy, *The algorithm to determine the chord type of any group of notes*](https://musicpy.readthedocs.io/) —
  test the notes in their given order, then rotate the bass to the top and test again; stop at the first type that
  fits.
- [scales-chords.com, Chord Identifier](https://www.scales-chords.com/chordid.php) — the practical scope of a
  reverse chord finder: triads, the eight sevenths, ninths, elevenths, thirteenths, sixths, sus2/sus4 and altered
  basses.

This module takes the deterministic part of that work: a finite table of interval sets and a scan over every root.
It does not guess from audio, and it has no neighbouring chords for context, so the bass is its only tie-break.

## The table, and how a name is chosen

`app/chord.c` holds 34 chord types. Each row is

- **full** — every tone the type allows; the upper extensions 9, 11 and 13 are read modulo 12 (2, 5, 9), and the
  lower extensions beneath them are optional, as a lead sheet writes them;
- **req** — the tones that must sound. The fifth is optional everywhere: a seventh without its fifth is still that
  seventh;
- **mark** — the suffix after the root ("m", "maj7", "7#11", "m13", …).

For every type and every root the identifier rotates the held pitch classes around that root and measures three
things: required tones missing, tones the type does not explain, and the type's size. Candidates are ranked by

1. no missing tone before one that is missing;
2. fewer unexplained tones;
3. a shorter type — **the simplest chord wins**, so C E G B is `Cmaj7`, not C major plus a note;
4. a bass that is the root — so C E G A over A is `Am`, over C is `C6`;
5. the table's order, which only breaks remaining ties.

The bass is the lowest note actually held. When it is not the winning chord's root, its name is written after a
slash. Augmented triads are symmetric (`C E G#` = `Eaug` = `G#aug`) and diminished sevenths have four roots; the
bass breaks those ties. If no type fits at all, the nearest one is returned with a `?` and the count of stray tones
(`Cmaj+2`) — a guess that says it is a guess.

Two notes are an interval, not a chord: with fewer than three different pitch classes the name is empty and the
screen asks for three notes. The staff still shows what is held.

## The screen

`SELECT` four times on PRACTICE, then `SEL` enters CHORD ID. The staff is the same renderer as the drills. In the
default AUTO view it is the same **grand staff** as a scale or a progression: notes below middle C are written on
the bass staff, the rest on the treble, at the octave actually played. Each staff holds up to six green noteheads
in a parked step at the cursor. The name is drawn above it in the lead-sheet grammar; the note names below it use
the same spelling as the name.

| Control | On this screen |
| --- | --- |
| `K1`, `ARP` | cycle the view: AUTO 2 STAVES → TREBLE → BASS → AUTO (a one-clef view folds every note onto that staff) |
| `K2`, `ENV` | spelling: BOOK (`Db Eb F# Ab Bb`), SHARP or FLAT |
| `SEL` | let go of every note and start again |
| `HOME` | back to PRACTICE, with the exercise the player was on left as it was |
| `GLO`, `REC`, `SAVE` | sound, Bluetooth keyboard, keep the view and spelling |

The notes the player hears are the notes the identifier reads: panel presses and incoming MIDI both go through the
same held-note bits, so a Bluetooth piano works without a second code path. In AUTO a low chord stays low on the
bass staff; only in a one-clef view is an outlying note moved by whole octaves into that clef's two-ledger room. The
name uses pitch classes, so the register never changes it. The note-name line is empty (not stack garbage) until a
note is held.

## Tests and limits

`chord_selftest()` runs 17,742 checks: every type from every root, inversions, the symbols a player would expect,
the ambiguous sets, the nearest-match marker, and an invariant sweep over all 4,096 pitch-class sets. The host case
`chord-id` is standalone: it drives the panel from C–G through C major, the inversion, maj7 and maj9, then cycles the
view and spelling, saves, reboots and checks that both came back. It also checks the two-staff default and a low C
major fed through MIDI, which must sit on the bass staff at its played register.

What it cannot do: decide between `Am7` and `Cmaj/A` without a key or a progression; name two-note shells and power
chords on purpose; resolve every enharmonic root the way a written key would. Those need context, and this screen
has none — which is why its answer is always the shortest interval set that fits the notes actually down.
