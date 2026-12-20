# Features

What the simulator and its tooling do. What the study asserts about the game
is in CLAIMS.md.

## Target users

The author and any AI development partner continuing the study; later, a
reader of the article who wants to reproduce a figure.

## Out of scope

- A playable game, a graphical board or a human-against-computer mode.
- Reproducing any publisher's artwork or rule text.
- Optimal play for the full game. The game has hidden tiles and chance; only
  the two-player endgame is solved exactly.
- Claims about human players. Every result is about the computer players
  defined in SPEC.md.

## Features

### Engine

### F-001 Board and move engine
**Priority:** Must
**Acceptance:**
- Points-and-cells board as in SPEC.md §1, with incremental frontier
- Generates every legal placement for a hand, with its score, hexagon count,
  bridge and two-sided flags
- `place` and `unplace` are exact inverses, frontier order included
**Status:** Complete (Phase 0; `unplace` added in Phase 4)
**Notes:** D-001, D-002. Checked by the self-test (F-016). Referenced by: C-014, D-003.

### F-002 Complete rounds and games
**Priority:** Must
**Acceptance:**
- Deal, opening, turns with drawing and penalties, going out, blocked rounds
  and settlement, for 2 to 6 players
- Games of rounds to a target score
**Status:** Complete (Phase 0)
**Notes:** SPEC.md §3.3, §3.4. Referenced by: D-016.

### F-003 Rule presets and overrides
**Priority:** Must
**Acceptance:**
- `--rules wikipedia | pressman | goliath | race`
- Any single rule overridable with `--set key=value`, recorded in the results
- The rules in force are printed at the top of every report
**Status:** Complete (Phase 1; `race` in Phase 1a)
**Notes:** D-005, D-013, D-016. Known departures from the sources: SPEC.md §3.6, BUG-008. Referenced by: C-011, C-020, D-024.

### F-004 The full 76-tile set
**Priority:** Should
**Acceptance:**
- `--tiles 76` adds the 20 mirror-image tiles; every experiment runs with it
**Status:** Complete (Phase 1). First used for a result in Phase 5 (R-12).
**Notes:** D-002. Referenced by: C-019.

### F-005 Reproducible seeding with paired seatings
**Priority:** Must
**Acceptance:**
- The same command line gives the same output, digit for digit, when built as
  in BUILD.md
- The deal and all later draws for a seed do not depend on the players
- Every pairing experiment plays each seed with the hero in every seat
**Status:** Complete (Phase 0; build flags fixed in Phase 1)
**Notes:** D-004, D-006, AV-004.

### Players

### F-006 Baseline players: random and greedy
**Priority:** Must
**Acceptance:** SPEC.md §4.1, §4.2
**Status:** Complete (Phase 0)
**Notes:** Referenced by: C-001.

### F-007 Tile-counting players: counter and inferrer
**Priority:** Must
**Acceptance:**
- Exact expected value of the next player's reply under the model in SPEC.md §4.3
- The inferrer uses only public deductions (`ruledOut`, `fresh`)
- `--weight` sets the value of a point denied
**Status:** Complete (Phase 0; `fresh` in Phase 1a)
**Notes:** D-007, D-008, AV-006. Referenced by: C-001, C-002, C-003, C-004.

### F-008 Flexibility players: flexible and planner
**Priority:** Should
**Acceptance:**
- `flexible`: the tile with the fewest placements
- `planner`: inferrer plus the flexibility term, `--flex` and `--decay`
**Status:** Complete (Phase 2)
**Notes:** D-009. Referenced by: C-001, C-003, C-006, C-007.

### F-009 Rollout player
**Priority:** Must
**Acceptance:**
- Sampled look-ahead as in SPEC.md §4.6, with `--samples`, `--width`, `--horizon`
- Deals are consistent with the board and with the public deductions
- The board is left exactly as found
**Status:** Complete (Phase 3)
**Notes:** D-010, AV-003. This is the "thinking more than one move ahead" the author asked for. Referenced by: C-001, C-008.

### F-010 Exact two-player endgame solver
**Priority:** Should
**Acceptance:**
- Returns the perfect-play margin and a best move when the pool is empty
- Agrees with plain minimax on small positions; gives up cleanly over budget
**Status:** Complete (Phase 4)
**Notes:** D-012, AV-005, BUG-009. Points rules only. Referenced by: F-013, C-010.

### Experiments and output

### F-011 Pairing and table experiments
**Priority:** Must
**Acceptance:**
- `ladder`, `duel`, `selfplay`, `all` at game level (`ladder` and `duel` on every core); `rounds` at round level on two threads
- Win rates, points per round, "no play" rates, round statistics, per-tile stuck rates
**Status:** Complete (Phases 0 to 3)
**Notes:** D-011, SPEC.md §6. Referenced by: C-001, C-009, C-012, C-015.

### F-012 Triple-timing experiment
**Priority:** Should
**Acceptance:**
- `--exp triples` with any `--hero` and `--field`: forced early and late play
  of each triple against normal play on the same deals, with the splits in
  SPEC.md §6
**Status:** Complete (Phase 0; configurable hero in Phase 2)
**Notes:** D-021. Referenced by: C-005, C-007.

### F-013 Endgame study
**Priority:** Should
**Acceptance:**
- `--exp endgame`: share of rounds with an endgame, points given up against
  perfect play, best-move rate, unsolved share, gain from perfect play
**Status:** Complete (Phase 4)
**Notes:** F-010. Referenced by: C-010, D-012.

### F-014 Race-variant experiment
**Priority:** Should
**Acceptance:**
- `--rules race` runs all pairings of the five race players and an all-planner
  table, reporting wins, draws and the share of decided games
**Status:** Complete (Phase 1a)
**Notes:** D-013. No rollout or endgame result for the race yet. Referenced by: C-013.

### F-015 Results log
**Priority:** Must
**Acceptance:**
- Every printed figure is appended to a CSV with rules, overrides, tile set,
  players, seed, weight, value, standard error and n
**Status:** Complete (Phase 1)
**Notes:** D-014, SPEC.md §8. Weaknesses: BUG-006, IMP-006.

### F-016 Built-in self-test
**Priority:** Must
**Acceptance:**
- `--selftest` checks geometry, scoring, tile conservation, the look-ahead
  simulator against the engine, board restoration, the endgame solver against
  plain minimax and against its own promise, and reproducibility
- Exits non-zero with a message on failure
**Status:** Complete (grown in every phase)
**Notes:** AV-002, AV-003, AV-005. About 13 seconds (22 before the speed-up of 2026-12-20). Referenced by: F-001.

### F-017 Stage 5 batch
**Priority:** Should
**Acceptance:**
- `scripts/run_stage5.sh [games] [jobs] [seed]` builds, self-tests, runs 29
  rule variations in parallel and merges their CSVs into
  `results/stage5_results.csv` (or `results/stage5_seed<seed>_results.csv`)
**Status:** Complete (Phase 5) — run at 5 000 games per seating on 2026-12-20
and analysed in R-12; rerun under seed 100 000 000 (R-13); claims adjudicated
in D-025. `tools/stage5_tables.py` prints the R-12 tables and
`tools/stage5_seed_check.py` the R-13 comparison
**Notes:** Referenced by: C-009, C-018, C-019, C-021, D-022.

### Planned

### F-018 Luck-against-skill experiment
**Priority:** Should
**Acceptance:**
- For a pairing, the probability that the stronger player is ahead after
  1, 3, 5, 10, 20 and 50 games, and the number of games needed for 90% and 95%
  (`tools/stage6_series.py`)
- The same as the target score, the draw penalty and the number of players vary
- `--exp luck`: for each deal played from every seat, whether skill, the deal
  or neither decided it, with per-deal standard errors; win rates identical to
  the ladder's for the same seed
**Status:** Planned (Phase 6, D-027)
**Notes:** The target-score and draw-penalty effects on the ladder are in R-12 and R-13. Referenced by: C-021, D-027.

### F-019 Round-robin of all players
**Priority:** Should
**Acceptance:**
- Every player against every other on the same deals, as one table, under a
  chosen rule set
**Status:** Not started (Phase 7)
**Notes:** Referenced by: C-015.

### F-020 Calibration experiment
**Priority:** Could
**Acceptance:**
- A built-in experiment that logs, for the counter and the inferrer, the
  predicted value of the next player's turn against what was scored
- Reproduces or corrects R-04
**Status:** Not started
**Notes:** Exists only as archived instrumented builds. C-002 depends on it. Referenced by: AV-006.

### F-021 The article
**Priority:** Must
**Acceptance:**
- A draft titled *Luck and Skill in Triominoes* (D-023) with methods, result
  tables, limits and a reproducibility section, framed as computational game
  analysis (D-015)
- Every figure traceable to a row of the results files
**Status:** Not started (Phase 8)
**Notes:** Referenced by: C-016, D-023.

### F-022 Cross-reference checker
**Priority:** Could
**Acceptance:**
- `tools/check_xrefs.py` reports every ID that is referenced but not defined,
  and lists one-directional links
**Status:** Complete (handoff)
**Notes:** Supports Maintenance Rule 6 of the documentation standard.

## Candidate features (uncommitted)

- A rollout player and an exact endgame for the race variant.
- A targeted "hold for a specific block" policy for the triple test (C-005).
- An opening-rule experiment beyond the three variations in stage 5.
- A viewer that draws a board from a seed, for figures in the article.
- Replaying recorded human games, if a source of them exists (AV-002).
