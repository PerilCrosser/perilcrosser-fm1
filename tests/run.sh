#!/bin/sh
# The host suite, in one place: build the simulator when its sources changed, run app/tests/basic.txt,
# then run every checker on what the run leaves behind. This is the definition of "the suite passes":
# tools/dev.sh --host and the CI job (.github/workflows/host-tests.yml) both run this script, so a green
# here is the same green in the push log.
#   tests/run.sh                 the whole session, then the checkers, then the standalone contract
#   tests/run.sh --case ID       one self-contained (standalone-tagged) case (tools/host_case.py writes the block out)
#   tests/run.sh --until-case ID the script up to and including one case
#   tests/run.sh --verify-standalone the standalone contract alone: every tagged case in a fresh process
# A case run skips the checkers: they read what a whole run leaves behind (chord.wav, ring.raw, ...),
# and a single block plays most of those nothing.
# The run's outputs are wiped before the run (a full run: app/build/test; a case run: its own scratch
# dir inside it). An output the script stopped producing - a dropped `wav`/`fbdump` line - must fail
# its checker on a missing file, never pass against the previous run's leftovers; and PUBLISH_SHOTS
# must not republish dead shots.
# Every checker runs to the end: the first failure is labelled and counted, the rest still run, and
# the exit code is the number of failed checkers.
# PUBLISH_SHOTS=1 copies the session's shots to ~/emu-web/shots, where the browser can open them
# (https://emu.perilcrosser.com/shots/) - the developer loop's job, and only of a run that passed.
# Off by default: a build machine must not publish, and must need no ~/emu-web to pass.
# Stock machine: system cc + python3 only. The host build is plain cc (python3 base/tools/build.py app
# --host); nothing here downloads a toolchain.
set -e
cd "$(dirname "$0")/.."
host=app/build/host/perilcrosser_host
# the build is the slow half of an iteration (7 s against the suite's 1.2 s), so it is skipped when the
# host binary is newer than every source file it is built from - a warm run is then the suite alone.
# Any change to the app's sources, headers, tables, fm1.toml or a base build tool (.py - build.py,
# gen_font.py, gen_words.py are build inputs) rebuilds, as does a missing binary. app/build is pruned:
# it is the build's own output (a --web build rewrites app/build/gen), and its mtimes must not force
# a rebuild. A cold CI checkout has no binary, so it builds; a second CI step (the standalone contract)
# reuses the first's build instead of paying the 7 s twice.
if [ -x "$host" ]; then
    stale=$(find app base -path app/build -prune -o -newer "$host" \
        \( -name '*.c' -o -name '*.h' -o -name '*.py' -o -name '*.toml' -o -name '*.tsv' \) -print -quit)
    if [ -z "$stale" ]; then
        echo "host: $host is newer than its sources, nothing to build"
    else
        python3 base/tools/build.py app --host
    fi
else
    python3 base/tools/build.py app --host
fi
# the standalone contract (PR 1): every case tagged `# @case ID standalone` must run on its own, in a fresh host
# process (a fresh, empty flash) and pass. A case that secretly leans on the block before it would ride the full
# session's green and then fail when run alone - so --verify-standalone is the fail-closed check, and it runs both
# on its own (`tests/run.sh --verify-standalone`, a separate CI step so its failures read clearly) and as part of
# the default run below. It is cheap: the build already happened, so it is one fresh process per tagged case.
verify_standalone() {
    rm -rf "$1"
    mkdir -p "$1"
    python3 tools/host_case.py "$host" app/tests/basic.txt "$1" --verify-standalone
}
mkdir -p app/build/test
st=0
if [ $# -eq 1 ] && [ "$1" = "--verify-standalone" ]; then
    # the contract alone: build already happened; run every standalone case in a fresh process, exit on the result
    verify_standalone app/build/test/_case || exit $?
    exit 0
elif [ $# -gt 0 ]; then
    # the case's own scratch dir, wiped first: stale case outputs are the same hazard at smaller scale
    out=app/build/test/_case
    rm -rf "$out"
    mkdir -p "$out"
    python3 tools/host_case.py "$host" app/tests/basic.txt "$out" "$@" || st=$?
else
    out=app/build/test
    rm -rf "$out"
    mkdir -p "$out"
    "$host" app/tests/basic.txt "$out" || st=$?
fi
if [ $# -gt 0 ] || [ $st -ne 0 ]; then
    exit $st
fi
# one failed checker must not hide the rest: run every checker, label it, count the failures
fail=0
check() {
    ck=$1; shift
    echo "==> $ck"
    if "$@"; then
        :
    else
        fail=$((fail + 1))
    fi
}
# the sound, which no register read can prove: the samples of a chord the script played must carry every note
# of it, and eight voices at once must stay under full scale (PLAN M4a)
check "audio: the chord carries its notes" \
    python3 tools/audio_check.py "$out/chord.wav" --skip 100 --span 250 --min-db -45 \
        --note 60 --note 64 --note 67
# a struck C4's second partial, at 2 x 1.0006 x 261.63: with the odd-only 2:1 tone of 0.4.0 there was nothing
# here but the floor, which is what "like a piano" means at the level of a spectrum
check "audio: the struck C4's second partial" \
    python3 tools/audio_check.py "$out/chord.wav" --skip 100 --span 250 --min-db -40 --tone 523.6
check "audio: eight voices under full scale" \
    python3 tools/audio_check.py "$out/eight.wav" --skip 100 --span 250 --min-db -45 --peak-db -0.5 \
        --note 53 --note 55 --note 57 --note 58 --note 60 --note 62 --note 64 --note 67
# a progression's labels - the chord and its degree in one string - at GUIDE and gone at BLIND, and on the far
# side of the staves from the notes: above them at home, below them an octave up
check "labels: at home, above the staves" \
    python3 tools/label_check.py "$out/label_guide.raw" "$out/label_blind.raw" above
check "labels: an octave up, below the staves" \
    python3 tools/label_check.py "$out/label_up_guide.raw" "$out/label_up_blind.raw" below
# the ring: while the queue travels into the next period, nothing already played is drawn ahead of the cursor
# (one column of played green, the chord the cursor waits on is not green)
check "ring: the queue travels" \
    python3 tools/ring_check.py "$out/ring.raw" --expect-green-columns 1
# and the other half of it: in the second loop a played step keeps its green where the player meets it (the mark is
# drawn in the period the cursor stands in - the owner, on the device, saw the notes white from the first wrap on)
check "ring: the second loop keeps its green" \
    python3 tools/ring_check.py "$out/ring2.raw" --expect-green-columns 1 --expect-cursor-clear
# the seam itself: the period that has just been played keeps its green as it scrolls off behind the cursor - the
# descent's last two notes, Mi and Re, two columns behind - while the tonic the next period begins with waits
# amber at the cursor (0.5.31 - "Mi and Re went white when I played Re"). The columns are named because a frame
# that drew the tonic green and the two behind it white would still have green at or behind the cursor
check "ring: the seam keeps its green" \
    python3 tools/ring_check.py "$out/ring_seam.raw" --expect-green-columns 2 --expect-cursor-clear
# a chord is coloured note by note: the ones in the hand green, the one still owed amber, and a release takes its
# own note back (0.5.26 - "do mi la" shows do and mi green and sol amber)
check "held: a chord coloured note by note" \
    python3 tools/held_check.py "$out/chord_none.raw" "$out/chord_c.raw" "$out/chord_ce.raw" \
        "$out/chord_c_back.raw"
# the standalone contract, as part of the default run: a case that secretly leans on the block before it must not
# ride the full session's green. One fresh process per tagged case, after the checkers.
sfa=0
verify_standalone app/build/test/_case || sfa=1
if [ "${PUBLISH_SHOTS:-0}" = "1" ] && [ "$fail" -eq 0 ] && [ "$sfa" -eq 0 ]; then
    # the shots, where the browser can open them: https://emu.perilcrosser.com/shots/
    mkdir -p "$HOME/emu-web/shots"
    cp -f app/build/test/*.png "$HOME/emu-web/shots/" 2>/dev/null || true
fi
if [ "$fail" -ne 0 ]; then
    echo "tests: $fail checker(s) failed"
fi
if [ "$sfa" -ne 0 ]; then
    echo "tests: standalone verification failed (a tagged case does not run on its own)"
fi
exit $(( fail + sfa ))
