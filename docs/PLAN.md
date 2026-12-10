# PERILCROSSER - the plan (revision 2)

Everything that is planned lives here: the decisions, what exists today, each milestone with what it must do to count as
done, the judge's rules in detail, the layers after the scales, what is out of scope, the risks, and what is still open.
`docs/DESIGN.md` is the longer reasoning; this file is the working plan.

Revision 2 folds in an external review of revision 1: the vertical pixel budget, the polyphonic step, the key signature,
the 27-key limit on pieces, and the sample budget. Each point says what changed and, where I did not take the advice as
given, why.

Repository layout:

```
~/PerilCrosserFM1/            this repository
  app/                        the firmware: app.c, app.h, fm1.toml, tests, site
  base/                       fm1-base + felucca-bsp, submodule (the platform, MPL-2.0)
  docs/                       DESIGN.md, PLAN.md
  tools/dev.sh                build for the browser or the host simulator
```

Development loop: `tools/dev.sh` builds the firmware to WebAssembly and publishes it to the
emulator host at **https://emu.perilcrosser.com/** (a tunnel with a trusted certificate, so the
audio worklet is allowed to start). A change is a rebuild and a page reload, not a flash.
The emulator is behind an access gate during development and opens to everyone at release.

---

## 0. What this is for (the owner's words, tightened)

**The aim is hands that can comp.** Not repertoire, not a recital piece, not a seven-note voicing. The owner wants to sit
at a keyboard, name a key and a progression, and have the left hand play it - in any key, without hunting - while the
right hand moves freely on that key's scale. That is what "learn the piano" means here: the technique that makes the
instrument usable.

So the exercises are the boring ones, done properly, because they are the ones that train the hand's geography:

1. **Scales** and **arpeggios** teach the hand where the keys are in every key, one hand at a time.
2. **Chord progressions in the left hand** are the next layer and the owner's favourite: the shapes of the common
   progressions, the moves between them, and the travelling broken chord - root, fifth, octave, tenth, two octaves up and
   back - which is what an accompanist's left hand actually does. Hearing a progression and finding it must become one
   motion.
3. **The right hand stays free** in that layer: it plays on the scale, or improvises, unjudged. The drill teaches the
   left hand the harmony; the melody is the player's own.

Therefore, and explicitly:

- **hands are practised separately**; playing both hands together is not a goal of this firmware (PLAN §5 keeps it out);
- **pieces are deferred** (they were M5; they are M7 now, and they wait);
- **nothing is scored** (decision 29): there is no verdict and no record, and the drill runs on until STOP (decision 47).

## 1. Decisions

### 1.1 The product

| # | Decision |
|---|---|
| 1 | **A firmware of its own**: its own repository, its own identity, not a fork of anything. |
| 2 | **Name: PERILCROSSER** - package identity `FM-1_70xxyyzz`, USB name `PERILCROSSER FM-1`. |
| 3 | **English only** for now. |
| 4 | **The staff on the screen**, sliding **right to left, smoothly, at the player's pace**. Two staves, treble and bass, one time axis, the hands told apart by staff. **One scroll engine everywhere** - no page turning, not even for pieces. |
| 5 | **Written from scratch.** No code copied from any other firmware. The platform (fm1-base, MPL-2.0) and the music font (Bravura, SIL OFL 1.1, extracted by our own tool) are the only inheritances. |
| 6 | **Notation before sound.** The two-operator voice stays until M4. |
| 7 | **No rhythm scoring.** Wait mode only. |
| 8 | **The fingering rule**: an exercise is offered only if its fingering exists in print. |
| 9 | **No on-screen key strip.** The 240 px belong to the staves; the LEDs on the physical keys are the key view (see 3.1). |
| 10 | **Finger numbers sit on the noteheads** (above in the treble staff, below in the bass staff), and fade with the help level. |
| 30 | **The aim is comping, hands separate.** The firmware exists to make one hand at a time fluent: scales and arpeggios for the geography, then the left hand's chord progressions - the owner's favourite - so that naming a key and a progression and hearing a progression become the same motion. The right hand is left free on that key's scale. Hands together is not a goal here (see §5), and a complex voicing is not a goal either: the common progression played cleanly is the point. |
| 31 | **Chord progressions are the next layer, before pieces, and pieces wait.** They were the fourth row of §4's table of layers; they are M5 now. The three pieces of decision 17 are not dropped, they are deferred to M7: no arrangement, no song format, no repertoire until the hands are the thing they should be. |
| 45 | **Eight voices, and the mixer has a ceiling.** A chord is heard as its notes (M4a): eight two-operator voices, an envelope each, allocated by strike order - the same note retriggers its own voice, a free one is taken, else the one let go, else the oldest held. Under 0.70 of full scale the mix is the signal itself (a triad is untouched); above it a tanh knee reaches 0.90, so eight voices, a stolen one and the click cannot wrap the 24-bit output. The interrupt reads a ring of note events the UI writes, so it never touches the drill; the render's body runs from `.ram_text`. |
| 46 | **The practice sound is a small synth with a piano's *shape*, not a piano.** The owner's bar: while a hand learns the fingering the note should sound struck rather than switched on, and when the playing is real the digital piano is the sound. So the tone keeps four cheap properties of a struck string and buys nothing else: the modulator runs with the carrier (1.0006 of it), so the partials are the harmonic series instead of a 2:1 modulator's odd-only ladder - the reedy, electronic half of 0.4.0; the brightness has its own envelope, falls faster than the level and settles at a small residual index rather than at a bare sine; the level's decay is the note's own, halving its time constant an octave up, so a bass note rings and a treble one goes; and every strike carries a short low-passed knock of its own, gone in 50 ms. **No velocity layers and no samples**: the panel's keys have no velocity, the aim is the hand's geography rather than dynamics, and this is a practice sound. A sampled voice (M4b) stays available as a later option; nothing here needs it. |
| 47 | **Every drill is a ring, not just the progressions.** M5's ring was the right shape for a practice loop, so the scales and arpeggios take it too: the score holds one period and the staff draws it again and again, so the exercise runs on until PLAY stops it. The owner's words: "after the last note it does not move - I want PLAY to play on, and the score itself is the same every time, so it should just keep extending." A one- and two-octave shape therefore repeats note for note, and a climb turns back to the bottom of its period - with the one correction of decision 49, that the bottom tonic is struck once at the seam and not twice. `drill_tick` wraps instead of setting `done` in every family. |
| 48 | **K3's ladder climbs to 600 notes a minute.** One note is one step, so the setting is notes a minute; 600 is 150 in sixteenths, the top of the band conservatory students practise at (126-152), a little under ABRSM's Grade 8 guide of 176 in sixteenths (704 notes a minute). The books' first six gears (60, 72, 84, 96, 108, 120) keep their places so a stored setting means what it did, and eleven rungs climb from 120 in steps a hand can hear (132, 144, 160, 176, 200, 240, 280, 320, 400, 480, 600). The green dwell and the wait-mode glide shrink with the beat, so the tempo is the pace: without that, the old flat 300 ms held every drill to 200 notes a minute however far the knob was turned. |
| 49 | **A ring's two turns strike once each: the period stops on the second degree.** The written scale runs tonic-to-tonic and back to the tonic, and decision 47 looped that line as it stands - which doubles the bottom tonic at the seam and leaves the top one single, so the thumb plays a note twice that the little finger plays once. The owner heard it (2026-11-17) and asked what real practice does; the answer is that both are the same turn and both strike once. The loop a scale is actually practised in is **14 notes** (8 up, 6 down: "one full cycle is 14 notes", Nathaniel School's rhythm lesson), the turning note *sounds once* (the piano-journal formula chapter), and an extra repetition at the turn "changes the rhythm" (Vienna Piano School's ABRSM preparation, 2026-11); the teacher who taught the doubling is the minority case, answered on Music StackExchange with "I've never heard of it being repeated myself, nor seen it that way in scale books… Do it without the repeated note", and Kotchie's method book asks for a scale "up and then down, 3 times without stopping at either the top or the bottom". A single reading of the scale still ends on the tonic - that is the printed 15 notes and the one-pass form of a drill; a ring cannot, because the next period's first note *is* that tonic. `shape_degrees` therefore comes down only to degree 1 (14 notes for one octave, 28 for two; a triad 6, a seventh 8), and every drill is a ring, so the rule holds everywhere: both ends of every exercise, scale or arpeggio, are struck once. |
| 50 | **A chord is coloured note by note.** The judge colours a step, but a chord struck as a set cannot say *which* of its notes was missed when the whole step shares one colour: the owner, practising BLOCK, played C E A instead of C E G and saw all three noteheads turn the wrong-colour amber, which tells him that the chord failed and not where (2026-11-17). So the step at the cursor - once the queue has arrived at it - is painted per note: a note whose pitch the hand is holding is green, the ones still owed keep the step's colour (amber while it waits, red when its beat has passed), and letting a note go takes its own note back to amber. The harmony is no longer all-or-nothing; the shape of the miss is on the staff. A single note's step is unchanged (there is nothing to tell apart, so a wrong key still turns it red), and a wrong key in a chord no longer paints the whole chord red: it holds the queue, and the note still owed is the mark of what is missing. Nothing green is ever drawn ahead of the cursor: a note held for the next bar waits for the bar to arrive before it shows its green, which is the ring's own rule. |
| 51 | **An octave-up progression that crosses middle C is written across the two staves.** Before 0.5.27 OCT+ moved the whole period onto one staff, and where the treble staff did not hold it whole, the low roots of the broken figures were written under its second ledger line - G3 and A3, which belong to the bass staff and which the owner read exactly that way ("a note drawn under the second ledger line below the treble - why not on the bass staff?", 2026-11-17, in the canon's BROKEN 1). `transpose_split` (prog.c) now writes an octave-up period the way a score writes a part through the middle of the grand staff: below middle C on the bass staff (the lower one, its own clef), from middle C up on the treble. The bass staff still takes the whole period where its room holds it; the split is the second placement, and it also gives BROKEN 2 an octave up (its low roots used to make the octave impossible) instead of `NOT ENOUGH ROOM`. A step is one staff (a chord cannot straddle), so a chord must fit one of them; the broken figures have one note a step and cross note by note. |
| 52 | **The menu is the way in: a carried octave that does not fit comes back to the frame.** The octave is one setting for all three families, and a knob turned in one family stayed turned in the next: enter SCALES after a progression's BROKEN 1 at OCT+ and a two-octave scale cannot be drawn an octave up, so `menu_enter` refused and the player could not open the scale drill at all (the owner, 2026-11-17). The menu entry is not a change the player asked for, so it now retries at the frame's own octave (`OCT 0`) when the stored one does not fit, says `OCT 0` in the message band, and opens the drill; the octave knob still moves it again. A genuine refusal (no room at any octave) still stays in the menu with `NOT ENOUGH ROOM`. |
| 53 | **The period just played keeps its colours as it scrolls off behind the cursor.** A ring keeps one set of marks, the period at the cursor's, so the wrap cleared them and the staff drew the copy behind the cursor from the new, empty ones. At 600 a minute the owner climbed a C major scale and came back down: on Re, the period's own last note, the tonic the next period begins with stood amber at the cursor and Mi and Re - green a frame before - were drawn white ("照道理说 Mi 跟 Re 应该还是绿色的，因为我弹对了的话", 2026-11-18). Each step now carries a second byte (`step_t.mark_prev`): at the wrap the finished period hands it its marks, and the staff draws the copy behind the cursor (`k = -1`) from those, so a note played just before the seam keeps its green while it is still on the screen. The period at the cursor still starts clear and the copy ahead of it (`k = +1`) is still unplayed - nothing green is ever drawn ahead of the cursor, as decision 50 holds - and a mark is a colour, not a score: nothing is counted. |
| 54 | **The placement spends the fewest ledger lines, and a period that crosses middle C may be written across the two staves.** A one-octave G major right hand is G3..G4, the tonic nearest middle C; until 0.5.32 the whole line stayed on the treble staff (the bass clef cannot hold G4 inside its two ledger lines), so G3 was drawn under the second ledger line while the bass staff, drawn and empty, sat below unused - and the owner asked the right question: "why not write it on the bass staff, which has nothing in it at all? The two staves are one system, not each other's exclusion" (2026-11-18). `place()` (drill.c) now measures all three placements - whole on the treble, whole on the bass, or split at middle C (below it on the bass, from it up on the treble, decision 51) - and takes the one with the fewest ledger lines; a single staff wins a tie, because one line in one clef reads better than one that changes staff. G major's one octave is now G3 A3 B3 on the bass and C4..G4 on the treble: one ledger line in the whole period, at C4, where two hung under the treble. C major's one- and two-octave shapes and C3's are unchanged, already as cheap on one staff as split. The hand is still the fingering and not the staff: a right-hand scale is written where its notes live. |
| 55 | **PLAY runs on through a change of exercise.** A knob turned inside the drill was a full stop: K1's key, K2's shape, ALGORITHM's hand, SELECT's scale or chord, ARP's position and OCT's register each rebuilt the score and paused it, so a player running the drill who changed one pressed PLAY again every time (the owner: "I don't want to press PLAY again after every change", 2026-11-18). A change of exercise is now one drill with another exercise in it: the score is rebuilt, the queue and the judge stand at the new exercise's first note, and PLAY keeps running - the metronome's beat starting again at that note, so the click and the first note still meet. A change made while the drill is stopped does not start it, and the two entrances that are not settings - the menu's entry and SEL's "from the first note" - still stand at the first step, so nothing starts under the player's hand unless they left it running. |
| 56 | **A test case owns its state, and the host can run one.** `app/tests/basic.txt` was one continuous session: every block inherited the screen, the key, the gear and the drill's step from the block before it, so a behaviour change that invalidated one block's assumption failed three blocks later, and no case could be run alone (0.5.32's PLAY change took ten whole-script runs to align, five of them on `press PLAY` lines that had assumed a setting change stopped the drill). Three things answer that, all host-side: a line `# @case ID` names a block (the next such line ends it; it is a comment, so the platform's own host, a submodule of fm1-base, reads the file unchanged and nothing forks it); `tools/host_case.py` writes the wanted block out and runs the host on it - `--case ID` one case and nothing else, `--until-case ID` the script to the end of one (a whole suite is 8 s, the case `ring-seam` 21 ms) - and a name that does not exist fails loudly; a case that wants to be runnable alone begins with `reboot` and states its needs in absolute terms - `set root 0`, `set speed 16`, `set metro 1` - because a knob's turn is relative. `reboot` is now a real one: `app_host_reboot()` puts every app static back to what the device's zeroed RAM holds before `app_init()` lays the store's settings over it (until 0.5.32 it called only `boot()`, so the screen, the open modal and the blink's clock survived a line that said reboot - a reboot in name only, and a block that trusted it was reading the block before it). A pixel check was also too weak to catch the bug it was written for: `tools/ring_check.py` accepted any green at or behind the cursor, so a frame that drew the tonic green and the two notes behind it white passed; it now takes `--expect-green-columns N` (a chord is one column) and `--expect-cursor-clear`. |
| 26 | **The keys are offered in the practice books' order**, not up the chromatic ladder: K1 walks the circle of fifths - C G D A E B F# Db Ab Eb Bb F for a major key or an arpeggio's root, A E B F# C# D G C F Bb Eb Ab for a minor key - one accidental more each notch, the white-key group before the black-key group. The chromatic sweep is a warm-up for a player who already has all twelve, not the order of the lesson, and a drill that walks it teaches the keys out of order. The stored root is the tonic's pitch class in every family, so a change of scale changes the mode and never the key: F major's SELECT is F minor, not its relative D minor, and only K1 moves the tonic. |

**The scale catalog (2026-12-10, the keydex port).** SCALES holds 27 scales, the books' order of teaching first and
the rest appended after, in six groups:

- **the books' six**: major, natural minor, harmonic minor, melodic minor, major and minor pentatonic;
- **the church modes** (five): dorian, phrygian, lydian, mixolydian, locrian - each a rotation of a major scale, so
  its key signature is the parent major's and a natural mode needs no written accidental;
- **the blues** (two): minor blues and major blues;
- **bebop** (four): bebop dominant, bebop major, lydian dominant and altered - the improvisers' eighth-note scales,
  two adjacent degrees sharing one letter;
- **the symmetric** (three): whole tone, diminished half-whole and diminished whole-half;
- **the exotic and the world** (seven): phrygian dominant, double harmonic, hungarian minor, hirajoshi, in sen,
  egyptian and chinese zhi.

The first six indices are persisted and never move; every later scale is appended, so a stored scale index keeps its
meaning and SET_VER is untouched. The synthetic scales have no single written signature that their degrees obey: they
are written with none, their accidentals on the degrees themselves, and any degree that would print a double
accidental is respelled with its enharmonic neighbour (`scale_note`) - the staff carries one accidental only. Only
the four book scales with a printed chart carry fingering (decision 34); the other 23 carry none.

### 1.2 Notation

| # | Decision |
|---|---|
| 11 | **A key signature is drawn in a fixed column** beside the clef; accidentals appear on the notes only when they depart from it. |
| 12 | **A courtesy accidental** (a faded # or b on a note that the key signature already implies) is added at the high help levels and disappears at the low ones. |
| 13 | Glyphs extracted in M1: treble and bass clefs, notehead (hollow and filled), stem, **natural**, sharp, flat, **tie**. The tie's *meaning* is M5; the glyph is cheap now. |
| 13b | **Four help levels**, and exactly what each one takes away: |

| Level | Lights | Staff |
|---|---|---|
| **GUIDE** | the expected note bright, the scale's notes and the root at the mid level | finger numbers, courtesy accidentals |
| **FRAME** | the same | finger numbers; no courtesy accidental, no note name |
| **ANCHOR** | the roots only, at the mid level | nothing extra: the staff as written |
| **BLIND** | nothing | the staff alone; the notes are where they are, the lights are gone |
| 14 | **A step is polyphonic from the start**: it carries a set of expected pitches (up to 6) and, where a note must be struck again, a retrigger mask - even while M2 only ever fills in one note (see §2). |
| 15 | **Seek: PRESET moves the queue along the exercise**, a notch a step, clockwise later. The step it lands on waits at the cursor, so a bar that went wrong can be wound back to and played again. |
| 16 | **The exercise's octave: OCT- / OCT+** transpose the exercise and the keys together, so the same keys play it an octave up or down. The staves follow the hands, not the other way round: each staff takes the clef (treble or bass) that holds its hand within two ledger lines, so a high left hand is written with a treble clef on the lower staff instead of five ledger lines above a bass clef. |
| 27 | **A fingering table is read the way the chart is printed**: per pitch class and per hand, the tone digits the book gives, and, where the book names them, the digit it gives the octave note and the one that begins the next octave. The black-key arpeggio charts are of that kind (Db right hand 2 1 2 4, the 4th finger on the octave), so they carry two extra numbers rather than being left empty; the sevenths are one position on every root (four fingers over a seventh), so their rows do not vary with the root's colour. Nothing is invented: where no chart exists the row is empty and the drill prints no number (decision 8). |
| 32 | **The judge is the player's, at any register, and the beat decides when.** The note mask covers MIDI 0..127, so a low register after OCT-, a chord tone and an external keyboard's note are all judged (the stage review's finding: the old mask stopped at F3 and let a step be taken by the next note). The green dwell is a *display*: it never clears a note that was struck early for the step after it, and a later key never extends it. Inside the window a held note counts when the beat arrives. |
| 33 | **A key is spelled like a key.** Key signatures come from the tonic's spelling rather than its pitch class (Eb minor writes six flats, not six sharps), and an arpeggio's root takes the spelling its quality lives in - C# minor rather than Db minor, which would need Fb. The pitch class is what the keys are indexed by; the spelling is what the score says. |
| 34 | **A finger number is printed only where a chart is in hand - and the charts are one teacher's, read two octaves at a time.** Decision 8's silence was for a combination no book prints; the black-key group is the second half of the curriculum, so its rows are printed like the white keys'. A row is one chart, eight digits from the tonic to its octave, by mode (major, minor, melodic minor) and by pitch class and hand, and it is the **two-octave** chart read back, because a scale is practised climbing: one octave and a continuous two-octave run must be the same hand. The owner's piano teacher ruled on every cell where the printed sheets disagree (2026-11-17 and -18; Twedt's *Scale and Arpeggio Fingering Sheet* and the Bellingham Music Teachers Association's chart were what they were compared with), and his rules are the table's: **"黑键起手的调，右手一律从 2 或者 3 起手、拇指不上黑键"** - so the five black-key majors all start on 2 in the right hand (Db 2 3 1 2 3 4 1 2, Eb 2 1 2 3 4 1 2 3, F# 2 3 4 1 2 3 1 2, Ab 2 3 1 2 3 1 2 3, Bb 2 1 2 3 1 2 3 4) where Twedt and Bellingham print Eb and Ab from 3 and Bb from 4; **Gb major's left hand 4 3 2 1 3 2 1 2** ("最高音改用2指" - the octave note on 4, only the run's last note on 2); **C# minor's and F# minor's right hand 2 3 1 2 3 1 2 3**, C#'s left hand 3 2 1 4 3 2 1 3; **Ab (his G#) minor** right hand 2 3 1 2 3 1 2 3 and left hand 3 2 1 4 3 2 1 3 - the one cell whose thumb lands on a black key (the seventh degree), where the books print 3 2 1 3 2 1 4 3 to keep it white; **Bb minor's right hand 2 1 2 3 1 2 3 4**, its major's; the **melodic minor** is its own mode, its climb's raised sixth and seventh read as the tonic major's keys (C# and F# 2 3 1 2 3 4 1 2, Eb 2 1 2 3 4 1 2 3, Ab 2 3 1 2 3 1 2 3) and its way down the natural minor's notes ("上行升高六七级，下行还原"), one set of digits serving both; and the arpeggios' second inversion stays 1 2 4 ("123和124都可以，大部分用124"). A minor key's row is the natural minor's, which is the harmonic minor's too ("和声，自然，同指法"). The octave note is derived from the row (a chart that starts on the thumb lets the thumb take it, one that starts on 2, 3 or 4 keeps its closing digit there) and the second octave continues on the row's own tail, with one rule: where that digit would repeat the one the crossing used, it moves up one (2 3 1 ... crosses on 3 and goes on 4 1 2 3 ...), since one finger cannot play two notes in a row. Four invariants are tested: the thumb on a white key (with the one Ab-minor left-hand cell marked), no two notes of a run on one finger, each key's two-octave run digit for digit against his table (36 runs, three modes), and a melodic minor's climb raised with its way down natural. The pentatonic scales print none: no single chart is printed for them, and none will be added (the owner's call, 2026-11-17) - a five-note scale is a hand position and an ear, not a scale that is climbed. |
| 35 | **The audio interrupt makes sound and nothing else.** `app_render` runs in the ALNK0 DMA interrupt; the MIDI queue is read and the drill judged in the main loop, where the UI also writes it. (The host and the browser are one thread, so no test can show this; the device can.) |
| 38 | **The boot picture is 208 x 208 and one byte a pixel.** The logo is full-bleed artwork, so the screen's frame is its margin: 208 px leaves 16 px round it on a 240 px panel. A 256-colour palette and an index byte a pixel is 43 KiB where the same picture in RGB565 would be 86, and the boot expands it a band of rows at a time through the palette, the buffer in the pool. `tools/make_splash.py [--px N]` regenerates it. |
| 44 | **With SEQ on, a note is taken and the queue arrives on the next click.** The queue stays the player's, as in wait mode: a wrong key, or a beat that passes unplayed, holds it and marks the step red (decision 24). What the metronome adds is *when* it moves: a note that is taken sends the queue on in the time that is left of the beat (`staff_glide`), so the next note's head is on the cursor at the instant the next click sounds - play each note on its beat and the score and the click never part. At PLAY the first note starts one slot behind the cursor and glides in over one beat, so it too arrives on the first click; a note played late glides for the time that is left (it must still land on the click), one played early arrives at the click and waits there. Wait mode is untouched: there the step moves 300 ms after the note that took it, and the green is seen. |
| 43 | **The panel is painted a half a frame, and everything drawn in a half goes into that half's canvas.** A 240 x 120 half is 57.6 KiB, about 10 ms at the panel's rate - inside its 16.7 ms refresh; both halves are 21 ms, which is not, and the FM-1 has no TE line to hide the seam. So the app sends one transfer a frame, alternating halves (each half therefore 30 times a second, which at 22 px a second is under a pixel of travel), and the HUD, the knobs' line, the footer and the two lower lines are drawn into the canvas before it goes out instead of being sent as three or four extra windows. The modal is the one band that crosses the halves and keeps a transfer of its own. This is what the flicker was: six transfers, 140 KiB, 25 ms a frame. |
| 42 | **SAVE never lights up to ask.** It is a working button like the others, so it glows faintly, but nothing makes it bright: a player who wants to save saves. (The store's dirty flag still exists, for `SAVE` itself and the tests - it is not a lamp.) |
| 41 | **The instrument's own voice is a switch: GLO.** The FM-1 speaks when a key goes down; GLO silences it, so a digital piano connected over Bluetooth or USB is the sound, and the drill goes on judging (the keys, the lights, the queue) in silence. The metronome's click is not the voice and always sounds - a player in headphones wants the beat and not the piano - and the switch also covers a Bluetooth keyboard's own notes. A mute while a key is down takes that note away at once rather than leaving it hanging. The setting is kept with the rest (SAVE). |
| 40 | **The logo is the platform's own boot picture, and the app does not hold it.** Until 0.5.26 `app_ui_init` blitted the picture a second time and kept it for two seconds, which the owner saw as a blink followed by a padded wait: the platform had already drawn it, and the app's re-draw and hold were the app talking over the boot. Since 0.5.27 the app paints no splash of its own: the picture is on the panel for exactly the time the platform's boot takes (about half a second on the device), and the practice's first frame paints over it. `APP_SPLASH` / `app_splash` remain for the platform and for the `view splash` shot. |
| 39 | **Every published package carries its version.** `APP_VERSION` in `app/app.h` (milestone major.minor plus the fix count: 0.3.5 was the first), the menu shows it at the right of its title row beside the product's name and mark, and `tools/publish_fw.sh` publishes `PERILCROSSER-FM-1_v<version>.fwsc` plus its sha256 and a line in `versions.txt` - so two downloads never collide, and a device and a file can be told apart. A version already published with other bytes is refused: bump the version, never overwrite. |
| 37 | **The panel's lights are written once a frame, and they say two things.** What is *lit*: the note to play, the keys held down, the buttons held - and PLAY, which since 0.5.24 blinks (lit, dark, lit, dark, half a second each way) while the drill's queue is running, against the steady mid glow it holds at rest; that light is now what says WAIT or STOP, and the HUD's own word for it is gone. What is *live*: the buttons that do something on this screen, and - at GUIDE and FRAME - the exercise's own notes and the root, all at the mid level with the glow left under it (SEL, SAVE and REC always; PLAY, HOME, SEQ, ENV and the octave pair in the drill; ARP in the arpeggio family; an octave key only where pressing it would change something). The hint keys sat at the glow alone - **DIM HI, the panel's own default** - until 0.5.18, when the player still read them as too faint on the device: the panel has no level between the glow and the mid one, so the whole hint set takes the mid step, the root with it (a root alone a step darker read as a mistake, and the note to play stays the only lit key). Writing the matrix twice a frame with two different masks tears it against the panel's 910 Hz scan, which a player reads as flicker; the platform is written for one write a frame and the fork does exactly that. The encoders have no lights, so the screen names them: **the control in the HUD's own face** (the size the key's name has, in white) and what it does in the tiny face and grey, two spaces between the two and a wider gap between the pairs. **One line above the staff** at y=23, centred - `K1 KEY K2 SHAPE K3 TEMPO K4 HELP`, the arpeggio's `K2 OCT` - high under the HUD, because the two ledger lines above the treble staff want that room; and **two lines at the very bottom**, right-aligned at y=214 and 226 - all of one size, the control white and its job grey, since a larger control read as a heading - the buttons above (`SEQ CLICK`, `GLO SOUND`, `ENV KEYS`) and the encoders below (`SELECT SCALE`, `ALGO HAND`, `PRESET SEEK`; the arpeggio's `SELECT CHORD`, `ARP POSITION`). The rows swapped at 0.5.25 for the footer's ask: the buttons' band is the shorter (its first glyph at x=91), so NEEDS PIANO can sit on its row without meeting it. They sit below the lowest finger number a drill can place (a second ledger line's, which ends at y=212), so even C2's exercise shows them; each row's left end stays the footer's - the help level (`GUIDE`..`BLIND`) in its corner at y=227, where the encoders' band starts at 55 and the widest level, `ANCHOR`, ends at 38, and `NEEDS PIANO`, which only some exercises ask for, above it at y=214, where the buttons' band starts at 91 and the ask ends at 58 (0.5.25, the owner: the permanent level keeps its corner and the occasional ask goes above it) - and each hint band is only as wide as its text so the two never meet. A band that has to fit *between* things - the earlier y=196 - was the wrong place: the drill's own finger numbers reach 212. PLAY, HOME and SEL are left out: a player can see what they do, and the old line called the SELECT **knob** "SEL", which is the *button* beside it - the knob now wears its own name. |
| 36 | **An exercise the 27 keys cannot reach says so.** When a note of the current exercise is outside F3..G5 in FM-1 mode, the footer and the reader say `NEEDS PIANO`: the drill still draws and judges it (for a piano of one's own), but a player on the panel alone is told why some keys stay dark. Since 0.5.24 the word is drawn only while no piano of one's own is connected (REC's Bluetooth keyboard, the same link the drill's notes come in on), and while it is drawn it blinks: the owner, looking at the screen, asked that the ask be noticed rather than sit there as furniture. |
| 29 | **Practice is not graded.** No record, no error count on the screen, no verdict at the end of a round: the judge still colours the step (green once played, red while a wrong key is down - and, in a chord since 0.5.26, note by note: the ones the hand holds green and the ones still owed amber, so a half-formed chord shows which note is missing) because that is the teaching, but nothing is totalled, stored or compared with last time. A player who finishes has finished; one who does not start again. The settings SAVE keeps are the drill's, never a score. |
| 28 | **An arpeggio has positions, and the panel's ARP button walks them**: the root, then the inversions the chord can hold - three for a triad, four for a seventh - because a graded syllabus and the music itself ask for them, not only the root. The inverted positions use one chart per quality and hand (that is how the books print them, "the same in every key"); the root position keeps the per-key chart. |

### 1.3 Pieces and scope

**Pieces are deferred (decision 31):** the decisions below stay written down for the day they come back, and nothing here
is being built before the left hand's progressions are.

| # | Decision |
|---|---|
| 15 | **Pieces (M5) are arranged to fit within the 27 keys** *on the FM-1's own keys*: the two hands, sounding together, never need more than `F#3..G5`. On a piano of your own, the notation is played as written and judged by relative octave (as the scale drill already judges), so a three-octave piece is fine there. |
| 16 | **No automatic octave shift** inside a piece in v1. An arrangement that needs one is not yet an arrangement. |
| 17 | **First three pieces**, all public domain: **Beyer op.101 no.1** - the five-finger study in C, which for the 27 keys is transposed to **F major** so both hands' five-finger positions sit inside F3..G5 (right F4..C5, left F3..C4), played as written on a piano; ***Ode to Joy*** within two octaves; the ***Minuet in G*** (BWV Anh. 114) arranged so the left hand stays on the device's keys. |
| 18 | **Earlier experiments outside this repository are frozen** after one pull request: the drill was offered upstream, and work moved here. |
| 19 | **Transport: PLAY.** It stops the queue and lets it go on where it stands. An exercise does not end (decision 47): the last note wraps to the first, so PLAY is the only thing that stops it. |
| 20 | **The screen tree.** The firmware opens on the product's own page - the mark, the name ("PERILCROSSER" over "PIANO PRACTICE") and the version, then the list of exercise types: the SELECT knob moves the highlight, SEL goes in, HOME comes back up. The drill is the third level (the menu > SCALES > the drill); an exercise joins the list when its milestone lands. The list is the three that shipped - SCALES, ARPEGGIOS, PROGRESSIONS; **PIECES left the menu at 0.5.21** (the owner: a row that only says LATER is not worth a place on the product's page), and it returns with M7 if M7 ever comes. |
| 21 | **SAVE keeps what was set.** The drill's scale, key, shape, tempo, hand, help and octave, and the Bluetooth keyboard's name, in the app's own store object; the next visit starts with them. |
| 22 | **REC is the Bluetooth keyboard.** A press scans for MIDI devices and lists what it finds; ALGORITHM picks one; REC connects it, and REC again lets it go. The keyboard it connected last is remembered by name and comes first in the next scan, so the usual case is REC, REC. Playing the drill on a real keyboard is half the firmware's point. |
| 23 | **The beat is the player's own step.** Every step that is played is a beat: a low tick under the keys (70 Hz, ~50 ms), the PLAY light bright on it (mid between), and the canvas a step lighter for 90 ms. In wait mode the playing is the clock, so there is no separate metronome to drift from the notes; a fixed-tempo click track would be another mode, and is not this one. |
| 24 | **The metronome is a switch, SEQ.** Off (the default): any correct note moves the queue on - wait mode as before. On: the click and the canvas pulse keep 4/4 at K3's tempo with the first beat accented, and a note counts only inside a window a quarter of a beat wide on either side of a beat (250 ms at 60, 125 at 120); the right note outside it does not count, a wrong key is an error, and a window that closes unplayed marks the step red and counts, while the click carries on. Any beat's window will do - the first note need not be the bar's downbeat. The setting is kept with the rest. |
| 25 | **A fourth shape, RUN UP (M2.5).** The three shapes are literal: one octave up and down, two up and down, two up. The exercise a pianist calls "the four-octave climb" is one of its own: from the tonic to the highest tonic octave the drill's range holds (C2's climb ends on C6, two ledger lines up), split across the two staves where it crosses middle C. **No 2 DOWN**: `2 OCT` already descends through the same notes with the same fingers. **RUN DOWN** (the mirror of RUN UP) is a fifth shape only if it is practised for descending reading; the list stays four until then. |

## 2. The judge, in full (the part worth arguing about)

Everything else is drawing; this is the piece that decides whether the firmware feels right. It is defined once, here,
so that M2 (one note a step) and M5 (six notes a step) use the same machine.

A **step** is:

```c
struct step {
    uint16_t pitch_set;      /* bit per pitch class: what must sound (1..6 of them) */
    uint16_t retrigger;      /* of those, which must be struck again rather than merely held (ties, repeated chords) */
    uint8_t  finger[6];      /* 0 when the score gives none */
    uint8_t  staff;          /* 0 treble, 1 bass: which of the two the step belongs to visually */
};
```

The player's state is `held`: a 12-bit mask of the pitch classes currently down (counted, so a key held by two hands is
still one class).

| Event | Rule |
|---|---|
| **Advance** | when `held ⊇ pitch_set` **and** every pitch in `retrigger` has been struck since this step began. |
| **Common tone** (a pitch in this step and the previous one) | counts as held. It is *not* re-struck unless it is in `retrigger`. This is the C-E-G -> C-F-A case the reviewer raised: keeping C down is correct. |
| **A pitch not in `pitch_set`** | an error: in wait mode the round stops and the key flashes red; in free mode it is counted and the step stays. |
| **A pitch of the *next* step played early** | held, not counted as an error, and it satisfies that step when it comes (this is how a legato run of chords feels). |
| **A key released that is still expected** | nothing happens; the step simply is not satisfied yet. |
| **Several notes within 60 ms** | the normal case, not an error: the rule is a set match on `held`, never a single note-on trigger. |
| **Step timeout** | none. Wait mode waits; there is no clock to lose to, because nothing is scored by time. |

Why the mask and not a note-on event: a hand cannot strike three keys on the same millisecond, and a wait-mode engine
that expects it will refuse correct playing. This is the one place where the firmware has to be smarter than its input.

## 3. Milestones

Each milestone ships on its own and has an acceptance test that runs in the host simulator or the browser.

### M1 - the staff (2 sessions) - **done**

**As built** (2026-11-15). The tables are `app/music.c` (`note_t`, the six scales, `music_step` per clef, key
signatures from the circle of fifths, and the step of §2 with its masks); the score is `app/scores.c`; the renderer and
the scroll are `app/staff.c` with the glyph table generated into `app/gen/glyphs.h` by `tools/make_glyphs.py` from
Bravura (SIL OFL 1.1, `docs/licenses/OFL-1.1-Bravura.txt`); the font itself is not in the repository, the tool fetches
the pinned revision and checks its SHA-256. The key signature column starts at a fixed x and is as wide as the key's
accidentals; the music starts after it and the cursor is never left of 80 px. The cursor is a 1 px amber line running
16 px past the staves at both ends, so it is visible above and below them. Both hands are drawn in white (the staff
tells them apart); a notehead's shape is its length - filled for a quarter, hollow for a half (step_t.dur) - and the
step the cursor asks for is drawn a pixel bolder, in the highlight colour, so "what to play" never rides on the
notehead's shape. Until M2's judge exists, a key (or a MIDI note) opens the gate at the cursor and the queue glides one
slot; the speed is `STAFF_NPM` (60 quarter notes a minute) and the start is a three-slot glide in from the right, so the
first note arrives at the cursor and stops there. PLAY stops and resumes it (a key then does nothing) and, at the end of
the exercise, starts it again from the first step - which is what M1 alone did: since 0.5.19 a drill is a ring and wraps
into the next period (decision 47); the PLAY light is green while the queue is live and red when it is stopped. `tools/emu_frame.mjs` runs the browser build headlessly to compare its
frame with the host simulator's `fbdump`.

**The vertical budget**, as built (the M1 table said 120 px and summed to 148; the stage review caught it, and the
hint band of decision 37 takes its place in the spare above the staff):

| Band | Pixels |
|---|---|
| HUD: key, shape and position, state, tempo | 20 |
| spare above the staff, the knobs' line (y=23) in it (decision 37) | 50 |
| ledger room above the treble staff (2 ledger lines) | 16 |
| treble staff | 32 |
| between the staves | 24 |
| bass staff | 32 |
| ledger room below the bass staff (2 ledger lines) | 16 |
| the two lower hint lines (y=193, 208) when the bass staff is empty (decision 37) | 32 |
| spare below | 1 |
| footer: the help level, and NEEDS PIANO (y=224) | 16 |
| **total** | **240** |

**Two staff positions, always**: the upper slot (treble clef) and the lower slot (bass clef), 24 px apart, are the
picture's frame, and the hand is not part of it - the hand is the fingering. What the **register** decides is which part
of that frame is drawn. The exercise's octave puts its tonic nearest middle C, and OCT-/OCT+ move it from there:

| register | the picture |
|---|---|
| C4 (C4..C5) | both staves, the base picture; the notes on the upper staff |
| C3 (C3..C4) | both staves; the notes on the lower staff |
| C2..C3 | both staves; the notes on the lower staff, their two ledger lines in the room below it |
| C5..C6 | both staves; the notes on the upper staff, their ledger lines in the room above it |
| a range through middle C (C3..C5) | both staves, the notes split: below middle C on the bass staff, from it up on the treble |

When both staves are drawn and the notes' staff cannot hold them in its own clef, that staff takes the other clef.

The spare is deliberate. Two ledger lines above and below are enough *because the drill chooses the octave it draws*: a
two-octave shape is placed so its extremes sit within two ledger lines, which is free information the firmware has. The
survey found the failure mode (three ledger lines plus a key strip), and both halves of it are gone: no strip, and an
octave placement that never needs a third line.

**Build**

- our own music tables: note names, the six scales' intervals, note-to-staff position per clef;
- our own glyph extraction from Bravura (OFL) with the list in decision 13, into a table of our own format;
- the staff renderer: two staves, clefs, key signature column, five lines, bar lines, notes with stems, ledger lines,
  ties;
- the scroll: a fixed cursor at a third of the width, a queue of steps moving left at "notes per second", the step under
  the cursor highlighted;
- the step structure of §2, filled with one pitch per step;
- the drawn notehead carries the step's length (filled quarter, hollow half), never the highlight: the highlight is the
  cursor's bold, coloured note.

**Acceptance**

- a hard-coded two-bar melody in C major draws both staves with clefs, key signature, a bar line and correct positions;
- it scrolls right to left gently and stops when the head reaches the cursor;
- the highlighted step advances as the queue moves;
- the host simulator's screenshot and the browser show the same frame;
- a unit test places every note of every scale in every octave on the right staff position, and asserts that no note
  ever needs a third ledger line.

**M2 verified**: `tools/dev.sh --host` runs the M2 script of 83 checks (0 failed): the shell in and out, the queue
gliding in and stopping, a note played right (green) and a wrong key (red, the step held), a full 15-note round with one
error, SAVE across a `reboot`, PRESET's seek, OCT+/OCT- with the lower staff's clef switching, and REC
finding, connecting and letting go of the host's stand-in keyboard. The device build compiles (226 kB image, 82 kB pool).

**M1 verified**: `tools/dev.sh --host` runs 6453 music checks (0 failed, 66 scale placements skipped as outside the two
ledger lines by construction), 31 layout checks (0 failed) and the host script's checks of the queue, the transport
and the screen reader (0 failed); the idle and mid-glide host shots are
`app/build/test/idle.png` and `scrolling.png`; the browser build's 240 x 240 frame is byte-identical to the host's
`fbdump` at four seconds (`tools/emu_frame.mjs`), and the live page's canvas has the same colour histogram, one 8-bit
step apart where the page's RGB565 expansion differs. The melody, in C major, is C4 E4 G4 F4 | F4 A4 C5 G4 with the F4
tied over the bar line, and C3 G3 | F3 C3 in half notes under it; the glyph sheet (`view accidentals` in the host)
draws a G major signature plus a natural, a sharp and a flat.

### M2 - the scale drill on the staff, and the shell (3 sessions) - **done, but two aids**

**As built** (2026-11-15). `app/drill.c` holds the drill: the twelve keys' spellings, the three shapes (1 octave up and
down, 2 up and down, 2 up), the octave each exercise is placed in, the wait-mode judge of §2 (by note on the FM-1's own
keys, by pitch class on a piano of one's own). The screen tree is in `app/app.c`:
the menu > SCALES > the drill, the SELECT knob moving, SEL entering and going again, HOME back, with the exercises that
had not shipped yet greyed (nothing is greyed now: PIECES left the menu in 0.5.21). K1 the key, K2 the shape, K3's ladder (60..600 notes a minute, decision 48), K4 the help, ALGORITHM the hand,
ENV the keyboard, PRESET the seek, OCT- / OCT+ the exercise's octave (the keys move with it, and each staff takes the
clef that holds its hand inside two ledger lines: a high left hand is written with a treble clef on the lower staff).
The drill stands at its first step, stopped, when it is entered and after any change of key, shape or hand; PLAY
starts it, and a speed change never starts it again. The keys of the FM-1 follow the exercise (their pitch classes
kept: key k sounds F3 + 12*ko + k), so the left hand practises in the bass clef, its own register, and the exercise is
not pushed up to the treble staff for want of keys. SAVE keeps all of it, and the Bluetooth keyboard's name, in the
app's own store object. REC scans, ALGORITHM picks, REC connects (the remembered keyboard first), REC lets it go. The lights are §2's:
the note to play bright on its own key, the scale's notes and the root at the mid level, nothing at BLIND; the step under the cursor
is bold amber, green once played, red-amber while a wrong key is down, and a wrong key never moves the queue; a chord is
coloured note by note (decision 50). One hand
sits on the staff its register belongs to, both staves carrying that register's clef (see the vertical budget below);
the hand changes only which fingering the noteheads will carry. The HUD's left end is three parts in three
colours - the root in white, the scale in a muted blue, the hand in white - so a change of any one is seen at once, and
the speed stays at the right end through every turn, alone there since 0.5.24 (the state word left with the PLAY
light's blink). Every step played is a beat: a 70 Hz tick under the keys, the canvas lifted from black to a dark grey
for 90 ms, and the PLAY light blinking while the queue runs - the player's own playing is the clock, so nothing can
drift from the notes. A refused change (a key or a hand with no room, a shape that does not fit) says so in a box in
the middle of the screen for a second instead of covering the HUD; ALGORITHM changes the hand and says which.

**The two aids, as built**: the printed chart's finger numbers sit on the noteheads (GUIDE and FRAME; above a treble
staff, below a bass one) in the bold 16 px face since 0.5.24 - the owner read the 15 px semibold digits as too small on
the device - from a table by mode and pitch class with the right hand's and the left hand's values. The
octave note is read off that same chart: a chart that starts on the thumb lets the thumb take it, the hand re-anchoring
there, and a chart that starts on 2, 3 or 4 keeps its closing digit there - so C major, right hand, one octave reads
1 2 3 1 2 3 4 5, Db major 2 3 1 2 3 4 1 2, and F major ends on 4, not 5. The pentatonic scales
carry no numbers (no single chart is printed for them) - the table is data a teacher corrects, not code. A courtesy accidental
(GUIDE) is drawn faded where the key signature already implies the note's sharp or flat. No record is kept (decision 29); the tempo is
K3's ladder, with no automatic ladder, and since 0.5.19 the drill is a ring (decision 47): the last note wraps to the first
and PLAY is what stops it.

**The menu, as the product's own page** (0.5.14, the owner: "the space above PRACTICE is empty - put my project's name
there, a small logo, and the version, and PRACTICE is already in the name"). The first screen wears the mark rather than
a title: the compass rose from the Peril Crosser artwork (`app/gen/mark.h`, `tools/make_mark.py` - the rose alone, because
the beige card and the two words are a smudge at that size, drawn in the panel's amber on its black), "PERILCROSSER"
beside it with "PIANO PRACTICE" under it, and the version at the right of that row. The hint line under them speaks the
drill's grammar - the control in the bright face, its job in the quiet one, a wider gap between the pairs:
`SELECT MOVE  SEL IN  HOME BACK` - so the menu and the drill name their controls the same way.

**The page laid out again** (0.5.21, from the owner looking at it: the page was "squeezed into the middle", the logo
small with "all that empty space above it", and the three entries wanted to be wider and in a bigger face, with "a little
design"). It is three bands now instead of one block: a **head** of 64 rows - the rose at **62 x 39**, the artwork's own
proportions rather than squared (its east and west points are the long ones) and 2.6 times the width it had, with the
name in the 24 px face and "PIANO PRACTICE" and the version under it; a **list** of 120 rows with the three exercises one
a row (38 px a row, the name in the 24 px face, the cursor a full-width band with a 4 px amber edge, a hairline rule
between the rows); and a **foot** of 56 rows with a rule and the three controls in the 16 px face, one size up from the
drill's own line. The head and the foot do not change, so they are drawn once when the screen is entered and only the
list is sent on a turn.

That keeps the panel-write property it was built for. A turn of a knob used to clear the whole 240 x 240 panel to black
and then draw the menu *twice* (the redraw logic paints two frames a change, which is what the drill's two halves need):
four transfers, and on the device the black one is 21 ms of the panel showing nothing - a flash at every detent, which is
what the owner saw in the browser page too, since the page repaints its canvas for every transfer it receives. Since
0.5.14 the menu is never cleared; since 0.5.21 the three bands are painted on entry (three writes) and a turn sends only
the list (57.6 KB, one write), which is what `app/tests/basic.txt` counts. The 24 px face costs 11.8 KB of the font set,
so the image went from 291,648 to 305,968 B - the price of the bigger type, and the flash has the room.

**The scales' charts are one teacher's, read two octaves at a time** (2026-11-16 to -18: from the owner practising on
it - F# major showed its six sharps and not one finger - through "we practise scales climbing two octaves, be a teacher,
standard, not convenient", to his piano teacher writing the whole table out by hand and ruling on every cell where the
printed sheets disagree). Decision 34 had left the five black-key tonics without numbers rather than print a wrong one,
but the row it wanted is printed in every scale book: the position simply starts on 2, 3 or 4 because a thumb is not put
on a black key. So `FING_R`/`FING_L` hold one chart for each of the twelve keys in each of three modes, eight digits from
the tonic to its octave, and the two octave digits the old `FING_OCT` table kept apart are read off the row instead
(`fing_oct`: the thumb takes the octave of a chart that starts on 1, the chart's closing digit where the position carries
on).

The teacher's rulings, and what each one changed against the sheets: **a black-key tonic's right hand always starts on
2 or 3** ("黑键起手的调，右手一律从 2 或者 3 起手、拇指不上黑键"), so Eb and Ab major and C#, Eb and Ab minor moved from
3 to 2 (Bb major had already come back from Twedt's 4); **Gb major's left hand 4 3 2 1 3 2 1 [4] ... [2]** - the octave
note on 4 and only the run's last note on 2 ("最高音改用2指"), where the sheets print 4 on both; **F# minor's right hand
2 3 1 2 3 1 2 3**, which is also C#'s and Ab's, and Ab's left hand 3 2 1 4 3 2 1 3 - the one cell whose thumb lands on a
black key in the app's Ab spelling (his chart is G# minor's, where that key is F#; the books print 3 2 1 3 2 1 4 3 to
keep the thumb white, so the selftest marks this one exception and a correction is one cell); **Bb minor's right hand**
its major's; **the melodic minor as its own mode**, the climb on the raised sixth and seventh (C# and F# 2 3 1 2 3 4 1 2,
Eb 2 1 2 3 4 1 2 3, Ab 2 3 1 2 3 1 2 3) and the way down on the natural minor's notes; the **second inversion arpeggio**
left at 1 2 4 ("123和124都可以，大部分用124").

Two things the code now carries because of the climbing. **A run's second octave is not always the first one repeated**:
where the digit after a crossing would repeat the one the crossing used, it moves up one (2 3 1 ... crosses on 3 and goes
on 4 1 2 3 ...) - `fing_tail`, which also fixes what the sheets print for C# and F# minor; the invariant "no two notes of
a run on one finger" is what catches a row that cannot carry on. And **a melodic minor is raised up and natural down**, so
the same degree index is two different keys in the two directions: `scale_tone` takes a `down` flag, the score is built
with it, and the lights carry both forms (nine keys: `SCALE_MINOR_MELODIC` counts the seven degrees plus the raised pair).

**What the tests hold now**: `the_two_octave_charts` reads the fifteen-digit run of every key, mode and hand off the table
and compares it digit for digit with the teacher's table - 36 runs, up and back - so a cell that only works for one
octave fails by name; `the_scale_charts` reads every note of every key, mode, hand and shape, the climb included;
`the_thumb_stays_on_the_white_keys` holds his thumb rule over both shapes and every row; `the_melodic_minors_climb` reads
F# and C# melodic minors note by note, the raised sixth and seventh up and the natural ones down (89,832 checks, 0
failed). A script outside the repo re-read all 72 rows, the 36 runs and the thumb rule against them: all match.

**Build**

- the six scales (major, natural minor, harmonic minor, melodic minor, major and minor pentatonic), the shapes, the
  fingerings - our own tables, checked against their printed source;
- the wait-mode judge of §2, with one pitch per step;
- the lights: expected pitch bright, the scale's notes and the root at the mid level, the wrong key blinking red;
- the step under the cursor, in colour: bold amber while it waits, **green** once it has been played, a **deeper
  red-amber** while a wrong key is down, and the round does not advance on a wrong key (§2: wait mode stops); a chord is
  coloured note by note since 0.5.26 (decision 50): the notes the hand holds are green, the ones it still owes amber;
- the tempo ladder, in our own store object - and, since decision 29, no verdict and no record;
- the screen tree of decision 20: PRACTICE (the three exercises; the ones not yet built were greyed) > the drill, the SELECT knob
  moving and SEL entering, HOME back, each level announced to a screen reader;
- the settings store of decision 21: SAVE keeps the drill's scale, key, shape, tempo, hand, help and octave, and the
  Bluetooth keyboard's name; the next visit restores them;
- REC, the Bluetooth MIDI keyboard (decision 22): a press scans and lists, ALGORITHM picks, REC connects (the
  remembered keyboard already at the head of the list) and REC again lets it go;
- the transport's seek: PRESET moves the queue along the exercise, and the step it lands on waits at the cursor;
- the exercise's octave: OCT- / OCT+ transpose the exercise and the keys together; each staff takes the clef that holds
  its hand within two ledger lines (a treble clef on the lower staff for a high left hand), and the notation is
  re-placed so no note needs a third ledger line;
- the controls in the firmware's grammar: SELECT the scale, K1 the key, K2 the shape, K3 the tempo, K4 the help
  (the staff and the lights give progressively less away), ALGORITHM the hand, ENV the keyboard.

**Acceptance**

- the fork's proven cases, rewritten as our tests: shape lengths and ends, octave lock, the bounce guard, a clean round
  +8, a stalled turn holds the tempo, a wrong note holds the round and colours the step, the step turns green when it is
  played right;
- a host script plays a whole round through the emulated keys and asserts that it is over;
- booting lands on PRACTICE, SEL enters the drill, HOME comes back, and a reboot after SAVE starts with the same
  scale, key, shape, tempo, hand, help and octave;
- REC scans and finds the simulated Bluetooth keyboard (the host's `ble` stand-in), REC connects it, the drill plays
  from it, REC lets it go; the second time the remembered keyboard is the one already picked;
- wound back two bars with PRESET, the exercise waits there and goes on when it is played;
- one octave up, the left hand's part is written on a treble-clef lower staff and the right hand's above the treble
  staff, both still within two ledger lines;
- the same round in the browser with the staff scrolling at the player's pace.

### M2.5 - the run-up shape and the metronome - **done, one test to add**

A clock of its own: a low click and the canvas's pulse on every beat (the PLAY light too), 4/4 at K3's tempo with the
first beat accented, running whether or not the player does. The drill's step is due on the beat: a correct key inside
the beat's window takes it, a wrong key or a beat that passes unplayed marks the step red and holds the queue, and the
metronome does not stop, so the player falls back into time and carries on. Wait mode stays the default; this is a mode
beside it (decision 24), not a replacement - nothing is scored by time, the click is a guide.

**The fourth shape, done**: RUN UP (decision 25) - from the tonic to the top of the drill's range (C2 climbs to C6, 29
notes through both staves, a number on every note). RUN DOWN stays out until it is asked for.

**The metronome, as built**: `beats()` in app.c runs 4/4 at K3's tempo, the first beat accented, the click, the canvas's
pulse and the PLAY light; `drill_key` takes a note only inside the window around a beat, a window that closes unplayed
marks the step red and holds the queue, and a note that *is* taken sends the queue on in the time left of the beat, so
the next note meets the cursor on the next click (decision 44). **The one thing missing is a host assertion for that
missed beat** (the script proves the window takes a note and refuses one outside it, not the red step): planning it as a
short-term task, not a milestone (§10).

**Acceptance**: a round played on the beat with the clicks where they belong; a missed beat turns the step red while the
click goes on; a late note rejoins on the next beat; the host script counts the beats and their accent; and RUN UP from
C2 climbs to C6 through both staves with a number on every note.

### M3 - arpeggios (1-2 sessions) - **done**

Triads and sevenths with a printed fingering (major, minor, maj7, dom7, min7), broken up and down, one or two octaves.
Acceptance: the same matrix of tests, plus the fingering tables checked against their source, note by note.

**Decided while building it** (nothing left to ask): the arpeggio is the same drill screen, the same judge and the same
metronome; K2 keeps its meaning of how far, but reads 1 OCT / 2 OCT only (up and down, the third and fifth - and seventh -
of each octave), since "2 UP" and "RUN UP" would end on a bare root. Its fingerings are printed for the triads and the
sevenths in the method books, and go into a table by pitch class beside the scales' - again data a teacher corrects, not
code. The chord tables are in `music.c` (five types, twelve roots, spelled and tested).

**As built** (2026-11-15). `drill.c` grew one layer and nothing else moved: `tone_note(kind, id, …)` returns the note of
a tone index from either source - a scale's degrees or a chord's tones, an octave up every `len` of them - and the
shapes, the octave placement, the two staves, the fingers and the judge all ask it, so the arpeggio is the scale drill
with a different source and no second machine. `drill_set_t` gained `kind` (DRILL_SCALES / DRILL_ARPS) and `chord`. The
arpeggio's root is a pitch class spelled from `ROOT_MAJOR` (Db, Eb, Ab, Bb on the flat side, F# on the sharp), indexed by
K1 exactly as a scale's key is; its key signature is its tonic's (a minor triad or min7 takes its relative major's), and
`music.c` gained `chord_name`. The menu's ARPEGGIOS is live (`draw_menu`'s grey was PIECES' alone; since 0.5.21 the
menu has no grey at all); entering it clamps the
shape to the two octave shapes, SELECT walks the five chords where a scale's drill walks the six scales, and the HUD reads
"C MAJ7 ARP RH" in the same three colours (the arpeggio's two words set 4 px apart, since the XS font's space is 2 px).

The fingering table (`ARP_R`/`ARP_L`, [chord][pitch class][tone], right and left) holds the printed charts' digits for
each tone within the octave, and the two octave digits that complete a row (the second pass below).

**The fingers, revised for the practice room** (2026-11-15, second pass). The first pass printed only what a single
per-tone table could hold, which left the black-key roots and both close-position sevenths blank - and the black-key
group is the second half of the curriculum, so that was a hole, not caution. The table now carries six numbers a row
([chord][pitch class][hand]): the four chord tones, then the finger of the root where a new octave starts, then the
finger of the root that ends the run, with a zero in those last two meaning the drill's own rule (the thumb under, 5
right / 1 left on the top note). That is exactly what the charts need: the white-key group repeats 1 2 3 / 5 4 2 and lets
the rule place the octaves, while the black-key group prints Db right hand 2 1 2 4 - the octave taken by the 4th finger -
and carries that digit on at every octave boundary (2 1 2 4 1 2 4). Eb and Ab read 3 1 4 2 in the left hand, Bb 3 2 1 3,
and so on; the twelve roots of major and minor triads are all filled. The sevenths are one position on every root
(1 2 3 4 / 5 4 3 2): the root, a third, a third and a second take four fingers, which no 2-1-2-4 position can hold, so
the root's colour does not change the hand - the printed charts' own words, 1234 + 1234 + 5 and 5 + 4321 + 4321. The
charts give the root's position, not the third's size, so a minor triad keeps the major's digits of its root. A teacher
corrects a row; the demo in the host script and the unit test both read the digits back note by note.

**The keys, in the books' order** (2026-11-15, second pass, PLAN 1.1 #26). K1 no longer walks the chromatic ladder:
it walks the circle the way a practice book does - C G D A E B F# Db Ab Eb Bb F for a major key or an arpeggio's root,
A E B F# C# D G C F Bb Eb Ab for a minor key, whose circle starts on its own tonic and enters the flat side from D. One
accidental more each notch, which is how a pupil meets them, and the white-key group then the black-key group; the
chromatic sweep is a warm-up for later, not the order of the lesson. The stored root keeps its own numbering, so the
spellings and the scan's keys do not move; only the notch of K1 does (`drill_root_step`).

**M3 verified**: `tools/dev.sh --host` runs `drill_selftest`'s 19,924 checks (0 failed) - every chord, root, shape and
hand built and read note by note: the count, the line up and down, the same notes back, the top as the root two octaves
up, every tone's pitch and letter against `chord_note`, every note inside its staff and two ledger lines, one note a step,
a finger on every note of every row, plus a table audit (no root of any chord left without its chart), the twelve keys of
each order walked slot by slot, a played-through arpeggio round and a wrong key that holds it, and the scale drill's own
numbers unchanged (C major right hand still 1 2 3 1 2 3 4 5, RUN UP still C6). The host script's 150 assertions
(0 failed) walk the menu into ARPEGGIOS, read C major's 1 2 3 5, walk K1 a fifth up to G and six notches on to Db with
its 2 1 2 4, play a C major triad round through the emulated keys to its end, a wrong key that colours its step, the metronome's
window, the two shapes, all five chords (9 notes and 1 2 3 4 5 for a seventh), SAVE across a `reboot`. The behaviour it
inherits and does not change: the metronome's missed-beat rule is still off. (M3.5 then changed two of these: the
arpeggio is placed where the frame holds it rather than refused, and the matrix grew a position axis - see below.)

### M3.5 - the positions - **done**

Root position is the beginning of an arpeggio, not the whole of it: the graded syllabuses ask for the root, the first
inversion (E G C) and the second (G C E) - and, for a seventh, the third (Bb C E G) - and real music uses them at least
as often as the root.

**As built** (2026-11-15). The position is a third axis beside the chord and the shape: `drill_set_t.pos`, a triad's
three, a seventh's four (`drill_pos_count`), and the **ARP button** - the panel's own arpeggio key, unused until now -
walks it a press a step, saying "POSITION 1ST" and so on in the middle of the screen. The run starts on the chord's
`pos`-th tone and rises `1 OCT` or `2 OCT` from there, so a first-inversion C triad reads E4 G4 C5 E5 and turns round on
E5; the octave's own root is no longer the exercise's first note, and the finger rule's "top of the climb" is that top
tone. SELECT keeps walking the chords, and a change of chord keeps the position; a position the new chord cannot hold
(a seventh's third inversion, then a triad) lands back on the root. The HUD's middle reads "1 OCT 1ST"; the name gains
the position where it is not the root's ("C MAJOR ARP 1ST RH"), so the reader says it and the tests can read it.

The fingerings: the **inverted positions carry one chart per chord quality and hand** (`ARP_INV_R`, `ARP_INV_L`), because
that is how the books print them - one pattern, then the same in every key - while the root position keeps the per-key
charts of M3. The first inversion is the books' 1 2 4 in the right hand (E G C E) and 5 4 2 in the left; the second is
1 2 4 in the American books (Alfred prints F major's second inversion 1 2 4) and 1 2 3 in the ABRSM-aligned sheets - one
row to change if a teacher prefers the other - and 5 3 2 in the left. The sevenths keep their four-finger group in every
inversion, since the group is still four tones and only the tone it starts on moves.

**Two behavioural notes.** First, an arpeggio is now placed *where the frame holds it*: the tonic nearest middle C
first, then the octaves below it (two at most), because a high position starts as much as a seventh above the tonic and a
two-octave run needs the room - a player asked for the exercise, not for an octave, and OCT- / OCT+ still move it. The
scales keep M2's rule and its refusal, untouched. Second (and since decision 29 there is no second): the round is
judged, coloured and over - nothing is kept, at any position.

**Acceptance, met**: the matrix is now chord × position × root × hand × shape - 960 exercises, every one placed and read
note by note (86,033 checks, 0 failed: the pitch of each tone against `chord_note` at its octave, the line up and down,
the same notes back, the top an octave above the run's first tone, every note inside its staff and two ledger lines, a
finger on every note); the first inversion's fingers read 1 2 4 5 / 5 4 2 1 and the third inversion of a seventh starts
on its seventh; the host script presses ARP through the three positions and back, plays a first-inversion round through
the emulated keys to its end, and SAVE keeps the position across a `reboot`.

### M4 - a piano voice worth playing (2-3 sessions)

**Its first slice is polyphony, and it comes before M5 because M5 cannot work without it**: the voice of M1-M3 is one
note (`voice_note`), so three keys pressed for a chord sound as the last one only. A progression drill whose chords are
silent is not a drill. So M4a - four to eight voices on the *existing* two-operator tone, with the voice allocation, the
envelope per voice and the mix - is the first thing to build, one session, and it is what makes the left hand's chords
audible. M4b is the sampled voice below.

**M4a, as built** (2026-11-16). `app/voice.c` is the voice now: eight two-operator voices, an envelope each, one
mixer, and the metronome's click in the same sum. Nothing about the tone changed - the same 2:1 modulator, the same
index (2.2 at the strike, falling with the envelope), the same level a voice (0.22 at full velocity) - so one key
sounds as it did, and three keys sound as three notes.

- **The handover.** The UI writes note events into a ring of sixteen; the audio interrupt drains it. A single producer
  and a single consumer, published with a compiler barrier, so the interrupt never touches the drill and the drill's
  judge never runs in the interrupt (the stage review's finding). An event carries the phase step the UI computed, so
  the one exponent a key needs is paid outside the audio's way.
- **The allocation.** The same note again retriggers its own voice (a repeated key, no second voice, no click: the
  phase is never reset and the level is already there); else a free voice; else the one let go longest ago; else the
  oldest held one. A stolen voice keeps its phase and ramps from where it was, so a steal is a glitch at worst.
- **The mixer's limiter.** Under 0.70 of full scale the mix is the signal itself - a triad (three voices, 0.52) is
  untouched, which is what a chord must be - and above it a tanh knee reaches a 0.90 ceiling, so eight voices at once
  (1.39) or a repeated key on top of them cannot wrap the 24-bit output the platform writes. MASTER's own smoothing
  and the click are unchanged.
- **The table's sine.** `fm_sinf`'s polynomial, twice a voice and sixteen times a sample, does not fit eight voices;
  a 256-point table with a straight line between its points does, at -82.5 dB of error against the polynomial (-60.7 dB
  on a whole FM sample, from the index that multiplies the modulator's error). The table is filled at boot into RAM
  from `fm_sin_turns`, so the audio code reads no flash at all - not even a constant.
- **`app_render` out of the XIP path.** The body is `voice_render`, in `.ram_text`, and `build.py` refuses a
  `.ram_text` that calls out of itself. The platform calls `app_render` by name from XIP, and XIP -> RAM is beyond the
  23-bit call range, so `app_render` is a five-instruction trampoline that hands the block over through a pointer the
  compiler cannot fold back (felucca-bsp's own `FL_FAR` idiom, `fm1_flash.h`). Everything that runs per sample is in
  RAM.
- **GLO and panic** silence every voice at once and bump a generation, so a note still in the ring when the button is
  pressed dies with it rather than sounding after the silence.
- **The CPU, measured.** From the device's own disassembly (`app/build/perilcrosser.dis`): `voice_render` is 408
  instructions with no call in it, its per-sample loop is 251, and the body of one voice in it is 100 - so a sample
  costs 151 + 100·N instructions, 951 at eight voices, 243,456 in a 256-frame block. The block's budget is 5.81 ms, or
  2.09 M cycles at the 360 MHz the FM-1 runs at, so eight voices are **11.6% of the audio frame if an instruction
  takes a cycle** and more in truth (the FPU's latency, the branches of two phase wraps a voice) - a floor, not a
  measurement, and nearer 10% once the strike's knock has finished, since its block is then skipped. For scale: the
  monophonic voice of M1-M3 was 200 instructions a sample, and 0.4.0's eight voices 722. The
  host build reports 0.1-0.2% of the audio budget (x86 wall clock) - a regression guard, `expect cpu <15` in the
  script, not the device's number, which needs the device (§9).

**The tone, tuned** (0.4.1, decision 46). 0.4.0's eight voices were the old tone multiplied, and the old tone's
modulator ran at twice the carrier - which puts its partials on the odd multiples only, the hollow ladder of a clarinet
rather than the full series of a string. That is where the "electronic" came from, and it cost nothing to fix: the
modulator now runs with the carrier (1.0006 of it, so the series is stretched by 0.06 % an order, as a string's is).
Three cheap things went with it, and nothing else did: the brightness has its own envelope and falls ~57 ms to a small
residual index (a struck string loses its upper partials before its loudness); the amplitude's decay is the note's own,
halving an octave up (a C2 holds its level for 370 ms and a C6 is 5 dB down); and each strike has a 50 ms low-passed
knock of its own, so eight keys struck together knock eight times rather than once, eight times as loud. There are no
velocity layers and there will be none: the panel's keys have no velocity, the owner practises fingering here and plays
for real on a digital piano, and this is a small synth's practice sound. The measured effect, per note of a C major
triad struck through the emulated keys: the second partial went from below the file's floor to within 7 dB of the
fundamental, and the partials now stand (`tools/audio_check.py`: C4's 2nd at -24.4 dBFS against a -84 dB floor).

That tuning costs 29 more instructions a sample (the per-voice knob of the brightness, the note's own decay, and the
knock), so the per-sample figure below is now 151 + 100·N and the eight-voice block 243,456 instructions: **11.6% of
the audio frame at one cycle an instruction**, and nearer 10% while no knock is sounding, since the knock's block is
skipped. Still inside the 15% bar, and still the only arithmetic the tone costs.

**The budget, corrected** (the review's point): the 1 MiB part also carries the loader, the code and the font. Our own
image stays small - it carries no teaching synth and one language; the
arithmetic gets measured at M2, not guessed. What is decided now:

- samples are **IMA ADPCM, 4 bits** (4:1, a cheap decoder) **or 8-bit µ-law**, whichever the ear prefers, with a
  **wavetable loop tail** so a note does not need seconds of sample;
- the target is **8 voices sounding at once within 15% of the audio frame budget**, including the pitch shifting and the
  crossfade that avoids a click - not "one note at 1%", which would hide the cost of polyphony (the review's point);
- the source is CC0 (VCSL), recorded per sample in a provenance file.

**Acceptance**: the image stays under budget with room to spare; 8 voices at 15% or less; no click on a repeated key;
the same note sounds better than the two-operator one, judged by ear and by a spectrum check on the emulator.

**M4a verified**: `tools/dev.sh --host` runs `voice_selftest`'s 22 checks (0 failed) - the table's sine against the
polynomial over every phase this voice uses (-82.5 dB); the tone's own shape, which is what decision 46 is about (C4's
2nd partial 6.8 dB and its 3rd 6.5 dB below the fundamental, where the odd-only tone had nothing there; the
upper partials 17.3 dB down after 100 ms while the level has barely moved; a C2 keeping its level at 370 ms where a C6
is 5 dB down in its samples; a strike's knock at 0.060 and gone by 180 ms; a repeated key keeping its phase, sample for
sample); the limiter's curve (the identity under the knee, monotone above it, one ceiling both ways, the ceiling times
MASTER inside 24 bits); and one block of the real mixer driven through the ring: eight voices at full velocity on one
pitch class so their peaks meet, red at 0.877 of full scale where the sum alone would have been 1.76. The script's 27
new assertions (249 now, 0 failed) play a C major triad - three voices, `voice0..2` read as 60, 64, 67 - release the
middle one and see two, add the fifth voice and six more to eight, check the peak under full scale, press a ninth key
and watch the oldest voice go (F3, and `voice0` becomes 55), and press GLO with a chord down. `tools/audio_check.py`
reads the samples the host wrote: the three notes of the chord and all eight of the cluster are in them at 20 dB or
more above the file's own floor (-84 dB), and the peak is inside the knee's ceiling. Image 281,760 B (+1,336), RAM
76,884 of 98,304 (+1,872: the table, eight voices and the ring).

### M5 - the progressions, in the left hand (2-3 sessions) - **done**

The layer the owner actually wants (decisions 30, 31): a progression in a key, played by one hand, over and over, until
naming it and playing it are the same motion. Same screen, same judge, same metronome as the scales - the third source of
tones beside a scale's degrees and a chord's.

**The thirteen progressions** (the first eight settled after the stage review: no two of them are a rotation of one
another, the minor has two, and the blues is a blues; then the owner asked for the rest of the names the books print -
the canon, the Andalusian cadence, the royal road, the long turnaround and the circle of fifths - and every one of the
eight earned its place, so nothing was taken out):

| # | progression | bars | note |
|---|---|---|---|
| 1 | `I IV V I` | 4 | the first thing every method book prints |
| 2 | `I vi IV V` | 4 | the "50s" turn |
| 3 | `I V vi IV` | 4 | the pop turn |
| 4 | `Imaj7 vi7 ii7 V7` | 4 | the turnaround, written in sevenths |
| 5 | `ii7 V7 Imaj7 Imaj7` | 4 | the cadence, padded to a bar of tonic |
| 6 | `I7 I7 IV7 I7 V7 IV7 I7 V7` | 8 | the eight-bar blues, every bar a dominant seventh |
| 7 | `i iv V7 i` | 4 | the minor cadence, V a dominant seventh (the harmonic minor's raised seventh, drawn as an accidental) |
| 8 | `i VI III VII` | 4 | the natural-minor loop |
| 9 | `I V vi iii IV I IV V` | 8 | the canon (Pachelbel) |
| 10 | `i VII VI V` | 4 | the Andalusian (Phrygian) cadence, V major |
| 11 | `IV V iii vi` | 4 | the royal road (the J-pop turn) |
| 12 | `iii vi ii V` | 4 | the long turnaround |
| 13 | `I IV vii iii vi ii V I` | 8 | the circle of fifths; `vii` is the key's own diminished triad |

**Seventh qualities**: the four progressions in sevenths write the quality into the numeral - `maj7` for a major
seventh, `7` for a dominant or minor seventh - so `Imaj7` is never read as a dominant seventh's `I7`; the blues' I7
and IV7 draw their lowered sevenths (Bb over C, Eb over F) as the accidentals they are, and the minor cadence's V7
still raises the natural minor's seventh as it always did. MY OWN stays the key's own triads.

**The left hand's three patterns** (K2's axis, where a scale has its shape):

- **BLOCK** - the chord struck, one a bar, in the *closest voicing* to the chord before it, anchored in `C3..E4`: the
  hand travels a step or two instead of leaping, which is what an accompanist's hand does, and it is the only pattern in
  which §2's common-tone rule shows (a shared note stays down). Judged by §2's set rule with its retrigger mask.
- **BROKEN 1** - one octave, and the third is in it: `1-5-3-5` (or `1-3-5-8` for a triad with no seventh), because a
  broken chord without its third teaches the ear nothing about major and minor. One pitch a step.
- **BROKEN 2** - the travelling one: `1-5-8-10-8-5`, root under, tenth on top. A tenth is 16 semitones, so every key
  lands inside `C2..E4` and two ledger lines; the earlier "two octaves up" would not have fit the staff in five of the
  twelve keys, and no accompanist plays it (the review's two points, both taken).

**The notation**: the bass staff carries the left hand; the treble staff stays blank on purpose, because the right hand
is the player's own - the key's scale is a knob away in SCALES. Each bar carries its **Roman numeral** above the staff
(`I`, `vi`, `V7`, `i`) at GUIDE, FRAME and ANCHOR, and nothing at BLIND: the progression must be learned as degrees, not
as a row of low noteheads. The HUD names the key, the pattern and the position of the loop.

**The clock**: the metronome (decision 24) is the natural driver - one chord a bar, on the beat - and wait mode is still
the default. **The progression loops**: it does not end, because the point is to keep playing; PLAY stops it and PLAY
starts it (the scales and arpeggios joined the ring in 0.5.19, decision 47). That is a *ring*, not a longer array: the score holds one period (4 or 8 bars, at most 48 steps of a broken pattern)
and the staff draws absolute slots modulo it, so the array is as long as the longest period of the thirteen - 48 - and a
12-bar blues later would raise that one constant, not the design. `drill_tick` wraps its position instead of setting
`done`.

**No fingering, hands separate**: no book prints a fingering for a progression, so no number rides on a note (decision 8,
§4's table); and this is the left hand's exercise - a right-hand melody is not judged here, and the two-hands version is
out of scope (§5).

**Acceptance**: in the browser and on the device, a key and a progression are chosen and the left hand plays the loop in
BLOCK, in BROKEN 1 and BROKEN 2, with the metronome on, in at least three keys; each bar's Roman numeral is legible above
the bass staff at GUIDE and gone at BLIND; the judge takes a chord as a set (§2), holds a common tone, and does not
advance on a wrong note; the tenth's ledger lines fit; the loop wraps without a hitch at the seam; and a year of practice
later the thirteen progressions are still the whole list.

**As built** (2026-11-16). `app/prog.c` is the third source of tones: the thirteen progressions as a table of degrees and
qualities (a bar a line), the numeral each bar is drawn as, and the score one period of them makes in a key. `drill.c`
grew the branch that asks it - `DRILL_PROGS`, `build_prog`, and the ring in `advance_step` - and nothing else moved: the
judge, the metronome, the staff and the lights are the machine the scales use.

- **A bar lasts as long as its pattern has notes.** BLOCK strikes the chord on the bar's first beat and holds it four
  beats; BROKEN 1 plays four notes and BROKEN 2 six, one to a beat, so every note of every pattern falls on a click and
  decision 24's window grades it without a second rule. A bar of six is what makes the blues' period 48 slots - so
  `SCORE_STEPS_MAX` is **48**, not the 32 this plan said: eight bars of six notes cannot live in 32, and the array holds
  the longest period of the eight rather than a wish.
- **BLOCK's voicing** is the closest to the chord before it: every inversion, in every octave the staff holds, scored by
  the hand's travel (each note's distance to the nearest note it replaces, plus the bass's), anchored in C3..E4. The
  first bar takes the lowest voicing the anchor allows, which is the tonic in root position wherever the room holds it.
  A note the chord before it already had stays down - `retrigger = pitch_set & ~previous pitch_set`, which is §2's
  C-E-G -> C-F-A case - and the loop's first bar is a fresh attack of all of its notes.
- **BROKEN 1** is 1-3-5-8 for a triad and 1-5-3-5 for a chord with a seventh (the octave note would leave the seventh,
  which is the one tone a V7 is for); **BROKEN 2** is 1-5-8-10-8-5, the tenth on top. Their roots are *searched*, not
  walked: each bar's chord root has two or three octaves the staff holds, and the period is the one whose roots the left
  hand reaches with the least travel - the panel's 27 keys first, because they are 26 semitones wide and start on an F.
- **One clef holds the family.** Every note of every pattern in every key is placed inside the bass staff and its two
  ledger lines (Bb1..F#4 - a note's *letter* decides its step, so Gb4 would be a third line where F#4 is the space by
  the second), so the lower staff always carries the left hand in the bass clef and the treble staff is drawn blank on
  purpose for the right hand the player brings.
- **The one thing the panel cannot reach.** BROKEN 2's tenth makes the period's lowest note a chord root, and a period
  whose lowest root is an E or an Eb lies a semitone or two under the panel's F3: 43 of the 96 keys' periods of BROKEN 2
  are out of its reach and the footer says NEEDS PIANO (decision 36), while BLOCK and BROKEN 1 are on the panel's keys
  in all twelve and a piano of one's own plays all of them.
- **A played step's green belongs to the period it was played in.** The staff draws each step a period either side of
  the cursor, and a mark lives on the step, not on a copy of it - so a finished loop's first chord used to scroll in
  green from the right, ahead of the cursor, and only turn amber on arrival. The mark is drawn only in the period the
  cursor stands in - and *that* copy is `k = 0`, the one at `ring_base()`, not `k = sc.slot / slots`, which is the
  absolute period index and matched nothing from the second loop on: the notes the player had just played were white
  (the owner, on the device: "it does not turn green, it looks white") while their next-period copies, a period to the
  right, carried the green. `tools/ring_check.py` reads two frames - one while the queue travels in the first loop, one
  with the second loop's first chord played - and finds the greens at or behind the cursor and none ahead in both.
- **The ring.** `score_t.ring` and a loop counter make the period repeat. The staff's slots are *absolute*: the drill
  reports `loop * slots + the step's slot`, the staff draws each step at the occurrence nearest the cursor, and the bar
  lines come round with it - so the seam is not a jump but the next bar. `drill_tick` wraps instead of setting `done`,
  and wrapping clears the period's marks.
- **Every drill is a ring (0.5.19).** The same wrap is what the owner asked for the scales and arpeggios: "PLAY should
  play on until STOP, and the score is the same every time, so it should just keep extending." A scale's period is its
  shape (fourteen notes for one octave up and down, twenty-eight for two - decision 49), the staff draws it a period
  either side of the cursor as it does a progression's, and `drill_build` sets `ring` for both scale families. The seam
  reads as the score it is - the bottom tonic begins one period and the degree above it ends the one before, so the
  tonic is struck once - and a climb that turns back to the bottom does so
  before the seam, in the drawing as in the playing. `the_scale_ring` and `the_arp_round` hold it: the last note wraps
  to the first, the loop counts, and `drill_slot_abs` keeps growing.
- **The tempo is the pace (0.5.19).** K3's ladder now reaches 600 a minute (decision 48), and two old constants had to
  follow. The green dwell was a flat 300 ms, which capped every drill at 200 notes a minute: it is now half the step's
  beat, 60..300 ms (`drill_dwell`). And a scale's queue used to travel its slot at the nominal speed *after* that dwell,
  so a "120" exercise really asked for 75 notes a minute; a scale or an arpeggio now glides the beat's remainder, so the
  next note reaches the cursor one beat after the last was struck. A progression keeps its bar's travel: its step is a
  bar of music, and the bar is the unit the click counts.
- **The notation.** The numerals sit in the gap above the bass staff, in the tiny face, centred on the bar's first note:
  rows 121..132 of the layout, under the treble staff's bottom line and above the highest stem a note raises. They are
  there at GUIDE, FRAME and ANCHOR and gone at BLIND. No finger numbers, because no book prints one for a progression.
- **The HUD** reads `C MAJOR | BLOCK 1/4 | 120`: the key, the pattern and the bar of the loop, and the tempo - the
  state (wait or stopped) left the HUD in 0.5.24, where the PLAY light blinks while the queue runs and glows steadily
  at rest. The hint line says K2 PATTERN, and the buttons SELECT PROG and PRESET SEEK; ALGORITHM does nothing and the
  octave pair has no light, because the register is the voicing's.
- **The clock.** A click is a slot, so a broken note is graded in the window that grades a scale's; the accent falls on
  the bar's first beat (four for a scale, four or six for a progression's bar). A note that is taken sends the queue on
  to the step's *own* beat however many clicks away it is - a chord a bar glides a bar - and a step turns red only when
  its own beat has passed. In wait mode the queue goes to the step's own *slot* too, not to the step's index: a chord a
  bar travels a bar (it travelled one slot until the owner played it, which is 0.5.2).

**M5 verified**: `tools/dev.sh --host` runs `prog_selftest`'s 59,897 checks (0 failed) - every progression, pattern and
key built and read note by note: each numeral's words and its case, each bar's chord spelled from the key's degree, the
pattern's intervals (the tenth sixteen semitones above the root and spelled as the chord's own third), BLOCK's voicing
the closest of every admissible candidate, the common-tone mask, the room (nothing outside the staff and its two ledger
lines, no double accidental) and the key signature that writes every note but the minor cadence's raised seventh; plus
the matrix's floor. `drill_selftest` grew the family's own: a chord taken as a set (three keys, not the third one), the
C held across I -> IV, a wrong key that holds the queue without painting the whole chord (its unplayed note keeps the
amber, decision 50), the loop wrapping with its counter and its marks cleared, the cursor's absolute slot through the seam, and every progression in every key and pattern built. The
host script's 163 new assertions (436 now, 0 failed) walk the menu into PROGRESSIONS, read the HUD and the numerals and
their absence at BLIND, play all four bars of BLOCK with the common tone and the queue's bar of travel, seek, wrap, run BROKEN 1's 1-3-5-8 and
BROKEN 2's 1-5-8-10 through their pitches, grade a note on the metronome's window, change key, and SAVE across a
`reboot`. `tools/roman_check.py` reads the GUIDE and BLIND frames: 29 pixels of ink above the bass staff in the first
and none in the second, and nothing else on the staff moved. `tools/frame_check.sh` compares the browser and the host on
the progression's screen too: 0 of 57,600 pixels. Image 287,552 B (+5,792), RAM 77,492 of 98,304 (+608); after the
second pass 288,464 B and 77,556 of 98,304; after the third 290,032 B and 77,588; after MY OWN's mode 290,288 B and
77,588 of 98,304; after the broken figures' judge 290,336 B and 77,588; after the ring's second loop 290,304 B; after the thirteen progressions 290,784 B; after the menu's own page 291,648 B and 77,636; after the menu laid out again (0.5.21, the bigger rose and the 24 px list face) 305,968 B and 77,636.

**M5's second pass** (2026-11-16, from the owner practising on it). Two things the layer wanted once it was playable:

- **One label a bar: the chord and its degree, and the chord always spelled out.** "Cmaj(I)", "G7(V7)", "Am(vi)" - what
  the chord is and where it is in the key, in one string, because they answer one question together. **Every quality is
  written**: an "Ab" over a progression in C minor does not say whether the sixth is major or minor (the owner's point),
  so a major triad reads "Cmaj" and the minor one "Cm". The label is drawn on the **far side of the staves from the
  notes and beyond the cursor's own end**, so it can sit on neither: a left hand written on the lower staff has its
  labels above the treble staff (rows 55-69, clear of the cursor's top at 70), and a left hand written an octave up on
  the upper staff has them below the bass staff (195-209, clear of the cursor's bottom at 190) - which is also what a
  lead sheet does with a chord symbol. The labels follow the help level, so BLIND has none. `tools/label_check.py`
  reads two pairs of frames: 178 px of ink above at GUIDE and 0 at BLIND, and 178 px below with the part an octave up,
  with nothing else on the staff moved in either pair. `tools/ring_check.py` proves the other half of the notation: a
  played step never appears ahead of the cursor (24 px behind it, 0 ahead).
- **And the bar lines stand clear of an accidental.** A note's flat, sharp or natural is drawn 14 px left of its head,
  so the bar line is 17 px before the bar's first note rather than half a slot (11 px): 3 px of air between them, which
  the courtesy accidentals of a flat key at GUIDE needed most.
- **The octave.** OCT-/OCT+ move a progression by an octave: down is the lower staff an octave lower (C3..E4 becomes
  C2..E3), up is the same music **on the upper staff, where the treble clef already is** (C4..E5) - each staff keeps its
  own clef, and the music goes to the staff that holds it (the owner's correction: a hand written high belongs on the
  treble staff, not on a bass staff relettered). That is the left hand's part as a right hand reads and practises it.
  The octave is the period *transposed*, not re-searched, so it is exactly what was heard twelve semitones away, and it
  is refused where the two ledger lines cannot hold it: BROKEN 2's roots already fill the bass room and the treble's
  floor is a twelfth higher, and BROKEN 1's lowest note is G2, whose lower octave wants a third line. A refusal says
  NOT ENOUGH ROOM, which is the drill's word for every change the frame cannot take.

`prog_selftest` grew 15 checks (59,912 at the second pass: the eight progressions' chord names, the octave's twelve semitones bar by
bar, and the two refusals) and the host script 14 (364 now: the names at GUIDE and their absence at BLIND, OCT+ reading
C4 on the treble clef, OCT- reading C2 on the bass, and BROKEN 2's refusal).

**M5's third pass, the player's own progression** (2026-11-16, asked for while practising). The engine was already a
degree a bar, so what was missing was the way to write one:

- **MY OWN** is the ninth entry on SELECT, after the eight: degrees typed in a bar at a time, in a *major* key (the
  named eight keep the minor ones). Two knobs write it, and both are ones the screen already had: **PRESET** walks the
  bars - it is the seek, so it moves along the score the player is looking at, a bar a notch - and **ALGORITHM** steps
  that bar's degree. The screen is the editor: the labels redraw after every press, so `1563` is two PRESET notches and
  three ALGORITHM notches away, the cursor stays on the bar being written, and the score is already playing it (the
  owner's correction: a button for the degree was one control too many next to the seek that already walked the bars).
- **The grid is eight bars, written or not.** PRESET walks all eight slots and the HUD reads `MINE 3/8`, so a
  progression is extended by walking past its end and writing the empty bar - which is what "make it eight blocks"
  needed and what the first version could not do (its seek walked the *written* bars, so a four-bar progression could
  never grow, and setting a bar to the end shrank it to one). The first bar always has a chord: a progression that
  starts with nothing has nothing to play. The score still plays only the bars before the first empty one.
- **The mode is ARP's**, in MY OWN only: a press toggles major and minor, the modal says which, the HUD's left end
  reads "C MINOR", and K1 walks that mode's circle. The key's own triads follow it - major I ii iii IV V vi vii°, minor
  i ii° III iv V VI VII (the fifth major, the harmonic minor's raised seventh, drawn as the accidental it is) - and so
  do the tonic's spelling and the key signature. It is stored with the degrees (`prog_mine_t`), so SAVE keeps it.
- **Seven degrees.** ALGORITHM cycles 1..7, then 0 (the end), then round again, in both directions. Degree 7 is the key's
  own **diminished triad** (B D F in C), which no practice chart prints a fingering for and the arpeggio family therefore
  does not offer (decision 8) - a progression has no fingerings anyway, so the chord lives in `prog.c`: its own three
  intervals and its own spelling, label `Bdim(vii)`.
- **A chord waits for its bar; a broken figure does not.** In a progression, a *block* step is a bar of music, so the
  queue has to *arrive* at it before the chord can be taken: `drill_ready()` is the staff's word that the cursor stands
  there. A chord played early is held - neither right nor wrong - and it counts when the bar comes round, which is what
  the owner meant by "I must not be able to clear the whole loop in one breath". A scale's step is one beat and keeps
  M2's rule (the playing is the clock), and with the metronome on the window is the clock, so neither family changes.
  **BROKEN 1 and BROKEN 2 keep that rule too** (the owner, playing BROKEN 1 in C at 60: the first C3 turned green, and
  then nothing - every note inside the second the queue spent travelling was dropped, and the next figure's note, which
  a player reaches long before the queue settles, was marked red). Theirs is one note a beat, not a chord a bar, so the
  bar's gate was the wrong rule for them: `step_may_go()` holds only `PAT_BLOCK` steps for the queue's arrival, and a
  broken figure's note is taken as it comes and the queue follows.
- **SELECT says what it chose.** It walks all fourteen, so a turn names the one it landed on - "I V vi IV" as the
  numerals read, or "MY OWN" - instead of leaving the player to infer it from the labels the score redraws. The key's own triads are the chords (I ii
  iii IV V vi); the seventh degree is not offered because its triad is diminished, which no practice chart prints and
  this chord set does not hold.
- What it costs: eight bytes in the store, and MY OWN's mode makes them a nine-byte `prog_mine_t` (`deg[8]` and
  `minor`), so `SET_VER` is 6 and the settings reset once more; the score, the judge, the ring, the octave and the
  labels are the same machine, and `prog_bars()` simply counts the bars before the first empty one.

`drill_selftest` grew 19 checks (87,021 at the third pass: I IV V I as the default, `1563` read as I V vi iii with C, G, Am, Em, an
empty bar ending the progression and refilling bringing it back) and the host script 52 (416 at the third pass: the labels, the
octave both ways with the clef it takes, MY OWN written degree by degree - `1 4 5 1` to `1 5 6 3` - and the degrees
kept across a `reboot`).

**M5's fourth pass, the names the books give** (2026-11-16, asked for while practising: "is there a canon in there?").
The list was the eight the stage review settled; the owner then asked for the canon and for whatever else has a name,
and for the box a turn of SELECT raises to say *what* the progression is, not only its numerals.

- **Five more, and none of the eight taken out.** The canon (`I V vi iii IV I IV V`, eight bars), the Andalusian cadence
  (`i VII VI V`), the royal road (`IV V iii vi`), the long turnaround (`iii vi ii V`) and the circle of fifths
  (`I IV vii iii vi ii V I`, whose seventh degree is the key's own diminished triad - the one chord that lives in
  `prog.c` rather than `music.h`, and the only one whose numeral is lower case for a *diminished* third). Thirteen in
  all; the eight were asked about and each earned its place, so the list grew rather than changed.
- **The box says what it is.** `prog_name()` holds the books' names - "CANON", "ANDALUSIAN", "ROYAL ROAD", "CIRCLE OF
  FIFTHS" - and a plain description where the books have no name ("THREE CHORDS", "DOO-WOP", "POP", "TURNAROUND",
  "CADENCE", "MINOR LOOP", "LONG TURNAROUND"), because a player looking at a knob wants to know what it landed on. The
  box is two lines then: the name in the small bold face and the numerals under it, in the white the staff writes.
- **And a buffer that had been too small since the blues.** The name the reader speaks ("C MAJOR I V vi iii IV I IV V")
  is built into `drill_t.name`; it was 24 bytes, and the eight-bar progressions' numerals ran past it - the canon's 26
  wrote "IVV" over `nroot`, and the HUD read "IVV MAJOR". The buffer is 48 now and the builder is bounded (`nm_add`), so
  a name that does not fit is cut instead of written over the HUD; `drill_selftest` reads the canon's and the circle's
  names whole and the HUD's parts after both.
- What it costs: `SET_VER` is 7, because a stored `prog` means something else now (MY OWN moved from 8 to 13), so the
  settings reset once more; `prog_selftest` is 106,075 checks (13 progressions x 3 patterns x 12 keys, and the names),
  `drill_selftest` 87,328 and the host script 433.

### M6 - release (1 session) - **on hold**

The owner's decision (2026-11-16): no formal release for now; when M6 comes it is a **0.5.x**, not a major version.

Manual page, site, package, first release, the README a stranger reads.

### M7 - pieces (deferred, not scheduled)

The song format (one line per bar: staff, notes, lengths, optional finger, `~` for a tie), the three pieces of decision
17 arranged within 27 keys, hands split across the two staves, the tie and retrigger rules of §2 exercised. Deferred by
decision 31: it is repertoire, and this firmware is technique. The design is kept so that nothing has to be re-decided if
it comes back.

**Acceptance, when it comes back**: a piece plays through in wait mode on the FM-1's own keys; the left hand's chords and
the right hand's melody are both judged; a held common tone between two chords does not stop the round; the notation is
legible at arm's length in the browser.

## 3.5 The device's memory, in plain words

Four places, and it is worth knowing which is which before reading any budget number (`base/device/app.ld` is the
authority; this is the same thing said plainly):

| Place | Size | What lives there | Why it matters |
|---|---|---|---|
| **Flash, "the app slot"** (XIP) | **567.9 KiB** for us (the part is 1 MiB) | the *code* and every constant table: the fonts (70.9 KiB, the menu's 24 px face included since 0.5.21), the splash (28.8 KiB), the music and drill tables, the string tables | it is read in place, never written at run time; the only cost is that it must fit. **298.8 KiB used, 269.1 KiB free** |
| **Flash, "the app data area"** (`plat_data`, three windows) | **~400 KiB** | where a *sample bank* goes later (M4). Nothing uses it today | written only by a flashing/provisioning step, read by the audio code |
| **Flash, the settings sectors** | 2 x 4 KiB | what SAVE writes: the drill's settings and the Bluetooth keyboard's name | written rarely (flash wears out), so nothing else may live there |
| **RAM** (`.data` + `.bss`) | **96 KiB** | the program's own variables as it runs: the screen canvas, the drill's state, the voice's sine table and its eight voices, the stacks' neighbours, the audio block | this is the small, fast memory; **75.8 KiB used, 20.2 KiB free** - the tightest number in the project |
| **RAM pool** (`.pool`, 336 KiB) | **336 KiB** | the *big buffers the platform fills at run time*: the Bluetooth stacks above all, and a decoding voice's short buffers | it starts empty, so "free pool" is where a new big feature pays. **83.8 KiB used, 244.2 KiB usable** (the build insists on 8 KiB spare) |
| **RAM text** (32 KiB) | 32 KiB | code that must not be fetched from flash while the flash is busy (the flash driver, our audio code) | a platform rule: audio runs from RAM, not XIP |

Two sentences that make the numbers make sense:

- **Flash is the bookcase, RAM is the desk.** Things in flash are read where they lie; things in RAM have to be *there*
  to be worked on. Adding a table costs flash; adding a buffer costs RAM.
- **The pool is the part of the desk the platform lends out.** Sampling, Bluetooth, a big decoder: they reserve space in
  the pool. That is why a sample bank is bounded by the pool (255 KiB free), not by the 314 KiB of spare flash - the
  samples have to be *reachable* while they play.

At the time of writing (0.5.21): image 298.8 KiB (305,968 B), RAM 75.8 KiB of 96, pool 83.8 KiB of 336
(244.2 KiB usable). **M4b's samples do not live in the pool**: they live in the data area's resource region (276 KiB) and are
decoded in place, a voice at a time, so 4-bit ADPCM there is 276 KiB of compressed bank - about 1.1 MiB of 16-bit PCM,
12 s of mono at 44.1 kHz or 25 s at 22.05 kHz - and the pool only holds the decoding states and short buffers. (The
earlier text put the bank in the pool and quoted the 4:1 ratio against the pool's size; the review was right that those
cannot both be true.)

## 4. The layers after the scales

Same engine, different sequence and rule; the control budget never changes.

| Layer | Sequence | Fingering | Judgement |
|---|---|---|---|
| **Scales** | a scale's notes, a shape | per key per hand, in print | one pitch a step (M2) |
| **Arpeggios** | a chord's notes plus the octave | per key per hand, in print | one pitch a step (M3) |
| **Patterns** | a degree figure (Hanon) | Hanon (1873, public domain) | one pitch a step, plus the turn marker |
| **Progressions** | chords by roman numeral | none in print: no finger numbers | the set rule of §2 (M5; the left hand's layer) |
| **Ear** | a chord or interval to play back | not applicable | pitch set; a quiz mode, not a finger exercise |

## 5. Out of scope

| Idea | Why not |
|---|---|
| A Simply Piano clone | it listens to an acoustic piano, separates hands, shows a full score and lives on licensed arrangements |
| Rhythm grading | needs MIDI timestamps the FM-1 never sends |
| Score following at speed | wait mode is the honest version of it |
| Left/right hand policing | one channel |
| Hands together | the aim is one hand at a time (decision 30): each hand's geography first. A two-hand mode is an extra, to be decided after the left hand's progressions are fluent |
| Repertoire and licensing | pieces are deferred to M7 (decision 31); when they come back they are public domain or CC0 |
| Full-score sight reading | the display cannot hold it; this device is for looking at your hands |
| The teaching synth, the quiz, the lab | out of scope by design: this is a practice tool, not a teaching product |

## 6. Risks

| Risk | Mitigation |
|---|---|
| Flash tightens with samples and notation | measured at M2 and M4; our own code stays small (no teaching synth, one language); ADPCM/µ-law and a loop tail instead of long samples |
| Staff legibility | 8 px a space with two ledger lines fits in 164 of 240 px; the drill chooses the octave, so a third line never comes up |
| The polyphonic judge feels wrong | §2 is written before M1's data structures, so the rule is fixed before the screens depend on it |
| The browser emulator is the whole loop | it is a Cloudflare-tunnelled HTTPS page now, so the worklet starts; the host simulator still runs every test headless |
| Scope creep | this file is the list; anything not here needs a decision, not a commit |
| M5's progressions turn into a harmony course | the exercise set is thirteen progressions and three patterns, and each addition was the owner's word, not a commit; a fourteenth needs another |
| A chord drill whose chords cannot be heard | M4a (polyphony on the existing tone) is a prerequisite, and it is scheduled first |
| Both hands at once (the fork's parallel and contrary motion) | not built, and not planned (decision 30): one hand a round, the staff of that hand. Pieces (M7) would split the hands across the staves if they ever come back |
| Sample licensing | VCSL is CC0; provenance recorded per sample |

## 7. Still open

Nothing blocking. The four questions this section used to put in front of M5 were answered by M5's own text before it
was built, and they are recorded here with their answers so the two sections say one thing:

1. **Which progressions** - the eight of M5's table, and the owner added the five named ones (the canon, the
   Andalusian cadence, the royal road, the long turnaround, the circle of fifths): thirteen, and another is a decision,
   not a commit. They are in `app/prog.c`, a bar a line.
2. **Bars and repeats** - one chord a bar, and the loop repeats forever. A progression is a practice loop, not an
   exercise that ends (a round that ends is a round you stop playing): PLAY stops it and starts it, and nothing is
   counted or stored (decision 29).
3. **Voicing** - the closest voicing to the chord before it, anchored in C3..E4, for BLOCK; the broken patterns take the
   nearest octave of each bar's root. Not the fixed inversion a book prints: this layer teaches the hand the travel, and
   the drill's data is the roots and the search, not a voicing per key.
4. **The minor progressions** - V major: the harmonic minor's raised seventh, drawn as the accidental it is. The natural
   v is not offered.

Smaller open items: whether the emulator's Access session should last a day or a week, and whether a second five-finger
exercise should sit beside Beyer no.1 the day pieces come back.

## 8. The short term (a tidy before the next milestone) - **done**

1. **The metronome's missed beat has its assertion** (§M2.5): the script lets a beat pass unplayed and reads the red
   step and the held queue (`expect mark 2`), then takes the next beat's note and moves on - 168 assertions now.
2. **Dead code out**: `fits()` went with the placement it duplicated (2026-11-15); `SET_MAGIC` became a used header
   (below) instead of a comment.
3. **The settings object is versioned**: `app_set_t` starts with a magic and `SET_VER`, and `set_load` trusts the bytes
   only when both match, so the next layout change cannot be read as if it were this one. Bump `SET_VER` when it changes.
4. **The docs and the code are in step**: the record, the verdict and the "metronome next" paragraphs were rewritten
   against what the code does; this file is the list, and the list is now what the firmware is.
5. **The frame check is one command**: `tools/frame_check.sh [MS]` builds both, runs the wasm headless through its own
   exports and compares the frames byte for byte - **on the boot menu and on the drill** (0 of 57,600 pixels each; the
   review's point was that only the menu had been compared).
6. **The stage review's findings are in** (`docs/STAGE_REVIEW.md`, read and answered item by item): the judge's note
   mask covers MIDI 0..127 and the early-note skip is gone; the metronome's statics are cleared on pause; the audio
   interrupt no longer reads the MIDI queue; a transposed key releases the pitch it struck; the seek clears every mark;
   the store is validated field by field; the signatures come from the spelling; the scale fingers are the printed
   charts' (F major ends on 4) with no numbers where no chart is held; the cursor stands clear of a wide key signature and
   the footer no longer clips the lowest finger number; and the `NEEDS PIANO` hint exists for exercises past the 27 keys.
   What was *not* taken: the review's "no key needed to pass" reading (a key press was always needed - the real failure
   was the early-note skip, now tested), the `held` octave counting (PLAN §2's sentence was self-contradictory; the
   sentence is what changed), and the left-edge note "pop" (a note still leaves the screen at the legend's edge rather
   than being drawn over the clef: accepted, not a defect).

## 9. For a reviewer

What a reviewer of this plan - or of the code - should know before reading, so that the report lands on the arguments
that matter:

- **The platform is not ours** (`base/`, MPL-2.0): a finding there belongs upstream, not here. `app/` is ours, and
  `app/drill.c` is the file with the most machinery.
- **Three invariants hold the whole thing together**, and a change that breaks one needs a decision, not a patch: the
  step of §2 is a *set* of pitch classes with a retrigger mask (never a note-on event); the drill's placement keeps every
  note inside the staff and two ledger lines (a test asserts it over the arpeggios' 960 exercises and the progressions'
  288 periods); and the screen is drawn in two 120-row halves per frame (a blit must fit between two panel refreshes).
- **What is deliberately absent**: no timing score, no record, no hands-together, no page turning, no on-screen keyboard.
  Each is a decision in §1, and each will read as an omission to a reviewer who has not seen the brief.
- **The tests are the specification**: `drill_selftest` (89,832 checks), `prog_selftest` (106,077) and `voice_selftest`
  (22) read the tables and the mixer note by note and measure the tone's shape, and `app/tests/basic.txt` (463 assertions)
  walks the shell, the judge, the metronome, the voices, the progressions' loop, SAVE and the shots through the host
  simulator. A reviewer's cheapest useful finding is "this number in the
  table is wrong"; the second is "this test proves less than its name says".
- **A stage review has already been done** (`docs/STAGE_REVIEW.md`, 2026-11-15) and its accepted items are in the code
  and in §8; a new reviewer should read §8.6 before repeating them, and `git log --oneline` for what changed since.
- **The one thing this PC cannot do**: play the audio. The wasm page is the only place to hear it, so any claim about
  sound quality is by ear - though the samples themselves can be read: `tools/audio_check.py` measures the tones of a
  WAV the host wrote, which is how "a chord sounds as its notes" is a number here (M4a) and not a claim.

