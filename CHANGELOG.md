# Changelog

All notable changes to PERILCROSSER are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/);
the version numbers follow [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2026-12-06

Initial public release.

Try it in the browser first: [the emulator](https://perilcrosser.github.io/perilcrosser-fm1/emu/)
runs the same code with sound — no FM-1 needed. The [install guide](INSTALL.md) covers the
device; the [manual](https://perilcrosser.github.io/perilcrosser-fm1/manual/) covers every screen.

- **203,000+ unit checks** in the host simulator and **488 scripted assertions** driven through
  the emulated panel run on every commit; the browser build and the device build are compared
  pixel for pixel on every screen.
- Every release is built from source on GitHub by CI, with signed build provenance.
- It installs over the official firmware (V15 and V16) and returns to it, and installs over
  another community firmware and back — all verified on real hardware on 2026-12-06; both FM-1
  flash chips supported (JEDEC `0x856014` and `0xB36014`).

### Added

- **Five pages**: Scales, Arpeggios, Progressions, Scale Flow and Chord ID.
- **Six scales** in all twelve keys, four shapes (one octave, two octaves, two up, the
  four-octave climb), either hand, with printed fingering on the four diatonic scales.
- **Arpeggios**: major, minor, maj7, dom7, min7 — twelve roots, every inversion, one or two
  octaves, with the charts' fingering.
- **Left-hand progressions**: eight standard turns in three patterns (BLOCK, BROKEN 1, BROKEN 2),
  plus **MY OWN** — eight bars of your own degrees, drawn on the staff as you write them.
- **Scale Flow**: an endless sight-reading stream in nine patterns (`WANDER`, `FLOW`, `SEQ 3`,
  `SEQ 4`, `3RDS`, `TRIADS`, `7THS`, `INV 1538`, `BRK 8VE`) over a window of one to three octaves,
  either hand, dealt as you play and never dealt the same way twice.
- **Four levels of help**: GUIDE, FRAME, ANCHOR, BLIND — the aids taken away one at a time.
- **The judge**: green on the played note, red while a wrong key is down, amber for a chord note
  still owed; the queue never moves on a wrong note; chords wait for their bar.
- **Metronome**: 4/4, accented downbeat, notes counted only inside the beat's window.
- **Tempo ladder**: seventeen gears, 60–600 notes a minute (ABRSM Grade 8 guide 176).
- **Chord ID**: live naming of whatever your hands hold — triads, sevenths, extensions, slash
  chords.
- **GLO** sends the sound to a digital piano over Bluetooth or USB while the judge keeps working
  in silence; **REC** pairs a Bluetooth MIDI keyboard; **SAVE** keeps key, shape, pattern, tempo,
  help level and octave.
- Eight-voice practice tone with a piano's shape, fully synthesized — no samples.
- Installs over the official firmware (V15 and V16) and returns to it, and over another
  community firmware and back (all verified on real hardware, 2026-12-06); both FM-1 flash
  chips supported
  (JEDEC `0x856014` and `0xB36014`).

### Known limitations

- One hand at a time, by design; no hands-together drills (see `docs/PLAN.md`).
- The Bluetooth MIDI pairing list holds a small number of devices.

---

Installing this firmware is at your own risk; the FM-1's bootloader is in ROM and the official
firmware can always be put back.
