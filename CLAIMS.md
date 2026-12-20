# Claims

Empirical and mathematical assertions made by this study, with falsification
conditions.

Status vocabulary: Proposed | Supported | Refuted | Withdrawn.

## Scope

Claims about the game of Triominoes as modelled in SPEC.md, established by
simulation with the players defined there. Unless a claim says otherwise it is
about two players, the `wikipedia` rule preset and games to 400. That was the
simulator's default when these claims were made; the default is now `pressman`
(D-024), which does not change any claim. Every claim
about "skill" is relative to this project's computer players, not to human
play and not to optimal play. Figures and their sources are in RESULTS.md
(sections R-01 to R-12); "± x" is one standard error.

No claim here has yet had an adversarial review; the **Authors** lines say so.
An independent re-implementation of the rules is the strongest test available
and has not been done (AV-002).

## Claims

### C-001 Skill stacks: each player on the ladder beats the one below
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-006, F-007, F-008, F-009, F-011, D-004, AV-002, AV-007, R-01, R-09, R-10, AV-014, R-12, C-021, R-13

**Statement.** In two-player games to 400: greedy beats random 62.6% ± 0.5;
counter beats greedy 55.8% ± 0.5; inferrer beats greedy 57.0% ± 0.5 and counter
53.0% ± 0.5; planner beats greedy 60.7% ± 0.5 and inferrer 53.8% ± 0.6; rollout
(40 samples, 8 turns) beats planner 60.6% ± 0.8.

**Falsification conditions.** A rerun with fresh seeds, or an independent
implementation of the same rules and players, in which any of these pairings
is within two standard errors of 50% or favours the lower player.

**Current evidence.** R-01, R-09, R-10. Same ordering under the pressman and
goliath presets for the pairings run there (C-011). The stage 5 default run
reproduces the first six figures exactly (R-12). Outside this claim's scope,
under 28 rule variations no pairing favours the lower player, but two are
within two standard errors of 50%: inferrer against counter with no draw
penalty (50.49 ± 0.50) and planner against inferrer with 76 tiles under
pressman (50.91 ± 0.50).

**Fresh-seed evidence (R-13, 2026-12-20).** Under seed 100 000 000 the stage 5
default run gives 63.70, 55.61, 57.60, 52.02, 61.50 and 53.30 for the first six
pairings, each at least four standard errors from 50% and favouring the higher
player, so the falsification condition does not fire for them. Outside the
claim's scope, inferrer against counter with no draw penalty is 49.94 ± 0.50
(even, as under seed 1). The rollout pairing was not rerun.

**Reversal conditions.** Refuted if the falsification condition fires for any
pairing; that pairing would be struck from the statement.

### C-002 An opponent's hand is far from a random sample of the unseen tiles
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-007, F-020, D-007, AV-006, AV-009, R-04

**Statement.** Modelling the next player's hand as a uniform random subset of
the unseen tiles over-predicts the value of their reply by more than a factor
of two (12.9 points predicted, 5.4 scored). Removing the tiles their earlier
failures to play rule out brings the prediction to 6.9.

**Falsification conditions.** A logged, reproducible calibration run (F-020) in
which the random-hand prediction is within 20% of the realised reply.

**Current evidence.** R-04. Ad hoc: instrumented builds, figures not logged.
The inferrer's 53.0% over the counter (R-01) is independent, logged support.

**Reversal conditions.** Move to Proposed if F-020 cannot reproduce the gap;
Refuted if the falsification condition fires.

### C-003 One-move look-ahead cannot engineer a forced draw
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-007, F-008, AV-008, R-01, R-08, R-09

**Statement.** The next player is left with no legal move after 35% to 38% of
placements whoever made them. The counter, inferrer and planner, which all
value blocking, raise that rate by about one percentage point or less over
greedy or random. Their advantage comes from denying points, not from forcing
draws.

**Falsification conditions.** Any player built from public information only
that leaves the next player without a move at least 5 percentage points more
often than greedy does against the same opponent.

**Current evidence.** R-01 (37.4% to 38.1%), R-09 (planner 37.0% vs greedy
36.0%), R-08 (race: counter 34.0% vs random 33.1%). Not measured for the
rollout player beyond the 35% to 36% in its game runs.

**Reversal conditions.** Refuted if the falsification condition fires.

### C-004 Defence is undervalued by a one-for-one weighting
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-007, D-008, AV-007, AV-009, R-05

**Statement.** For the inferrer against greedy, valuing a point denied at about
three times a point scored wins more games than valuing it equally (59.5%
against 57.3%), and the gain stops by a weight of five.

**Falsification conditions.** A logged scan of `--weight` in which weight 3
does not beat weight 1 by at least two standard errors.

**Current evidence.** R-05. The scan is ad hoc; the single logged weight-3 run
(59.52% ± 0.63 against 57.00% ± 0.50 at weight 1) is consistent with it.

**Reversal conditions.** Refuted if the falsification condition fires. A
possible explanation, untested, is that a one-turn model misses the later cost
to the opponent of a poor turn.

### C-005 Holding a triple back loses points, for every triple
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-012, D-021, AV-008, R-07, C-007, C-017

**Statement.** Against a greedy opponent, a player that keeps a playable triple
until nothing else is legal loses between 2.6 points a round (0-0-0) and 15.7
(5-5-5) relative to its normal play, in the rounds where the choice arises. The
loss is larger, not smaller, when the player also holds a tile with two of the
same number. Playing the triple at the first chance is never worse than normal
play.

**Falsification conditions.** Any triple for which the hold-back policy shows a
gain of at least two standard errors, for the inferrer or the planner, against
greedy or a stronger opponent.

**Current evidence.** R-07, inferrer over 500 000 rounds and planner over
160 000.

**Reversal conditions.** Refuted for a triple if the falsification condition
fires for it. Scope note: "hold back" is one blunt policy; a targeted hold for
a specific blocking moment is untested, and so is any opponent other than
greedy (ROADMAP Phase 7).

### C-006 Hand flexibility helps only as a weighed term
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-008, D-009, AV-007, R-09, C-007

**Statement.** Adding to the inferrer a term for how many of its own remaining
tiles will still fit gains about 3 percentage points of win rate against the
inferrer (52.8% to 53.8% across four conditions). A rule that simply plays the
tile with the fewest places to go loses to greedy (39.4%).

**Falsification conditions.** A rerun with fresh seeds at the chosen settings
(flex 5, decay 0.5) in which the planner's win rate against the inferrer is
below 51.5%.

**Current evidence.** R-09. The headline 53.8% is the best of a 15-cell scan
and is biased upward; the three robustness runs (52.8%, 53.2%, 53.1%) are not.

**Reversal conditions.** Refuted if the falsification condition fires.

### C-007 Flexibility explains about half of the triple effect
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-008, F-012, C-005, C-006, R-07, D-009, D-021

**Statement.** Forcing 0-0-0 out at the first chance gains the inferrer 5.9
points a round and the planner 2.6; for 1-1-1 the figures are 5.2 and 2.6. The
planner, which values keeping tiles playable, already captures roughly half of
what the rule "play a triple at once" offers.

**Falsification conditions.** A rerun in which the planner's gain from forcing
out 0-0-0 or 1-1-1 is not lower than the inferrer's by at least two standard
errors.

**Current evidence.** R-07.

**Reversal conditions.** Refuted if the falsification condition fires.

### C-008 Looking ahead: depth has a sweet spot and samples matter most
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-009, D-010, D-011, AV-003, AV-004, R-10, IMP-005

**Statement.** For the rollout player against the planner: (a) looking one turn
ahead loses (−2.9 points a round); (b) the gain begins at two turns; (c) at
12, 40 and 120 samples, eight turns ahead beats playing to the end of the
round; (d) raising the samples from 12 to 120 more than doubles the gain, to
+14.8 ± 1.3 points a round, and the gain had not levelled off at 120.

**Falsification conditions.** A rerun with fresh seeds in which (a) the
one-turn margin is positive by two standard errors, or (c) is reversed at two
of the three sample sizes, or (d) 120 samples is not better than 12 by two
standard errors.

**Current evidence.** R-10. Part (c) rests on differences of 0.7 to 3.3 points
with standard errors of about 0.9 to 1.8 on the difference, so it is the
weakest part.

**Reversal conditions.** Refuted in the part whose condition fires.
Consequence if it stands: +14.8 points a round over the planner is a floor on
the skill ceiling, not the ceiling.

### C-009 Opening is an advantage, and it comes with the opening rule
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-011, F-017, D-005, R-02, R-12, C-018, R-13, D-025

**Statement.** With the highest triple opening for a bonus, the opener has the
top round score 58.0% ± 0.4 of the time and averages 143.6 points to 124.2
(all-greedy table). With a random player opening for no bonus the figures are
52.5% ± 0.6 and 128.5 to 124.3.

**Falsification conditions.** A rerun in which the opener's top-score rate
under the wikipedia preset is below 55%, or under the goliath preset is above
55%.

**Current evidence.** R-02, R-12. Stage 5 reproduces the wikipedia figures
exactly; the goliath opening rule alone (`open_random`) gives 51.69% ± 0.40 and
132.2 to 129.4. The split between bonus, choice of opener and moving first is
C-018.

**Amendment (2026-12-20, D-025).** None to the
statement; the falsification condition did not fire. C-018 carries the new
finding.

**Fresh-seed evidence (R-13, 2026-12-20).** Under seed 100 000 000 the opener
has the top score 58.43% ± 0.40 under the wikipedia preset and 51.93% ± 0.40
with the goliath opening rule; the falsification condition does not fire.

**Reversal conditions.** Refuted if the falsification condition fires.

### C-010 The endgame is small; the game is decided before it
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-010, F-013, D-012, AV-005, AV-011, BUG-009, R-11

**Statement.** Under the wikipedia and goliath presets, 21% to 23% of
two-player rounds reach a decision with the pool empty, with 7 to 8 tiles in
the two hands. Perfect play from there is worth between +0.24 and +1.23 points
a round to the players tested, and they rank against perfect play in the same
order as against each other (random 6.1 points lost per endgame, greedy 3.7,
planner 2.4, rollout 1.5).

**Falsification conditions.** A rerun in which perfect endgame play gains the
planner more than 1.5 points a round under either preset, or in which the
ranking by points lost differs from the ladder.

**Current evidence.** R-11; the solver is checked against plain minimax and
against its own promise in the self-test.

**Reversal conditions.** Refuted if the falsification condition fires. The
claim excludes the pressman preset, where a third of decisions could not be
solved, and the race variant, which the solver does not cover.

### C-011 The findings hold under three rule books
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-003, D-005, AV-001, BUG-008, R-01, R-02, R-09, R-11, C-001, D-016, R-12, C-019, C-020, D-024, R-13, D-025

**Statement.** With the 56-tile set, the ladder pairings run under all three
presets (greedy/random, counter/greedy, inferrer/greedy, inferrer/counter,
planner/inferrer) favour the same player under each, by at least 1.8
percentage points, and the gaps to greedy are 1 to 4 points larger under
pressman and goliath than under wikipedia, because of their draw limit and
opening rule (C-020). *(Amended 2026-12-20, D-025; the statement before read:
"The ladder pairings run under all three presets … favour the same player
under each, by at least 1.8 percentage points, and the gaps to greedy are
slightly larger under pressman and goliath than under wikipedia.")*

**Falsification conditions.** A rule preset faithful to a published rule book
under which any of those pairings reverses by two standard errors.

**Current evidence.** R-01, R-09. Caveat: the `wikipedia` preset is not fully
faithful to Wikipedia (BUG-008), and the pressman draw rule needs checking
against a physical rulebook (AV-001).

**Reversal conditions.** Refuted if the falsification condition fires. Stage 5
tests this far more widely (29 rule variations).

**Stage 5 evidence (R-12).** The falsification condition did not fire: with 56
tiles every pairing favours the same player under all three presets, by at
least 1.95 points (inferrer against counter under pressman), and no pairing
changes sides under any of the 28 variations. Two qualifications. With the
76-tile set, planner against inferrer under pressman is 50.91 ± 0.50, below
the 1.8-point margin in the statement. And the larger gaps under pressman and
goliath come from one rule each, the draw limit and the opening rule (C-020).

**Amendment (proposed 2026-12-20, adopted 2026-12-20 with "1 to 4 points",
D-025).** Restrict the statement to the 56-tile set, and replace "the gaps to
greedy are slightly larger under pressman and goliath" with the range and
cause above. Status unchanged.

**Fresh-seed evidence (R-13, 2026-12-20).** Under seed 100 000 000 every 56-tile
pairing under the three presets favours the same player by at least 2.02 points
(inferrer against counter under wikipedia). With 76 tiles under pressman,
planner against inferrer is 50.36 ± 0.50 (pooled with seed 1, 50.63 ± 0.35),
which supports restricting the statement to the 56-tile set as proposed. The
proposed "2 to 4 points" does not hold: the gaps of counter, inferrer and
planner to greedy are larger under pressman and goliath than under wikipedia
by 2.35 to 3.64 points under seed 1 but 1.06 to 2.82 under the fresh seed
(planner under pressman the smallest). The amendment was adopted with "1 to
4 points".

### C-012 The low triples are the tiles most often left in hand
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-011, C-014, R-03

**Statement.** At an all-greedy table 0-0-0, 1-1-1 and 2-2-2 are among the four
most often stuck tiles of the 56 (36.0%, 30.2% and 22.6% of the times held),
and stuck rates fall steadily from 0-0-0 to 5-5-5 (13.7%) under all three
presets.

**Falsification conditions.** A rerun in which a triple's stuck rate is not
monotonically decreasing in its number, by two standard errors, or in which
0-0-0 is not the most-stuck tile.

**Current evidence.** R-03. The decline with the number is expected for two
reasons the data cannot separate: the highest triple held opens the round, and
greedy plays high-value tiles first.

**Reversal conditions.** Refuted if the falsification condition fires.

### C-013 In the race variant, draws are common and tending your own hand beats blocking
**Status:** Supported
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-014, D-013, AV-012, R-08, IMP-008

**Statement.** Under the author's race rules (draw one tile and pass): (a)
between 26% and 47% of games are drawn, depending on the players; (b) the
planner is the strongest player tested, winning 62.3% of decided games against
random and 51% to 52% against the counter and the inferrer; (c) players that
value blocking draw about 9 percentage points more of their games against the
same opponent than players that do not; (d) the six triples are stuck at similar rates (16.7% to
23.5%), unlike in the points game; (e) the inferrer has no measurable edge over
the counter (50.6% ± 0.7).

**Falsification conditions.** A rerun with fresh seeds in which the planner's
share of decided games against random is below 58%, or the drawn share of
planner-against-planner games is outside 24% to 34%.

**Current evidence.** R-08, including the two other readings of the draw rule,
which give the same pattern.

**Reversal conditions.** Refuted in the part contradicted. The planner's race
settings (flex 1, decay 0) were never tuned, and the race has no rollout or
exact-endgame result.

### C-014 A triple fits against only five tiles
**Status:** Supported
**Domain:** Mathematical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-001, D-001, D-002, SPEC.md §2, C-012

**Statement.** In the 56-tile set, storing each tile as a ≤ b ≤ c read
clockwise gives every real tile exactly once; 20 of the 76 possible tiles (the
mirror images of those with three different numbers) are absent. A triple
n-n-n can be placed only against an edge showing n twice, and exactly five
other tiles (n-n-x, x ≠ n) have such an edge, each on one side.

**Falsification conditions.** A counter-example by enumeration.

**Current evidence.** By construction; the self-test checks the counts 56 and
76.

**Reversal conditions.** Refuted by a counter-example.

### C-015 Skill still counts with four players, but the edges shrink
**Status:** Proposed
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-011, F-019, AV-009, R-06

**Statement.** With four players, one greedy player among three random wins
33.6% (luck 25%); a counter among three greedy 29.3%; an inferrer among three
greedy 30.0%; a planner among three inferrers 27.8%. An inferrer among three
counters has no measurable edge (25.5% ± 0.6).

**Falsification conditions.** A logged rerun in which any of the first four
figures is within two standard errors of 25%.

**Current evidence.** R-06. Proposed, not Supported, because four of the five
figures are from an early ad hoc run and the counter family models only the
next player.

**Reversal conditions.** Move to Supported when rerun and logged (ROADMAP
Phase 6, planned in D-027); Refuted if the falsification condition fires.

### C-016 The game has had no published statistical analysis
**Status:** Proposed
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18; no Crucible review yet)
**Related:** F-021, D-015, D-023, ROADMAP Phase 8

**Statement.** There is no published academic analysis of strategy or
statistics for the triangular tile game Triominoes. Published work on
"triominoes" concerns three-square polyominoes (for example Triomineering).

**Falsification conditions.** Any paper, thesis or technical report analysing
the tile game's strategy or statistics.

**Current evidence.** Web searches in English, Dutch and German on 2026-12-09
and 2026-12-18 found two hobby projects (a Java implementation,
github.com/AgileBitFlipper/triominos, and a blog post with a greedy player,
statox.fr/posts/2021/01/triomino/) and no study. No scholarly index was
searched.

**Reversal conditions.** Refuted by one counter-example. Must be re-checked
with a scholarly index before the article makes this statement (Phase 8).

### C-018 The opener's advantage is the bonus and the choice of opener, hardly moving first
**Status:** Supported
**Domain:** Empirical
**Authors:** Claude (2026-12-20, stage 5); Shane Hartley (adjudicated 2026-12-20, D-025)
**Related:** C-009, F-017, R-12, R-13, D-025

**Statement.** Under the wikipedia preset with 56 tiles, the opener leads the
other player by 19.5 ± 0.7 points a round (all-greedy table). About 10.7 of
those points are the opening bonus, about 6.0 come from the highest triple
being the one to open, and about 2.8 ± 0.7 from moving first. With a random
opener and no bonus, the opener has the top round score 51.69% ± 0.40 of the
time, against 58.01% ± 0.40 under the default rule.

**Falsification conditions.** A rerun with fresh seeds in which, with a random
opener and no bonus, the opener's lead is above 5 points a round or the
opener's top-score rate is above 53%; or in which removing the bonus alone
(`open_no_bonus`) leaves a lead above 12 points.

**Current evidence.** R-12, runs `tiles56_wikipedia`, `open_no_bonus`,
`open_random`, `open_big_bonus`, from seed 1; R-13, the same runs from seed
100 000 000.

**Fresh-seed evidence (R-13, 2026-12-20).** Under seed 100 000 000 the lead is
20.27 ± 0.67: bonus 10.54, highest triple opening 6.50, moving first
3.23 ± 0.66; the opener's top-score rate with a random opener and no bonus is
51.93% ± 0.40, and the lead in `open_no_bonus` 9.72. No falsification
condition fires. No amendment. Supported on both seeds (D-025).

**Reversal conditions.** Refuted if the falsification condition fires.

### C-019 The 76-tile set removes blocked rounds but not the need to count
**Status:** Supported
**Domain:** Empirical
**Authors:** Claude (2026-12-20, stage 5); Shane Hartley (adjudicated 2026-12-20, D-025)
**Related:** F-004, F-017, R-12, C-011, R-13, D-025

**Statement.** Under each of the three presets, replacing the 56-tile set with
the 76-tile set cuts blocked rounds from 27–29% to under 2%, increases hexagons
by more than half and cuts bridges by about a third. Greedy's lead over random
grows by 3 to 5 points, but every tile-counting player's lead over greedy
shrinks, by 0.6 to 3.0 points. *(Amended 2026-12-20, D-025; the last sentence
before read: "Greedy's lead over random grows by 3.6 to 4.4 points, but no
tile-counting player's lead over greedy grows by more than half a point.")*

**Falsification conditions.** A rerun in which, with 76 tiles, blocked rounds
exceed 5% under any preset, or counter, inferrer or planner against greedy
rises by more than three standard errors over its 56-tile figure, or any of
them is higher with 76 tiles than with 56 under the same preset by more than
two standard errors of the difference.

**Current evidence.** R-12, the six `tiles56_*` and `tiles76_*` runs (seed 1);
R-13, the same runs (seed 100 000 000).

**Fresh-seed evidence (R-13, 2026-12-20).** Under seed 100 000 000 blocked rounds
with 76 tiles are 1.47–1.73%, hexagons rise by 58–79% and bridges fall by
33–35%; no falsification condition fires. Two parts of the statement need
changing. Greedy's gain over random is 3.25 to 5.06 points, outside the stated
3.6 to 4.4. And the tile-counting players do not merely fail to gain: under
every preset and both seeds counter, inferrer and planner each lose 0.6 to 3.0
points against greedy with 76 tiles, by 2.0 to 4.3 standard errors in 12 of
the 18 cases.

**Amendment (proposed and adopted 2026-12-20, D-025).** The last sentence of
the statement and the last falsification condition, as above. The condition
was proposed as "any of them rises with 76 tiles"; it was given a two-standard-
error margin when adopted, because the smallest observed fall (0.61 points)
is about one standard error and noise alone could make one cell rise.

**Reversal conditions.** Refuted if the falsification condition fires.

### C-020 The three rule books differ in play through two rules only
**Status:** Supported
**Domain:** Empirical
**Authors:** Claude (2026-12-20, stage 5); Shane Hartley (adjudicated 2026-12-20, D-025)
**Related:** C-011, D-005, F-003, R-01, R-12, D-024, R-13, D-025

**Statement.** Of the settings that distinguish the goliath and pressman
presets from the default, only the opening rule (goliath) and the unlimited
draw (pressman) change the ladder. Changing either alone reproduces the
preset's ladder to within 0.5 points on all six pairings; every other
distinguishing setting, changed alone, moves no pairing by more than 0.6
points. *(Amended 2026-12-20, D-025: "0.3 points" became "0.5 points".)*

**Falsification conditions.** A rerun in which `open_random` and the goliath
preset, or `draws_unlimited` and the pressman preset, differ by more than three
standard errors on any ladder pairing, or in which `empty_penalty_0`,
`hexagon_60_70`, `two_side_40`, `blocked_fewest` or `blocked_subtract` moves a
pairing by more than three standard errors.

**Current evidence.** R-12 (seed 1), R-13 (seed 100 000 000). The table statistics agree as well (blocked rounds,
tiles drawn, failed turns). Interactions between the minor settings were not
tested separately; they could cancel.

**Fresh-seed evidence (R-13, 2026-12-20).** Under seed 100 000 000 the opening
rule alone matches the goliath ladder to within 0.50 points and unlimited
drawing the pressman ladder to within 0.43; the five minor settings move no
pairing by more than 0.48 (`two_side_40`). None is near three standard errors,
so no falsification condition fires, but the stated 0.3 points is exceeded.
Tiles drawn per round match as well (+0.653 against +0.651; +0.502 against
+0.513).

**Amendment (proposed and adopted 2026-12-20, D-025).** "to within 0.3 points"
became "to within 0.5 points".

**Reversal conditions.** Refuted if the falsification condition fires.

### C-021 The draw penalty and the game length set the size of the skill edge
**Status:** Supported
**Domain:** Empirical
**Authors:** Claude (2026-12-20, stage 5); Shane Hartley (adjudicated 2026-12-20, D-025)
**Related:** C-001, F-017, F-018, R-12, R-13, D-025

**Statement.** Of the 28 rule variations tried, the draw penalty moves counter,
inferrer and planner against greedy, and inferrer against counter, further
than any other, in both directions; after it the target score moves planner
against greedy most. Planner against greedy is 56.21% ± 0.50 with no
draw penalty, 60.71% ± 0.49 at the default 5 points and 68.62% ± 0.46 at 10;
58.70% to 200 and 65.69% ± 0.47 to 800. Inferrer against counter is
indistinguishable from even with no draw penalty (50.49% ± 0.50). *(Amended
2026-12-20, D-025; the first sentence before read: "Of the 28 rule variations
tried, the draw penalty and the target score move the ladder most.")*

**Falsification conditions.** A rerun with fresh seeds in which planner against
greedy is not monotone in the draw penalty (0, 5, 10) or in the target (200,
400, 800), or in which any other single variation in R-12 moves planner
against greedy by more than the draw penalty at 10 does.

**Current evidence.** R-12, runs `draw_penalty_0`, `draw_penalty_10`,
`target_200`, `target_800` and the default, from seed 1; R-13, the same runs
from seed 100 000 000. Bears on stage 6 (F-018).

**Fresh-seed evidence (R-13, 2026-12-20).** Under seed 100 000 000 planner
against greedy is 56.66, 61.50 and 67.73 at draw penalties 0, 5 and 10, and
58.71, 61.50 and 65.90 to 200, 400 and 800: monotone in both. No other
variation moves it as far as the draw penalty at 10 does; inferrer against
counter with no draw penalty is 49.94 ± 0.50. No falsification condition
fires. But "move the ladder most" is too broad: under both seeds greedy
against random moves most without the hexagon bonus (down 4.86 and 5.43) or
with 76 tiles, and planner against inferrer moves most with 76 tiles under
pressman. What holds under both seeds is that the draw penalty gives the
largest move, up and down, of counter, inferrer and planner against greedy and
of inferrer against counter.

**Amendment (proposed and adopted 2026-12-20, D-025).** The first sentence of
the statement, as above. The wording proposed first ("moves the tile-counting
pairings most") was narrowed when adopted: planner against inferrer moves
most with 76 tiles under pressman, so the four pairings the draw penalty does
move most are named.

**Reversal conditions.** Refuted if the falsification condition fires.

## Withdrawn / refuted claims

### C-017 A low triple is a nearly free blocker worth holding
**Status:** Refuted
**Domain:** Empirical
**Authors:** Shane Hartley, Claude (2026-12-18)
**Related:** C-005, D-021, R-07

**Statement.** Because 0-0-0 and 1-1-1 cost almost nothing if left in hand,
holding them back as a late blocking move is good play, and a triple with its
matching doubles in hand is strongest when held.

**Falsification conditions.** The hold-back policy losing points for the low
triples.

**Current evidence.** Advanced in discussion before any test. R-07 shows
holding 0-0-0 costs 2.6 points a round and more with a matching double.

**Reversal conditions.** Would be reopened only by the targeted-hold test noted
under C-005.
