#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The README's screenshots, taken from the host simulator.

    tools/dev.sh --host        (once: it builds the simulator and the shots the script makes)
    tools/make_shots.py

`app/tests/basic.txt` already dumps a frame at each interesting moment - so the pictures on the front page are the
firmware's own, not drawings of it. This script runs that script into a temporary directory, picks the frames the README
shows, and writes them into `docs/img` at the panel's own size (240 x 240
reads as small as the panel does). The boot picture is a frame of its own, so it has a line of its own.

Nothing here is needed to build or run the firmware: it is the page's own tool, and the images it writes are checked in.
"""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image, ImageOps

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "app" / "build" / "host" / "perilcrosser_host"
SCRIPT = ROOT / "app" / "tests" / "basic.txt"
OUT = ROOT / "docs" / "img"
SCALE = 1

# the frame the README shows, and the shot the host script takes for it
SHOTS = [
    ("front", "menu.png"),             # the menu, the five exercises and the mark
    ("scales", "drill.png"),           # a scale waiting at the cursor
    ("judge", "wrong.png"),            # a wrong key, red, the queue held
    ("arpeggios", "arp_1st.png"),      # an arpeggio in its first inversion
    ("progressions", "prog_guide.png"),   # the left hand, I IV V I, with the bar's numeral
    ("broken", "prog_broken2.png"),    # BROKEN 2: 1-5-8-10-8-5, the tenth on top
    ("blind", "prog_blind.png"),       # BLIND: the staff alone
    ("flow", "scale_flow.png"),        # SCALE FLOW: the pattern running, the steps played green
    ("chord", "chord_c.png"),          # CHORD ID: three notes down, Cmaj, the spelling below
]
SPLASH = ("splash", "wait 300\nview splash\nshot splash.png\n")


def main():
    if not HOST.exists():
        sys.exit(f"make_shots: no {HOST.relative_to(ROOT)} - run tools/dev.sh --host first")
    tmp = Path(tempfile.mkdtemp(prefix="shots-"))
    try:
        subprocess.run([str(HOST), str(SCRIPT), str(tmp)], check=True, stdout=subprocess.DEVNULL)
        splash = tmp / "splash.txt"
        splash.write_text(SPLASH[1])
        subprocess.run([str(HOST), str(splash), str(tmp)], check=True, stdout=subprocess.DEVNULL)
        OUT.mkdir(parents=True, exist_ok=True)
        for name, shot in SHOTS + [(SPLASH[0], "splash.png")]:
            src = tmp / shot
            if not src.exists():
                sys.exit(f"make_shots: the simulator wrote no {shot}")
            im = Image.open(src).convert("RGB")
            if SCALE != 1:
                im = im.resize((im.width * SCALE, im.height * SCALE), Image.NEAREST)
            # a one-pixel frame, so three pictures side by side read as three screens and not as one wide one
            im = ImageOps.expand(im, border=1, fill=(70, 70, 78))
            im.save(OUT / f"{name}.png")
            print(f"docs/img/{name}.png  {im.width * SCALE} x {im.height * SCALE}")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    main()
