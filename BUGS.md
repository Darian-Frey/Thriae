# Bugs

Catalogue of bugs discovered during development. Per Maintenance Rule 8 of the
documentation standard, bugs are **logged here when found, not silently
fixed**. The author decides whether to fix immediately, defer, or leave alone.

Status vocabulary: open | fixed | wontfix | deferred.
Severity vocabulary: low | medium | high.

Entries BUG-001 to BUG-007 were found and fixed during the chat session of
2026-12-18, before this file existed, and are recorded retroactively. BUG-006,
BUG-008 and BUG-009 are open and have deliberately not been fixed for the
handoff.

## Open

### BUG-008: The `wikipedia` preset does not match Wikipedia
**Status:** open
**Found:** 2026-12-18 (handoff review, on re-reading the sources)
**Location:** [src/triominoes_sim.cpp](src/triominoes_sim.cpp) `struct Rules` defaults and `Rules::wikipedia()`
**Severity:** medium (no wrong arithmetic, but the default rules are mislabelled and every headline figure uses them)
**Description.** The preset is the rule set the first version of the simulator
happened to use. It differs from the Wikipedia article in two ways: Wikipedia
gives 40 points for adding a tile to a bridge, where the preset has
`twoSide = 0`; and the preset's 150 for a triple hexagon is this project's own
figure. Wikipedia's wording on the end of the game ("triggers one final
round") may also differ from the simulator's rule and has not been resolved.
**Reproduction.** `build/triominoes_sim --rules wikipedia --exp selfplay --games 10 --out none`
prints "two sides 0, hexagons 50/100/150" in its rules line.
**Notes.** Do not change the preset in place: every row of
`results/results.csv` labelled `wikipedia` would then be mislabelled (the
failure in BUG-004). Options for the author: rename the preset to something
honest such as `baseline`; or add a faithful `wikipedia` under a new name and
re-run. Stage 5's `two_side_40` run measures how much the difference matters
(it moves no pairing by more than 0.3 points, R-12). Since D-024 the preset is no
longer the default, which lowers the severity; most logged results still use it.
See D-005, D-016, AV-001, C-011. Referenced by: F-003.

### BUG-009: The endgame study effectively hangs under the pressman preset
**Status:** open
**Found:** 2026-12-18 (stage 4 runs)
**Location:** [src/triominoes_sim.cpp](src/triominoes_sim.cpp) `Endgame::solve()`, `endgameExperiment()`
**Severity:** medium (a run that never finishes; no wrong output)
**Description.** With no draw limit one player can draw most of the pool, so
endgames start with far larger hands. Many decisions then run to the full
300 000-position budget before giving up, at up to about a second each, and a
20 000-deal run did not finish in 16 minutes of processor time.
**Reproduction.** `build/triominoes_sim --exp endgame --hero planner --field planner --rules pressman --rounds 20000 --out none`
**Notes.** Workaround used for R-11: `--budget 20000 --rounds 2000`, which
leaves 34% of decisions unsolved (AV-011). A real fix needs a cheaper way to
recognise hopeless positions, for example skipping the solver when the hands
total more than about 14 tiles, or iterative deepening with a time limit. See
D-012, C-010, IMP-004. Since `pressman` became the default (D-024),
`--exp endgame` without `--rules` hits this bug. Referenced by: F-010.

### BUG-006: Standard errors of zero are logged where none was computed
**Status:** open
**Found:** 2026-12-18 (handoff review)
**Location:** [src/triominoes_sim.cpp](src/triominoes_sim.cpp) `skillExperiment()`, `selfPlayExperiment()`, `tripleExperiment()` calls to `logRow`
**Severity:** low
**Description.** The rows `…:rounds_per_game`, `points_when_played:*` and
`…:choice_rate` are written with `stderr = 0`, which reads as "known exactly"
to anything that consumes the CSV.
**Reproduction.** `grep -E "rounds_per_game|points_when_played|choice_rate" results/results.csv | head`
**Notes.** Either compute the error or write an empty field. Related: the
game-level binomial errors are themselves approximate (AV-014). Referenced by: F-015.

## Fixed

### BUG-010: The report header shows an opening bonus that a random opener does not get
**Status:** fixed (2026-12-20, at the author's decision)
**Found:** 2026-12-20 (stage 5 analysis)
**Location:** [src/triominoes_sim.cpp](src/triominoes_sim.cpp) `Rules::describe()`, the format string with `opening %s (+%d, 0-0-0 +%d more)`
**Severity:** low
**Description.** With `--set opening=random`, the rules line of the printed
report still says "(+10, 0-0-0 +30 more)", but the engine scores a random
opening for the tile's value only (`playRound()`, the opening block; SPEC.md
§3.3). The figures are right; only the description is misleading. It affects
the header of `results/stage5/open_random.txt`. The goliath preset prints
"+0" because it also sets both bonuses to 0.
**Reproduction.** `build/triominoes_sim --exp selfplay --games 10 --set opening=random --out none | sed -n 2p`
**Notes.** Fixing it changes printed text only, not play or the CSV. Fixed by
printing the bonuses only with the highest-triple rule; a random opener now
reads "random player, any tile (its value only)". Checked on every experiment:
only the header of goliath and `opening=random` reports changes. The reports
already logged (`results/stage5/open_random.txt`, the goliath reports) keep
the old header. Referenced by: R-12.

### BUG-001: The self-test's bridge scenario was not a bridge
**Status:** fixed (2026-12-18, stage 1)
**Found:** 2026-12-18 (stage 1, first run of the extended self-test)
**Location:** [src/triominoes_sim.cpp](src/triominoes_sim.cpp) `selfTest()`
**Severity:** low (a wrong test, not a wrong engine)
**Description.** The test placed four tiles of a hexagon and expected the
sixth cell to score a bridge. Cells 0 and 5 around a point share an edge, and
the corner opposite that edge is unset, so the engine correctly scored a plain
placement and the test failed.
**Reproduction.** Not reproducible in the current source.
**Notes.** Replaced by an explicit construction: a tile sharing one side with
its far corner touching an otherwise separate tile, then a second tile
matching two sides. See AV-002.

### BUG-002: Results changed by 0.01 percentage points between builds
**Status:** fixed (2026-12-18, stage 1)
**Found:** 2026-12-18 (stage 1, comparing the refactored build with its baseline)
**Location:** build flags; `chooseCounter()` move values
**Severity:** medium (broke exact reproducibility)
**Description.** With `-O3 -march=native` the compiler fused multiply-adds in
the expected-reply arithmetic differently after an unrelated code change,
flipping a handful of near-tied decisions.
**Reproduction.** Build the current source twice, once as in BUILD.md and once
with `-O3 -march=native`, and compare `--exp ladder --games 1500 --out none`.
**Notes.** Fixed by the supported build line `-O2 -ffp-contract=off` (D-006).
Guarded by the regression check in BUILD.md (AV-004).

### BUG-003: "Points per round" silently changed meaning in a refactor
**Status:** fixed (2026-12-18, stage 1)
**Found:** 2026-12-18 (stage 1, comparing reports before and after)
**Location:** [src/triominoes_sim.cpp](src/triominoes_sim.cpp) `skillExperiment()`
**Severity:** low
**Description.** Adding standard errors changed the figure from total points
over total rounds to the mean of per-game ratios, which is a different and
larger number (141 against 137 for the same games).
**Reproduction.** Not reproducible in the current source.
**Notes.** Restored to total over total, with a standard error from per-game
residuals (`struct Ratio`).

### BUG-004: Race results were labelled with the wrong draw rule
**Status:** fixed (2026-12-18, race variant)
**Found:** 2026-12-18 (when the race preset's draw rule was changed)
**Location:** `results/results.csv`, rows with `rules=race`
**Severity:** medium (wrong provenance for two complete result sets)
**Description.** The first two race runs were logged under `race` with empty
overrides. The preset was then changed to the author's rule (draw one tile and
pass), so those rows described a rule the label no longer meant.
**Reproduction.** Not applicable; a data fault.
**Notes.** The rows were relabelled by hand with `playDrawn=1` and
`playDrawn=1;draws=0`. The general weakness remains: see AV-009, D-014,
IMP-006, and the warning under BUG-008.

### BUG-005: The race draw rule was implemented from a misreading
**Status:** fixed (2026-12-18, race variant)
**Found:** 2026-12-18 (the author's clarification)
**Location:** [src/triominoes_sim.cpp](src/triominoes_sim.cpp) `Rules::raceGame()`, draw loop in `playRound()`
**Severity:** medium (the wrong game was being simulated)
**Description.** "You draw a tile until there were no tiles to draw" was read
first as "draw one and play it if it fits", with "draw until something fits"
run as an alternative. The author's rule was a third: draw one tile and the
turn passes.
**Reproduction.** The earlier readings remain available:
`--rules race --set playDrawn=1` and `--rules race --set playDrawn=1 --set draws=0`.
**Notes.** Fixed by the `playAfterDraw` setting, with `fresh` added so the
inference stays sound (AV-006). All three readings are in R-08. See D-013,
AV-012.

### BUG-007: A stray duplicate assignment in `cornersOf`
**Status:** fixed (2026-12-18, prototype)
**Found:** 2026-12-18 (prototype, reading the code back)
**Location:** [src/triominoes_sim.cpp](src/triominoes_sim.cpp) `cornersOf()`
**Severity:** low (harmless: the wrong value was overwritten on the next line)
**Description.** A leftover line assigned the wrong corner before the correct
assignment.
**Reproduction.** Not reproducible in the current source.
**Notes.** Removed.

## Won't Fix

### BUG-011: Nearby seeds share almost every deal
**Status:** wontfix (2026-12-20, at the author's decision)
**Found:** 2026-12-20 (fresh-seed rerun of stage 5)
**Location:** [src/triominoes_sim.cpp](src/triominoes_sim.cpp) `skillExperiment()`, `selfPlayExperiment()` and the other experiments: game `g` is played from seed `seed + g`
**Severity:** medium (no wrong figure, but an easy way to mistake a repeat for a confirmation)
**Description.** Because game `g` uses `seed + g`, a run under `--seed 2` plays
games 0 to n−1 on the deals of seed 1's games 1 to n: all but one deal are
shared. A rerun of stage 5 under seed 2 matched seed 1 to within 0.03 standard
errors on all 174 ladder figures (`results/stage5_seed2/`), where independent
samples would differ by about one. A seed gives fresh deals only if it is more
than `games` away from every other seed used, and the table experiment adds
0x1000000 (about 16.8 million) to the seed, so a seed of 100 000 000 or more
is clear of seed 1 for every experiment up to that many games. The rounds,
triples and endgame experiments hash the seed first (`splitmix(seed ^ …) + g`)
and share the same flaw between nearby seeds.
**Reproduction.** Compare `results/stage5/tiles56_wikipedia.csv` with
`results/stage5_seed2/tiles56_wikipedia.csv`.
**Notes.** No logged result is affected: every row of `results/results.csv`
is seed 1. But the documents' advice to rerun with "`--seed` other than 1"
was wrong and is corrected in CLAUDE.md. Fixing it (for example
`splitmix(seed) + g`) would change every figure for every seed and break the
reproduction of every logged result, so the seeding stays as it is. The guard
is in the documents instead: CLAUDE.md and `scripts/run_stage5.sh` warn
against nearby seeds, and `tools/stage5_seed_check.py` refuses a seed within a
million of 1 or of 1 ± 0x1000000. Decided in D-026; the claims it nearly
misled are settled in D-025. Related: the planner
robustness runs that AV-007 counts as a confirmation of D-009 were seed 1, on
deals that include those of the scan. Referenced by: AV-007, R-12.

## Deferred

None.
