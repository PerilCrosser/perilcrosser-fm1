#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The bar labels are ink at GUIDE and gone at BLIND (PLAN M5, and the labels' second pass).

    tools/label_check.py guide.raw blind.raw above
    tools/label_check.py guide.raw blind.raw below

The two files are `fbdump`s of the panel - 240 x 240 RGB565, high byte first - taken by the host simulator at the same
place in one progression, once at GUIDE and once at BLIND. A bar's label is one string, the chord and its degree
("C(I)"), drawn in the tiny face (12 px) on the far side of the two staves from the left hand's notes:

  * above - the notes on the lower staff, so the labels sit over the treble staff and over the cursor's own end:
    `y_tr_top` is 86, and the labels start 31 px above it, rows 55 to 69;
  * below - the notes written an octave up on the upper staff, so the labels sit under the bass staff and under the
    cursor's other end: `y_bs_bot` is 174, plus 21, rows 195 to 209.

Nothing else on the staff may move between the two frames, so every pixel that differs anywhere else is a bug; the help
level's own word in the footer does change, and its rows are left out on purpose (it sits in the bottom-left corner at
y=227, and the footer's NEEDS PIANO, when it asks, blinks above it at y=214 - both below this mask). The standard
library only.
"""
import sys

W, H = 240, 240
BANDS = {"above": (55, 70), "below": (195, 210)}
FOOTER = 212                        # the footer's two rows start here (the help level's 227 and the ask's 214)


def load(path):
    data = open(path, "rb").read()
    if len(data) != W * H * 2:
        raise SystemExit(f"label_check: {path} is {len(data)} B, wanted {W * H * 2}")
    return data


def px(buf, x, y):
    return buf[(y * W + x) * 2:(y * W + x) * 2 + 2]


def white(buf, x, y):
    hi, lo = px(buf, x, y)
    v = (hi << 8) | lo
    return (v >> 11) >= 0x1C and ((v >> 5) & 0x3F) >= 0x38 and (v & 0x1F) >= 0x1C


def main(argv):
    if len(argv) != 4 or argv[3] not in BANDS:
        raise SystemExit("usage: label_check.py guide.raw blind.raw above|below")
    guide, blind = load(argv[1]), load(argv[2])
    top, bottom = BANDS[argv[3]]
    ink = sum(white(guide, x, y) for y in range(top, bottom) for x in range(W))
    at_blind = sum(white(blind, x, y) for y in range(top, bottom) for x in range(W))
    bad = 0
    for y in range(20, FOOTER):
        if top <= y < bottom:
            continue
        for x in range(W):
            if px(guide, x, y) != px(blind, x, y):
                bad += 1
    print(f"label ({argv[3]}): {ink} px of ink at GUIDE, {at_blind} at BLIND, {bad} pixels differ elsewhere on the staff")
    fails = 0
    if ink < 8:
        fails += 1
        print(f"label: FAIL nothing is drawn {argv[3]} the staff at GUIDE")
    if at_blind:
        fails += 1
        print(f"label: FAIL the labels are still there at BLIND")
    if bad:
        fails += 1
        print("label: FAIL something else on the staff moved between GUIDE and BLIND")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
