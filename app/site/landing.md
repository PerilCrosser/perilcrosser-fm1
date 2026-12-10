# PERILCROSSER

Piano fingering practice on the M-VAVE FM-1. Name a key, name an exercise, and play it: the
score scrolls on the instrument's own screen at your pace, the keys under your hand light up,
and every note is judged the moment you strike it — one hand at a time.

![A scale waiting at the cursor, the fingering printed on the noteheads](img/scales.png "A scale on the staff, the fingering on the noteheads")

Version {{VERSION}}. Installing is at your own risk; the installer can put M-VAVE's official V16 back.

- [Try it in the browser](emu/): the same code the FM-1 runs, with sound, played with the mouse, a
  touch screen or the computer keyboard. No FM-1 needed.
- [Install](install/): from Chrome or Edge, with the FM-1 connected by USB.
- [Manual](manual/): the five pages, the four levels of help, the judge, the tempo ladder.
- [Download {{PKG}}](firmware/{{PKG}}): for the command-line installer,
  `python3 base/tools/fm1_install.py {{PKG}}`.
- [Source](https://github.com/perilcrosser/perilcrosser-fm1): MPL-2.0. Built on fm1-base and
  felucca-bsp; staff glyphs from Bravura (SIL OFL 1.1).

Six scales in all twelve keys with the printed fingering; arpeggios in every inversion; the left
hand's eight standard progressions plus one you write yourself; a Scale Flow page that deals an
endless sight-reading stream in nine patterns; four levels of help that take the aids away one at
a time; a metronome and a tempo ladder from 60 to 600 notes a minute; and a Chord ID page that
names whatever your hands hold.

No songs, no rhythm grade, no score storage — those are decisions, not omissions, and
[the plan](https://github.com/perilcrosser/perilcrosser-fm1/blob/main/docs/PLAN.md) says why.

M-VAVE and FM-1 are trademarks of their owners. PERILCROSSER is not affiliated with M-VAVE.

Installing this firmware is at your own risk; the FM-1's bootloader is in ROM and the official
firmware can always be put back.
