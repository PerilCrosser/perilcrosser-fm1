#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The ring's rule, from the panel's own pixels.

    tools/ring_check.py frame.raw [--expect-green-columns N] [--expect-cursor-clear]

The file is an `fbdump` of the panel - 240 x 240 RGB565, high byte first. Three things are read from it:

  * no played-green pixel is drawn to the right of the cursor. A step that has been played is green; everything to
    the cursor's right is still to come, so a green pixel there means the ring has drawn a *finished* step at the
    position of its next-period copy - which is what the owner saw: the loop's first chord scrolling in green from
    the right.
  * some green stands at or behind the cursor, or the frame proves nothing (a frame taken before anything was played
    fails, by design: a check that can only fail on a bug is not a check).
  * with --expect-green-columns N: exactly N columns of played green stand behind the cursor. A chord is one column
    (its notes are stacked), a run of single notes is one column a note, so the seam's Mi and Re are two.
  * with --expect-cursor-clear: the step at the cursor is NOT green. This is the other half of the seam's rule: the
    tonic the next period begins with waits amber (or red) at the cursor, and only the copy behind it is green. A
    frame that drew that tonic green - the bug's mirror image - can pass the first check alone, which is why this
    one exists.

The played step is RGB(80, 210, 110); the cursor is a one-pixel line the height of the staves, so the check finds its
column by shape (the frame's longest unbroken run of one colour that is neither the background nor the grid). The
standard library only.
"""
import sys

W, H = 240, 240
CURSOR_X = 80                     # the fallback: the staff's own floor, which is C major's column


def pack(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


OK = pack(80, 210, 110)


def columns(xs, gap=6):
    """the green noteheads' columns: consecutive x runs, one per column of the score (a chord is one column)"""
    out = []
    for x in sorted(xs):
        if out and x - out[-1][-1] <= gap:
            out[-1].append(x)
        else:
            out.append([x])
    return [((c[0] + c[-1]) / 2.0) for c in out]


def main(argv):
    if len(argv) < 2:
        raise SystemExit("usage: ring_check.py frame.raw [--expect-green-columns N] [--expect-cursor-clear]")
    path = argv[1]
    want_columns = None
    cursor_clear = False
    i = 2
    while i < len(argv):
        if argv[i] == "--expect-green-columns" and i + 1 < len(argv):
            want_columns = int(argv[i + 1])
            i += 2
        elif argv[i] == "--expect-cursor-clear":
            cursor_clear = True
            i += 1
        else:
            raise SystemExit(f"ring_check: {argv[i]}: --expect-green-columns N or --expect-cursor-clear")
    data = open(path, "rb").read()
    if len(data) != W * H * 2:
        raise SystemExit(f"ring_check: {path} is {len(data)} B, wanted {W * H * 2}")
    # The staff draws the cursor clear of the key signature, so its column moves right as the signature widens. Find it
    # by shape, not by a fixed colour: the cursor is a one-pixel line the height of both staves, so its column carries
    # the longest unbroken run of one colour. The frame's most common colour is the background; the next most common is
    # the grid (the staff lines and the bar lines, one colour), and neither can be the cursor.
    counts = {}
    for i in range(0, len(data), 2):
        v = (data[i] << 8) | data[i + 1]
        counts[v] = counts.get(v, 0) + 1
    common = sorted(counts, key=counts.get, reverse=True)
    bg = common[0]
    grid = common[1] if len(common) > 1 else None
    cursor, best = CURSOR_X, 0
    for x in range(W):
        col, run = None, 0
        for y in range(H + 1):
            v = ((data[(y * W + x) * 2] << 8) | data[(y * W + x) * 2 + 1]) if y < H else bg
            if v != bg and v != grid:
                if v == col:
                    run += 1
                else:
                    col, run = v, 1
            else:
                col, run = None, 0
            if run > best:
                best, cursor = run, x
    if best < 30:                 # no cursor in the frame: the documented floor
        cursor = CURSOR_X
    ahead = behind = 0
    xs = []
    for y in range(H):
        for x in range(W):
            i = (y * W + x) * 2
            if ((data[i] << 8) | data[i + 1]) != OK:
                continue
            xs.append(x)
            if x > cursor + 6:            # half the notehead is to the right of the cursor when it is played
                ahead += 1
            else:
                behind += 1
    cols = columns(xs) if xs else []
    at_cursor = [c for c in cols if abs(c - cursor) <= 8]
    left = [c for c in cols if c < cursor - 8]
    print(f"ring: {behind} px of played-greens at or behind the cursor (x {cursor}), {ahead} ahead of it, "
          f"{len(cols)} column(s) of green ({len(left)} behind), {len(at_cursor)} at it")
    ok = True
    if ahead:
        print("ring: FAIL a played step is drawn to the right of the cursor")
        ok = False
    if not behind:
        print("ring: FAIL nothing has been played in this frame - the check proves nothing")
        ok = False
    if want_columns is not None and len(left) != want_columns:
        print(f"ring: FAIL {len(left)} green column(s) behind the cursor, wanted {want_columns}")
        ok = False
    if cursor_clear and at_cursor:
        print("ring: FAIL the step at the cursor is drawn green (it is still to be played)")
        ok = False
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
