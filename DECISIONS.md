# Decisions

Append-only log of significant design decisions.
Each entry: D-NNN, with Decided and Recorded dates (ISO 8601), status, context,
alternatives, decision, consequences, and reversal conditions.
Status vocabulary: Proposed | Accepted | Superseded by D-NNN | Deprecated.

All entries to date were decided in one working session on 2026-12-18 between
Shane Hartley and Claude and recorded the same day. None has had a Crucible
review.

### D-001 Numbers live on the lattice points, not on the tiles
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-001, C-014, AV-002, SPEC.md §1, AV-010

**Context.** The simulator needs a board representation for triangular tiles
whose corners must match wherever they meet.

**Options.**
- **A. Store each tile with its three numbers and compare neighbours edge by
  edge.** Direct, but corner-only contact (bridges) needs separate handling and
  every legality check walks up to six neighbours.
- **B. Store one number per lattice point and a filled flag per cell.** Chosen.

**Decision.** Option B. A point's number is fixed as soon as any tile touches
it; a placement is legal if its three numbers agree with the points already
set.

**Consequences.**
- Legality is three comparisons; hexagons and bridges are local counts.
- The real rule "all touching corners must match" is assumed. If an edition
  allowed mismatched corner-only contact, this model could not express it.

**Reversal conditions.** Revisit if a rule book is found under which two tiles
may touch at a corner with different numbers.

### D-002 Tiles are clockwise triples; rotation only
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-001, F-004, C-014, SPEC.md §2

**Context.** The real set has 56 of the 76 possible tiles; the mirror images of
tiles with three different numbers are missing.

**Options.**
- **A. A hand-written list of 56 tiles.** Error-prone.
- **B. Generate a ≤ b ≤ c read clockwise; allow three rotations, never a flip.**
  Chosen.

**Decision.** Option B. The 76-tile set adds (a, c, b) for a < b < c.

**Consequences.** The missing mirror images fall out of the representation with
no special cases. Depends on Wikipedia's statement that the omitted tiles are
the clockwise-descending ones.

**Reversal conditions.** Revisit if a physical set is found to contain a tile
this rule excludes, or to lack one it includes.

### D-003 One C++17 source file with no dependencies
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-001, IMP-001, IMP-002, BUILD.md, IMP-010

**Context.** The simulator began as a sketch and grew to about 2 100 lines in a
day.

**Options.**
- **A. Python.** Quicker to write; far too slow for millions of rounds.
- **B. C++ split into modules with a build system.** Cleaner, but slowed
  iteration while the design was still moving.
- **C. A single C++17 file built with one command.** Chosen.

**Decision.** Option C.

**Consequences.**
- Anyone can build it with one line; nothing to install.
- Experiment settings are file-level globals (`gLambda`, `gFlex`, …), which is
  why some experiments must be run as separate processes.
- The file is now large enough that splitting it is a live candidate (IMP-001).

**Reversal conditions.** Split when a change needs two experiments with
different player settings in one process, or when the file passes about 3 000
lines.

### D-004 One seed per round, with the deal independent of the play
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-005, C-001, AV-004, AV-013, SPEC.md §5, AV-014

**Context.** Luck dominates a single round, so comparing two players needs the
luck to cancel.

**Options.**
- **A. Independent random games for each player.** Simple; needs far more games.
- **B. One seed fixes the shuffle; a separate stream serves the players; each
  seed is replayed with the hero in every seat.** Chosen.

**Decision.** Option B.

**Consequences.**
- Both players face the same tiles from the same seats.
- Any odd result can be replayed from its seed.
- Once play diverges the draws go to different players, so pairing reduces
  variance but does not remove it.

**Reversal conditions.** None foreseen; would be revisited only if a
variance-reduction scheme with measurably tighter errors were adopted.

### D-005 Rules are run-time settings; "wikipedia" stays the default for now
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-003, C-011, BUG-008, AV-001, SPEC.md §3.5, C-009, D-020, C-020

**Context.** The first version hard-coded the rules as summarised on Wikipedia.
The stage 1 rulebook check found that Pressman, Goliath and Wikipedia disagree
on the opening, the draw limit, several bonuses and blocked rounds.

**Options.**
- **A. Pick one rule book and re-run everything.** Leaves the choice arbitrary
  and discards comparability with earlier runs.
- **B. Make every rule a setting, with named presets and `--set` overrides;
  keep the original rules as the default preset so earlier figures reproduce.**
  Chosen.

**Decision.** Option B. Presets: `wikipedia` (default), `pressman`, `goliath`,
`race`.

**Consequences.**
- Earlier results reproduce exactly under the default.
- The default is not a real rule book, and its name overstates its fidelity
  (BUG-008).
- The author was asked which edition he plays and has not yet said.

**Reversal conditions.** Change the default once the author names his edition
or the article settles on one; at that point re-run the ladder under it and
record the change as a new decision.

**Author's answer (recorded 2026-12-20).** The author's set is named
*Tri-Ominos*, the Pressman name, so the nearest preset is `pressman`. The
reversal condition above is therefore met in part. Not yet decided: whether the
default becomes `pressman` (a new decision and a re-run of the ladder), and
whether the author's own table follows the Pressman book on the opening, the
draw limit, the penalty when the pool is empty and blocked rounds. Until then
the default stays `wikipedia` and no preset is changed.

**Update 2026-12-20.** The author chose `pressman` as the default; recorded as
D-024. The rest of this decision (rules as run-time settings, presets frozen
once used) stands.

### D-006 Build without fused multiply-add
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** BUG-002, AV-004, BUILD.md, F-005, IMP-003

**Context.** After a refactor, two win rates differed by 0.01 percentage
points from the previous build although no logic had changed. Building both
versions with `-ffp-contract=off` made them identical: with `-march=native`
the compiler was fusing multiply-adds differently and flipping a few
near-tied decisions.

**Options.**
- **A. Accept run-to-run differences at the 0.01-point level.** Makes exact
  regression checks impossible.
- **B. Build with `-O2 -ffp-contract=off` and no `-march=native`.** Chosen.

**Decision.** Option B is the only supported build line.

**Consequences.** Results are bit-identical across builds and should be across
machines. A small speed cost.

**Reversal conditions.** Revisit if the move values are made integer or
compared with a tolerance wide enough to be immune, or if results are found to
differ between machines despite the flag.

### D-007 The opponent model for one-turn players
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-007, C-002, AV-006, AV-008, IMP-008, SPEC.md §4.3

**Context.** The author counts tiles and gauges what opponents can play. A
computer version needs an explicit model of the next player.

**Options.**
- **A. Sample opponent hands and average.** General but noisy and slow.
- **B. Closed form: assume the next player is greedy and their hand is a
  random subset of the candidate tiles; compute the expected reply exactly.**
  Chosen for the counter.
- **C. As B, with the candidates reduced by public deductions: when a player
  cannot play, nothing they hold fits the board at that moment.** Chosen for
  the inferrer.

**Decision.** B and C as two separate players, so the value of the deductions
can be measured. A tile drawn and kept under draw-and-pass rules is counted as
unknown (`fresh`) until that player next fails to play.

**Consequences.**
- The counter's prediction was found to be badly wrong (C-002), which is
  itself a result.
- Only the next player is modelled, so the family is weaker with more players.
- `fresh` is cautious: the unknown tile may already have been played (IMP-008).

**Reversal conditions.** Replace the greedy assumption if a stronger opponent
model is shown to improve the inferrer by two standard errors against the
planner or rollout players.

### D-008 The defence weight stays at 1 although 3 tests better
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-007, C-004, R-05

**Context.** Weighting a point denied at about three times a point scored beat
the one-for-one weighting for the inferrer against greedy.

**Options.**
- **A. Make 3 the default.** Better play against greedy; but tuned against one
  opponent and on an unlogged scan.
- **B. Keep 1, the weight with a principled meaning, and expose `--weight`.**
  Chosen.

**Decision.** Option B.

**Consequences.** Every ladder figure is at weight 1, so the counter family is
somewhat weaker than it could be; the planner's edge over the inferrer was
checked at weight 3 and holds.

**Reversal conditions.** Change the default if a logged scan against at least
two opponents (greedy and planner) confirms a weight above 1.

### D-009 The planner's flexibility term and its settings
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-008, C-006, C-007, AV-007, R-09, SPEC.md §4.5, D-024, IMP-013

**Context.** The triple result suggested a general principle: play the tile
that will be hardest to place later. The first attempt, a rule that plays the
tile with the fewest places to go, was barely better than random.

**Options.**
- **A. The simple rule.** Kept as the `flexible` player, as a baseline.
- **B. Add to the inferrer a bonus per own remaining tile that still fits.**
  Works, but does not reward using a rare opening.
- **C. As B, but a tile with k places left counts 1 − decay^k.** Chosen.

**Decision.** Option C with flex 5 and decay 0.5 in the points game, chosen
from a 15-cell scan; flex 1 and decay 0 in the race, untuned.

**Consequences.** The scan is flat near its top, so the exact values matter
little; the best cell is biased upward (AV-007).

**Reversal conditions.** Retune if the rule set or the default weight changes,
or if a scan against the rollout player disagrees.

### D-010 One rollout player with adjustable depth and samples
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-009, C-008, AV-003, AV-008, IMP-005, R-10, SPEC.md §4.6, D-024, IMP-013

**Context.** The author asked for players that think more than one move ahead
using what has been played. The plan listed a two-move look-ahead, a rollout
player and a depth sweep.

**Options.**
- **A. Three separate players.** Three code paths to keep in step with the
  rules.
- **B. One sampled look-ahead whose horizon and sample count are settings.**
  Chosen. Horizon 2 is the two-move look-ahead; the sweep is a set of runs.
- **C. Information-set Monte Carlo tree search.** Stronger in principle; much
  more code, and not needed to show that look-ahead pays.

**Decision.** Option B. Candidates are the planner's top six moves; every
imagined turn is greedy; the same deals are used for every candidate. Defaults
40 samples and 8 turns, the best affordable setting found.

**Consequences.**
- Truncated rollouts have no evaluation of the position at the horizon, which
  is why one turn ahead loses to the planner.
- Greedy playouts assume simpler opponents than the player may face.
- Roughly twenty times slower than the planner (about 20 to 30 ms a round).

**Reversal conditions.** Revisit if planner-guided playouts or a leaf
evaluation (IMP-005) beat the current player by two standard errors at equal
time.

### D-011 Slow players are measured in rounds, on two threads
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-011, C-008, IMP-003, SPEC.md §6, §7, AV-014

**Context.** Whole games to 400 are about 3.2 rounds each and the game
experiments are single-threaded; the rollout player made them too slow.

**Options.**
- **A. Games only.** Win rate is the natural measure but costs three times the
  rounds for the same information.
- **B. A round-level experiment reporting the hero's margin per round, one
  sample per deal averaged over the seatings, on two threads.** Chosen, with a
  game-level run for the headline setting only.

**Decision.** Option B (`--exp rounds`).

**Consequences.** Stage 3 figures are margins in points, not win rates, except
for two game-level runs. The thread count is fixed at two.

**Reversal conditions.** Revisit when the game experiments are threaded
(IMP-003).

**Note (2026-12-20).** `ladder` and `duel` are now threaded (IMP-003), so the
reversal condition has partly fired: game-level runs of the slow players are
about 16 times faster on 16 cores. The decision stands until the author
revisits it.

### D-012 An exact solver for the two-player endgame
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-010, F-013, C-010, AV-005, AV-011, BUG-009, IMP-004, SPEC.md §4.7

**Context.** With two players and an empty pool nothing is hidden, so that part
of the game can be solved, giving a true optimum to measure players against.

**Options.**
- **A. Plain minimax.** Correct but too slow beyond about nine tiles.
- **B. Negamax with alpha-beta, score ordering and a transposition table,
  under a node budget.** Chosen. Plain minimax is kept as a self-test oracle.

**Decision.** Option B, for points rules only. Budget 300 000 positions per
decision; over budget means unsolved and the decision is excluded.

**Consequences.**
- Over 99.5% of decisions solve under the wikipedia and goliath presets.
- Under pressman a player can hold most of the pool, positions are too large,
  and excluding them biases the figures (AV-011).
- The solver assumes a perfect opponent; against a weaker one it is safe but
  not necessarily the most profitable line.

**Reversal conditions.** Revisit the exclusion rule if unsolved decisions
exceed 2% under a preset the article relies on.

### D-013 The race variant, modelled as tile counting
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley (rules), Claude
**Related:** F-014, C-013, BUG-005, AV-006, AV-012, SPEC.md §3.7, F-003

**Context.** The author described a variant he used to play: first to play all
their tiles wins; a player who cannot play draws one tile and the turn passes
to the next player; if nobody can play and the pool is empty it is a draw.

**Options.**
- **A. A separate engine for the variant.** Duplicates the turn logic.
- **B. A rule preset in which every tile placed counts +1 and every tile drawn
  −1, with a game decided by who goes out.** Chosen; the existing players work
  unchanged.

**Decision.** Option B (`--rules race`). The draw rule was clarified by the
author in two steps; the two other readings stay available as overrides. The
highest triple opening is an assumption.

**Consequences.** Greedy is meaningless in the race (every move scores 1), so
the race has its own ladder.

**Reversal conditions.** Change the opening rule if the author says how the
variant was started.

**Author's answer (recorded 2026-12-20).** The variant is the house game for
new players. In the author's words: "it starts as usual each player gets their
tiles but in this game there is no scoring, the aim is to get rid of your tiles
the first, if you can't place a tile you pick up a new one until there are no
tiles left, the first to play all of their tiles wins". "Starts as usual" is
taken as the normal opening, the highest triple opening, which is what the
`race` preset already does; the opening is no longer an assumption, and the
reversal condition above does not fire. The drawing wording is the same as the
author's original description, which he clarified on 2026-12-18 as "draw one
tile and the turn passes" (BUG-005); that reading stands unless he says
otherwise.

**Confirmed 2026-12-20.** Asked directly, the author confirmed: a player who
cannot place a tile draws one and the turn ends, even if that tile would fit.
This is the `race` preset as it stands (`draws=1`, `playDrawn=0`); nothing
changes and R-08's main figures are for the right game.

### D-014 Results are an append-only CSV with the configuration in each row
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-015, BUG-004, AV-009, IMP-006, SPEC.md §8

**Context.** Early figures existed only as terminal output. The plan called
for every result to be written with its seed and margin of error.

**Options.**
- **A. One file per run.** Easy to lose track of.
- **B. One CSV that every run appends to, each row carrying rules, overrides,
  tile set, players, seed, weight, metric, value, standard error and n.** Chosen.

**Decision.** Option B. Player settings added later (flex, decay, samples,
width, horizon) are embedded in the metric label instead of new columns.

**Consequences.** Any figure can be traced to its configuration, but not to
the build that produced it; a rule preset whose meaning changes invalidates
old labels (this happened once, BUG-004).

**Reversal conditions.** Move to explicit columns and a build identifier
(IMP-006) before the article's final runs.

### D-015 The work is computational game analysis, not game theory
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-021, C-016, D-023, ROADMAP Phase 8

**Context.** The author asked whether there was enough for a game theory
article.

**Options.**
- **A. Call it game theory.** Invites the expectation of equilibria and
  optimal mixed strategies, which the study does not compute.
- **B. Call it computational game analysis.** Chosen.

**Decision.** Option B for the title and framing of any write-up.

**Consequences.** The exact endgame is the only game-theoretic result in the
strict sense.

**Reversal conditions.** Revisit if the study comes to include equilibrium
computation for a reduced form of the game.

### D-016 Scoring interpretations where the rule books are silent or unclear
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-002, C-011, BUG-008, AV-001, SPEC.md §3.2, §3.6, F-003

**Context.** Several scoring details had to be fixed to write the engine.

**Decision.**
- **Bridge:** one side matched and the opposite corner already touching
  another tile (Pressman's definition), used for every preset.
- **Two-sided match:** two or three sides matched with no hexagon completed;
  its bonus is a separate setting because the sources differ.
- **Triple hexagon:** 150 in the wikipedia preset (invented); 70 under goliath;
  70 borrowed for pressman, whose rulebook gives no figure.
- **Blocked-round ties:** settled by the other measure, then at random.

**Options.** Each alternative reading is reachable with `--set`.

**Consequences.** Hexagon and bridge frequencies are comparable across
presets. Triple hexagons are rare enough that their value hardly matters.

**Reversal conditions.** Revise any item if a physical rulebook states
otherwise.

### D-017 RESULTS.md added as a project document
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** CLAIMS.md, README.md

**Context.** The study's output is a body of numbers. CLAIMS.md needs evidence
to point at, and the standard asks for one source of truth per fact.

**Options.**
- **A. Put every table in CLAIMS.md.** Buries the claims.
- **B. Leave the numbers in the CSV and reports only.** Unreadable.
- **C. A RESULTS.md holding the tables with their sources, with stable R-NN
  section IDs; claims cite sections.** Chosen.

**Decision.** Option C, as a project-specific extension under the standard's
extension clause. `RESULTS` is not a reserved name.

**Consequences.** Headline figures appear in both CLAIMS.md (inside the claim
statements, which must be precise to be falsifiable) and RESULTS.md. RESULTS.md
is authoritative if they differ.

**Reversal conditions.** Fold into the article draft once that exists and
becomes the place the tables are maintained.

### D-018 LICENSE deferred until the first public commit
**Decided:** 2026-12-20
**Recorded:** 2026-12-18 (as Proposed); accepted 2026-12-20
**Status:** Accepted
**Authors:** Shane Hartley (choice), Claude (options)
**Related:** README.md

**Context.** `LICENSE` is a Tier 1 document. The choice is the author's and was
not discussed.

**Options.**
- **A. MIT for the code, CC BY 4.0 for the documents and results.** Suggested:
  permissive, and suits an article that wants to be reproduced.
- **B. GPL-3.0.** Keeps derivatives open.
- **C. Leave it unlicensed for now.** Current state.

**Decision.** The MIT licence, for the whole repository: code, documents and
results alike (a variant of option A without the separate CC BY licence for the
documents). Copyright 2026 Shane Hartley. `LICENSE` is at the repository root.

**Consequences.**
- Anyone may reuse, modify and redistribute the simulator and the results with
  the copyright notice, which suits a reproducible article.
- The first public push (commit `f3a5a71`, 2026-12-20) went out before the
  licence, so that one commit carries no licence of its own; the licence was
  added in the next commit.

**Reversal conditions.** A venue or co-author requiring a different licence for
the article text; the code would stay MIT.

### D-019 Project name: Thriae
**Decided:** 2026-12-20
**Recorded:** 2026-12-18 (as Proposed); accepted 2026-12-20
**Status:** Accepted
**Authors:** Shane Hartley
**Related:** README.md, D-023

**Context.** The project had only the working title "Triominoes Study" and the
binary name `triominoes_sim`.

**Options.**
- **A. Keep the working title.**
- **B. Tyche (chance) or Metis (cunning),** the study being a measurement of
  one against the other.
- **C. Thriae.** The three prophetic nymphs of Parnassus, associated with
  divination by pebbles drawn from an urn: three, and drawing lots. Chosen.
- Also considered: Kairos, Trivia, Trigonon.

**Decision.** The project is named Thriae. The repository folder is `thriae`.

**Consequences.**
- The binary stays `triominoes_sim`, and the source file, rule presets and
  results labels are unchanged, so no logged result or documented command is
  affected.
- The article has its own title (D-023).

**Reversal conditions.** A clash with another project of the same name found
before the first public commit.

### D-020 An eight-stage plan
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** ROADMAP.md

**Context.** After the first results the author asked for a plan covering every
further test discussed, including look-ahead players.

**Options.**
- **A. Run the quick tests first.** Risks building on unverified rules.
- **B. Foundations first (rule check, switchable rules, logging), then players
  of increasing depth, then the exact endgame, then game design, luck against
  skill, robustness and the write-up.** Chosen.

**Decision.** Option B; the stages are the phases of ROADMAP.md. The race
variant was added between stages 1 and 2 at the author's request.

**Consequences.** Stages 1 to 4 were completed on the day; stage 5 was scripted
so that the author could run it on his own machine.

**Reversal conditions.** Reorder if stage 5 shows a rule dependence large
enough that stages 6 and 7 should be run under a different default (D-005).

**Note (2026-12-20).** Stage 5 is analysed and its claims adjudicated (R-12,
R-13, D-025). No ladder pairing changed sides, so the reversal condition did
not fire, and stage 6 may start.

### D-021 Testing a policy by forcing it on identical deals
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Shane Hartley, Claude
**Related:** F-012, C-005, C-007, C-017, AV-008, SPEC.md §6

**Context.** The author's question was whether holding a triple back, as a
blocker, is good play.

**Options.**
- **A. Observe when players happen to hold triples.** Confounded: hands that
  hold a triple late differ in other ways.
- **B. Replay each deal with the policy forced (triple out at the first
  chance, or held until nothing else is legal) and compare with normal play.**
  Chosen.

**Decision.** Option B, with the choice point classified from the normal run,
which is identical to the forced runs up to that moment.

**Consequences.** The effect is causal for the policy as defined, but "hold"
is one blunt policy against one opponent.

**Reversal conditions.** Extend, not reverse: add a targeted-hold policy and a
stronger opponent (Phase 7).

### D-022 Repository layout for the handoff
**Decided:** 2026-12-18
**Recorded:** 2026-12-18
**Status:** Accepted
**Authors:** Claude (at Shane Hartley's request to prepare a Claude Code handoff)
**Related:** README.md, BUILD.md, CLAUDE.md, F-017

**Context.** The work existed as one source file, one script, one CSV and a
set of terminal reports in a chat workspace.

**Options.**
- **A. A flat folder.** Fewest changes; reports and documents mixed together.
- **B. `src/`, `scripts/`, `results/` (CSV plus reports by stage) and
  `archive/instrumented/`, with the documents at the root.** Chosen.

**Decision.** Option B. `scripts/run_stage5.sh` was updated for the new paths
and now builds into `build/` and writes into `results/stage5/`. The source
file is unchanged from the last session build.

**Consequences.** The instrumented builds in `archive/` are snapshots of
earlier versions and do not match the current source; they are kept only as
the record behind R-04.

**Reversal conditions.** Revisit when the source is split (IMP-001).

### D-023 Article title: Luck and Skill in Triominoes
**Decided:** 2026-12-20
**Recorded:** 2026-12-20
**Status:** Accepted
**Authors:** Shane Hartley
**Related:** D-015, D-019, F-021, C-016, ROADMAP Phase 8

**Context.** The article needed a title separate from the project name. Other
game studies use one of a few patterns: a verdict ("Checkers Is Solved"), a
method plus the game ("Monte Carlo Methods for the Game Kingdomino"), a
question, or a coined word.

**Options.**
- **A. A verdict.** Not available: the game is not solved.
- **B. Method plus game,** for example "Monte Carlo Methods for the Game
  Triominoes". Searchable but says nothing of what was found.
- **C. A finding,** for example "Never Hold a Triple". Memorable, but ties the
  title to one result before stage 5 has shown which is strongest.
- **D. "Luck and Skill in Triominoes".** Plain, searchable, and names the
  question the whole study answers. Chosen.

**Decision.** Option D. A subtitle may be added once stage 5 shows the
strongest finding.

**Consequences.** Consistent with D-015: the title claims an analysis of luck
and skill, not a solution or a theory.

**Reversal conditions.** The article's scope changes, or a venue requires a
different form.

### D-024 Pressman becomes the default rule set
**Decided:** 2026-12-20
**Recorded:** 2026-12-20
**Status:** Accepted
**Authors:** Shane Hartley (choice), Claude (implementation)
**Related:** D-005, BUG-008, BUG-009, D-009, D-010, C-011, C-020, R-01, R-12, F-003, AV-001

**Context.** D-005 kept `wikipedia` as the default until the author named his
edition. His set is Tri-Ominos, the Pressman name (D-005, 2026-12-20). The
`wikipedia` preset is also not faithful to its namesake (BUG-008).

**Options.**
- **A. Keep `wikipedia` as the default** and pass `--rules pressman` when
  wanted. No change, but the default would be a rule set nobody plays.
- **B. Make `pressman` the default without touching any preset.** `main()`
  starts from `Rules::pressman()`; `--rules` still replaces it. Chosen.
- **C. Change the struct defaults to the Pressman rules.** Rejected: the other
  presets are built on those defaults, so their meaning would change (the
  invariant behind BUG-008).

**Decision.** Option B, at the author's request. The self-test now resets to
`wikipedia` itself, so its result does not depend on the default.

**Consequences.**
- No preset changes meaning and no logged row changes: every row records its
  preset in the `rules` column. A run with no `--rules` now gives exactly what
  `--rules pressman` gave before (checked to the last digit on the 1 500-game
  ladder and on the full 5 000-game ladder and table against
  `results/stage5/tiles56_pressman.txt`).
- Commands that relied on the old default now need `--rules wikipedia` to
  reproduce their figures: the BUILD.md regression checks and the stage 5
  script were updated in the same commit. BUILD.md gains a check of the new
  default.
- Every existing claim and result stays about the rule set it names, mostly
  `wikipedia`; CLAIMS.md and RESULTS.md say so.
- `--exp endgame` with no `--rules` now hits BUG-009 and does not finish; pass
  `--rules wikipedia` or `--rules goliath`.
- The planner and rollout defaults were tuned under `wikipedia` (D-009, D-010)
  and are not retuned here (IMP-013).
- D-005's reversal condition asked for the ladder under the new default. It
  exists: R-01 (5 000 games per pairing) and the stage 5 run
  `tiles56_pressman` (10 000, R-12).

**Reversal conditions.** The author's own table turns out to differ from the
Pressman book in a way that moves the ladder (the opening rule or the draw
limit, C-020); then add a preset for his house rules and make that the default.

### D-025 The stage 5 claims are adjudicated
**Decided:** 2026-12-20
**Recorded:** 2026-12-20
**Status:** Accepted
**Authors:** Shane Hartley (decision), Claude (proposals and evidence)
**Related:** C-009, C-011, C-018, C-019, C-020, C-021, R-12, R-13, AV-007, D-020, BUG-011

**Context.** Stage 5 (R-12) proposed C-018 to C-021 and amendments to C-011,
all from seed 1. AV-007 asks for a fresh-seed run before a claim is quoted;
the rerun under seed 100 000 000 (R-13) fired no falsification condition but
showed that three statements gave ranges or scopes the fresh seed does not
bear out. A first rerun under seed 2 was not evidence (BUG-011).

**Options.**
- **A. Adopt the claims as first proposed.** Rejected: C-019's greedy range,
  C-020's 0.3 points and C-011's "2 to 4 points" are contradicted by R-13,
  and C-021's "the ladder" is wrong for greedy against random.
- **B. Adopt them as amended on the evidence of both seeds.** Chosen, at the
  author's decision on Claude's recommendation.
- **C. Hold them at Proposed for a third seed.** Rejected: no condition came
  near firing, and the stage 6 work does not need more.

**Decision.** Option B.
- C-018 Supported, unchanged.
- C-019 Supported, amended: greedy's lead over random grows by 3 to 5 points
  and every tile-counting player's lead over greedy shrinks, by 0.6 to 3.0;
  falsified also if any of them rises by more than two standard errors with
  76 tiles (the margin added on adoption, since the smallest fall is about one
  standard error).
- C-020 Supported, amended: within 0.5 points, not 0.3.
- C-021 Supported, amended: the draw penalty moves counter, inferrer and
  planner against greedy, and inferrer against counter, most; after it the
  target moves planner against greedy most. Narrowed on adoption from "the
  tile-counting pairings", which would have included planner against
  inferrer.
- C-011 stays Supported, amended: restricted to 56 tiles, gaps 1 to 4 points
  larger under pressman and goliath because of their draw limit and opening
  rule (the proposal said 2 to 4).
- C-009 needs no amendment.

**Consequences.** CLAIMS.md has 18 Supported claims, two Proposed (C-015,
C-016) and one Refuted. Each amended statement keeps its old wording in a
note. Stage 6 may start (D-020). None of these claims has had an adversarial
review.

**Reversal conditions.** Any of the claims' falsification conditions firing
in a later run; each claim is then handled on its own.

### D-026 The seeding stays as it is, though nearby seeds share deals
**Decided:** 2026-12-20
**Recorded:** 2026-12-20
**Status:** Accepted
**Authors:** Shane Hartley (decision), Claude (analysis)
**Related:** BUG-011, D-004, AV-004, AV-007, R-13

**Context.** Game g is played from seed + g, so runs whose seeds are closer
than their number of games share deals (BUG-011). A rerun under seed 2 was
almost a copy of seed 1.

**Options.**
- **A. Hash the seed per game** (for example `splitmix(seed) + g`). Nearby
  seeds would be independent, but every figure for every seed would change,
  BUILD.md's regression checks with them, and no logged result could be
  reproduced by the current build. Rejected.
- **B. Keep the seeding and guard against the mistake.** Chosen: the
  documents say to use a seed far from 1, such as 100 000 000, and
  `tools/stage5_seed_check.py` refuses a seed within a million of 1 or of
  1 ± 0x1000000.

**Decision.** Option B, at the author's decision on Claude's recommendation.
BUG-011 is wontfix.

**Consequences.** Every logged figure stays reproducible. A fresh-seed run
must pick its seed with care; any future experiment that adds its own offset
to the seed must be checked for overlap in the same way.

**Reversal conditions.** A change that alters play for every seed anyway (a
rules or engine fix that invalidates the logged figures); then fix the
seeding in the same change.

### D-027 Design of stage 6, luck against skill
**Decided:** 2026-12-20
**Recorded:** 2026-12-20
**Status:** Accepted
**Authors:** Shane Hartley (decision), Claude (proposal)
**Related:** F-018, C-001, C-015, C-021, R-12, R-13, AV-007, AV-014, BUG-011, D-020, D-024

**Context.** Stage 6 asks how much of an evening's result is luck. Games in
the simulator are independent (each has its own seed), so the chance that the
better player leads after n games follows exactly from the per-game win rate;
what a win rate alone cannot say is how often a single game is decided by the
tiles rather than the players.

**Options.**
- **A. Simulate series of games for each pairing.** Rejected as the main
  method: it only re-derives the binomial arithmetic at a much higher cost.
  Kept as a single check.
- **B. Compute series probabilities from win rates, and add a paired-deal
  ("duplicate") count of which deals skill decides and which the deal
  decides.** Chosen.

**Decision.** Option B, with these choices, all on Claude's recommendation:
- `pressman` is the primary rule set; `wikipedia` is run alongside for the
  headline pairings.
- Random stands for a beginner, greedy for a casual player, planner for a
  careful one; planner against greedy is the headline pairing.
- The rollout player is included for two players only.
- An evening is assumed to be three games to 400 between two players, decided
  by games won or by total points, both reported for 1 to 10 games. This is
  an assumption, not the author's answer: he did not yet say how his table
  plays, and may correct it.
- Main runs from seed 1, headline figures confirmed at seed 100 000 000.

**Consequences.** One new experiment (`--exp luck`) and two tools; no change
to existing experiments or figures. Three-to-six-player runs settle C-015.

**Reversal conditions.** The author describes his evening differently (games,
target, players, or how the winner is decided); then the headline is
recomputed for his format.

