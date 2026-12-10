# Contributing

Fork, branch, PR. Small PRs merge faster than clever ones.

## The bar a PR must clear

`tests/run.sh` green, on your machine, before you open the PR. It runs the host unit suite
(203,000+ checks), the scripted panel suite (488 assertions through the emulated panel), and the
pixel comparison of every screen against the golden frames. If a change is right and a test is
wrong, say so in the PR and explain why the golden should move — a golden only moves with an
argument.

## Rules that keep the suite honest

- **Standalone cases.** A panel case that must run alone carries the tag `# @case <ID> standalone`
  above it; `--case` refuses untagged drift and `--verify-standalone` enforces the contract in CI.
  New interactive behaviour gets a case; a bug fix gets the case that would have caught it.
- **Pixel diffs.** `tools/frame_check.sh` renders every screen and compares it pixel for pixel.
  If you touch drawing code, run it; a layout change without a golden update is a failed PR.
- **The judge and the theory are not guessed.** Scale, chord and notation code is written from
  the theory up and covered by unit tests. PRs that special-case one key or one chord instead of
  fixing the rule will be asked to fix the rule.
- **Budgets are assertions.** `expect cpu <N>` lines are the performance contract; do not quietly
  raise one.

## Before a big change

Open an issue first. The design decisions are written down in `docs/PLAN.md` and `docs/DESIGN.md`
— a PR that reverses one of them needs the issue conversation before the code, not after.

## Licence

The files you change stay under MPL-2.0; that is the whole obligation and it is file-level, so a
new file you write is yours under MPL-2.0, and untouched files keep theirs. `base/` is upstream
(fm1-base, felucca-bsp) — changes there belong in those repositories first.
