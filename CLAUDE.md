# CLAUDE.md

Handoff for AI development sessions. Current state, not history: rewrite this
file when the state changes. Last rewritten 2026-12-20, after the stage 5 run
and analysis.

## Project

Thriae (D-019) is a simulation study of Triominoes, the triangular tile game,
by Shane Hartley, heading for a short article of computational game analysis,
*Luck and Skill in Triominoes* (D-015, D-023). The binary keeps the name
`triominoes_sim`. One C++17
program plays the game under several rule sets, pits seven computer players
against each other on identical deals, and logs every figure with its
standard error. Stages 1 to 5 of an eight-stage plan are done; the claims
stage 5 proposed are waiting for the author.

## Current state

- `src/triominoes_sim.cpp` — the whole simulator, about 2 100 lines. Works;
  the self-test passes. Unchanged since the last chat-session build
  (md5 `6e5ac53e8bb060583e41fb4dc4a0a5d7`).
  - Engine, rule presets (`wikipedia` default, `pressman`, `goliath`, `race`),
    56- and 76-tile sets: complete.
  - Players random, greedy, counter, inferrer, flexible, planner, rollout:
    complete.
  - Exact two-player endgame solver: complete for points rules; unusable in
    practice under `pressman` (BUG-009).
  - Experiments `ladder`, `selfplay`, `all`, `duel`, `rounds`, `triples`,
    `endgame`, and the race ladder: complete.
- `scripts/run_stage5.sh` — complete; run at 5 000 games per seating on
  2026-12-20 (16 cores, about 6 minutes).
- `results/results.csv` — 958 rows, stages 1 to 4. Append-only.
- `results/reports/` — the printed reports behind RESULTS.md, stages 1 to 4.
- `results/stage5/` — the 29 stage 5 reports and per-run CSVs;
  `results/stage5_results.csv` — the same 4 731 rows merged. Treat both as
  append-only like `results.csv`.
- `tools/stage5_tables.py` — prints the RESULTS.md R-12 tables from
  `results/stage5/*.csv`.
- `archive/instrumented/` — three one-off builds of older versions behind
  R-04. They do not match the current source; do not build on them.
- `tools/check_xrefs.py` — works; reports 0 undefined IDs.
- Documents — written 2026-12-18, stage 5 added 2026-12-20. CLAIMS.md has 14
  Supported claims, six Proposed (C-015, C-016, and C-018 to C-021 from
  stage 5) and one Refuted; none has had an adversarial review.
- Not present: `LICENSE` (D-018, the author's choice), a Makefile (IMP-002),
  version control history (everything so far was built in one chat session).

## Active task

**Stage 5 is analysed (R-12); waiting for the author.**

1. The author adjudicates C-018 to C-021 (Proposed) and the proposed amendment
   to C-011's statement. Record each decision in DECISIONS.md. The new claims
   rest on seed 1 only, so a fresh-seed rerun of the runs they cite
   (`--seed` other than 1) is the evidence they need for Supported (AV-007).
2. BUG-010 (report header text) is open; the author decides whether to fix it.
3. Then stage 6, luck against skill (F-018, ROADMAP Phase 6). Do not start it
   before step 1 (D-020).

Stage 5 findings, briefly: no ladder pairing changes sides under any of the
28 variations, so no DECISIONS entry was needed. The presets differ in play
through the opening rule (goliath) and the draw limit (pressman) only. The
draw penalty and the target move the skill edge most. The 76-tile set
almost removes blocked rounds. The opener's lead is mostly the bonus and the
highest-triple rule; moving first is worth about 3 points a round.

**Sanity check for any rerun of stage 5:** at 5 000 games per seating the run
`tiles56_wikipedia` uses the same command and seed as the stage 1 ladder, so
its six win rates must be 62.59%, 55.81%, 57.00%, 52.95%, 60.71% and 53.74%
(R-01; confirmed again by the stage 5 run on 2026-12-20). If they are not,
stop and log it: the build differs (AV-004).

## Questions waiting for the author

Do not guess these; ask, and record the answers in DECISIONS.md.

- His set is Tri-Ominos, the Pressman name (D-005, answered 2026-12-20).
  Still open: should the default preset become `pressman`, and does his table
  follow the Pressman book on the opening, draw limit, empty-pool penalty and
  blocked rounds? This also decides how to resolve BUG-008.
- The race variant starts as usual (D-013, answered 2026-12-20). Still open:
  confirm that a player who cannot place draws one tile and the turn passes,
  as recorded in BUG-005, given his new wording "pick up a new one until there
  are no tiles left".
- Licence (D-018).

## Invariants

- **Players use public information only.** Everything a player may know is in
  its `View`. The exact endgame may read both hands only with two players and
  an empty pool (AV-006).
- **The deal never depends on the players.** `dealRng` is for the shuffle, the
  random opener and settlement ties only.
- **Look-ahead leaves the board exactly as found**, frontier order included.
- **`simulate()` and `playRound()` implement the same turn rules.** Change
  both or neither; the self-test compares them (AV-003).
- **Results are deterministic.** The regression figures in BUILD.md must match
  to the last digit unless the change is meant to alter play, in which case
  replace them in the same commit and say why in CHANGELOG.md.
- **A rule preset's meaning is frozen once results are logged under its
  name.** Add a new preset or use `--set`; never edit one in place (BUG-004,
  BUG-008).
- **`results/results.csv` is append-only.** Never edit or delete rows; if rows
  are wrong, log a BUGS.md entry and add corrected rows.

## Build & test

```bash
mkdir -p build
g++ -O2 -ffp-contract=off -std=c++17 -pthread -o build/triominoes_sim src/triominoes_sim.cpp
build/triominoes_sim --selftest                                    # ~22 s
build/triominoes_sim --exp ladder --games 1500 --out none | grep wins   # compare with BUILD.md
python3 tools/check_xrefs.py
```

Use exactly that compiler line. No `-march=native`, `-O3` or `-ffast-math`
(D-006).

## Conventions

- **Documentation standard:** the Development Documentation Standard,
  revision 2026-05-21 (github.com/Darian-Frey/project-scaffold). Stable
  append-only IDs: F- features, C- claims, D- decisions, AV- attack vectors,
  BUG-, IMP-, and this project's R- results sections (D-017).
- **Maintenance Rule 8 applies: log when found, do not silently act.** A bug
  or an improvement noticed while doing something else goes into BUGS.md or
  IMPROVEMENTS.md, and the author decides. BUG-006, BUG-008 and BUG-009 are
  open on purpose.
- **Docs are part of the commit.** A change that makes a document wrong and
  does not update it is incomplete.
- **Every figure carries a standard error and a source.** New tables go in
  RESULTS.md with the report file and CSV rows named; mark anything unlogged
  as ad hoc.
- **Tuned settings need a fresh-seed confirmation** before their figure is
  quoted (AV-007).
- **Always pass `--out`** (IMP-011). Save the printed report of any run that
  feeds RESULTS.md under `results/reports/<stage>/`.
- **Language:** British English, ISO 8601 dates, plain words. Call the work
  computational game analysis, not game theory (D-015). Say "the next player
  has no legal move", not jargon.
- **Code style:** as in the source — C++17, four-space indent, lines to about
  110 columns, comments that say why, no dependencies.
- **Commits:** reference the IDs touched; explain the reason, not just the
  change.

## Pitfalls

See ATTACK_VECTORS.md for the canonical list. The ones most likely to bite:

- The default preset is named `wikipedia` but is not faithful to Wikipedia
  (BUG-008). Do not "fix" it in place.
- `--exp endgame --rules pressman` does not finish at the default budget
  (BUG-009).
- `--exp all`, `ladder`, `duel` and the race are single-threaded; `rounds`,
  `triples` and `endgame` use exactly two threads. Parallelise by running
  several processes, as the stage 5 script does.
- Planner and rollout settings are globals, so a scan must be one process per
  setting (IMP-010).
- `--games` counts games per seating: `--games 5000` with two players is
  10 000 games. `--rounds` counts deals: each is played from every seat.
- Four findings rest on runs that were never logged (R-04, R-05, part of
  R-06, the inferrer half of R-07). Their reports are kept, but they cannot be
  regenerated from the CSV.
- Cross-references are checked for existence by `tools/check_xrefs.py`, not
  for sense, and many links are one-way. Treat them as possibly stale.
- The rule books were read from online copies on 2026-12-18. SPEC.md §3.6
  lists where the presets depart from them and what is still uncertain.

## Out of scope

Do not do these without asking the author:

- Change a rule preset, the default rules, or any default player setting.
- Change anything that alters play for existing seeds, including "harmless"
  refactors of random-number use (IMP-007) or floating-point expressions.
- Split the source file or add a build system (IMP-001, IMP-002).
- Edit or prune `results/results.csv`, or delete reports.
- Change the status of a claim. Propose it; the author adjudicates, and the
  change gets a DECISIONS entry.
- Choose the licence, or rename the binary, the source file or the presets.
- Start stages 6 to 8 before stage 5 is analysed (D-020).
- Publish anything, or contact anyone about the study.
