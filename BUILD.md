# Build

## Supported platforms

Developed and run on Linux (x86-64) with g++ 13.3. Any C++17 compiler with
POSIX threads should work; nothing else has been tried. The batch script needs
a POSIX shell with `xargs -P` and `nproc`.

## Dependencies

None beyond the C++ standard library. Python 3 is needed only for
`tools/check_xrefs.py`.

## Build commands

From the repository root:

```bash
mkdir -p build
g++ -O2 -ffp-contract=off -std=c++17 -pthread -o build/triominoes_sim src/triominoes_sim.cpp
```

This is the only supported build line (D-006). Do not add `-march=native`,
`-O3` or `-ffast-math`: fused multiply-add changes a handful of near-tied
decisions and the results stop matching.

There is no debug or package build. For a debug build add `-g -O0` to the same
line; the results are the same, only slower.

## Test

```bash
build/triominoes_sim --selftest        # about 22 seconds; prints "self-test passed"
```

## Regression check

The simulator is deterministic. After any change that is not meant to alter
play, these outputs must match to the last digit (AV-004). The first four
checks name `--rules wikipedia`, the default when they were captured; the last
checks the current default, `pressman` (D-024).

```bash
build/triominoes_sim --rules wikipedia --exp ladder --games 1500 --out none | grep wins
```

```
  greedy   wins           62.48% +/- 0.88   (pure luck would be 50.00%)
  counter  wins           55.72% +/- 0.91   (pure luck would be 50.00%)
  inferrer wins           57.48% +/- 0.90   (pure luck would be 50.00%)
  inferrer wins           53.77% +/- 0.91   (pure luck would be 50.00%)
  planner  wins           59.70% +/- 0.90   (pure luck would be 50.00%)
  planner  wins           52.93% +/- 0.91   (pure luck would be 50.00%)
```

```bash
build/triominoes_sim --rules race --games 300 --out none | sed -n '6,7p'
```

```
  flexible  random      38.67% +/- 1.99   27.17%   53.09% +/- 2.39   (luck: 50.00%)
  counter   random      39.17% +/- 1.99   35.33%   60.57% +/- 2.48   (luck: 50.00%)
```

```bash
build/triominoes_sim --rules wikipedia --exp rounds --hero rollout --field planner --rounds 300 --out none | sed -n '5p'
```

```
  hero margin per round     +7.83 +/- 3.37
```

```bash
build/triominoes_sim --rules wikipedia --exp endgame --hero greedy --field greedy --rounds 4000 --out none | sed -n '5,8p'
```

```
  rounds with an endgame decision    23.12% +/- 0.47
  tiles in hand when it starts        7.35 +/- 0.07
  size of the perfect-play margin    28.34 +/- 0.59 points
  decisions too large to solve        0.00%   (budget 300000 positions)
```

```bash
build/triominoes_sim --exp ladder --games 1500 --out none | grep wins
```

```
  greedy   wins           64.47% +/- 0.87   (pure luck would be 50.00%)
  counter  wins           57.23% +/- 0.90   (pure luck would be 50.00%)
  inferrer wins           60.85% +/- 0.89   (pure luck would be 50.00%)
  inferrer wins           51.52% +/- 0.91   (pure luck would be 50.00%)
  planner  wins           62.98% +/- 0.88   (pure luck would be 50.00%)
  planner  wins           52.60% +/- 0.91   (pure luck would be 50.00%)
```

The first four were captured on 2026-12-18 from the source as handed off
(md5 `6e5ac53e8bb060583e41fb4dc4a0a5d7`) and reproduced exactly on 2026-12-20
after the default changed (md5 `5cc91bfa9db35ca8da344329fc01f9fc`); the last
was captured then, and equals what `--rules pressman` gave before the change. A
change that is meant to alter play must replace them here, in the same commit,
with a CHANGELOG entry saying why.

## Running experiments

```bash
build/triominoes_sim --help
build/triominoes_sim --exp all --games 5000 --out results/results.csv
build/triominoes_sim --exp rounds --hero rollout --field planner --rounds 4000 --out results/results.csv
scripts/run_stage5.sh 5000        # 29 runs; about 70 core-minutes
```

Always pass `--out`. Without it the simulator appends to `results.csv` in the
current directory (IMP-011).

Rough cost per two-player round on a two-core container: 0.25 ms for greedy
against random, 0.7 ms with an inferrer, 1.2 ms for planner against inferrer,
20 to 30 ms with the rollout player at its defaults. A game to 400 is about
3.2 rounds, and each pairing plays every seed from every seat.

## Documentation check

```bash
python3 tools/check_xrefs.py      # exits non-zero if an ID is referenced but not defined
```

## Cross-compilation

Not applicable.

## Troubleshooting

- **Figures differ from the regression check.** Check the build line first
  (BUG-002). If it is exact, the compiler or standard library differs in a way
  that matters; record the compiler version and the differing figures as a new
  BUGS.md entry before doing anything else, because every logged result
  depends on this.
- **The endgame experiment does not finish under `--rules pressman`,** which is
  also the default now (D-024). Known (BUG-009); pass `--rules wikipedia`. Use `--budget 20000` and fewer rounds, and treat the figures as
  rough.
- **A `results.csv` appears in the repository root.** A run was made without
  `--out`. It is ignored by git; move its rows into `results/results.csv` if
  they are wanted.
- **`board overflow` and an abort.** The play reached the edge of the 96 × 96
  grid (AV-010). It has never happened; if it does, raise `N` in the source and
  log it.
