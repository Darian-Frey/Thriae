# Improvements

Catalogue of code-quality improvements, refactors, and architectural changes
proposed during development. Per Maintenance Rule 8 of the documentation
standard, improvements are **logged here when noticed, not silently applied**.
The author decides whether to apply, defer, or decline.

This is the dual of BUGS.md: bugs are broken; improvements work but could be
better.

Status vocabulary: suggested | applied | declined | deferred.
Effort vocabulary: trivial | small | medium | large.

All entries were noted on 2026-12-18, during the session or at the handoff
review.

## Suggested

### IMP-001: Split the single source file into modules
**Status:** suggested
**Found:** 2026-12-18 (handoff review)
**Location:** [src/triominoes_sim.cpp](src/triominoes_sim.cpp) (about 2 100 lines)
**Effort:** medium
**Description.** Rules, board, players, look-ahead, endgame, round engine,
experiments and self-test share one file. The sections are already marked by
banner comments and depend on each other mostly in one direction.
**Proposal.** One header and source per section (`rules`, `board`, `players`,
`lookahead`, `endgame`, `engine`, `experiments`, `selftest`, `main`), with no
change in behaviour; the regression check in BUILD.md must pass unchanged.
**Trade-offs.** Loses the one-line build and the ease of reading top to bottom;
needs a build system (IMP-002); risk of accidental behaviour change in a
project whose results depend on bit-exact reproduction. Not worth doing before
stage 5's runs are in, since they should come from the same source as stages
1–4.
**Notes.** D-003 gives the reversal condition. Pairs with IMP-010. Referenced by: D-022, IMP-012.

### IMP-002: Add a Makefile
**Status:** suggested
**Found:** 2026-12-18 (handoff review)
**Location:** repository root
**Effort:** trivial
**Description.** The build line is repeated in README.md, BUILD.md and
`scripts/run_stage5.sh`.
**Proposal.** `make` builds `build/triominoes_sim`; `make test` runs the
self-test and the regression check; the script calls `make`.
**Trade-offs.** One more file to keep in step; `make` becomes a requirement.
Small enough that the main cost is the decision.
**Notes.** Would also be the natural home of the regression check that AV-004
lacks. Referenced by: D-003, IMP-001.

### IMP-003: Run the game experiments on all cores
**Status:** applied for `ladder` and `duel` (2026-12-20); suggested for `selfplay` and the race
**Found:** 2026-12-18 (stage 3)
**Location:** `skillExperiment()`, `selfPlayExperiment()`, `raceExperiment()`
**Effort:** small
**Description.** `ladder`, `selfplay`, `duel` and the race run on one thread;
`rounds`, `triples` and `endgame` use exactly two. Stage 5 works around this by
running many processes.
**Proposal.** A worker per hardware thread over ranges of seeds, merging
accumulators, as the two-thread experiments already do; a `--threads` option.
**Trade-offs.** Results must not depend on the thread count; the merge order of
floating-point sums has to be fixed or the logged figures will differ in the
last digits between machines, which is the kind of drift D-006 was adopted to
stop.
**Notes.** See D-011. Applied 2026-12-20 to `skillExperiment()`, which serves
`ladder`, `duel` and the ladder half of `all`: every game is played on a pool
of `--threads` workers (default one per core) into its own slot, then the
slots are added up in the original game-and-seat order, so every figure is
identical to the bit whatever the thread count (checked at 1, 3 and 16
threads against the previous build). The BUILD.md ladder check went from 35 s
to 2.2 s on 16 cores. `selfPlayExperiment()` and `raceExperiment()` remain
single-threaded: the first accumulates into a shared `Stats`, which would need
a per-game record to merge in order.

### IMP-004: Keep the endgame transposition table across decisions
**Status:** suggested
**Found:** 2026-12-18 (stage 4)
**Location:** `Endgame::begin()`, the endgame hook in `playRound()`
**Effort:** small
**Description.** The table is discarded at every decision although the next
decision is a position inside the tree just searched.
**Proposal.** Maintain the position hash through the real moves of the endgame
and clear the table once per round.
**Trade-offs.** The hash would have to be updated on every real placement and
pass, a new place to get wrong (AV-005); the saving is modest because later
decisions are already the cheap ones. Does not address BUG-009, where the cost
is in the first, largest decision.
**Notes.** See D-012.

### IMP-005: Better rollouts: guided playouts or a leaf evaluation
**Status:** suggested
**Found:** 2026-12-18 (stage 3)
**Location:** `simulate()`, `chooseRollout()`
**Effort:** medium
**Description.** Imagined turns are greedy for everyone, and a truncated
rollout scores only the points made within the horizon. One turn ahead
therefore loses to the planner, and the sweet spot at eight turns is partly an
artefact of having no evaluation at the horizon.
**Proposal.** Either play the imagined turns with the planner's valuation, or
add the planner's flexibility term for the position at the horizon.
**Trade-offs.** Planner playouts cost many times more per turn than greedy ones
(not measured), so far fewer samples fit in the same time, and stage 3 found samples matter most;
a leaf evaluation adds a tuned constant (AV-007). Either changes what C-008
is a claim about.
**Notes.** D-010 gives the reversal condition. This is the main route to a
better estimate of the skill ceiling.

### IMP-006: Proper columns and a build identifier in the results file
**Status:** suggested
**Found:** 2026-12-18 (stage 2)
**Location:** `logRow()`, `label()`
**Effort:** small
**Description.** Planner and rollout settings are packed into the metric
label; there is no record of which build produced a row.
**Proposal.** Add columns for flex, decay, samples, width, horizon and budget,
and a `build` column holding the git commit or a hash of the source.
**Trade-offs.** Changes the CSV schema, so `results/results.csv` would need
migrating or a second file started; anything already written to parse the
labels would break.
**Notes.** See D-014, AV-009, BUG-004. Referenced by: F-015.

### IMP-007: Unbiased range reduction for random numbers
**Status:** suggested
**Found:** 2026-12-18 (handoff review)
**Location:** every `rng() % n` (shuffles, tie-breaks, random player)
**Effort:** trivial
**Description.** Modulo reduction of a 64-bit value is biased by a negligible
amount.
**Proposal.** Rejection sampling or a multiply-shift reduction.
**Trade-offs.** Changes every random choice, so every logged figure would move
within its error and the regression values in BUILD.md would all need
replacing, for no visible gain in accuracy.
**Notes.** See AV-013. Probably one to decline.

### IMP-008: Reason properly about a drawn tile that was kept
**Status:** suggested
**Found:** 2026-12-18 (race variant)
**Location:** `fresh` handling in `playRound()`, `chooseCounter()`, `chooseRollout()`
**Effort:** medium
**Description.** Under draw-and-pass a kept tile is treated as unknown until
that player next fails to play, even after they have played tiles, one of
which may have been it.
**Proposal.** Track the probability that the unknown tile is still held, and
which constraints apply to it.
**Trade-offs.** Considerably more reasoning code for an effect that only exists
in the race variant; under the author's rule the inferrer showed no edge over
the counter at all, so the upside may be small.
**Notes.** See D-007, C-013.

### IMP-009: Model the two Pressman rules that are left out
**Status:** suggested
**Found:** 2026-12-18 (handoff review, on re-reading the rulebook)
**Location:** opening in `playRound()`; end of game in `playGame()`
**Effort:** small
**Description.** A player holding both 0-0-0 and the highest triple may choose
to open with 0-0-0 for the larger bonus; and if more than one player passes
400 in the final round, the round's winner takes the game.
**Proposal.** A setting for each; the opening choice goes to the strategy.
**Trade-offs.** The first is rare (one player must hold two specific tiles)
and the second affects only close games, so both add code for a small effect;
the first also needs every strategy to be able to value an opening.
**Notes.** Listed as known departures in SPEC.md §3.6.

### IMP-010: Replace the file-level settings with a configuration object
**Status:** suggested
**Found:** 2026-12-18 (handoff review)
**Location:** `R`, `gLambda`, `gFlex`, `gDecay`, `gRollSamples`, `gRollWidth`, `gRollHorizon`, `gEndgameBudget`, `gHero`, `gField`
**Effort:** medium
**Description.** Player and rule settings are globals read from everywhere, so
two differently configured planners cannot meet in one process, and the
threaded experiments rely on nobody writing to them.
**Proposal.** A `Config` passed to strategies, or per-seat player objects
carrying their own settings.
**Trade-offs.** Touches almost every function signature; best done with
IMP-001 or not at all. Until then parameter scans must stay one process per
setting, which works.
**Notes.** D-003 notes the consequence.

### IMP-011: Write results under `results/` by default
**Status:** suggested
**Found:** 2026-12-18 (handoff review)
**Location:** `main()`, default of `--out`
**Effort:** trivial
**Description.** Without `--out` the simulator appends to `results.csv` in the
working directory, which from the repository root creates a stray file beside
the documents (ignored by `.gitignore`).
**Proposal.** Default to no file, and make logging explicit.
**Trade-offs.** A run made without `--out` would then be lost, which is the
opposite failure; the current default errs on the side of keeping data.
**Notes.** CLAUDE.md tells sessions to pass `--out` explicitly.

### IMP-012: Separate the self-test from the simulator binary
**Status:** suggested
**Found:** 2026-12-18 (handoff review)
**Location:** `selfTest()`, test hooks in `RoundOptions` and `RoundResult`
**Effort:** medium
**Description.** Test-only fields (`verifySim`, `egBruteChecked`, …) live in
the engine's option and result structures, and the self-test takes about 22
seconds.
**Proposal.** A separate test program with a quick and a full mode.
**Trade-offs.** The hooks exist because the checks need to run inside a real
round; moving them out means exposing engine internals instead. Depends on
IMP-001.
**Notes.** See AV-002, AV-003, AV-005.

### IMP-013: Check the planner and rollout settings under the pressman rules
**Status:** suggested
**Found:** 2026-12-20 (making `pressman` the default, D-024)
**Location:** `gFlex`, `gDecay`, `gRollSamples`, `gRollWidth`, `gRollHorizon` defaults in `main()`
**Effort:** moderate (a scan like R-09, then a fresh-seed confirmation)
**Description.** The planner's flex 5 and decay 0.5 (D-009) and the rollout
defaults (D-010) were chosen under the `wikipedia` rules. D-009's reversal
condition says to retune if the rule set changes, and the default rule set has
now changed. Under `pressman` the planner still beats greedy (63.25% ± 0.48)
and the inferrer (52.91% ± 0.50, R-12), so the settings work, but they may not
be the best ones.
**Proposal.** Repeat the R-09 scan under `--rules pressman`, one process per
setting; change a default only if a fresh-seed run confirms the gain, and only
with the author's agreement, since it alters play.
**Trade-offs.** Changing a default player setting changes the meaning of
"planner" in later results; it would need a new label or a decision.
**Notes.** See D-009, D-010, D-024. Fits stage 7 (robustness).

## Applied

None recorded as improvements. Changes made during the session are in
CHANGELOG.md.

## Declined

None.

## Deferred

None.
