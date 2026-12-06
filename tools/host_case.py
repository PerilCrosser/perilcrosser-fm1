#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Run one case of a host-simulator script, or the script up to one case, or verify the standalone ones.

    tools/host_case.py BINARY SCRIPT OUTDIR (--case ID | --until-case ID | --verify-standalone)

`app/tests/basic.txt` is one session: a block may lean on what the block before it left, and the whole file takes
about eight seconds and thirty blocks to reach the part a change touched. A line `# @case ID` names the block that
follows it (the next such line ends it), and this tool writes just that block - or every line up to its end - to a
script of its own and runs the host on it.

A case marked `# @case ID standalone` can be run alone: it owns its state (it starts with `reboot` and says what it
needs in absolute terms, because a knob's turn is relative), so it is the only kind of case `--case` will run - a
session case that leans on the block before it would pass or fail against the wrong state. `--verify-standalone` is
the fail-closed contract: it runs every standalone case, each in a fresh host process (a fresh, empty flash), and is
green only if every one stands on its own. A name that is not in the script is an error, never a quiet pass.

The markers are comments, so the shipped host binary (base/host, a submodule of fm1-base) reads the whole file with
or without them, and nothing here changes the platform.
"""
import os
import subprocess
import sys

MARK = "# @case "
TAG = "standalone"


def blocks(lines):
    """the script's cases: {id: (first line index, one past the last, is standalone)}"""
    out = {}
    starts = []
    for i, line in enumerate(lines):
        if line.startswith(MARK):
            tok = line[len(MARK):].split()
            if not tok:
                raise SystemExit(f"host_case: line {i + 1}: a {MARK.strip()} marker needs a case ID")
            bad = next((t for t in tok[1:] if t != TAG), None)
            if bad:
                raise SystemExit(f"host_case: line {i + 1}: unknown token {bad!r} after the case ID "
                                 f"(the only tag is {TAG!r} - a misspelled tag must not register as none)")
            starts.append((i, tok[0], TAG in tok[1:]))
    for k, (i, name, solo) in enumerate(starts):
        end = starts[k + 1][0] if k + 1 < len(starts) else len(lines)
        if name in out:
            raise SystemExit(f"host_case: duplicate case {name!r} at lines {out[name][0]} and {i + 1}")
        out[name] = (i + 1, end, solo)            # the marker line itself is not copied: it is a comment, but the
    return out                                    # block is written as the case's own script


def run_one(binary, outdir, how, name, body):
    os.makedirs(outdir, exist_ok=True)
    path = os.path.join(outdir, "_case.txt")
    with open(path, "w") as f:
        f.write("\n".join(body))
        f.write("\n")
    print(f"host_case: {how} {name}: {len(body)} lines -> {path}")
    return subprocess.call([binary, path, outdir])


def verify_standalone(binary, script, outdir, lines, cases):
    """run every standalone case, each in a fresh host process (a fresh flash); 0 only if all pass."""
    solo = sorted(n for n, (_, _, s) in cases.items() if s)
    if not solo:
        raise SystemExit(f"host_case: --verify-standalone: no case in {script} is tagged standalone")
    fail = []
    for n in solo:
        first, last, _ = cases[n]
        sub = os.path.join(outdir, n)
        if os.path.isdir(sub):               # a rerun in the same tree: the case's own leftovers are stale too
            for p in os.listdir(sub):
                os.remove(os.path.join(sub, p))
        if run_one(binary, sub, "standalone", n, lines[first:last]) != 0:
            fail.append(n)
        # each case keeps its own dir: its outputs survive the run (a failure's .wav/.png/.raw reach the CI
        # upload) and a case cannot read the one before's files
    if fail:
        print(f"standalone: {len(fail)} of {len(solo)} FAILED: {', '.join(fail)}")
        return 1
    print(f"standalone: all {len(solo)} pass (each in a fresh process)")
    return 0


def main(argv):
    args = argv[1:]
    if len(args) not in (4, 5):
        raise SystemExit("usage: host_case.py BINARY SCRIPT OUTDIR (--case ID | --until-case ID | --verify-standalone)")
    binary, script, outdir, how = args[0], args[1], args[2], args[3]
    name = args[4] if len(args) == 5 else None
    if how in ("--case", "--until-case"):
        if name is None:
            raise SystemExit(f"host_case: {how} needs a case ID")
    elif how == "--verify-standalone" and len(args) == 5:
        raise SystemExit("host_case: --verify-standalone takes no case ID (it runs every tagged case)")
    elif how != "--verify-standalone":
        raise SystemExit(f"host_case: {how}: --case ID, --until-case ID, or --verify-standalone")
    try:
        with open(script) as f:
            lines = f.read().split("\n")
    except OSError as e:
        raise SystemExit(f"host_case: {script}: {e.strerror}")
    cases = blocks(lines)

    if how == "--verify-standalone":
        return verify_standalone(binary, script, outdir, lines, cases)

    if name not in cases:
        raise SystemExit(f"host_case: no case {name} in {script} (have: {', '.join(sorted(cases))})")
    first, last, solo = cases[name]
    if how == "--case" and not solo:
        raise SystemExit(
            f"host_case: {name} is not standalone: it leans on the session state the block before it left, so running "
            f"it alone would test the wrong thing. Make it own its state (start with `reboot`, then absolute `set`s) "
            f"and tag it `# @case {name} standalone`, or run the whole session.")
    body = lines[first:last] if how == "--case" else lines[:last]
    return run_one(binary, outdir, how, name, body)


if __name__ == "__main__":
    sys.exit(main(sys.argv))
