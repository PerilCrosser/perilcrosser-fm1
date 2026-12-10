# Install and recovery

Short version: Chrome or Edge, USB, one click. Long version, below.

## What you need

- An FM-1 and the USB cable it came with.
- Chrome or Edge on any computer (or an Android phone). No software to install.
- No batteries in the FM-1 are required, but a charged one is kinder.

## Install

1. Open the firmware's card on [The Firmware Hub](https://thefirmwarehub.com/) and press **Install**.
2. Plug in the FM-1 when the page asks. Pick the FM-1 in the browser's MIDI dialog.
3. Wait for the progress to finish; the FM-1 restarts into PERILCROSSER on its own.

Command line instead (any OS, Python 3):

```
python3 base/tools/fm1_install.py perilcrosser-1.1.0.fwsc
```

(The package is `perilcrosser-1.1.0.fwsc` from the GitHub release or this firmware's own site, and
`PERILCROSSER-FM-1_v1.1.0.fwsc` from The Firmware Hub's card — the same bytes, named per channel.)

The tool finds the FM-1 over USB MIDI, writes the package in blocks, and checks the identity
after the restart. Errors it can report: no device (plug it in, close other MIDI apps), wrong
model, or an unexpected identity after install (do not repeat; go to Recovery).

## Which FM-1 you have

FM-1s built from late 2026 use a different flash chip (JEDEC `0xB36014`, UC25HQ80; older units
`0x856014`). PERILCROSSER accepts both. Saves and settings are kept on both. If a firmware you
install says otherwise, do not install it — a firmware that recognises only the old chip will
lose your saves on a new unit.

## Going back to the official V16

Any of these works from any state:

1. **The Firmware Hub** — the FM-1's page has a *back to stock* action; it writes M-VAVE's
   official firmware back.
2. **M-VAVE's own updater** — download the official V16 from
   [m-vave.com/download](https://m-vave.com/download) and flash it with M-UPGRADE or the
   [FM1 Workbench](https://open.m-vave.com/fm1-workbench).

The update loader is never removed, so the door back is always open.

## If something goes wrong

The bootloader lives in ROM — the FM-1 cannot be bricked by a firmware. If the screen is dark
after a flash, hold the power for ten seconds and plug in again; if it still does not come up,
the Hub's [rescue tool](https://thefirmwarehub.com/tools/rescue/) recovers the flash from the
browser. Flashing third-party firmware is at your own risk.

## First boot

The FM-1 boots to the five-page menu: **Scales · Arpeggios · Progressions · Scale Flow · Chord ID**.
Turn the leftmost encoder to choose a page, PLAY to run it, and the help level starts at GUIDE —
the manual's four-level table explains what each level takes away. On Progressions, the leftmost
encoder walks nine turns: the eight standard ones and **MY OWN**, the ninth, where you write the
degrees yourself.

---

Installing this firmware is at your own risk; the FM-1's bootloader is in ROM and the official
firmware can always be put back.
