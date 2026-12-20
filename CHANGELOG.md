# Changelog

Format follows [Keep a Changelog](https://keepachangelog.com).

Everything below was built in one session on 2026-12-18 and had no version
control at the time. The entries under 0.1.0 are grouped by the phase of
ROADMAP.md in which they were made, oldest first.

## [Unreleased]

Stage 5 (F-017) has been run, rerun on a fresh seed and adjudicated (D-025).
Stage 6 may start (D-020).

### Added
- F-017 stage 5 run at 5 000 games per seating: 29 reports in
  `results/stage5/` and 4 731 rows in `results/stage5_results.csv`
- RESULTS.md R-12: tile set, opening, and rule sensitivity tables
- `tools/stage5_tables.py`, which prints the R-12 tables from the per-run CSVs
- C-018 to C-021, Proposed: the opener's advantage split, the 76-tile set, the
  presets differing through two rules, and the draw penalty and target as
  levers on skill
- BUG-010 the report header shows an opening bonus that a random opener does
  not get (open)
- `LICENSE`: MIT, for the whole repository (D-018)
- IMP-013 check the planner and rollout settings under the pressman rules
- Stage 5 rerun under seed 100 000 000 (AV-007): 29 reports in
  `results/stage5_seed100000000/` and 4 731 rows in
  `results/stage5_seed100000000_results.csv`; RESULTS.md R-13 compares it with
  seed 1. No falsification condition fires
- `tools/stage5_seed_check.py`, which prints R-13 and checks the stage 5
  claims' falsification conditions on a fresh seed
- BUG-011 nearby seeds share almost every deal (open). Found because a rerun
  under seed 2 matched seed 1 to within 0.03 standard errors; that run is kept
  in `results/stage5_seed2/` as the evidence

### Changed
- D-025: C-018 to C-021 Supported, C-019, C-020 and C-021 amended; C-011
  amended (56 tiles only, gaps 1 to 4 points larger under pressman and
  goliath). Old wordings kept in notes. D-020 noted: stage 6 may start
- D-026: the seeding stays as it is; BUG-011 is wontfix
- BUG-010 fixed: the report header shows the opening bonus only with the
  highest-triple rule. Printed text only; no figure changes
- IMP-003 applied to `ladder` and `duel`: games are played on every core
  (`--threads N`, default one per core) and summed in the original order, so
  every figure is identical whatever the thread count. Checked at 1, 3 and 16
  threads on all experiments, BUILD.md's regression figures, the self-test and
  a full stage 5 run. The BUILD.md ladder check takes 2.2 s instead of 35 s;
  a stage 5 run alone, 9 s instead of 2.5 minutes. `scripts/run_stage5.sh`
  passes `--threads 1`, since it already runs one process per core. D-011's
  reversal condition has partly fired; noted there for the author
- The simulator is about 1.7 times faster for the counting players, with every
  figure unchanged: a cell's bonuses are worked out once per cell
  (`Board::cellBonus`) rather than once per tile and rotation; the counter
  finds a tile's best untouched cell from a per-decision ordering and counts
  its own fits by subtracting the cells a move affects; the draw inference
  tests the fit alone. Checked against the previous build on all experiments,
  presets, tile sets and players, the self-test, BUILD.md's regression
  figures, and three full stage 5 runs (`tiles56_wikipedia`, `open_random`,
  `tiles76_pressman`), which reproduce `results/stage5/` byte for byte
- `scripts/run_stage5.sh` takes a seed as an optional third argument (default 1,
  which keeps the old paths); any other seed writes to its own folder and
  merged CSV, so a rerun never overwrites the seed 1 results
- C-001, C-009, C-011, C-018 to C-021 given the fresh-seed evidence (R-13);
  amendments proposed to C-019, C-020 and C-021, and C-011's proposed range
  corrected to "1 to 4 points". No status changed
- CLAUDE.md and AV-007: the advice to rerun with "`--seed` other than 1" was
  wrong (BUG-011)
- C-001, C-009, C-011 given the stage 5 evidence; an amendment to C-011's
  statement is proposed, status unchanged
- F-004 and F-017 statuses; back-references in F-003, F-018 and D-005
- D-005, D-013 record the author's answers: his set is Tri-Ominos (Pressman);
  the race variant opens as usual, so SPEC.md §3.7 and AV-012 no longer call
  the opening an assumption. No preset changed
- D-024 the default rule set is now `pressman`, at the author's request. No
  preset changed: `main()` starts from `Rules::pressman()`, and the self-test
  resets to `wikipedia` itself. This alters play for any command without
  `--rules`, so BUILD.md's regression checks now name `--rules wikipedia`
  (figures unchanged) and gain a check of the new default; the stage 5 script
  pins its variations to `--rules wikipedia`
- D-013 the author confirmed the race draw rule: draw one tile and the turn
  ends
- D-009, D-010 linked to IMP-013 (check the planner and rollout settings under
  the new default)
- D-019 the project is named Thriae and its folder is `thriae`; the binary
  stays `triominoes_sim`
- D-023 the article is titled *Luck and Skill in Triominoes* (F-021)

## [0.1.0] - 2026-12-18

Handoff release: the simulator as it stood at the end of stage 4, with the
project documents.

### Added — Phase 0, prototype
- F-001, F-002 board model with numbers on lattice points (D-001), 56 tiles as
  clockwise triples (D-002), complete rounds and games to 400
- F-005 one seed per round with separate deal and play streams (D-004)
- F-006 random and greedy players
- F-007 counter and inferrer players with an exact expected-reply model
  (D-007) and the `--weight` setting (D-008)
- F-011 skill and all-greedy experiments
- F-012 triple-timing experiment (D-021)

### Added — Phase 1, foundations
- F-003 rule presets `wikipedia`, `pressman`, `goliath` and `--set` overrides
  (D-005, D-016), including a bonus for two-sided matches
- F-004 the 76-tile set
- F-015 CSV results with configuration, seed and standard error (D-014)
- F-016 extended self-test: scoring cases under two presets, every preset and
  tile set for conservation
- Named command-line options in place of positional arguments

### Added — Phase 1a, race variant
- F-014 `race` preset and its experiment (D-013): first to empty their hand
  wins, draw one tile and pass, blocked game drawn
- F-008 `flexible` player and the first `planner` (flexibility term, `--flex`)
- `playDrawn` rule setting and the `fresh` count of kept draws, so the
  inferrer stays sound under draw-and-pass (AV-006)

### Added — Phase 2, flexibility
- F-008 fragility setting `--decay` for the planner; defaults flex 5, decay
  0.5 in the points game (D-009)
- `--exp duel` with `--hero` and `--field`; configurable hero for `triples`
- Planner added to the standard ladder

### Added — Phase 3, thinking ahead
- F-009 rollout player with `--samples`, `--width`, `--horizon` (D-010);
  defaults 40, 6, 8
- Look-ahead simulator and board journal; `settleRound` shared with the engine
- `--exp rounds`: round-level head-to-head on two threads (D-011)
- Self-test: simulator against engine, board restoration (AV-003)

### Added — Phase 4, endgame
- F-010 exact two-player endgame solver (D-012) with `--budget`
- F-013 `--exp endgame`: points given up against perfect play, and the gain
  from perfect endgame play
- `Board::unplace`, the exact inverse of `place`
- Self-test: solver against plain minimax and against its own promise (AV-005)

### Added — handoff
- F-017 `scripts/run_stage5.sh`: 29 rule variations for stage 5
- F-022 `tools/check_xrefs.py`
- Project documents: README, CLAUDE, FEATURES, CLAIMS, RESULTS (D-017),
  ROADMAP, ARCHITECTURE, DECISIONS, SPEC, ATTACK_VECTORS, BUGS, IMPROVEMENTS,
  BUILD
- Repository layout `src/`, `scripts/`, `results/`, `archive/` (D-022)

### Changed
- D-006 supported build line is `-O2 -ffp-contract=off`; `-march=native`
  dropped
- "Points per round" restored to total points over total rounds, now with a
  standard error (BUG-003)
- Race draw rule changed to the author's (draw one tile and pass); the earlier
  readings remain as overrides (BUG-005)
- `scripts/run_stage5.sh` builds into `build/` and writes into
  `results/stage5/` (D-022)

### Fixed
- BUG-001 self-test bridge scenario
- BUG-002 results differing by 0.01 percentage points between builds (AV-004)
- BUG-003 changed meaning of "points per round"
- BUG-004 race rows in `results/results.csv` relabelled with their draw rule
- BUG-005 race draw rule misread
- BUG-007 stray duplicate assignment in `cornersOf`

### Known issues
- BUG-006 zero standard errors logged for three metrics
- BUG-008 the default `wikipedia` preset does not match Wikipedia
- BUG-009 the endgame study does not finish under the pressman preset
