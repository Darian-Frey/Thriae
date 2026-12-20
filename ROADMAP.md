# Roadmap

The study follows an eight-stage plan agreed on 2026-12-18 (D-020). Each stage
is a phase here. Phase 0 is the prototype that preceded the plan; Phase 1a is
an addition made at the author's request.

Phases are append-only. Results for completed phases are in RESULTS.md.

## Phase 0 — Prototype
**Goal:** A working simulator and first answers to the author's questions about tile counting, blocking and the triples.
**Status:** Complete (2026-12-18)
**Features delivered:** F-001, F-002, F-005, F-006, F-007, F-011, F-012
**Deliverables:**
- [x] Board model and round engine (`src/triominoes_sim.cpp`)
- [x] random, greedy, counter and inferrer players
- [x] First ladder, the hand-calibration finding, the defence-weight scan
- [x] Triple-timing test (R-07)
**Acceptance:** The self-test passes and the ladder is measured with standard errors. Met.

## Phase 1 — Foundations
**Goal:** Make the results trustworthy: check the rules against the publishers, make them switchable, and log everything.
**Status:** Complete (2026-12-18)
**Features delivered:** F-003, F-004, F-015, F-016
**Deliverables:**
- [x] Rulebook comparison: Pressman, Goliath, Wikipedia (SPEC.md §3.5, §3.6)
- [x] Literature search (C-016; non-exhaustive)
- [x] Rule presets, `--set` overrides, the 76-tile option
- [x] CSV results with seed and standard error
- [x] Reproducible build (D-006); the old default reproduces earlier figures exactly
- [x] Ladder re-run under all three presets (R-01, R-02, R-03)
**Acceptance:** Default-rule output identical before and after the refactor; ladder holds under each preset. Met.
**Carried forward:** the author's edition was unknown (D-005; answered 2026-12-20, Tri-Ominos, and `pressman` made the default, D-024); the rule books have not been checked against physical copies (AV-001).

## Phase 1a — The race variant
**Goal:** Simulate the author's house variant, first to play all their tiles wins.
**Status:** Complete (2026-12-18)
**Features delivered:** F-014, and the `flexible` and first `planner` players of F-008
**Deliverables:**
- [x] `race` preset with the author's draw rule (draw one tile and pass)
- [x] Race ladder under that rule and two alternative readings (R-08)
**Acceptance:** All pairings run at 10 000 games; the rule confirmed by the author. Met, except that the opening rule is an assumption (AV-012).

## Phase 2 — The flexibility rule
**Goal:** Test whether "play your hardest-to-place tile first" is a general principle, and whether it explains the triple result.
**Status:** Complete (2026-12-18)
**Features delivered:** F-008
**Deliverables:**
- [x] Planner with a tunable fragility term; 15-setting scan (R-09)
- [x] Planner on the ladder and under other rules, weight and player count
- [x] Triple test repeated with the planner (R-07)
**Acceptance:** A measured win rate against the inferrer with a robustness check. Met (C-006, C-007).

## Phase 3 — Thinking ahead
**Goal:** Measure what looking more than one move ahead is worth, and find where the gain flattens.
**Status:** Complete (2026-12-18)
**Features delivered:** F-009, the `rounds` experiment of F-011
**Deliverables:**
- [x] Rollout player with adjustable depth, samples and width
- [x] Depth sweep at 12 samples; sample sweep to 120 (R-10)
- [x] Game-level result at the chosen setting
**Acceptance:** A sweep in both dimensions with standard errors. Met (C-008).
**Carried forward:** the gain had not levelled off at 120 samples, so the skill ceiling is bounded below only (IMP-005).

## Phase 4 — The endgame solver
**Goal:** An exact benchmark: solve the two-player game once the pool is empty and measure every player against it.
**Status:** Complete (2026-12-18)
**Features delivered:** F-010, F-013
**Deliverables:**
- [x] Solver, checked against plain minimax and against its own promise
- [x] Points given up and best-move rates for random, greedy, planner, rollout (R-11)
- [x] Gain from perfect endgame play
**Acceptance:** Over 99% of decisions solved under the default rules. Met (C-010).
**Carried forward:** the pressman preset is not handled (BUG-009).

## Phase 5 — Game design
**Goal:** Find out what the designers' choices do: the 20 missing tiles, the opening rule, and each scoring rule.
**Status:** Complete (2026-12-20; claims adjudicated in D-025)
**Features delivered:** F-017
**Deliverables:**
- [x] `scripts/run_stage5.sh`: 29 runs, each the ladder and the all-greedy table under one variation
- [x] Run it at 5 000 games per seating (2026-12-20); `results/stage5/` and `results/stage5_results.csv`
- [x] Tile set: 56 against 76 under each preset — hexagons, bridges, blocked rounds, "no play" rate, stuck rates, ladder
- [x] Opening: split the opener's advantage into bonus, choice of opener and moving first (`open_no_bonus`, `open_random`, `open_big_bonus`)
- [x] Rule sensitivity: a table of each variation's effect on the ladder and the table statistics, flagging any that reverses a pairing
- [x] Write the analysis into RESULTS.md R-12 and add or revise claims (C-009, C-011; new C-018 to C-021, Proposed)
- [x] Rerun under a fresh seed (100 000 000; RESULTS.md R-13): no falsification condition fires
- [x] The author adjudicates C-018 to C-021 and the amendments to C-011, C-019, C-020 and C-021 (2026-12-20, D-025): all Supported, three amended
**Acceptance:** R-12 written with sources; every changed or new claim has a falsification condition; any reversal of a ladder pairing recorded as a DECISIONS entry (D-020's reversal condition). Met: no pairing reversed, so no DECISIONS entry was needed.
**Notes:** Run on the author's 16-core machine with g++ 13.3; the default run reproduced the stage 1 ladder exactly. The new claims were rerun under seed 100 000 000 (R-13), which makes them eligible for Supported; a first rerun under seed 2 shared almost every deal with seed 1 and is not evidence (BUG-011).

## Phase 6 — Luck against skill
**Goal:** Say how much of an evening's result is luck: how often the better player comes out ahead, and how much of one game the tiles decide.
**Status:** Planned (2026-12-20, D-027); not started
**Features delivered:** F-018 (planned)
**Design (D-027).** Rules `pressman` (the author's game, the default) as primary, with `wikipedia` alongside for the headline pairings so the figures join up with C-001 and stage 5. Pairings stand for people: random a beginner, greedy a casual player, planner a careful one; the headline is planner against greedy. An evening is assumed to be three games to 400 between two players, decided either by games won or by total points; both are reported for 1 to 10 games (the author may correct the assumption). Main runs from seed 1, so the new experiment can be checked against R-01 and R-12; headline figures confirmed at seed 100 000 000 (AV-007, BUG-011).
**Deliverables:**
- [ ] A. Games to be sure: `tools/stage6_series.py` turns a pairing's per-game win rate into the probability the stronger player is ahead after 1, 3, 5, 10, 20 and 50 games ("strictly ahead" and "at least level") and the games needed for 90% and 95%, carrying the standard error through. Applied to every pairing logged, including target 200/400/800 and draw penalty 0/5/10 from R-12 and R-13 (seeds pooled)
- [ ] A check that independent games make that arithmetic exact: one pairing's series simulated directly and compared
- [ ] B. `--exp luck`: the ladder's games with both seatings of each deal kept together, classifying each deal as won by the better player from both seats (skill decided), by the weaker from both (luck beat skill), or by the same seat (the deal decided). Per-deal standard errors (AV-014) and per-game point totals for the points-total evening. Must reproduce R-12's win rates exactly under seed 1; existing experiments unchanged
- [ ] B baseline: greedy against greedy, where every deal is decided by the deal or split
- [ ] B across settings: target 200/400/800, draw penalty 0/5/10, both presets
- [ ] C. Three to six players: logged ladder runs for greedy/random, inferrer/greedy and planner/inferrer; settles C-015 (the counting players model only the next player, so their edge may be understated)
- [ ] The rollout player against the planner, two players only
- [ ] `scripts/run_stage6.sh` writing to `results/stage6/`; analysis in a new RESULTS.md section; new claims at Proposed
**Acceptance:** A table of "games to be 90% sure" by pairing and by player count, and the share of games the deal decides by pairing, both in RESULTS.md with sources; the `luck` experiment's win rates match R-12 to the last digit under seed 1; headline figures confirmed on a fresh seed.
**Notes:** Expected cost with the threaded build: two-player runs take seconds, rollout against planner at 10 000 games under a minute, six players a few minutes each; the whole stage under half an hour of computing.

## Phase 7 — Robustness
**Goal:** Make sure the findings are about the game and not about beating greedy.
**Status:** Not started
**Features delivered:** F-019, F-020 (planned)
**Deliverables:**
- [ ] Round-robin of every player against every other
- [ ] Triple test and defence-weight scan against the planner and the rollout player (C-004, C-005)
- [ ] Logged calibration run (C-002)
- [ ] A fresh-seed confirmation of the rollout defaults (AV-007)
**Acceptance:** Every Supported claim either confirmed against a second opponent or narrowed in scope.

## Phase 8 — Write-up
**Goal:** An article of computational game analysis, *Luck and Skill in Triominoes* (D-023).
**Status:** Not started
**Features delivered:** F-021 (planned)
**Deliverables:**
- [ ] Decide the rule set the article is written about (D-005) and its name (BUG-008)
- [ ] Literature search with a scholarly index (C-016)
- [ ] Check each preset against a physical rulebook (AV-001)
- [ ] Draft: methods, tables, limits, reproducibility
- [x] Choose a name (D-019, Thriae, 2026-12-20) and an article title (D-023)
- [x] Choose a licence (D-018, MIT, 2026-12-20); public repository (github.com/Darian-Frey/Thriae)
**Acceptance:** A draft in which every figure cites a results row, and the claims it makes are all Supported.
