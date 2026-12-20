# Architecture

How the simulator is put together, as it is now. Why it is this way is in
DECISIONS.md; exact behaviour is in SPEC.md.

## System overview

Everything is in `src/triominoes_sim.cpp`, in sections marked by banner
comments. Each section uses only the sections above it.

```
   command line (main)
          |
          v
   experiments ------------------------------> results CSV + printed report
   ladder, selfplay, duel, rounds,
   triples, endgame, race
          |
          v
   game (playGame)   rounds to a target, or one round in the race
          |
          v
   round engine (playRound) ---- RoundOptions / RoundResult (experiment hooks)
     |          |          |
     |          |          +--> endgame solver (Endgame)   exact, pool empty, 2 players
     |          v
     |     players (choose) --> View: public information only
     |       random, greedy, flexible
     |       counter / inferrer / planner (chooseCounter)
     |       rollout (chooseRollout) --> look-ahead simulator (simulate)
     v
   board (Board)  points, cells, frontier, place / unplace / journal
          ^
          |
   tiles (gTiles)        rules (Rules R)
```

## Module responsibilities

**Rules (`struct Rules`, global `R`).** Every rule as a field, the four
presets, the `--set` parser and a one-line description printed with each
report. Read everywhere; written only while parsing the command line and in
the self-test.

**Tiles (`gTiles`, `buildTiles`).** The 56- or 76-tile set, built once at
start-up. Tile ids index this vector; `tileValue` is the tile's sum, or 1 in
the race.

**Board (`struct Board`).** Point numbers, filled cells and the frontier list.
`evaluate` scores a placement and reports whether it is legal; `legalMoves`
lists every placement for a hand; `place` returns an undo record and `unplace`
reverses it exactly. For multi-move look-ahead, `mark` and `rollback` use a
journal. `tempPlace`/`undo` change points and filled cells only, for the
one-turn players.

**Players (`choose`).** One function per decision, given a `View` and the list
of legal moves, returning an index. `chooseCounter` serves the counter, the
inferrer and the planner; it builds a table of every unseen tile's best score
in every frontier cell once, then for each candidate move recomputes only the
cells that touch the new tile.

**Look-ahead (`struct Sim`, `simulate`, `settleRound`, `chooseRollout`).** A
copy of the hidden state that can be played forward with greedy turns on the
real board under a journal. `settleRound` is shared with the engine.

**Endgame (`struct Endgame`).** Negamax with alpha-beta and a transposition
table over the real board, using `place`/`unplace`. Also holds the plain
minimax used as a test oracle.

**Round engine (`playRound`).** Deals, opens, runs turns, maintains the public
deductions (`ruledOut`, `fresh`), calls the players, settles the round and
fills a `RoundResult`. `RoundOptions` carries the experiment hooks: forced
triple policies, choice-point recording, endgame analysis, perfect-endgame
seats and the simulator verification used by the self-test.

**Game (`playGame`).** Rounds to the target score, or a single round in the
race.

**Results (`logRow`, `Acc`, `Ratio`).** Accumulators with standard errors and
the CSV writer.

**Experiments.** One function each; they own the seeding scheme, the seating
loop and the printing. `rounds`, `triples` and `endgame` split their seeds
across two threads and merge.

**Self-test (`selfTest`).** Geometry, scoring, conservation, simulator against
engine, solver against oracle, reproducibility.

## Key invariants

1. **Public information only.** A player decides from its `View`. True hands
   are read only by the exact endgame, and only with two players and an empty
   pool, when they are public knowledge anyway (AV-006).
2. **The deal does not depend on the players.** `dealRng` is consumed only by
   the shuffle, the random opener and settlement ties; players use `playRng`
   (D-004).
3. **Look-ahead leaves the board as it found it,** including the order of the
   frontier list, since that order determines move order and so tie-breaks
   (AV-003).
4. **`simulate` follows the same rules as `playRound`.** Any change to the
   turn logic must be made in both; the self-test compares them (AV-003).
5. **Tiles are conserved:** board + hands + pool is always the full set.
6. **A preset's meaning does not change once results are logged under its
   name** (BUG-004, BUG-008).
7. **Determinism:** the same build, command line and seed give identical
   output (D-006).

## Cross-cutting concerns

**Configuration.** Rules and player settings are file-level globals set from
the command line (`R`, `gLambda`, `gFlex`, `gDecay`, `gRollSamples`,
`gRollWidth`, `gRollHorizon`, `gEndgameBudget`, `gHero`, `gField`). Nothing
writes them after start-up except the self-test (IMP-010).

**Threading.** `ladder` and `duel` (and the ladder half of `all`) play their
games on `--threads` workers, one per core by default (`parallelFor()`): each
game goes to its own slot, and the slots are summed afterwards in game and
seat order, so results do not depend on the thread count. `selfplay` and the
race are single-threaded. `rounds`, `triples` and `endgame` use two
`std::thread` workers over disjoint seed ranges. Per-thread state (the board, the players' work tables, the
solver) is `thread_local`. Results do not depend on thread scheduling because
each worker's seeds are fixed and the merge order is fixed.

**Error handling.** Bad command lines print the usage and exit 1. A board
overflow aborts. The self-test returns non-zero with a one-line reason. There
are no exceptions and no recoverable errors.

**Output.** A report on standard output and, unless `--out none`, rows
appended to a CSV. No logging beyond that.

**Performance.** Per two-player round on the development container (two
cores): greedy against random about 0.25 ms; inferrer against greedy about 0.7
ms; planner against inferrer about 1.2 ms; rollout at 40 samples and 8 turns
against the planner about 20 to 30 ms. The self-test takes about 22 seconds.
These figures predate the speed-up of 2026-12-20, which made the counting
players and the self-test about 1.7 times faster (the self-test now takes
about 13 seconds on the author's machine) without changing any result: a
cell's hexagon, bridge and two-sided bonus is worked out once per cell, not
once per tile and rotation (`Board::cellBonus`); the counter finds each
unseen tile's best untouched cell from a per-decision ordering instead of a
full scan; and the draw inference tests the fit alone.
