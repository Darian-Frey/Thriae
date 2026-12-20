# CLAUDE.md

Handoff for AI development sessions. Current state, not history: rewrite this
file when the state changes. Last rewritten 2026-12-20, after stage 5 was
run, rerun on a fresh seed and adjudicated (D-025), the simulator was sped up
and threaded, the default rules changed (D-024) and the licence was chosen.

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
  the self-test passes. Changed twice since the chat session, both on
  2026-12-20: to make `pressman` the default (D-024; md5
  `5cc91bfa9db35ca8da344329fc01f9fc`, the build behind R-12 and R-13), and a
  speed-up of about 1.7 times that changes no figure (ARCHITECTURE.md,
  Performance). No preset changed; `--rules wikipedia` reproduces every
  earlier figure.
  - Engine, rule presets (`pressman` default, `wikipedia`, `goliath`, `race`),
    56- and 76-tile sets: complete.
  - Players random, greedy, counter, inferrer, flexible, planner, rollout:
    complete.
  - Exact two-player endgame solver: complete for points rules; unusable in
    practice under `pressman` (BUG-009).
  - Experiments `ladder`, `selfplay`, `all`, `duel`, `rounds`, `triples`,
    `endgame`, and the race ladder: complete.
- `scripts/run_stage5.sh [games] [jobs] [seed]` — complete; run at 5 000
  games per seating on 2026-12-20 (16 cores, about 6 minutes) under seed 1 and
  again under seed 100 000 000. A seed other than 1 writes to
  `results/stage5_seed<seed>/`.
- `results/results.csv` — 958 rows, stages 1 to 4. Append-only.
- `results/reports/` — the printed reports behind RESULTS.md, stages 1 to 4.
- `results/stage5/` — the 29 stage 5 reports and per-run CSVs;
  `results/stage5_results.csv` — the same 4 731 rows merged. Treat both as
  append-only like `results.csv`.
- `results/stage5_seed100000000/` and `results/stage5_seed100000000_results.csv`
  — the fresh-seed rerun behind R-13. `results/stage5_seed2/` and its merged
  CSV — a rerun under seed 2 that shares almost every deal with seed 1, kept
  as the evidence for BUG-011 and not evidence for any claim. All append-only.
- `tools/stage5_tables.py` — prints the RESULTS.md R-12 tables from
  `results/stage5/*.csv`. `tools/stage5_seed_check.py [seed]` — prints the
  R-13 comparison and checks the stage 5 claims' falsification conditions.
- `archive/instrumented/` — three one-off builds of older versions behind
  R-04. They do not match the current source; do not build on them.
- `tools/check_xrefs.py` — works; reports 0 undefined IDs.
- Documents — written 2026-12-18, stage 5 added 2026-12-20. CLAIMS.md has 18
  Supported claims, two Proposed (C-015, C-016) and one Refuted; none has had
  an adversarial review. The stage 5 claims were adjudicated on 2026-12-20
  (D-025).
- `LICENSE` — MIT, the whole repository (D-018).
- Git: on `main`, pushed to the public repository
  github.com/Darian-Frey/Thriae. The local folder is `thriae` (D-019).
- Not present: a Makefile (IMP-002).

## Active task

**Stage 5 is finished: analysed (R-12), confirmed on a fresh seed (R-13) and
its claims adjudicated (D-025). Next: stage 6, luck against skill.**

1. Stage 6 (F-018, ROADMAP Phase 6), planned in D-027: games-to-be-sure from
   win rates (`tools/stage6_series.py`), a new `--exp luck` that counts which
   deals skill decides and which the deal decides, and three to six players.
   `pressman` primary; planner against greedy is the headline. The "evening"
   (three games to 400, two players) is an assumption the author may correct.
   Next step: build `--exp luck`; its win rates must equal R-12's under seed 1.
2. Any fresh-seed run must use a seed far from 1 and from 1 ± 0x1000000, such
   as 100 000 000: nearby seeds share almost every deal, and the seeding stays
   as it is (BUG-011, D-026).
3. D-011's reversal condition has partly fired now that `ladder` and `duel`
   are threaded (IMP-003); the author decides whether to revisit it.

Stage 5 findings, briefly: no ladder pairing changes sides under any of the
28 variations under either seed (inferrer against counter with no draw penalty
is even), so D-020's reversal condition did not fire. The presets differ in play
through the opening rule (goliath) and the draw limit (pressman) only. The
draw penalty moves the tile-counting pairings most. The 76-tile set almost
removes blocked rounds and shrinks the tile-counting players' edge over
greedy. The opener's lead is mostly the bonus and the
highest-triple rule; moving first is worth about 3 points a round.

**Sanity check for any rerun of stage 5:** at 5 000 games per seating the run
`tiles56_wikipedia` uses the same command and seed as the stage 1 ladder, so
its six win rates must be 62.59%, 55.81%, 57.00%, 52.95%, 60.71% and 53.74%
(R-01; confirmed again by the stage 5 run on 2026-12-20). If they are not,
stop and log it: the build differs (AV-004).

## Questions waiting for the author

Do not guess these; ask, and record the answers in DECISIONS.md.

Answered 2026-12-20: his set is Tri-Ominos and `pressman` is the default
(D-005, D-024); the race variant opens as usual and a player who cannot place
draws one tile and the turn ends (D-013); the licence is MIT (D-018); the
stage 5 claims as amended (D-025); BUG-010 fixed, BUG-011 left (D-026).

- Does his own table follow the Pressman book on the opening, the draw limit,
  the empty-pool penalty and blocked rounds? The opening rule and the draw
  limit are the two that move the ladder (C-020); a difference there would
  call for a house-rules preset (D-024's reversal condition).
- BUG-008: rename the `wikipedia` preset, or add a faithful one under a new
  name, or leave it?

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
build/triominoes_sim --selftest                                    # ~13 s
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
- **Review before committing.** Never commit or push until the author has
  reviewed the change. Show what changed and wait for his approval before
  committing, and again before pushing; an earlier approval does not carry
  over to a new change. The repository is public, so a push publishes at once.

## Pitfalls

See ATTACK_VECTORS.md for the canonical list. The ones most likely to bite:

- `--seed 2` is not a fresh run: game g uses seed + g, so nearby seeds share
  almost every deal (BUG-011). Use a seed such as 100000000.
- The default is `pressman` since 2026-12-20 (D-024). Almost every logged
  result is under `wikipedia`: pass `--rules wikipedia` to reproduce one.
- The `wikipedia` preset is not faithful to Wikipedia (BUG-008). Do not "fix"
  it in place.
- `--exp endgame` under `pressman`, which is now the default, does not finish
  at the default budget (BUG-009). Pass `--rules wikipedia`.
- `ladder`, `duel` and the ladder half of `all` use every core by default
  (`--threads N` to limit; results do not depend on it). `selfplay` and the
  race are single-threaded; `rounds`, `triples` and `endgame` use exactly two
  threads. When running many processes at once, as the stage 5 script does,
  pass `--threads 1`. Parallelise the rest by running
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
- Change the licence, or rename the binary, the source file or the presets.
- Start stages 6 to 8 before stage 5 is analysed (D-020).
- Publish anything (including pushing to the public repository), or contact
  anyone about the study.
