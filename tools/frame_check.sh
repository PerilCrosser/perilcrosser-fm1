#!/bin/sh
# The browser build and the host simulator must draw the same frame - on the boot menu, on the drill, on a
# progression (PLAN M5's staff: the ring, the bar numerals, the left hand's chords), on a progression in
# sevenths, where the numerals are wider ("Imaj7") and the labels must not write through or draw askew, and on
# the DORIAN drill, where the 27-scale catalog's HUD word must fit its twelve bytes.
#
#   tools/frame_check.sh [MS]        (MS of simulated time from a fresh boot; 4000 by default)
#
# Both builds come from the same C source, so a difference here is a bug in one of them rather than a matter of taste:
# the page's wasm runs headless through the same exports its worklet uses (tools/emu_frame.mjs), the simulator runs its
# own script, and the panel's 240 x 240 pixels are compared byte for byte. PLAN M1 made this check by hand; this is it
# with one command, and it covers both screens a player meets (the stage review's point: only the menu was compared).
# The drill pass drives SELECT - SEL - PLAY on both sides and waits long enough for the queue to settle at the cursor,
# so the two runs need not agree to the millisecond.
set -e
cd "$(dirname "$0")/.."
EMSDK="${EMSDK:-$HOME/emsdk}"
if [ -d "$EMSDK/upstream/emscripten" ]; then
    PATH="$EMSDK/upstream/emscripten:$EMSDK/upstream/bin:$EMSDK/node/$(ls "$EMSDK/node" 2>/dev/null | head -1)/bin:$PATH"
    export EMSDK PATH
fi
command -v node >/dev/null 2>&1 || { echo "frame_check: no node (set EMSDK, or install node)" >&2; exit 2; }

MS="${1:-4000}"
DRILL_MS=$((MS + 3000))                     # (the drill pass has to clear the three-slot glide in)
OUT=app/build/test
mkdir -p "$OUT"

python3 base/tools/build.py app --host >/dev/null
python3 base/tools/build.py app --web >/dev/null

compare() {                                 # $1 the host's script, $2 the emu's mode word, $3 the name
    app/build/host/perilcrosser_host "$1" "$OUT" >/dev/null
    node tools/emu_frame.mjs app/build/emu/app.wasm "$4" "$OUT/frame_web.raw" $2
    python3 - "$OUT/frame_host.raw" "$OUT/frame_web.raw" "$3" <<'PY'
import sys
a = open(sys.argv[1], "rb").read()
b = open(sys.argv[2], "rb").read()
if len(a) != len(b):
    raise SystemExit(f"frame_check: sizes differ, host {len(a)} B and browser {len(b)} B")
diff = sum(1 for i in range(0, len(a), 2) if a[i:i + 2] != b[i:i + 2])
print(f"{sys.argv[3]}: {diff} of {len(a) // 2} pixels differ")
raise SystemExit(1 if diff else 0)
PY
}

printf 'wait %s\nfbdump frame_host.raw\n' "$MS" > "$OUT/frame_menu.txt"
compare "$OUT/frame_menu.txt" "" "menu" "$MS"

printf 'wait 600\nturn SELECT 1\nwait 200\ntap SEL\nwait 300\ntap PLAY\nwait %s\nfbdump frame_host.raw\n' \
    "$DRILL_MS" > "$OUT/frame_drill.txt"
compare "$OUT/frame_drill.txt" "drill" "drill" "$DRILL_MS"

# the progression's screen: stopped at its first bar, the numerals at GUIDE, both staves and the left hand's chords
printf 'wait 600\nturn SELECT 2\nwait 200\ntap SEL\nwait %s\nfbdump frame_host.raw\n' \
    "$MS" > "$OUT/frame_prog.txt"
compare "$OUT/frame_prog.txt" "prog" "prog" "$MS"

# the seventh chords' labels: CADENCE's ii7 V7 Imaj7 Imaj7 - "Imaj7" is wider than a triad's numeral, and the buffer
# and the drawing must carry it (the write-through guard of 2026-12-10's seventh upgrade)
printf 'wait 600\nturn SELECT 2\nwait 200\ntap SEL\nwait 200\nturn SELECT 4\nwait %s\nfbdump frame_host.raw\n' \
    "$MS" > "$OUT/frame_prog7.txt"
compare "$OUT/frame_prog7.txt" "prog7" "prog7" "$MS"

# the DORIAN screen (the 27-scale catalog of 2026-12-10): the church modes joined the table, SELECT walks them, and
# the HUD's scale word - the table's short name - must fit its twelve bytes and draw as the browser draws it
printf 'wait 600\ntap SEL\nwait 300\nturn SELECT 6\nwait %s\nfbdump frame_host.raw\n' \
    "$MS" > "$OUT/frame_scale6.txt"
compare "$OUT/frame_scale6.txt" "scale6" "scale6" "$MS"
