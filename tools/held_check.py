#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""A chord is coloured by the hand: the notes held are green, the one still owed keeps the amber (PLAN 0.5.26).

    tools/held_check.py none.raw c.raw ce.raw c_back.raw

Four `fbdump`s of the panel - 240 x 240 RGB565, high byte first - taken at the first chord of a BLOCK progression
(C3 E3 G3), with no key down, with C down, with C and E down, and with C down again after E was let go. The notes in
the hand are RGB(80, 210, 110), the same green a played step has; the rest of the chord is the amber it waits in.

So the check is the counting: no green with the hand empty, one notehead's worth with one note down, twice that with
two, and the first frame's own count again after a release - which is what "the note goes back to amber" means at the
pixel level. The standard library only.
"""
import sys

W, H = 240, 240


def pack(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


OK = pack(80, 210, 110)          # the played/held green


def greens(path):
    data = open(path, "rb").read()
    if len(data) != W * H * 2:
        raise SystemExit(f"held_check: {path} is {len(data)} B, wanted {W * H * 2}")
    return sum(1 for i in range(0, len(data), 2) if ((data[i] << 8) | data[i + 1]) == OK)


def main(argv):
    if len(argv) != 5:
        raise SystemExit("usage: held_check.py none.raw c.raw ce.raw c_back.raw")
    none, one, two, back = (greens(p) for p in argv[1:])
    print(f"chord: {none} px of green with no key, {one} with C, {two} with C and E, {back} after the release")
    fails = 0
    if none:
        fails += 1
        print("chord: FAIL the chord is green with the hand empty")
    if one < 8:
        fails += 1
        print("chord: FAIL a held note is not green (a whole notehead is about 17 px)")
    if two <= one:
        fails += 1
        print("chord: FAIL the second held note added no green")
    if back != one:
        fails += 1
        print("chord: FAIL a released note did not go back to amber")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
