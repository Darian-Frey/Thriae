# Results

Result tables for the study, each with its source. This document is a project
extension to the documentation standard (D-017). CLAIMS.md states what the
study asserts; this file holds the numbers behind those claims.

Section IDs (R-01, R-02, …) are stable and append-only.

Conventions:

- Two players and the `wikipedia` rule preset unless stated. Games are to 400.
  `wikipedia` was the default when these runs were made; since D-024 the
  default is `pressman`, so reproduce them with `--rules wikipedia`.
- "± x" is one standard error.
- A pairing "A vs B" is one A against a table of B, every seating of every
  seed; the figure is A's share of wins.
- **Source** names the report under `results/reports/` and, where the run was
  logged, the rows of `results/results.csv`.
- Runs marked *ad hoc* were made with one-off builds before logging existed or
  with instrumented code; they are not in `results.csv` (AV-009).

---

## R-01 The skill ladder under three rule sets (stage 1)

| Pairing | wikipedia | pressman | goliath |
|---|---|---|---|
| greedy vs random | 62.59% ± 0.48 | 64.29% ± 0.68 | 64.60% ± 0.68 |
| counter vs greedy | 55.81% ± 0.50 | 58.07% ± 0.70 | 58.18% ± 0.70 |
| inferrer vs greedy | 57.00% ± 0.50 | 60.55% ± 0.69 | 59.95% ± 0.69 |
| inferrer vs counter | 52.95% ± 0.50 | 51.78% ± 0.71 | 52.97% ± 0.71 |
| Games per pairing | 10 000 | 5 000 | 5 000 |

Points per round (hero / field), wikipedia: greedy 136.59 / random 120.89;
counter 132.10 / greedy 125.00; inferrer 134.86 / greedy 125.75; inferrer
125.22 / counter 121.87.

Share of placements after which the next player had no legal move, wikipedia:
greedy 37.57%, random 37.44%, counter 37.74%, inferrer 38.07% (the field in
each pairing was within 0.4 points of its hero).

**Source:** `stage1/ladder_selfplay_{wikipedia,pressman,goliath}.txt`; rows
`experiment=skill`, seed 1, overrides empty.

## R-02 The all-greedy table (stage 1)

| Per round | wikipedia | pressman | goliath |
|---|---|---|---|
| Turns | 38.70 ± 0.11 | 37.75 ± 0.16 | 39.72 ± 0.15 |
| Tiles placed (of 56) | 36.65 ± 0.10 | 37.06 ± 0.15 | 37.70 ± 0.14 |
| Hexagons | 0.934 ± 0.009 | 0.952 ± 0.013 | 0.981 ± 0.012 |
| Bridges | 0.717 ± 0.007 | 0.747 ± 0.011 | 0.755 ± 0.011 |
| Two-sided matches | 0.031 ± 0.001 | 0.055 ± 0.003 | 0.034 ± 0.002 |
| Tiles drawn | 22.58 ± 0.11 | 23.48 ± 0.15 | 23.73 ± 0.14 |
| Failed turns | 2.05 ± 0.02 | 0.70 ± 0.02 | 2.01 ± 0.02 |
| Blocked rounds | 27.08% ± 0.36 | 27.61% ± 0.52 | 29.68% ± 0.50 |
| Opener has the top score | 58.01% ± 0.40 | 58.67% ± 0.57 | 52.51% ± 0.55 |
| Opener's points | 143.64 ± 0.47 | 153.57 ± 0.68 | 128.47 ± 0.64 |
| Other player's points | 124.17 ± 0.48 | 133.64 ± 0.72 | 124.28 ± 0.64 |
| Rounds | 15 600 | 7 391 | 8 212 |

**Source:** as R-01; rows `experiment=selfplay`.

## R-03 Which tiles get stuck (stage 1)

Share of the times a tile was held in which it was still in a hand at the end
of the round, all-greedy table.

| Triple | wikipedia | pressman | goliath | Avg points when played (wikipedia) |
|---|---|---|---|---|
| 0-0-0 | 36.0% | 38.2% | 37.4% | 5.65 |
| 1-1-1 | 30.2% | 31.9% | 31.3% | 5.75 |
| 2-2-2 | 22.6% | 23.9% | 25.7% | 8.76 |
| 3-3-3 | 17.8% | 17.9% | 20.3% | 12.32 |
| 4-4-4 | 15.5% | 14.7% | 18.1% | 16.14 |
| 5-5-5 | 13.7% | 13.0% | 15.7% | 20.71 |

Most often stuck (wikipedia): 0-0-0, 1-1-1, 0-2-4 (23.0%), 2-2-2, 0-1-3 (19.7%).
Least often stuck: 4-5-5 (1.3%), 4-4-5 (1.5%), 3-4-4 (1.5%), 3-3-4 (1.6%),
0-5-5 (1.8%).

**Source:** as R-01; rows `selfplay`, metrics `stuck_rate:*` and
`points_when_played:*` (all 56 tiles are in the CSV).

## R-04 Opponents' hands are not random (*ad hoc*)

The counter's predicted value of the next player's turn against what the next
player (greedy) actually scored on it, averaged over the counter's decisions.

| Opponent's hand modelled as | Predicted | Actual |
|---|---|---|
| A random sample of the unseen tiles (counter) | 12.9 | 5.4 |
| The same, first reply of each round only (n = 64 330) | 6.18 | 5.31 |
| A random sample of the tiles not ruled out by their draws (inferrer) | 6.9 | 5.4 |

The prediction formula itself was checked against a brute-force sampled
calculation on the same positions and agreed, for two and for four players, so
the gap is in the hand model, not the arithmetic.

**Source:** *ad hoc*, instrumented builds kept in `archive/instrumented/`
(`calibration_counter.cpp`, `formula_vs_bruteforce.cpp`,
`calibration_inferrer.cpp`). Figures as reported in the session; the runs were
not logged and should be reproduced (F-020).

## R-05 How much to value a point denied

Inferrer vs greedy as `--weight` varies.

| Weight | 0.5 | 1 | 1.5 | 2 | 3 | 5 |
|---|---|---|---|---|---|---|
| Inferrer wins | 56.1% | 57.3% | 58.0% | 58.8% | 59.5% | 59.1% |
| Games | 6 000 | 6 000 | 6 000 | 6 000 | 6 000 | 3 000 |

A separate 6 000-game run at weight 3 gave 59.52% ± 0.63, with the inferrer
leaving the next player no legal move after 38.08% of its placements.

**Source:** the scan is *ad hoc* (instrumented build, not logged; standard
errors about ± 0.65, ± 0.9 for weight 5). The weight-3 run is
`prototype/weight3_inferrer_vs_greedy.txt`.

## R-06 Four players

| Pairing (one hero, three of the field) | Hero wins | Luck alone |
|---|---|---|
| greedy vs random | 33.60% ± 0.61 | 25% |
| counter vs greedy | 29.25% ± 0.59 | 25% |
| inferrer vs greedy | 30.02% ± 0.59 | 25% |
| inferrer vs counter | 25.53% ± 0.56 | 25% |
| planner vs inferrer | 27.79% ± 0.58 | 25% |

6 000 games per pairing. With four players the next player had no legal move
after about 21% of placements, against about 38% with two.

**Source:** first four rows *ad hoc*, `prototype/four_players.txt`. Planner
row: `stage2/planner_vs_inferrer_four_players.csv` and `results.csv`
(players = 4).

## R-07 Triple timing

Change in the hero's round margin, in points, against its normal play, over the
rounds in which it could play the triple but had an alternative. Opponent:
greedy.

**Hero: inferrer** (500 000 rounds)

| Triple | Choice arose | Play at once | Hold back | Stuck with it: normal → held |
|---|---|---|---|---|
| 0-0-0 | 14.7% | +5.91 ± 0.33 | −2.61 ± 0.13 | 34.9% → 40.7% |
| 1-1-1 | 13.8% | +5.15 ± 0.32 | −4.70 ± 0.20 | 26.4% → 37.5% |
| 2-2-2 | 13.1% | +3.33 ± 0.29 | −8.26 ± 0.27 | 16.9% → 36.3% |
| 3-3-3 | 11.7% | +1.62 ± 0.23 | −12.77 ± 0.34 | 8.6% → 37.6% |
| 4-4-4 | 9.5% | +0.81 ± 0.18 | −15.23 ± 0.40 | 4.3% → 38.7% |
| 5-5-5 | 5.7% | +0.45 ± 0.18 | −15.68 ± 0.50 | 3.1% → 38.8% |

Holding back, split by whether the hero also held a tile with two of that
number at the choice point:

| Triple | With a matching double | Without |
|---|---|---|
| 0-0-0 | −3.32 ± 0.16 | −0.79 ± 0.17 |
| 1-1-1 | −6.00 ± 0.25 | −1.95 ± 0.31 |
| 2-2-2 | −10.56 ± 0.34 | −4.02 ± 0.44 |
| 3-3-3 | −16.51 ± 0.44 | −6.46 ± 0.53 |
| 4-4-4 | −20.25 ± 0.53 | −7.32 ± 0.60 |
| 5-5-5 | −22.47 ± 0.70 | −6.29 ± 0.67 |

The split by pool size (at least half full, or under) shows the same signs
throughout; the full table is in the report.

**Hero: planner (flex 5, decay 0.5)** (160 000 rounds)

| Triple | Play at once | Hold back | Stuck with it: normal → held |
|---|---|---|---|
| 0-0-0 | +2.55 ± 0.54 | −5.45 ± 0.34 | 21.9% → 35.2% |
| 1-1-1 | +2.63 ± 0.51 | −6.88 ± 0.42 | 16.7% → 33.2% |
| 2-2-2 | +1.32 ± 0.45 | −9.93 ± 0.52 | 10.9% → 32.5% |
| 3-3-3 | +0.75 ± 0.38 | −11.89 ± 0.61 | 5.6% → 33.1% |
| 4-4-4 | +0.21 ± 0.31 | −13.25 ± 0.71 | 3.4% → 34.1% |
| 5-5-5 | +0.23 ± 0.33 | −14.82 ± 0.88 | 2.9% → 36.7% |

**Source:** inferrer: `prototype/triples_inferrer_500k_rounds.txt` (*ad hoc*,
before logging). Planner: `stage2/triples_planner_160k_rounds.txt`; rows
`experiment=triples`.

## R-08 The race variant

First to empty their hand wins; a blocked game is a draw. 10 000 games per
pairing. "Decided" is the hero's share of the games that were not drawn.

**Draw one tile and pass (the author's rule; the `race` preset)**

| Hero vs field | Hero wins | Draws | Decided |
|---|---|---|---|
| flexible vs random | 38.82% | 26.42% | 52.76% ± 0.58 |
| counter vs random | 39.06% | 35.51% | 60.57% ± 0.61 |
| counter vs flexible | 36.51% | 36.17% | 57.20% ± 0.62 |
| inferrer vs random | 38.62% | 36.66% | 60.97% ± 0.61 |
| inferrer vs flexible | 36.58% | 36.31% | 57.43% ± 0.62 |
| inferrer vs counter | 26.58% | 47.43% | 50.56% ± 0.69 |
| planner vs random | 45.05% | 27.69% | 62.30% ± 0.57 |
| planner vs flexible | 43.85% | 27.07% | 60.13% ± 0.57 |
| planner vs counter | 32.79% | 37.51% | 52.47% ± 0.63 |
| planner vs inferrer | 31.73% | 38.09% | 51.25% ± 0.64 |

All-planner table (10 000 games): drawn 28.80% ± 0.45; opener wins 52.68% ±
0.59 of decided games; 59.45 turns, 36.36 tiles placed and 22.57 drawn per
game. Triples stuck at the end: 0-0-0 23.5%, 1-1-1 21.9%, 2-2-2 21.7%, 3-3-3
20.7%, 4-4-4 20.1%, 5-5-5 16.7%.

Next player left with no legal move: 34.0% of the counter's placements against
33.1% of random's (counter vs random; `results.csv`).

**The two other readings of the draw rule**

| | Play the drawn tile if it fits (`playDrawn=1`) | Draw until one fits (`playDrawn=1;draws=0`) |
|---|---|---|
| counter vs random, decided | 59.48% ± 0.60 | 64.20% ± 0.60 |
| inferrer vs counter, decided (draws) | 51.29% ± 0.67 (44.90%) | 51.05% ± 0.72 (52.05%) |
| planner vs random, decided | 62.53% ± 0.56 | 64.40% ± 0.57 |
| planner vs inferrer, decided | 51.46% ± 0.63 | 48.81% ± 0.66 |
| All-planner: drawn games | 28.19% ± 0.45 | 32.25% ± 0.47 |
| All-planner: opener wins, of decided | 50.80% ± 0.59 | 52.72% ± 0.61 |
| All-planner: turns per game | 47.49 | 39.30 |

**Source:** `race/race_draw_one_and_pass.txt`, `race/race_play_drawn_tile.txt`,
`race/race_draw_until_fits.txt`; rows `rules=race`, `experiment=race`, with
`overrides` naming the draw rule. Planner here used flex 1, decay 0.

## R-09 The flexibility term (stage 2)

**Planner vs inferrer as the two settings vary** (8 000 games each, ± 0.56)

| | flex 2 | flex 5 | flex 10 | flex 15 | flex 25 |
|---|---|---|---|---|---|
| decay 0 | 53.54% | 52.28% | 52.12% | 51.82% | 51.29% |
| decay 0.5 | 53.34% | **53.83%** | 52.63% | 52.48% | 51.38% |
| decay 0.75 | 52.23% | 53.38% | 53.67% | 53.17% | 52.26% |

Chosen: flex 5, decay 0.5 (D-009). The scan picks the best of 15 noisy cells,
so 53.83% is biased upward (AV-007); the robustness runs below are the fairer
estimate.

**The planner (flex 5, decay 0.5) elsewhere**

| Run | Planner wins |
|---|---|
| vs greedy, 10 000 games | 60.71% ± 0.49 (135.64 vs 122.21 points a round) |
| vs inferrer, pressman rules, 8 000 games | 52.79% ± 0.56 |
| vs inferrer, goliath rules, 8 000 games | 53.21% ± 0.56 |
| vs inferrer, weight 3 for both, 8 000 games | 53.11% ± 0.56 |
| vs three inferrers, 6 000 games | 27.79% ± 0.58 (luck 25%) |

Next player left with no legal move: after 37.04% of the planner's placements,
36.00% of greedy's.

**The simple rule (flexible)**

| Run | Flexible wins |
|---|---|
| vs greedy, 10 000 games | 39.36% ± 0.49 |
| vs random, 10 000 games | 52.49% ± 0.50 |

**Source:** `stage2/scan_planner_vs_inferrer_*.txt`, `stage2/planner_vs_greedy.txt`,
`stage2/flexible_vs_*.txt`, `stage2/planner_vs_inferrer_*.csv`; rows with
`planner(flex=…;decay=…)` in the metric.

## R-10 Thinking ahead (stage 3)

Rollout vs planner (flex 5, decay 0.5): the rollout player's margin per round,
in points. Width 6 unless stated. Each deal is played from both seats.

**How far ahead** (12 samples)

| Turns played forward | Margin per round | Has the top score | Deals |
|---|---|---|---|
| 1 | −2.92 ± 0.62 | 48.59% ± 0.40 | 8 000 |
| 2 | +2.61 ± 0.62 | 51.64% ± 0.40 | 8 000 |
| 4 | +5.33 ± 0.65 | 52.72% ± 0.39 | 8 000 |
| 8 | +6.57 ± 0.65 | 53.25% ± 0.39 | 8 000 |
| To the end of the round | +3.27 ± 0.58 | 51.66% ± 0.35 | 10 000 |

**How many deals to imagine**

| Samples | 8 turns ahead | To the end |
|---|---|---|
| 4 | not run | −4.86 ± 0.65 (8 000 deals) |
| 12 | +6.57 ± 0.65 (8 000) | +3.27 ± 0.58 (10 000) |
| 40 | +11.36 ± 0.90 (4 000) | +10.67 ± 0.92 (4 000) |
| 120 | +14.81 ± 1.27 (2 000) | +12.15 ± 1.28 (2 000) |

**Other settings** (12 samples, to the end)

| Run | Margin per round |
|---|---|
| Width 12 vs planner, 5 000 deals | +3.50 ± 0.82 |
| vs inferrer, 6 000 deals | +7.68 ± 0.76 |
| vs greedy, 6 000 deals | +16.53 ± 0.76 |

**Whole games to 400, rollout vs planner**

| Rollout settings | Rollout wins | Points a round |
|---|---|---|
| 12 samples, to the end, 5 000 games | 51.65% ± 0.71 | 128.80 vs 127.42 |
| 40 samples, 8 turns, 4 000 games | 60.62% ± 0.77 | 133.78 vs 121.62 |

Cost: about 20 to 30 ms a round for 40 samples and 8 turns on the development
container, roughly twenty times the planner.

**Source:** `stage3/*.txt`; rows `experiment=rounds` and `experiment=skill`
with `rollout(samples=…;width=…;horizon=…)` in the metric (`horizon=0` is to
the end).

## R-11 The endgame (stage 4)

Two players, from the first decision faced with the pool empty. Each player is
measured against itself except the last row.

| Player (rules) | Rounds reaching an endgame | Tiles in hand at the start | Points given up per endgame | Finds a best move | Unsolved decisions | Rounds |
|---|---|---|---|---|---|---|
| random | 22.77% ± 0.21 | 7.23 | 6.11 ± 0.22 | 67.8% | 0.24% | 40 000 |
| greedy | 23.48% ± 0.21 | 7.38 | 3.65 ± 0.16 | 77.1% | 0.11% | 40 000 |
| planner | 20.99% ± 0.20 | 7.75 | 2.44 ± 0.15 | 86.9% | 0.45% | 40 000 |
| planner (goliath) | 21.57% ± 0.21 | 7.81 | 2.30 ± 0.13 | 85.7% | 0.06% | 40 000 |
| planner (pressman, budget 20 000) | 21.00% ± 0.64 | 9.52 | 3.24 ± 0.58 | 87.2% | 33.95% | 4 000 |
| rollout, playing the planner | 20.83% ± 0.52 | 7.77 | 1.50 ± 0.32 | 93.4% | 0.14% | 6 000 |

In the last row the planner opposite gave up 2.49 ± 0.32 points and found a
best move 84.0% of the time. The mean size of the perfect-play margin at the
start of an endgame was 26 to 35 points.

**Gain from switching to perfect play once the pool is empty**

| Player (rules) | Per round, all rounds | Per round that reaches an endgame |
|---|---|---|
| random | +1.23 ± 0.05 | +5.39 ± 0.22 |
| greedy | +0.76 ± 0.04 | +3.25 ± 0.14 |
| planner | +0.45 ± 0.03 | +2.12 ± 0.14 |
| planner (goliath) | +0.43 ± 0.03 | +2.00 ± 0.12 |
| planner (pressman, budget 20 000) | +1.05 ± 0.15 | +4.99 ± 0.64 |
| rollout, playing the planner | +0.24 ± 0.06 | +1.16 ± 0.28 |

The pressman figures cover only the two thirds of decisions that could be
solved and are biased towards small positions (AV-011, BUG-009).

**Source:** `stage4/endgame_*.txt`; rows `experiment=endgame`.

## R-12 Game design (stage 5)

Each run is the six-pairing ladder (10 000 games per pairing) and the all-greedy
table, under one rule variation, all from seed 1. The default run
`tiles56_wikipedia` reproduces the stage 1 ladder to the last digit (62.59%,
55.81%, 57.00%, 52.95%, 60.71%, 53.74%), so the build matches the one behind
R-01 (AV-004). Win rates are in per cent, ± one standard error.

**Tile set.** "No play" is the share of moves after which the next player has
no legal move, averaged over the twelve seats of the ladder; "triples stuck" is
the mean stuck rate of the six triples; "most stuck" is the tile with the
highest stuck rate.

| Run | greedy/random | counter/greedy | inferrer/greedy | inferrer/counter | planner/greedy | planner/inferrer | no play | hexagons | bridges | blocked | triples stuck | most stuck |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tiles56_wikipedia | 62.59 ± 0.48 | 55.81 ± 0.50 | 57.00 ± 0.50 | 52.95 ± 0.50 | 60.71 ± 0.49 | 53.74 ± 0.50 | 37.42% | 0.934 ± 0.009 | 0.717 ± 0.007 | 27.08 ± 0.36 | 22.6% | 0-0-0 36.0% |
| tiles76_wikipedia | 66.94 ± 0.47 | 54.85 ± 0.50 | 55.93 ± 0.50 | 51.94 ± 0.50 | 60.10 ± 0.49 | 53.73 ± 0.50 | 29.03% | 1.467 ± 0.018 | 0.468 ± 0.007 | 1.30 ± 0.09 | 24.0% | 0-0-0 40.2% |
| tiles56_goliath | 64.59 ± 0.48 | 58.16 ± 0.49 | 60.22 ± 0.49 | 52.99 ± 0.50 | 64.00 ± 0.48 | 53.55 ± 0.50 | 38.32% | 0.962 ± 0.009 | 0.752 ± 0.007 | 29.39 ± 0.36 | 24.8% | 0-0-0 37.6% |
| tiles76_goliath | 68.23 ± 0.47 | 57.48 ± 0.49 | 58.14 ± 0.49 | 52.22 ± 0.50 | 62.08 ± 0.49 | 53.69 ± 0.50 | 31.50% | 1.527 ± 0.018 | 0.487 ± 0.007 | 1.64 ± 0.10 | 29.9% | 0-0-0 43.9% |
| tiles56_pressman | 64.19 ± 0.48 | 58.34 ± 0.49 | 60.65 ± 0.49 | 51.95 ± 0.50 | 63.25 ± 0.48 | 52.91 ± 0.50 | 34.41% | 0.946 ± 0.009 | 0.741 ± 0.008 | 27.36 ± 0.37 | 23.5% | 0-0-0 38.6% |
| tiles76_pressman | 68.17 ± 0.47 | 57.56 ± 0.49 | 58.56 ± 0.49 | 51.18 ± 0.50 | 60.32 ± 0.49 | 50.91 ± 0.50 | 27.69% | 1.697 ± 0.020 | 0.513 ± 0.007 | 1.54 ± 0.10 | 26.9% | 0-0-0 44.8% |

With 76 tiles, blocked rounds almost disappear (27–29% to 1.3–1.6%), hexagons
rise by 57–79%, bridges fall by about a third and the next player has no legal
move after 27.7–31.5% of moves instead of 34.4–38.3%. Greedy's lead over
random grows by 3.6 to 4.4 points under each preset, but the tile-counting
players gain nothing: every other pairing is the same or smaller with 76 tiles,
and planner against inferrer under pressman falls to 50.91 ± 0.50, within two
standard errors of even. The low triples are stuck more often, not less
(0-0-0 at 40–45%).

**Opening.** All four runs use the wikipedia preset with 56 tiles. In
`open_no_bonus` the highest triple still opens, for its value only; in
`open_random` a random player opens with any tile, for its value only (SPEC.md
§3.3); `open_big_bonus` raises the triple bonus from 10 to 25. The gap is the
opener's points per round minus the other player's.

| Run | opener top score | opener pts | other pts | gap | greedy/random | planner/inferrer |
|---|---|---|---|---|---|---|
| tiles56_wikipedia | 58.01 ± 0.40 | 143.6 ± 0.5 | 124.2 ± 0.5 | +19.5 ± 0.7 | 62.59 ± 0.48 | 53.74 ± 0.50 |
| open_no_bonus | 54.50 ± 0.39 | 133.1 ± 0.5 | 124.3 ± 0.5 | +8.8 ± 0.7 | 63.09 ± 0.48 | 53.67 ± 0.50 |
| open_random | 51.69 ± 0.40 | 132.2 ± 0.5 | 129.4 ± 0.5 | +2.8 ± 0.7 | 64.37 ± 0.48 | 53.67 ± 0.50 |
| open_big_bonus | 62.69 ± 0.40 | 157.4 ± 0.5 | 124.2 ± 0.5 | +33.2 ± 0.7 | 61.94 ± 0.49 | 53.80 ± 0.50 |

The default opener's 19.5-point lead per round splits into about 10.7 points
from the bonus (default against `open_no_bonus`), about 6.0 from the rule that
the highest triple opens (`open_no_bonus` against `open_random`) and about 2.8
from moving first (`open_random`), the last worth 1.7 points of top-score rate.
Raising the bonus by 15 adds 13.8 points, consistent with about nine rounds in
ten opening with a triple. The bonus barely touches the ladder: no pairing
moves by more than 0.9 points in `open_no_bonus` or `open_big_bonus`. A random
opener does: counter, inferrer and planner gain 2.3 to 3.0 points over greedy.

**Rule sensitivity.** Each row is the difference from the default run:
ladder win rates, blocked rounds and the opener's top-score rate in percentage
points; the other statistics per round. A pairing marked **\*** moved by more
than three standard errors of the difference, taken as sqrt(se₁² + se₂²); the
runs share their deals, so this overstates the true error and the flag is
conservative. **R** would mark a pairing that changed sides; there is none.

| Run | greedy/random | counter/greedy | inferrer/greedy | inferrer/counter | planner/greedy | planner/inferrer | hexagons | bridges | blocked | opener top | opener pts | other pts | drawn | failed turns | turns |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| blocked_fewest | -0.01 | +0.02 | +0.00 | +0.00 | +0.00 | -0.01 | +0.000 | +0.000 | -0.02 | +0.00 | -0.056 | -0.061 | +0.001 | -0.000 | +0.001 |
| blocked_subtract | +0.20 | +0.07 | +0.59 | +0.04 | +0.43 | -0.06 | -0.001 | -0.001 | -0.02 | +0.06 | -7.470 | -7.585 | -0.004 | -0.003 | -0.006 |
| bridge_0 | -1.72 | +0.40 | +2.20 **\*** | +0.27 | +1.32 | +0.71 | -0.003 | -0.203 | -0.24 | +0.02 | -14.191 | -14.434 | -0.062 | -0.011 | -0.038 |
| bridge_80 | +0.71 | -0.22 | -0.27 | -0.11 | -0.87 | -0.82 | -0.036 | +0.040 | -0.00 | -0.76 | +15.161 | +15.109 | +0.042 | -0.001 | +0.060 |
| draw_penalty_0 | -0.58 | -2.00 | -4.51 **\*** | -2.45 **\*** | -4.50 **\*** | -0.43 | +0.004 | -0.003 | +0.03 | +1.75 | +57.471 | +55.482 | -0.012 | -0.003 | -0.008 |
| draw_penalty_10 | +2.52 **\*** | +3.11 **\*** | +5.95 **\*** | +2.75 **\*** | +7.91 **\*** | +1.36 | +0.004 | +0.000 | +0.17 | -1.48 | -57.370 | -55.507 | +0.057 | -0.001 | +0.064 |
| draws_1 | +1.23 | -0.40 | +1.81 | +0.85 | +1.95 | +0.70 | -0.013 | +0.007 | +1.26 | -1.91 | -42.400 | -38.775 | -0.335 | +7.883 | +7.839 |
| draws_5 | +1.09 | +0.57 | +1.53 | -1.21 | +0.84 | +0.23 | +0.011 | +0.008 | +0.47 | +0.18 | +5.499 | +5.123 | +0.309 | -0.923 | -0.732 |
| draws_unlimited | +1.35 | +2.40 **\*** | +3.79 **\*** | -1.05 | +2.46 **\*** | -0.75 | +0.011 | +0.027 | +0.29 | +0.19 | +8.755 | +8.341 | +0.785 | -1.327 | -1.016 |
| empty_penalty_0 | -0.09 | -0.25 | -0.20 | +0.00 | +0.04 | +0.13 | -0.001 | +0.002 | -0.07 | +0.05 | +3.191 | +3.170 | -0.003 | -0.002 | -0.002 |
| fail_penalty_0 | +0.41 | -0.20 | -0.42 | -0.49 | +0.64 | +0.56 | +0.001 | +0.000 | +0.01 | -0.29 | +6.594 | +7.606 | +0.006 | -0.000 | +0.008 |
| fail_penalty_25 | -0.60 | +0.34 | +1.51 | +0.41 | +1.47 | -0.25 | -0.001 | +0.001 | -0.05 | +0.46 | -9.722 | -11.351 | +0.016 | -0.004 | +0.018 |
| hexagon_0 | -4.86 **\*** | +1.55 | +4.39 **\*** | +0.51 | +3.67 **\*** | +0.94 | -0.363 | +0.039 | -1.50 | -0.29 | -22.477 | -21.871 | -0.271 | -0.047 | -0.197 |
| hexagon_60_70 | -0.07 | +0.04 | +0.06 | +0.02 | +0.06 | +0.05 | +0.000 | +0.000 | +0.02 | +0.04 | -0.257 | -0.204 | +0.005 | +0.001 | +0.004 |
| hexagon_double | +1.73 | -0.68 | -1.02 | -1.09 | -1.14 | -0.79 | +0.003 | +0.000 | +0.09 | -2.04 | +23.317 | +23.597 | -0.009 | +0.003 | -0.000 |
| open_big_bonus | -0.65 | -0.23 | -0.14 | -0.20 | -0.06 | +0.07 | +0.000 | +0.000 | +0.02 | +4.68 | +13.789 | +0.037 | +0.011 | -0.002 | +0.018 |
| open_no_bonus | +0.50 | +0.48 | +0.36 | +0.31 | +0.91 | -0.07 | +0.000 | +0.002 | +0.08 | -3.52 | -10.584 | +0.089 | +0.012 | -0.001 | +0.015 |
| open_random | +1.78 | +2.29 **\*** | +2.96 **\*** | -0.03 | +3.00 **\*** | -0.07 | +0.026 | +0.035 | +2.24 | -6.32 | -11.467 | +5.205 | +0.902 | -0.053 | +0.778 |
| out_bonus_0 | +2.69 **\*** | +0.18 | -0.05 | -0.12 | -0.59 | -0.85 | +0.000 | +0.002 | -0.02 | +2.84 | -9.504 | -8.493 | +0.036 | +0.001 | +0.044 |
| out_bonus_50 | -1.98 | -0.34 | -0.37 | -0.10 | +0.50 | +0.69 | -0.000 | -0.000 | -0.06 | -1.53 | +9.809 | +8.503 | +0.009 | -0.002 | +0.017 |
| target_200 | -3.25 **\*** | -1.47 | -1.56 | -0.93 | -2.01 | -0.70 | +0.004 | -0.010 | -0.11 | -0.07 | -0.342 | +0.271 | -0.072 | -0.016 | -0.070 |
| target_800 | +5.25 **\*** | +2.29 **\*** | +3.80 **\*** | +1.20 | +4.98 **\*** | +1.56 | +0.001 | +0.002 | +0.23 | -0.20 | +0.006 | +0.199 | +0.075 | +0.007 | +0.084 |
| tiles56_goliath | +2.01 | +2.35 **\*** | +3.22 **\*** | +0.05 | +3.29 **\*** | -0.20 | +0.027 | +0.035 | +2.32 | -6.28 | -16.440 | +0.266 | +0.901 | -0.052 | +0.775 |
| tiles56_pressman | +1.60 | +2.53 **\*** | +3.64 **\*** | -0.99 | +2.54 **\*** | -0.83 | +0.012 | +0.024 | +0.28 | +0.08 | +9.314 | +9.203 | +0.788 | -1.330 | -1.020 |
| tiles76_goliath | +5.64 **\*** | +1.68 | +1.14 | -0.72 | +1.37 | -0.05 | +0.593 | -0.229 | -25.44 | -4.70 | +0.706 | +14.944 | -6.881 | -1.320 | -6.802 |
| tiles76_pressman | +5.58 **\*** | +1.76 | +1.56 | -1.76 | -0.39 | -2.83 **\*** | +0.762 | -0.204 | -25.53 | +2.98 | +27.797 | +20.679 | -5.031 | -1.971 | -7.290 |
| tiles76_wikipedia | +4.34 **\*** | -0.96 | -1.08 | -1.01 | -0.61 | -0.01 | +0.533 | -0.249 | -25.78 | +1.78 | +10.534 | +9.372 | -7.241 | -0.830 | -6.670 |
| two_side_40 | +0.28 | +0.02 | -0.18 | -0.21 | -0.16 | +0.07 | +0.002 | -0.003 | +0.09 | -0.12 | +0.945 | +0.934 | +0.006 | +0.002 | +0.003 |

- **No pairing changes sides** under any of the 28 variations (under the fresh
  seed of R-13, inferrer against counter with no draw penalty is 49.94 ± 0.50,
  even rather than reversed), so D-020's
  reversal condition does not fire. Two come close: inferrer against counter
  falls to 50.49 ± 0.50 with no draw penalty (`draw_penalty_0`), and planner
  against inferrer to 50.91 ± 0.50 with 76 tiles under pressman.
- **The draw penalty is the strongest lever on skill.** At 10 points a tile the
  planner beats greedy 68.62 ± 0.46 (default 60.71); at 0 it is 56.21 ± 0.50.
  The tile-counting pairings move with it the same way.
- **Longer games favour the better player,** as they must if skill adds up:
  greedy beats random 59.34 ± 0.49 to 200, 62.59 to 400 and 67.84 ± 0.47 to
  800; planner against greedy 58.70, 60.71 and 65.69.
- **Removing the hexagon bonus** helps random against greedy (57.73 ± 0.49)
  but helps the tile-counting players against greedy (inferrer 61.39 ± 0.49,
  planner 64.38 ± 0.48). A likely reading, not tested: much of greedy's edge
  over random is in taking hexagons, and without them the remaining points
  reward counting.
- **Unlimited drawing** raises the counter, inferrer and planner against greedy
  by 2.4 to 3.8 points; one draw (`draws_1`) moves nothing by more than three
  standard errors.
- **In between:** the bridge bonus (0 or 80), the going-out bonus (0 or 50),
  doubled hexagon bonuses and five draws move pairings by up to 2.7 points;
  `bridge_0` (inferrer against greedy) and `out_bonus_0` (greedy against
  random) each move one pairing just past three standard errors.
- **Negligible:** the blocked-round rule (both alternatives), the empty-pool
  penalty, hexagon bonuses of 60/70, the two-sided bonus, the fail penalty and
  the size of the opening bonus each move no pairing by more than 1.6 points
  and none by three standard errors.
- **The presets differ through two rules only.** Goliath's departures from the
  default (random opener with no bonus, no empty-pool penalty, hexagons 60/70,
  blocked rounds subtracted) give a ladder within 0.3 points of
  `open_random` on every pairing, and its table statistics match too (blocked
  rounds +2.32 against +2.24, tiles drawn +0.901 against +0.902). Pressman's
  (unlimited drawing, two-sided bonus 40, hexagons 60/70, fewest-tiles
  blocked rule) give a ladder within 0.25 points of `draws_unlimited`, and
  failed turns −1.330 against −1.327. The differences between the rule books
  seen in R-01 and R-02 are the opening rule and the draw limit.

The 29 printed reports also carry the stuck rate and points of every tile under
each variation; they are not tabulated here.

**Source:** `results/stage5/<run>.txt` (29 reports; outside `results/reports/`
because `scripts/run_stage5.sh` writes there, D-022) and
`results/stage5_results.csv` (4 731 rows; one run per value of `overrides`,
or of `rules` and `tiles` for the tile-set runs). Run 2026-12-20 with
`scripts/run_stage5.sh 5000`, g++ 13.3, source md5
`6e5ac53e8bb060583e41fb4dc4a0a5d7`. The tables are printed by
`tools/stage5_tables.py` from the per-run CSVs.

## R-13 Stage 5 under a fresh seed

The 29 stage 5 runs of R-12, repeated with seed 100 000 000 instead of 1 to
test the claims R-12 proposed (AV-007). Same command, games and build; only
the seed differs. A first attempt with seed 2 is not evidence: game g is played
from seed + g, so seed 2 shares all but one deal with seed 1 and matched it to
within 0.03 standard errors on every figure (BUG-011). Seed 100 000 000 shares
no deal with seed 1 in any experiment.

**Ladder.** Each cell is the fresh-seed win rate in per cent; in brackets, its
change from seed 1 in standard errors of the difference. Standard errors are
0.46 to 0.50. The two seeds share no deals, so these z's are honest; but the
runs of one seed do share their deals, so a seed's luck shifts all its runs
together (greedy against random is 1 to 2 standard errors higher in most rows
for that reason), and the 174 z's are not independent.

| Run | greedy/random | counter/greedy | inferrer/greedy | inferrer/counter | planner/greedy | planner/inferrer |
|---|---|---|---|---|---|---|
| tiles56_wikipedia | 63.70 (+1.6) | 55.61 (-0.3) | 57.60 (+0.9) | 52.02 (-1.3) | 61.50 (+1.1) | 53.30 (-0.6) |
| blocked_fewest | 63.71 (+1.7) | 55.60 (-0.3) | 57.60 (+0.9) | 51.98 (-1.4) | 61.48 (+1.1) | 53.33 (-0.6) |
| blocked_subtract | 63.98 (+1.7) | 55.79 (-0.1) | 57.83 (+0.3) | 52.03 (-1.4) | 61.76 (+0.9) | 53.42 (-0.4) |
| bridge_0 | 61.90 (+1.5) | 55.57 (-0.9) | 59.15 (-0.1) | 53.17 (-0.1) | 63.09 (+1.5) | 54.66 (+0.3) |
| bridge_80 | 63.87 (+0.8) | 55.16 (-0.6) | 56.76 (+0.0) | 52.36 (-0.7) | 60.02 (+0.3) | 52.47 (-0.6) |
| draw_penalty_0 | 63.15 (+1.7) | 52.90 (-1.3) | 52.87 (+0.5) | 49.94 (-0.8) | 56.66 (+0.6) | 53.50 (+0.3) |
| draw_penalty_10 | 66.04 (+1.4) | 58.52 (-0.6) | 63.91 (+1.4) | 55.55 (-0.2) | 67.73 (-1.3) | 55.43 (+0.5) |
| draws_1 | 64.34 (+0.8) | 55.42 (+0.0) | 59.80 (+1.4) | 53.35 (-0.6) | 63.18 (+0.8) | 53.30 (-1.6) |
| draws_5 | 63.27 (-0.6) | 56.22 (-0.2) | 58.03 (-0.7) | 52.45 (+1.0) | 61.57 (+0.0) | 53.85 (-0.2) |
| draws_unlimited | 63.60 (-0.5) | 57.56 (-0.9) | 59.42 (-2.0) | 52.44 (+0.8) | 62.99 (-0.3) | 53.62 (+0.9) |
| empty_penalty_0 | 63.68 (+1.7) | 55.34 (-0.3) | 57.56 (+1.1) | 51.86 (-1.5) | 61.36 (+0.9) | 53.29 (-0.8) |
| fail_penalty_0 | 63.77 (+1.1) | 55.52 (-0.1) | 57.79 (+1.7) | 52.52 (+0.1) | 61.27 (-0.1) | 53.83 (-0.7) |
| fail_penalty_25 | 63.07 (+1.6) | 56.07 (-0.1) | 58.63 (+0.2) | 52.74 (-0.9) | 62.30 (+0.2) | 53.34 (-0.2) |
| hexagon_0 | 58.27 (+0.8) | 57.12 (-0.3) | 59.89 (-2.2) | 53.33 (-0.2) | 64.29 (-0.1) | 54.41 (-0.4) |
| hexagon_60_70 | 63.77 (+1.8) | 55.62 (-0.3) | 57.67 (+0.9) | 52.04 (-1.3) | 61.59 (+1.2) | 53.37 (-0.6) |
| hexagon_double | 65.29 (+1.4) | 54.77 (-0.5) | 56.33 (+0.5) | 51.16 (-1.0) | 58.92 (-0.9) | 52.86 (-0.1) |
| open_big_bonus | 62.86 (+1.3) | 54.86 (-1.0) | 56.91 (+0.1) | 51.98 (-1.1) | 60.36 (-0.4) | 53.33 (-0.7) |
| open_no_bonus | 64.25 (+1.7) | 55.87 (-0.6) | 57.65 (+0.4) | 52.07 (-1.7) | 62.13 (+0.7) | 53.39 (-0.4) |
| open_random | 63.64 (-1.1) | 58.49 (+0.6) | 59.89 (-0.1) | 52.83 (-0.1) | 64.34 (+0.9) | 53.89 (+0.3) |
| out_bonus_0 | 66.23 (+1.4) | 55.55 (-0.6) | 57.38 (+0.6) | 51.94 (-1.2) | 60.73 (+0.9) | 52.57 (-0.5) |
| out_bonus_50 | 61.67 (+1.5) | 55.13 (-0.5) | 57.64 (+1.4) | 51.93 (-1.3) | 61.89 (+1.0) | 53.77 (-0.9) |
| target_200 | 60.47 (+1.6) | 54.30 (-0.0) | 55.56 (+0.2) | 51.06 (-1.3) | 58.71 (+0.0) | 52.72 (-0.5) |
| target_800 | 68.73 (+1.3) | 58.21 (+0.2) | 60.47 (-0.5) | 53.46 (-1.0) | 65.90 (+0.3) | 55.25 (-0.1) |
| tiles56_goliath | 64.04 (-0.8) | 58.43 (+0.4) | 60.39 (+0.3) | 52.43 (-0.8) | 64.24 (+0.4) | 53.78 (+0.3) |
| tiles56_pressman | 63.77 (-0.6) | 57.63 (-1.0) | 59.23 (-2.0) | 52.54 (+0.8) | 62.56 (-1.0) | 53.57 (+0.9) |
| tiles76_goliath | 68.06 (-0.2) | 56.46 (-1.5) | 58.80 (+1.0) | 51.40 (-1.2) | 61.63 (-0.6) | 53.21 (-0.7) |
| tiles76_pressman | 68.83 (+1.0) | 56.80 (-1.1) | 57.23 (-1.9) | 51.30 (+0.2) | 59.58 (-1.1) | 50.36 (-0.8) |
| tiles76_wikipedia | 66.95 (+0.0) | 54.23 (-0.9) | 55.11 (-1.2) | 51.84 (-0.1) | 59.17 (-1.3) | 53.55 (-0.3) |
| two_side_40 | 64.18 (+1.9) | 55.44 (-0.6) | 58.00 (+1.7) | 51.84 (-1.3) | 61.32 (+1.1) | 53.40 (-0.6) |

The largest change is 2.16 standard errors (`hexagon_0`, inferrer against
greedy). No pairing favours the lower player under the fresh seed except
inferrer against counter with no draw penalty, at 49.94 ± 0.50, which is even
under both seeds (pooled 50.21 ± 0.35). Planner against inferrer with 76 tiles
under pressman is 50.36 ± 0.50 (seed 1: 50.91; pooled 50.63 ± 0.35).

**The figures the proposed claims cite,** seed 1 and the fresh seed:

| Figure | Seed 1 | Seed 100 000 000 |
|---|---|---|
| C-018 opener's lead, default (points a round) | +19.47 ± 0.67 | +20.27 ± 0.67 |
| C-018 … of which the bonus | 10.67 | 10.54 |
| C-018 … of which the highest triple opening | 6.00 | 6.50 |
| C-018 … of which moving first (`open_random`) | 2.80 ± 0.66 | 3.23 ± 0.66 |
| C-018 opener top score, `open_random` | 51.69 ± 0.40 | 51.93 ± 0.40 |
| C-018 opener's lead, `open_no_bonus` | +8.79 ± 0.65 | +9.72 ± 0.66 |
| C-019 blocked rounds with 76 tiles (three presets) | 1.30–1.64% | 1.47–1.73% |
| C-019 hexagons, 76 against 56 tiles | +57% to +79% | +58% to +79% |
| C-019 bridges, 76 against 56 tiles | −31% to −35% | −33% to −35% |
| C-019 greedy/random, change with 76 tiles | +3.63 to +4.34 | +3.25 to +5.06 |
| C-019 counter, inferrer, planner against greedy, change with 76 tiles | −0.61 to −2.92 | −0.83 to −2.98 |
| C-020 largest gap, `open_random` against goliath | 0.29 | 0.50 |
| C-020 largest gap, `draws_unlimited` against pressman | 0.25 | 0.43 |
| C-020 largest move of the five minor settings | 0.59 (`blocked_subtract`) | 0.48 (`two_side_40`) |
| C-021 planner/greedy, draw penalty 0 / 5 / 10 | 56.21 / 60.71 / 68.62 | 56.66 / 61.50 / 67.73 |
| C-021 planner/greedy, target 200 / 400 / 800 | 58.70 / 60.71 / 65.69 | 58.71 / 61.50 / 65.90 |
| C-021 inferrer/counter, no draw penalty | 50.49 ± 0.50 | 49.94 ± 0.50 |

Win rates carry ± 0.46 to 0.50; the splits of the opener's lead are
differences of figures with about ± 0.66 each.

- **No falsification condition of C-018 to C-021 fires** under the fresh seed,
  and C-011's does not either (the 56-tile presets keep every pairing at least
  2.02 points from even).
- **Two statements give ranges the fresh seed falls outside**: greedy's gain
  over random with 76 tiles (C-019 says 3.6 to 4.4; 3.25 to 5.06 here), and
  how closely a single rule reproduces a preset (C-020 says 0.3 points; 0.50
  here). Neither is a falsification condition.
- **With 76 tiles the tile-counting players lose ground** against greedy
  under every preset and both seeds, by 0.6 to 3.0 points; the fall is 2.0 to
  4.3 standard errors in 12 of the 18 cases. C-019 says only that they gain
  nothing.
- **The draw penalty is the largest lever on every tile-counting pairing**
  except planner against inferrer, under both seeds: it gives the largest move
  up and down for counter, inferrer and planner against greedy and for
  inferrer against counter. Planner against inferrer moves most with 76 tiles
  under pressman (down 2.83 and 2.94). Greedy against random moves most
  without the hexagon bonus (down 4.86 and 5.43) and with 76 tiles (up 5.64
  and 5.13), more than with the target (C-021's statement says "the ladder").

**Source:** `results/stage5_seed100000000/<run>.txt` and `.csv` (29 runs) and
`results/stage5_seed100000000_results.csv` (4 731 rows, seed column
100000000). Run 2026-12-20 with `scripts/run_stage5.sh 5000 16 100000000`,
g++ 13.3, source md5 `5cc91bfa9db35ca8da344329fc01f9fc`. Tables and checks
printed by `python3 tools/stage5_seed_check.py`. The overlapping seed 2 run is
kept in `results/stage5_seed2/` as the evidence for BUG-011; it is not
evidence for any claim.
