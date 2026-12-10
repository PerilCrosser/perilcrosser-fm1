<h1><img src="docs/img/splash.png" width="52" alt="PERILCROSSER">&nbsp; PERILCROSSER</h1>

[![Release](https://img.shields.io/github/v/release/perilcrosser/perilcrosser-fm1)](https://github.com/perilcrosser/perilcrosser-fm1/releases/latest)
[![Build](https://img.shields.io/github/actions/workflow/status/perilcrosser/perilcrosser-fm1/release.yml?label=firmware%20build)](https://github.com/perilcrosser/perilcrosser-fm1/actions/workflows/release.yml)
[![License: MPL-2.0](https://img.shields.io/badge/License-MPL--2.0-blue)](LICENSE)
[![Firmware Hub](https://img.shields.io/badge/Install%20from-The%20Firmware%20Hub-6c5ce7)](https://thefirmwarehub.com/)

**Piano fingering practice on the M-VAVE FM-1.**

**Name a key, name an exercise, and play it.** The score scrolls on the keyboard's own little screen at your pace, the
keys under your hand light up, and every note is judged the moment you strike it — one hand at a time, nothing scored,
nothing to rush.

<p align="center">
<a href="https://emu.perilcrosser.com/"><img src="docs/img/front.png" width="200" alt="The five-page menu: SCALES, ARPEGGIOS, PROGRESSIONS, SCALE FLOW, CHORD ID"></a>
&nbsp;&nbsp;
<a href="https://thefirmwarehub.com/"><img src="docs/img/scales.png" width="200" alt="A scale waiting at the cursor, the fingering on the noteheads"></a>
&nbsp;&nbsp;
<a href="https://github.com/perilcrosser/perilcrosser-fm1/releases/latest"><img src="docs/img/judge.png" width="200" alt="The step just played is green, the wrong key's note is red"></a>
</p>

<p align="center">
<b><a href="https://emu.perilcrosser.com/">Try it in the browser</a></b> — no FM-1 needed, the same code in WebAssembly<br>
<b><a href="https://thefirmwarehub.com/">Install from The Firmware Hub</a></b> — one click from Chrome or Edge<br>
<b><a href="https://github.com/perilcrosser/perilcrosser-fm1/releases/latest">Download the .fwsc</a></b> — or run <code>python3 base/tools/fm1_install.py perilcrosser-1.1.0.fwsc</code><br>
<b><a href="https://perilcrosser.github.io/perilcrosser-fm1/manual/">Manual</a></b> ·
<b><a href="https://github.com/perilcrosser/perilcrosser-fm1">Source</a></b> (MPL-2.0)
</p>

Scales and arpeggios teach the hand where the keys are and which finger goes where. The left hand's chord progressions
teach it the harmony — and all three loop, so you practise an exercise the way you actually play one. Those three are what
makes a keyboard usable, and this instrument does them properly instead of adding songs.

---

## What you get, in one hand's worth of practice

| | |
|---|---|
| **Six scales** | major, natural, harmonic and melodic minor, major and minor pentatonic — in all twelve keys, four shapes (one octave, two octaves, two up, the four-octave climb), either hand. The four diatonic scales carry the **printed fingering** on the noteheads; the pentatonics carry none: no book prints one, and a five-note scale is a hand position and an ear, not a scale that is climbed |
| **Arpeggios** | major, minor, maj7, dom7 and min7 — twelve roots, the root and every inversion, one or two octaves, with the charts' fingers (a black-key Db right hand is 2 1 2 4) |
| **The left hand's progressions** | eight of them, the commonest comping turns, in three patterns — a loop you can play for a year. And a ninth that is **yours**: write `1 5 6 3` bar by bar and the score is playing it |
| **Scale Flow** | a sight-reading stream that never runs out: nine patterns — `WANDER`, `FLOW`, `SEQ 3`, `SEQ 4`, `3RDS`, `TRIADS`, `7THS`, `INV 1538`, `BRK 8VE` — dealt one note at a time from the key you name, across a window of one, two or three octaves, either hand. Nothing is stored, so the line never comes round the same way twice, and the notes stay within B1..D6 so no note ever needs a third ledger line |
| **A judge that teaches** | the step turns green when it is played, red while a wrong key is down, and the queue never moves on a wrong note. A chord counts as a *set* — and is coloured **note by note**: the notes your hand holds are green and the ones still owed stay amber, so a chord you played wrong shows exactly which note is missing, and letting a note go takes its own note back to amber. A note two chords share may stay down, and a progression's chord waits for its bar — played early it is held, not counted, so a loop cannot be cleared in one breath |
| **Four levels of help** | from GUIDE (the exercise's finger numbers where a chart exists, courtesy accidentals, the lights) to BLIND (the staff alone) — the same exercise, taken away piece by piece as your hand learns it |
| **Nothing ends until STOP** | every drill is a **ring**: the score holds one period — a scale's shape, an arpeggio's turn, a progression's bars — and the staff draws it again and again, so the exercise runs on for as long as you press PLAY. A one-octave scale repeats note for note, turning on a single strike at each end - the top tonic once, the bottom one once, at the seam; a progression is the loop it always was. Only STOP stops it: turn the key, the shape, the hand or the register while it runs and the new exercise starts from its first note with PLAY still on |
| **A staff that spends its ink** | the two staves are one system, not one hand each: a note is written where it reads best, so a right hand's one-octave G major runs from G3 on the bass staff up to G4 on the treble, one ledger line in the whole period, and the fingering — not the clef — says which hand plays it |
| **A metronome when you want one** | 4/4 at your tempo, the bar's first beat accented, notes counting only in the beat's window; a missed beat is shown and the click carries on |
| **A tempo ladder to 600** | seventeen gears from 60 to 600 notes a minute — the upper end is 150 in sixteenths, the top of the band conservatory students practise at (ABRSM's Grade 8 guide is 176). The green dwell and the queue's travel shrink with the beat, so a fast gear is a fast exercise rather than a fast number |
| **Chord ID** | a fifth page that listens to your hands instead of teaching them: hold C and G and it waits; add E and it says `Cmaj`; move E to the bass and it says `Cmaj/E`; add B and D and it says `Cmaj9`. Every press and release re-names the notes on the staff — triads, sevenths, extensions and slash chords ([the rules](docs/CHORD_ID.md)) |

<p align="center">
<img src="docs/img/progressions.png" alt="I IV V I in C: each bar's chord and degree above the staves" width="200"> &nbsp; <img src="docs/img/broken.png" alt="BROKEN 2: 1-5-8-10-8-5, the tenth on top" width="200"> &nbsp; <img src="docs/img/arpeggios.png" alt="An arpeggio in its first inversion, the fingers 1 2 4 5 4 2 1" width="200"> &nbsp; <img src="docs/img/blind.png" alt="BLIND: the staff alone" width="200">
<br>
<img src="docs/img/flow.png" alt="SCALE FLOW: SEQ 3 dealt across the two staves, the notes already played in green" width="200"> &nbsp; <img src="docs/img/chord.png" alt="CHORD ID: three notes down, Cmaj on the staff, C E G spelled under them" width="200">
</p>

---

## What it is for

This firmware is not there to entertain anyone. It is there for the part of piano you cannot
skip: the scales, arpeggios and chords that must be fluent before improvisation, before
comping for a song you just heard, before repertoire stops fighting back. Everyone who wants to
sit down and improvise, or hear a melody and put chords under it, arrives at the same unavoidable
stage — the material has to be so familiar it moves before you think. That stage is dull to
organise and easy to practise badly, and it is the whole job here: the material laid out the way
a method book lays it out, the fingering a teacher would give you printed where your eyes are,
the tempo a graded syllabus would ask for reached one gear at a time, and the aids removed in a
deliberate order instead of all at once. It takes a player from a weak foundation to a strong
one. Nothing on the panel is decoration.

---

## Built and tested

- **Tested on real FM-1 hardware**: installed from the official firmware (V15 and V16, both
  verified 2026-12-06), installed over another community firmware (Felucca 1.8.4), and taken
  back to the official firmware every time — the installed identity checked after every flash.
- **203,000+ unit checks** in the host simulator and **488 scripted assertions** driven through
  the emulated panel run on every commit; the browser build and the device build are compared
  pixel for pixel on every screen.
- **Built from source on GitHub** with signed build provenance (GitHub Actions), so The Firmware
  Hub shows this firmware as built from source.
- **Both flash chips** — old and new FM-1 hardware (JEDEC `0x856014` and `0xB36014`) are
  accepted, so saves work on current-production units.
- **It gives the stock firmware back any time**: the update loader is kept, so you can always
  return to M-VAVE's official firmware ([install and recovery guide](INSTALL.md)).

---

## Why it is built the way it is

No songs, no rhythm grade, no record of your mistakes, no hands together, no on-screen key strip, no page turning. Those
are not omissions but decisions, written down in [`docs/PLAN.md`](docs/PLAN.md): this instrument exists to make one hand
fluent at a time, and every screen is spent on that.

Everything above the platform is written from the theory up — the scale and chord tables, the note spelling, the judge,
the notation's layout, the screens. The platform ([fm1-base](https://github.com/charlesvestal/fm1-base), MPL-2.0, with
[felucca-bsp](https://github.com/hugelton/felucca-bsp)) and the staff glyphs, drawn from
[Bravura](https://github.com/steinbergmedia/bravura) under the SIL Open Font License 1.1, are the only inheritances. The
tests are the specification.

- [`docs/CHORD_ID.md`](docs/CHORD_ID.md) — the chord-symbol sources, the naming rules and the Chord ID screen.
- [`docs/PLAN.md`](docs/PLAN.md) — the decisions, the judge's rules, each milestone's acceptance test.
- [`docs/DESIGN.md`](docs/DESIGN.md) — why it is the way it is.
- [`app/README.md`](app/README.md) — the code, file by file, and how to build and test it.
- [`docs/CREDITS.md`](docs/CREDITS.md) — every inherited thing, named.
- [`INSTALL.md`](INSTALL.md) — installing, and getting back to stock.
- [`CONTRIBUTING.md`](CONTRIBUTING.md) — how to change this firmware; the test bar a PR must clear.

---

## Copyright and licence

**© 2026 PerilCrosser** — [www.perilcrosser.com](https://www.perilcrosser.com). The name, the logo and the artwork are the owner's; the sources
in this repository are published so that the instrument can be built, studied and improved, not so that the project's
identity can be reused.

| What | Licence |
|---|---|
| This firmware's own source (`app/`, `tools/`, `docs/`) | **MPL-2.0** — you may fork it and ship it, and the files you change stay under the same licence. `base/` is MPL-2.0 as it comes |
| The boot picture and the logo | the owner's own artwork, all rights reserved |
| The staff glyph shapes in `app/gen/glyphs.h` | from Bravura, SIL Open Font License 1.1 (see [`docs/licenses/`](docs/licenses/)) |

M-VAVE and FM-1 are trademarks of their owners; this project is not affiliated with M-VAVE. Flashing third-party
firmware is at your own risk; the FM-1's bootloader is in ROM and the official firmware can always be put back.
If you would like different terms — a permissive licence, a commercial or a
non-commercial one — the licence is a decision, not a technical fact: ask, and it can be changed.
