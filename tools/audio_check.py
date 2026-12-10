#!/usr/bin/env python3
"""What is in a WAV the host simulator wrote: its peak, and the level of each tone a check asks for.

The firmware's own tests read registers and counts - how many voices are sounding, which notes they hold. That says
nothing about whether the samples carry the chord: a mixer could sum eight voices into silence, or into a last-note-
only signal, and every count would still be right. This reads the file the host wrote (`wav FILE` in a script) and
measures the tones themselves, so "three keys sound as three notes" is a number, not a claim (PLAN M4a).

A Goertzel pass a tone: the standard recurrence, evaluated once per window, giving |X| at one frequency - a whole
DFT is not needed, and nothing outside the standard library is used.

    tools/audio_check.py FILE [--skip MS] [--span MS] [--note N ...] [--tone HZ ...] [--min-db DB] [--peak-db DB]

  --note N     a MIDI note; its frequency is the one the firmware plays (440 * 2^((N-69)/12))
  --tone HZ    a frequency, for a check that is not a note
  --min-db DB  every tone must be at least this loud (dBFS, a full-scale sine being 0)
  --peak-db DB the file's peak must not be above this (a limiter's ceiling, with room under full scale)
  --skip MS    start this far in (the attack, a click)
  --span MS    analyse this long (the whole rest of the file by default)
  --quiet      the numbers only, no verdicts

Exit 1 when a bound is missed, so a shell can run it as a check."""
import argparse
import math
import struct
import sys
import wave


def read_mono(path, skip_ms, span_ms):
    w = wave.open(path, "rb")
    try:
        if w.getsampwidth() != 2:
            sys.exit(f"audio_check: {path}: {8 * w.getsampwidth()}-bit, not 16")
        ch, rate, n = w.getnchannels(), w.getframerate(), w.getnframes()
        start = int(rate * skip_ms / 1000.0)
        count = n - start if span_ms <= 0 else min(int(rate * span_ms / 1000.0), n - start)
        if count <= 0:
            sys.exit(f"audio_check: {path}: nothing to analyse ({n} frames)")
        w.setpos(start)
        raw = w.readframes(count)
    finally:
        w.close()
    s = struct.unpack(f"<{len(raw) // 2}h", raw)
    if ch == 1:
        return rate, [v / 32768.0 for v in s]
    return rate, [(s[i] + s[i + 1]) / 65536.0 for i in range(0, len(s), ch)]   # (a mono voice is both channels)


def goertzel(x, rate, hz):
    """the amplitude of a sinusoid at hz in x, in the units x is in: 2|X|/N of a sine of amplitude A gives A"""
    n = len(x)
    w = 2.0 * math.pi * hz / rate
    c2 = 2.0 * math.cos(w)
    s1 = s2 = 0.0
    for v in x:
        s1, s2 = v + c2 * s1 - s2, s1
    power = s1 * s1 + s2 * s2 - c2 * s1 * s2
    return 2.0 * math.sqrt(power if power > 0.0 else 0.0) / n


def db(x):
    return 20.0 * math.log10(x if x > 1e-12 else 1e-12)


def main(argv):
    ap = argparse.ArgumentParser(add_help=True, description="the tones and the peak of a WAV the host wrote")
    ap.add_argument("file")
    ap.add_argument("--skip", type=float, default=0.0, metavar="MS")
    ap.add_argument("--span", type=float, default=0.0, metavar="MS")
    ap.add_argument("--note", type=int, action="append", default=[], metavar="N")
    ap.add_argument("--tone", type=float, action="append", default=[], metavar="HZ")
    ap.add_argument("--min-db", type=float, default=None, metavar="DB")
    ap.add_argument("--peak-db", type=float, default=None, metavar="DB")
    ap.add_argument("--quiet", action="store_true")
    a = ap.parse_args(argv)

    rate, x = read_mono(a.file, a.skip, a.span)
    bad = 0
    peak = db(max(abs(v) for v in x))
    if a.peak_db is None:
        print(f"peak {peak:6.1f} dBFS")
        print(f"     {len(x) / rate * 1000.0:.0f} ms at {rate} Hz")
    else:
        ok = peak <= a.peak_db
        bad += 0 if ok else 1
        print(f"{'  ok' if ok else 'FAIL'} peak {peak:6.1f} dBFS (<= {a.peak_db})")

    for n in a.note:
        f = 440.0 * 2.0 ** ((n - 69) / 12.0)
        # the fundamental, not the loudest partial: the tone is 2:1 FM, so a note's partials sit on the odd multiples
        # of f (f, 3f, 5f ...) and the loudest of them moves with the envelope's index - while two notes' odd
        # multiples can land on each other. f itself belongs to that note alone, and it is there: the index (2.2 at
        # the strike, 0 at the tail) leaves it within 12 dB of the strongest partial.
        level = db(goertzel(x, rate, f))
        if a.min_db is None:
            print(f"     {n:>4} {f:8.2f} Hz  {level:6.1f} dBFS")
            continue
        ok = level >= a.min_db
        bad += 0 if ok else 1
        print(f"{'  ok' if ok else 'FAIL'} note {n:>4} {f:8.2f} Hz  {level:6.1f} dBFS (>= {a.min_db})")
    for hz in a.tone:
        level = db(goertzel(x, rate, hz))
        if a.min_db is None:
            print(f"     {hz:8.2f} Hz {level:6.1f} dBFS")
            continue
        ok = level >= a.min_db
        bad += 0 if ok else 1
        print(f"{'  ok' if ok else 'FAIL'} tone {hz:8.2f} Hz {level:6.1f} dBFS (>= {a.min_db})")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
