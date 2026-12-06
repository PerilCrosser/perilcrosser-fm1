#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Extract the staff glyphs from Bravura into app/gen/glyphs.h.

Bravura is the SMuFL reference font by Steinberg Media Technologies GmbH (SIL OFL 1.1, see
docs/licenses/OFL-1.1-Bravura.txt). Only its shapes are used: the table this writes is our own format, the
firmware links no font file and rasterises nothing at run time.

    tools/make_glyphs.py                 # write app/gen/glyphs.h
    tools/make_glyphs.py --preview f.png # also draw the table into a PNG, to look at it

The font is not kept in the repository (889 kB): the script fetches the pinned revision into
tools/assets/bravura/Bravura.otf and checks its SHA-256 first, or uses $BRAVURA_OTF. Regenerating needs Pillow
(FreeType); another FreeType version may shift an edge by a pixel, so the committed header is the reference.

Scale: one staff space is SPACE px, and SMuFL draws on a grid of four spaces to the em, so the font is rendered
at EM = 4 * SPACE px. A glyph's origin is its pen position on the baseline (SMuFL: the staff line a clef is
registered on, the centre of a notehead, the bottom of a stem); the table stores, per glyph, how far its ink
sits from that origin, so the renderer places a glyph by the pitch it belongs to and nothing else.
"""
import hashlib
import os
import sys
import urllib.request
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app" / "gen" / "glyphs.h"
FONT = Path(os.environ.get("BRAVURA_OTF", ROOT / "tools" / "assets" / "bravura" / "Bravura.otf"))
URL = ("https://raw.githubusercontent.com/steinbergmedia/bravura/"
       "37b194378b71/redist/otf/Bravura.otf")           # master on 2026-08-24
SHA256 = "cdf0f893ee1fdb64b7f6713d71ee0dcfc349c0ac01429a8e451b01a9e79f5f3b"

SPACE = 8                                   # px between staff lines
EM = 4 * SPACE                              # SMuFL: four staff spaces to the em

# name in the table, SMuFL code point, ink width and height at SPACE px (from Bravura 1.482's metadata, a check
# that the font is the one this table was drawn from), and the ink's top above the baseline in px
GLYPHS = [
    ("clef_treble", 0xE050, 22, 56, 35),     # gClef: bBox 2.684 x 4.392 / -2.632 spaces
    ("clef_bass", 0xE062, 23, 30, 8),        # fClef: 2.736 x 1.048 / -2.540
    ("notehead_half", 0xE0A3, 10, 8, 4),     # noteheadHalf: 1.18 x 0.5 / -0.5
    ("notehead_filled", 0xE0A4, 10, 8, 4),   # noteheadBlack: the same box
    ("stem", 0xE210, 2, 28, 28),             # stem: 0.12 wide, 3.5 spaces up from its foot
    ("flat", 0xE260, 8, 21, 14),             # accidentalFlat: 0.904 x 1.756 / -0.7
    ("natural", 0xE261, 6, 22, 11),          # accidentalNatural: 0.672 x 1.364 / -1.34
    ("sharp", 0xE262, 8, 23, 11),            # accidentalSharp: 0.996 x 1.4 / -1.392
    ("tie", 0xE1FD, 12, 5, -6),              # SMuFL's tie/slur segment, drawn below its baseline (Bravura has no
                                             # separate tie glyph)
]


def font_path() -> Path:
    if FONT.exists():
        data = FONT.read_bytes()
    else:
        print(f"fetching {URL}", file=sys.stderr)
        with urllib.request.urlopen(URL) as r:
            data = r.read()
        FONT.parent.mkdir(parents=True, exist_ok=True)
        FONT.write_bytes(data)
    got = hashlib.sha256(data).hexdigest()
    if got != SHA256:
        raise SystemExit(f"{FONT}: sha256 {got}, expected {SHA256} (not the pinned Bravura)")
    return FONT


def raster(font, cp):
    """the glyph's ink as (w, h, x, top, rows of alpha 0..15), x and top from the pen and the baseline"""
    pad, base = 16, 136
    img = Image.new("L", (160, 176), 0)
    ImageDraw.Draw(img).text((pad, base), chr(cp), font=font, fill=255, anchor="ls")
    box = img.getbbox()
    if not box:
        raise SystemExit(f"U+{cp:04X}: no ink")
    x0, y0, x1, y1 = box
    ink = img.crop(box)
    rows = []
    for y in range(y1 - y0):
        row = []
        for x in range(x1 - x0):
            v = ink.getpixel((x, y))
            row.append((v * 15 + 127) // 255)          # 0..255 -> 0..15, rounded
        rows.append(row)
    return x1 - x0, y1 - y0, x0 - pad, base - y0, rows


def main() -> int:
    path = font_path()
    font = ImageFont.truetype(str(path), EM)
    out = []
    preview = os.environ.get("GLYPH_PREVIEW")
    for name, cp, w_ok, h_ok, top_ok in GLYPHS:
        w, h, x, top, rows = raster(font, cp)
        if (abs(w - w_ok) > 1 or abs(h - h_ok) > 1 or abs(top - top_ok) > 1):
            raise SystemExit(f"{name}: ink {w}x{h} at x {x} top {top}, expected about {w_ok}x{h_ok} at top {top_ok}")
        packed = []
        for row in rows:
            if len(row) & 1:
                row = row + [0]
            for i in range(0, len(row), 2):
                packed.append((row[i] << 4) | row[i + 1])
        out.append((name, cp, w, h, x, top, packed))
        print(f"{name:16s} U+{cp:04X}  {w:2d} x {h:2d}  x {x:3d}  top {top:3d}  {len(packed):4d} bytes")
        if preview:
            from PIL import Image as I
            im = I.new("L", (w * 6, h * 6), 0)
            for yy, row in enumerate(rows):
                for xx, a in enumerate(row):
                    for dy in range(6):
                        for dx in range(6):
                            im.putpixel((xx * 6 + dx, yy * 6 + dy), a * 17)
            im.save(preview.replace(".png", f"-{name}.png"))

    out_path = OUT
    out_path.parent.mkdir(parents=True, exist_ok=True)
    with out_path.open("w") as f:
        f.write("/* SPDX-License-Identifier: MPL-2.0 */\n")
        f.write("/* Generated by tools/make_glyphs.py from Bravura 1.482 (SIL OFL 1.1, (c) Steinberg Media\n"
                " * Technologies GmbH): the staff glyphs at one staff space = 8 px. Do not edit; run the tool.\n"
                " * Alpha is 0..15, two pixels a byte, the high nibble first, rows top to bottom. */\n")
        f.write("#pragma once\n#include <stdint.h>\n\n")
        f.write("/* a glyph's ink from its pen position: x px from the pen, y px above the baseline */\n"
                "typedef struct {\n    uint8_t w, h;\n    int8_t x, y;\n    const uint8_t *px;\n} staff_glyph_t;\n\n")
        f.write("enum { " + ", ".join("GLYPH_" + n.upper() for n, *_ in out) + ", GLYPH_COUNT };\n\n")
        for name, cp, w, h, x, top, packed in out:
            f.write(f"static const uint8_t GLYPH_{name.upper()}_PX[{len(packed)}] = {{")
            for i, b in enumerate(packed):
                f.write(("" if i % 16 else "\n    ") + f"0x{b:02X},")
            f.write("\n};\n")
        f.write("\nstatic const staff_glyph_t GLYPH[GLYPH_COUNT] = {\n")
        for name, cp, w, h, x, top, packed in out:
            f.write(f'    {{ {w:2d}, {h:2d}, {x:3d}, {top:3d}, GLYPH_{name.upper()}_PX }},   /* U+{cp:04X} */\n')
        f.write("};\n")
    print(f"wrote {out_path.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
