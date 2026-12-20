# Specification

The authoritative technical reference for the simulator in
`src/triominoes_sim.cpp`: the board model, the rules as implemented, the
players, the experiments, the statistics and the file formats. Why things are
this way is in DECISIONS.md; how the code is laid out is in ARCHITECTURE.md.

## 1. Board model

The numbers live on the lattice points, not on the tiles (D-001). Every tile
corner meeting at a point must show the same number, so a point's number is
fixed as soon as any tile touches it.

**Points.** A point is a pair (i, j): i runs right, j runs up-right. Its
position in the plane is x = i + j/2, y = j·√3/2.

**Cells.** Each (i, j) owns two triangular cells. Corners are listed clockwise.

| Cell | Corners, clockwise | Edge neighbours (neighbour k is across the edge opposite corner k) |
|---|---|---|
| Up U(i,j) | (i,j), (i,j+1), (i+1,j) | D(i,j), D(i,j−1), D(i−1,j) |
| Down D(i,j) | (i,j+1), (i+1,j+1), (i+1,j) | U(i+1,j), U(i,j), U(i,j+1) |

**Cells around a point.** The six cells around (i, j) are U(i,j), D(i−1,j),
U(i−1,j), D(i−1,j−1), U(i,j−1), D(i,j−1).

**Storage.** A fixed 96 × 96 grid, `point[N][N]` (−1 for unset, else 0–5) and
`filled[N][N][2]` (down, up). The first tile goes in U(48, 48). 56 tiles cannot
reach the edge; `place()` aborts if a cell comes within two of it (AV-010).

**Frontier.** The list of empty cells that share an edge with a filled cell. It
is maintained incrementally, and its order determines the order of generated
moves, so it is part of the reproducible state.

## 2. Tiles

A tile is three numbers 0–5 read clockwise. The real set stores each tile as
a ≤ b ≤ c, which gives exactly 56 tiles (D-002). The full set (`--tiles 76`)
adds the 20 mirror images (a, c, b) of the tiles with three different numbers.

A tile may be rotated but never flipped: it has three rotations, or one if it
is a triple. A tile's value is the sum of its numbers (1 in the race variant).

Consequence used throughout: a triple n-n-n fits only against an n-n edge, and
only the five tiles n-n-x (x ≠ n) have one.

## 3. Rules as implemented

### 3.1 Placement

A placement puts a tile in a frontier cell in one rotation. It is legal if each
of the tile's three numbers agrees with the cell's corner point wherever that
point is already set. Unset points are wildcards. The first tile of a round
goes in the centre cell.

### 3.2 Scoring a placement

score = tile value + bonuses. With `shared` the number of filled edge
neighbours and `hexes` the number of the tile's corner points whose other five
cells are all filled:

- **Hexagon:** `hex[hexes]` for hexes = 1, 2, 3.
- **Bridge:** if shared = 1 and the corner opposite the shared edge was already
  set by another tile, `bridge`.
- **Two-sided match:** if shared ≥ 2 and hexes = 0, `twoSide`. Geometrically
  this can only happen where a bridge or a loop already exists.

A hexagon needs shared ≥ 2, so a bridge and a hexagon cannot coincide.

### 3.3 A round

1. Shuffle, deal 9 tiles each for 2 players, 7 for 3–4, 6 for 5–6.
2. **Opening.** `opening=triple`: the highest triple held opens for its value
   plus `openBonus`, plus `zeroExtra` more if it is 0-0-0. If nobody holds a
   triple, the hand with the highest single tile opens with it for its value
   only (ties go to the next-highest tile). `opening=random`: a random player
   opens with any tile of their choice for its value.
3. Turns pass clockwise. On a turn:
   - If the player has a legal move, they choose one and score it.
   - Otherwise they draw, losing `drawPenalty` per tile, up to `draws` tiles
     (0 = no limit) while the pool lasts, stopping as soon as a tile fits, and
     then play. With `playDrawn=0` drawing ends the turn instead.
   - If they still cannot play they lose `failPenalty` (if they used all their
     draws) or `emptyPenalty` (if the pool ran out first).
4. The round ends when a player empties their hand, or when every player in
   turn has failed to play with the pool empty (blocked).
5. **Settlement.** Going out: `out` plus the value of every tile left in the
   other hands; nobody else loses points. Blocked, by `blocked=`:
   - `difference`: the lowest hand total collects (their total − own) from each
     opponent.
   - `fewest`: the player with the fewest tiles gains every other hand's total
     and loses their own.
   - `subtract`: every player loses their own hand total.
   Ties are settled by the other measure (tiles, then total, or the reverse),
   then at random.

### 3.4 A game

Rounds are played until some player's total reaches `target` at the end of a
round; the highest total wins, ties shared. In the race variant a game is one
round.

### 3.5 Rule presets

| Setting (`--set` key) | wikipedia | pressman (default, D-024) | goliath | race |
|---|---|---|---|---|
| `opening` | triple | triple | random | triple |
| `openBonus` / `zeroExtra` | 10 / 30 | 10 / 30 | 0 / 0 | 0 / 0 |
| `draws` | 3 | 0 (no limit) | 3 | 1 |
| `playDrawn` | 1 | 1 | 1 | 0 |
| `drawPenalty` | 5 | 5 | 5 | 1 tile |
| `failPenalty` / `emptyPenalty` | 10 / 10 | 10 / 10 | 10 / 0 | 0 / 0 |
| `bridge` / `twoSide` | 40 / 0 | 40 / 40 | 40 / 0 | 0 / 0 |
| `hex1` / `hex2` / `hex3` | 50 / 100 / 150 | 50 / 60 / 70 | 50 / 60 / 70 | 0 |
| `out` | 25 | 25 | 25 | 0 |
| `blocked` | difference | fewest | subtract | (draw) |
| `target` | 400 | 400 | 400 | one round |

### 3.6 Sources, and where the presets depart from them

Sources were read on 2026-12-18.

- **Pressman Tri-Ominos rulebook** (©2009, "Deluxe"):
  `https://cdn.1j1ju.com/medias/76/ac/dc-tri-ominos-rulebook.pdf`
- **Goliath Triominos Original instruction sheet** (2024 sheet, ©2025; names
  Vivid Toy Group Ltd as UK distributor):
  `https://funskoolindia.com/wp-content/uploads/2025/04/4935900-Triominos-Original-2024-Instruction-Sheet.pdf`
- **Wikipedia, "Triominoes":** `https://en.wikipedia.org/wiki/Triominoes`

Known departures (all logged):

| Preset | Departure | Logged as |
|---|---|---|
| wikipedia | No bonus for adding a tile to a bridge, though Wikipedia gives 40 for it | BUG-008 |
| wikipedia | 150 for a triple hexagon is this project's own figure; Wikipedia gives none | BUG-008, D-016 |
| pressman | 60 / 70 for multiple hexagons are borrowed from Goliath; the rulebook is silent | D-016 |
| pressman | "No draw limit" is the reading of an online copy and needs checking against a physical rulebook | AV-001 |
| pressman | A player holding both 0-0-0 and the top triple may choose which to open with; the simulator always opens with the highest triple | IMP-009 |
| pressman | If several players pass 400 in the last round the round winner takes the game; the simulator awards the highest total | IMP-009 |
| goliath | The sheet's bridge wording is unclear; the simulator uses the Pressman definition | D-016 |
| all | Dealing 6 tiles each to 5–6 players comes from Wikipedia only | — |

### 3.7 The race variant

The author's house variant (D-013). No points: the first player to empty their
hand wins; if nobody can play and the pool is empty the game is a draw. A
player who cannot play draws one tile and the turn passes, even if the tile
fits (confirmed by the author 2026-12-20). Internally every tile placed counts +1 and every tile drawn −1, so the
same players work unchanged with "score" meaning tiles. The game opens as the
points game does, with the highest triple; the author confirmed on 2026-12-20
that it "starts as usual" (D-013).

## 4. Players

All players see only public information through `View`: the board, their own
hand, every hand size, which tiles are on the board, the pool size, and two
public deductions about each opponent (4.3). The exact endgame is the one
exception (4.7).

### 4.1 random
A uniformly random legal move.

### 4.2 greedy
The highest-scoring legal move; ties broken at random.

### 4.3 counter and inferrer
One-turn look-ahead (D-007). A move's value is

    value = score − weight × E[next player's result on their turn]

with `--weight` default 1.

The expectation assumes the next player is greedy. For each unseen tile the
best score it could get on the board after the move is computed (incrementally:
only cells touching a corner of the new tile can change). Sorting the playable
tiles by score, s₁ ≥ s₂ ≥ …, with n candidate tiles and the opponent holding h
of them:

    P(their best is tile r) = P(none of the first r−1 held) × h / (n − r + 1)
    P(none of the first r held) = ∏ₜ₌₀..ᵣ₋₁ (n − h − t) / (n − t)

If they hold nothing playable they draw from the tiles outside their hand, of
which k are playable with mean best score m̄, paying `drawPenalty` per draw and
playing the first that fits; if none does they pay the fail or empty penalty.

- **counter** treats the opponent's hand as a random h-subset of all unseen tiles.
- **inferrer** removes from the candidates every tile that the opponent
  provably does not hold. `ruledOut[p]` is set each time player p has no legal
  move: every unseen tile that fits the board at that moment is ruled out for
  the hand they keep. `fresh[p]` counts tiles p drew and could not play that
  turn (only non-zero when `playDrawn=0`), which `ruledOut` says nothing about;
  it is reset at p's next failure (a cautious simplification, IMP-008).

A move that empties the hand is valued at score + `out` + the expected value of
the other hands.

### 4.4 flexible
Plays the tile with the fewest legal placements, at random among them. A
deliberately simple rule that ignores points and opponents.

### 4.5 planner
The inferrer plus a term for its own hand (D-009):

    value = inferrer value + flex × Σ over own remaining tiles (1 − decay^k)

where k is the number of cells the tile would fit after the move (0 contributes
nothing). Defaults: `--flex 5`, `--decay 0.5`; in the race, 1 and 0.

### 4.6 rollout
Sampled look-ahead (D-010). The planner ranks the legal moves and the top
`--width` (default 6) become candidates; the planner's own choice is always
included and wins ties. For each of `--samples` (default 40) possible worlds:

1. Deal the unseen tiles: each opponent gets hand-size − fresh tiles that are
   not ruled out for them, then `fresh` unconstrained tiles; the rest form the
   pool in random order.
2. For each candidate, play it, then play `--horizon` further turns (default 8;
   0 = to the end of the round) with every player greedy, using the same world
   and random stream for every candidate.
3. Value = own score − mean of the others' scores over those turns, including
   settlement if the round ended. In the race: +1 for winning, −1 for losing,
   0 otherwise, plus 0.01 × the tile margin.

The candidate with the highest mean value is played.

### 4.7 Exact endgame (two players, points rules)
When the pool is empty in a two-player game the opponent's hand is known. The
solver (D-012) returns the margin the player to move can guarantee from there
to the end of the round, settlement included, by negamax with alpha-beta
pruning, moves ordered by score, and a 2¹⁸-entry transposition table keyed on
the placements made, the side to move and whether the previous turn was a pass.
A decision that needs more than `--budget` positions (default 300 000) is left
unsolved and the player's own strategy is used.

It is used in two ways through `RoundOptions`: to measure each endgame move
against the best move (`endgameAnalysis`), and to make a seat play the endgame
perfectly (`perfectSeats`).

## 5. Randomness and reproducibility

- One 64-bit seed per round. `dealRng = mt19937_64(splitmix(seed))` shuffles
  the tiles (Fisher–Yates with `rng() % n`), chooses a random opener and breaks
  settlement ties. `playRng = mt19937_64(splitmix(seed ^ 0xA5A5A5A5A5A5A5A5))`
  serves the players.
- The deal and every later draw therefore do not depend on what the players do
  (D-004). Experiments replay each seed with the hero in every seat.
- A game with seed g plays rounds with seeds splitmix(g) + 0, 1, 2, …
- Results are bit-reproducible only when built as in BUILD.md (D-006).

## 6. Experiments (`--exp`)

| Name | What it does | Unit, threads |
|---|---|---|
| `ladder` | Six fixed pairings (greedy/random, counter/greedy, inferrer/greedy, inferrer/counter, planner/greedy, planner/inferrer): one hero against a table of the field, every seating of every seed | games, 1 |
| `selfplay` | All-greedy table: round statistics, opener advantage, per-tile stuck rates | games, 1 |
| `all` | `ladder` then `selfplay` (default) | games, 1 |
| `duel` | One pairing chosen with `--hero` and `--field`, as in `ladder` | games, 1 |
| `rounds` | As `duel` but single rounds; reports the hero's margin per round | deals, 2 |
| `triples` | Triple timing (below) | deals, 2 |
| `endgame` | Endgame study (below); two players, points rules | deals, 2 |
| (race) | With `--rules race`: all ten pairings of random, flexible, counter, inferrer, planner, then an all-planner table | games, 1 |

**Triple timing.** `--hero` (default inferrer) plays `--field` (default greedy).
A choice point for triple n is the first turn on which the hero could play
n-n-n and also had another legal move. Each deal with a choice point is
replayed with the triple forced out at the first chance, and again with it held
until nothing else is legal. The figure is the change in the hero's round
margin against normal play, also split by whether the hero held a tile with two
n's at the choice point and by whether the pool was at least half full.

**Endgame study.** Each deal is played normally with every endgame decision
measured against the solver, then replayed with the hero switching to perfect
play once the pool is empty.

## 7. Statistics

- **Win rate:** wins / games, a tie counting 1/(number tied); standard error
  √(p(1−p)/n).
- **Points per round in game experiments:** total points / total rounds, with
  a standard error from per-game residuals (`Ratio`).
- **Per-round means:** sample mean with standard error (`Acc`).
- **Margin per round (`rounds`):** hero's score minus the mean of the others',
  averaged over the seatings of a deal; one sample per deal.
- **"No play" rate:** the share of a player's placements after which the next
  player had no legal move before drawing.
- All ± figures in the documents are one standard error.

## 8. Results file

CSV, appended to by every run (`--out`, default `results.csv` in the working
directory; the project's file is `results/results.csv`).

    time_utc,rules,overrides,tiles,players,seed,weight,experiment,metric,value,stderr,n

`overrides` is the `--set` list. `metric` is `<hero>_vs_<field>:<name>` for
pairings; planner and rollout labels carry their settings, for example
`planner(flex=5;decay=0.5)` and `rollout(samples=40;width=6;horizon=8)`.
Rates are fractions, not percentages. There is no column for the build that
produced a row (IMP-006).

## 9. Command line

    --exp NAME       ladder | selfplay | triples | duel | rounds | endgame | all
    --hero NAME      random greedy counter inferrer flexible planner rollout
    --field NAME     the opponents (defaults: inferrer vs greedy)
    --games N        games per seating for ladder, selfplay, duel, race (default 5000)
    --rounds N       deals for rounds, triples, endgame (default 100000)
    --players N      2 to 6 (default 2; triples and endgame are always 2)
    --seed S         base seed (default 1)
    --threads N      threads for ladder and duel (default: one per core); no effect on results
    --weight W       counter family: value of a point denied (default 1)
    --flex W         planner (default 5; 1 in a race)
    --decay D        planner (default 0.5; 0 in a race)
    --samples N      rollout (default 40)
    --width N        rollout (default 6)
    --horizon N      rollout; 0 = to the end of the round (default 8)
    --budget N       endgame solver positions per decision (default 300000)
    --rules NAME     pressman (default) | wikipedia | goliath | race
    --tiles N        56 or 76
    --set KEY=VALUE  override one rule; repeatable (keys in 3.5)
    --out FILE       results CSV; 'none' to disable
    --selftest       run the built-in checks
