# The app

PERILCROSSER's firmware: the staff on the screen, the queue that waits at the cursor, and the tables the notes are
made of. This is M2, M3, M3.5, M4a and M5 (see `../docs/PLAN.md`): PRACTICE > SCALES, ARPEGGIOS or PROGRESSIONS > the
drill, the wait-mode judge with its lights, the settings SAVE keeps, REC for a Bluetooth keyboard, eight voices so that a
chord sounds as a chord, and a practice tone with some piano in it. An arpeggio's chord is walked by SELECT and its
position by the ARP button; a progression is chosen by SELECT and its three patterns by K2; the ninth entry on SELECT
is MY OWN, written degree by degree with ALGORITHM and ARP. A fifth menu entry, **CHORD ID**, is not a drill: it
shows the notes the hand is holding on a staff and names them as a lead sheet would (`Cmaj`, `Cmaj/E`, `Cmaj9`),
recomputed on every press and release (see `../docs/CHORD_ID.md`). **Every drill is a ring** - a scale's or an arpeggio's
shape as much as a progression's bars - so PLAY runs it on until STOP, and K3's ladder of seventeen speeds reaches 600
notes a minute (150 in sixteenths).

| File | What |
| --- | --- |
| `app.h` | The app's settings (name, canvas, the store's objects) and its half of the contract with the platform |
| `app.c` | The app: the shell (PRACTICE > the drill), the controls, the settings SAVE keeps, the Bluetooth keyboard, the host simulator's commands |
| `music.h`, `music.c` | The music tables: note spelling, MIDI, the six scales, the five chords, the staff grid of each clef, key signatures, the step of PLAN §2 and the score that holds one period. Our own, written from theory |
| `prog.h`, `prog.c` | The left hand's progressions (M5): the eight as roman numerals, the three patterns, each bar's chord from the key's degree and its lead-sheet name, the search for the register the staff and the panel's 27 keys both hold, the octave the player can move the period by, and the ring it repeats in |
| `chord.h`, `chord.c` | Chord ID: the interval table (34 chord types), the root/quality/bass search that names any set of held notes, and the enharmonic spelling shared by the name and the staff. Written from the sources in `../docs/CHORD_ID.md` |
| `drill.h`, `drill.c` | The drill: the three families (a scale's degrees, a chord's tones, a progression's bars) through one machine, the twelve roots in the books' key order, the shapes and patterns, two hands, the octave placement, the printed fingers, the ring that does not end, the player's own progression, and the judge of §2 |
| `voice.h`, `voice.c` | The voice (M4a, decision 46): eight two-operator voices with a harmonic modulator, a brightness that falls before the level does, the note's own decay and its strike's knock; the note ring the UI writes and the audio interrupt reads, the mixer's soft-knee limiter, the metronome's click, and `app_render` - whose body is `voice_render`, in `.ram_text`, built at `-O2` as `fm1.toml`'s `o2` unit |
| `scores.c` | M1's exercise (and, for the host's glyph sheet, a G major staff with all three accidentals) |
| `staff.h`, `staff.c` | The grand staff, its layout, the glyphs, the ledger lines and ties, the scroll and the wait gate, the ring's repeated slots, and the bars' two labels - the chord above the treble, the degree above the left hand |
| `gen/glyphs.h` | **Generated**: the nine staff glyphs, extracted from Bravura by `../tools/make_glyphs.py` |
| `fm1.toml` | Build and site settings: name, package identity, USB names, tagline, source, licence |
| `words.tsv` | The screen reader's words (fm1-reader) |
| `tests/basic.txt` | The host simulator's checks: the layout, the tables, the queue, the arpeggios, the progressions, the judge's edges (registers, legato, the beat's window, an external keyboard), the voices, Chord ID's naming and its two screens, the shots |
| `docs/MANUAL.md`, `site/landing.md`, `docs/img/` | The template's manual and site, still to be rewritten (M6) |

## Build and test

From the repository's root:

    tools/dev.sh                  # the browser emulator, published to the dev server
    tools/dev.sh --host           # the host simulator and its checks (fast), the samples' tones with them
    tools/dev.sh --host --case ring-seam   # one case alone (a block that owns its state: reboot + absolute settings)
    tools/dev.sh --host --until-case ID    # the script up to the end of one case
    tools/frame_check.sh [MS]     # both builds to the same moment; their frames must match pixel for pixel
    tools/build_fw.sh             # the device package: needs the AC79 SDK and the JieLi toolchain (~/fw-AC79_AIoT_SDK,
                                  # ~/.jieli/toolchain; the script says which variable overrides which)
    tools/publish_fw.sh           # the device package, under its version, to the dev server and ~/Downloads

`tools/dev.sh --host` runs `tools/audio_check.py` on the WAVs the script recorded: the tones of a chord and of the
eight-key cluster, and the peak the mixer's limiter leaves. It also runs `tools/label_check.py` on two pairs of frames the
script dumped: a progression's labels - the chord and its degree in one string - are 178 pixels of ink above the treble
staff at GUIDE and none at BLIND, and 178 below the bass staff when the part is written an octave up. Both read a
file with the standard library only.

A device package (not needed for M1) takes the JieLi toolchain and the AC79 SDK:

    JIELI_TOOLCHAIN=~/.jieli/toolchain AC79_SDK=~/.jieli/ac79-sdk python3 base/tools/build.py app

## The glyph table

`gen/glyphs.h` is checked in, and no build step needs the font. To regenerate it:

    python3 tools/make_glyphs.py

The tool fetches the pinned Bravura revision into `tools/assets/bravura/` (git-ignored) and checks its SHA-256. Bravura
is SIL OFL 1.1: `../docs/licenses/OFL-1.1-Bravura.txt` and `../docs/CREDITS.md`.
