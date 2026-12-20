# Attack Vectors

Project-specific failure modes the project must be resilient against.
Grouped by category. Each vector lists detection method and severity.
Severity: Critical (must hold) | Major (regression on release blocks) | Minor (track only).

For a simulation study the failure that matters is a wrong conclusion. These
are the ways this study could reach one.

## Rules and model validity

### AV-001 The simulated rules are not the rules of the game
**Severity:** Critical
**Description.** Every result is about the rules as coded. The published rule
books disagree with each other, were read from online copies, and some
readings are uncertain (the Pressman draw limit, the Goliath bridge wording).
A preset may also drift from the source it is named after.
**Detection.** Manual: compare SPEC.md §3.5 and §3.6 against a physical
rulebook for each preset. Partly automated: the self-test checks hexagon,
bridge and two-sided scoring on hand-built positions under two presets. Not
yet done against a physical copy.
**Related decisions.** D-005, D-016.
**Related claims.** C-011.
**History.** Stage 1 found the first version had no two-sided bonus and used
100 for a double hexagon. BUG-008 records that the `wikipedia` preset, the
default until D-024, still departs from its namesake.

### AV-002 An engine defect plays or scores the game wrongly
**Severity:** Critical
**Description.** There is one implementation and no independent check. A slip
in the geometry, the turn logic or the settlement would bias every figure
consistently and would not show up as noise.
**Detection.** `build/triominoes_sim --selftest`: neighbour and corner
geometry, scoring cases, tile conservation over thousands of rounds for every
preset, tile set and player count. Not implemented: an independent
re-implementation, or replaying logged human games (would require a second
code base or a source of recorded games).
**Related decisions.** D-001.
**Related claims.** C-001.
**Related entries.** F-016, IMP-012.
**History.** No engine defect has been found since the first build; BUG-001
was a defect in a test, not the engine.

### AV-012 A house rule is misread
**Severity:** Major
**Description.** The race variant comes from the author's description. A
misreading changes the game being studied.
**Detection.** Manual: confirm SPEC.md §3.7 with the author. The opening rule
was confirmed on 2026-12-20 ("starts as usual", D-013), and so was the draw
rule: draw one tile and the turn ends.
**Related decisions.** D-013.
**Related claims.** C-013.
**History.** The draw rule was first read two ways, both wrong; the author
corrected it (BUG-005).

## Players and information

### AV-006 A player uses information it could not have, or a deduction is unsound
**Severity:** Critical
**Description.** Players must act on public information only. A player that
read another hand, or an inference rule that excluded a tile an opponent could
in fact hold, would inflate its results. The risk is highest where rules
change: `ruledOut` is valid for a whole hand only if any tile drawn that turn
was also tested against the board.
**Detection.** Manual review: players receive a `View` and nothing else; the
only code that reads true hands is the exact endgame, which is gated on two
players and an empty pool. Not implemented as an automated check (would
require a test that perturbs hidden hands and asserts decisions are unchanged).
The calibration comparison (predicted against realised reply) would catch a
gross error; it exists only as archived ad hoc code (F-020).
**Related decisions.** D-007, D-013.
**Related claims.** C-002.
**Related entries.** F-007, BUG-005.
**History.** Anticipated when draw-and-pass was added: `fresh` was introduced
in the same change so that kept draws are treated as unknown.

### AV-008 A conclusion holds only against the greedy opponent
**Severity:** Major
**Description.** The counter family and the rollout playouts assume greedy
opponents, and the triple test was run against greedy only. A finding may be a
fact about beating greedy rather than about the game.
**Detection.** Manual: for each claim, check which opponents it was measured
against (the Related and evidence lines in CLAIMS.md say). Planned check:
ROADMAP Phase 7 repeats the key tests against the strongest player.
**Related decisions.** D-007, D-010, D-021.
**Related claims.** C-003, C-005.
**History.** Identified at the triple test; restated as a limit in every stage
report.

## Look-ahead and search

### AV-003 The look-ahead simulator diverges from the engine, or leaves the board changed
**Severity:** Critical
**Description.** `simulate()` re-implements the turn logic of `playRound()`.
If the two differ, the rollout player plans for a different game. If the board
is not restored exactly, including the order of the frontier list, later play
is silently corrupted.
**Detection.** Self-test: for every preset and two to four players, the rest
of a round is played in the simulator on copies of the random streams, the
board is rolled back and compared byte for byte, and the engine's final scores
must equal the simulator's.
**Related decisions.** D-010.
**Related claims.** C-008.
**Related entries.** F-009, F-016, IMP-012.
**History.** Built with the rollout player; has not failed.

### AV-005 The endgame solver returns a wrong value
**Severity:** Major
**Description.** Alpha-beta bounds, the transposition key or the settlement
could be wrong, giving a false optimum.
**Detection.** Self-test: the solver must equal plain minimax on positions of
up to nine tiles, and when both players follow it the round must end on
exactly the margin it promised, under three presets.
**Related decisions.** D-012.
**Related claims.** C-010.
**Related entries.** F-010, F-016, IMP-004, IMP-012.
**History.** Built with the solver; has not failed.

### AV-011 Unsolved endgames are excluded, biasing what remains
**Severity:** Minor
**Description.** Decisions over the node budget are dropped from the endgame
statistics. They are the largest positions, so the reported averages lean
towards small ones.
**Detection.** The `endgame` experiment prints and logs the unsolved share;
treat any figure with more than 2% unsolved as rough.
**Related decisions.** D-012.
**Related claims.** C-010.
**History.** 0.06% to 0.45% unsolved under wikipedia and goliath; 34% under
pressman with a reduced budget (BUG-009).

## Reproducibility

### AV-004 The same command gives different numbers
**Severity:** Major
**Description.** Fused multiply-add, a different compiler or library, or an
unintended change to the order in which random numbers are consumed changes
near-tied decisions and so the results.
**Detection.** The regression check in BUILD.md: four win rates and one race
line that must match to the last digit. Not implemented as a script or CI
check (would require a small wrapper that diffs the output).
**Related decisions.** D-004, D-006.
**Related claims.** C-008.
**Related entries.** F-005, IMP-002.
**History.** Found when two figures moved by 0.01 percentage points after a
refactor (BUG-002).

### AV-013 Weak or colliding random streams
**Severity:** Minor
**Description.** `rng() % n` is very slightly biased; round seeds within a game
are consecutive integers from a hashed base and could, rarely, coincide between
games.
**Detection.** Not implemented (would require a seed audit or a switch to
unbiased range reduction, IMP-007). Judged negligible against the standard
errors reported.
**Related decisions.** D-004.
**Related claims.** —
**History.** Noted at the handoff review, 2026-12-18.

## Statistics and provenance

### AV-007 The best of many noisy settings is reported as the result
**Severity:** Major
**Description.** A tuning scan picks its best cell; that cell's figure is
biased upward. The same applies to reading a trend from a few adjacent cells.
**Detection.** Manual: a tuned setting must be confirmed by a fresh run before
its figure is quoted. Done for the planner (three robustness runs); not done
for the rollout defaults or the defence weight.
**Related decisions.** D-009.
**Related claims.** C-001, C-004, C-006.
**Related entries.** IMP-005, BUG-011 (a nearby seed is not a fresh run: seeds
must be more than the number of games apart; D-026), D-025 (the stage 5 claims,
confirmed on a fresh seed).
**History.** Flagged when the 15-cell planner scan was run.

### AV-009 A figure cannot be traced, or is traced to the wrong run
**Severity:** Major
**Description.** Some findings rest on ad hoc runs that were never logged.
`results.csv` has no build identifier, so rows from different builds sit
together, and a preset whose meaning changes makes old labels wrong.
**Detection.** Manual: every table in RESULTS.md names its source, and ad hoc
ones are marked. Not implemented: a build identifier in each row (IMP-006).
**Related decisions.** D-014.
**Related claims.** C-002, C-004, C-015.
**History.** The race rows were once mislabelled after the draw rule changed
and had to be relabelled by hand (BUG-004).

### AV-014 Standard errors that assume more independence than there is
**Severity:** Minor
**Description.** In the game experiments each seed is played once per seating
and the games are counted as independent for the binomial standard error. They
share a deal, so the true error differs somewhat from the one printed.
Zero-valued standard errors are also logged for a few metrics (BUG-006).
**Detection.** Not implemented (would require per-seed aggregation in the game
experiments, as the `rounds` experiment already does). Planned for the stage 6
`luck` experiment (D-027). Until then treat the
game-level ± as approximate and prefer differences of several standard errors.
**Related decisions.** D-004, D-011.
**Related claims.** C-001.
**History.** Noted at the handoff review, 2026-12-18.

## Robustness of the program

### AV-010 The board runs off its grid
**Severity:** Minor
**Description.** The grid is 96 × 96. A larger tile set or a rule change could
in principle carry play to the edge.
**Detection.** `Board::place()` aborts with "board overflow" if a cell comes
within two of the edge.
**Related decisions.** D-001.
**Related claims.** —
**History.** Never triggered, including with 76 tiles.
