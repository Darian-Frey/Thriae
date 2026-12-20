> **Status:** Active
> **Provenance:** Shane Hartley (direction, play experience, race-variant rules); Claude (simulator, experiments, analysis, documentation — chat session 2026-12-18)
> **Last reviewed:** 2026-12-20
> **Why this status:** Stages 1–5 of an eight-stage plan have been run; the stage 5 claims await the author's review. Handed off to Claude Code on 2026-12-18.

# Thriae

A simulation study of Triominoes, the triangular tile game, aimed at a short
article of computational game analysis, *Luck and Skill in Triominoes* (D-023). One C++17 program plays the game under
several published rule sets, pits seven computer players of increasing skill
against each other on identical deals, and logs every figure with its seed and
standard error. As far as a non-exhaustive search could tell, the game has had
no published statistical analysis (C-016).

The project is named after the Thriae, three prophetic nymphs of Parnassus
associated with divination by pebbles drawn from an urn (D-019). This is an
independent study. It is not affiliated with Pressman or Goliath, who publish
the game as Tri-Ominos and Triominos.

## Quick Start

```bash
mkdir -p build
g++ -O2 -ffp-contract=off -std=c++17 -pthread -o build/triominoes_sim src/triominoes_sim.cpp
build/triominoes_sim --selftest
build/triominoes_sim --exp ladder --games 1500 --out none
```

The last command should print these four win rates first (see BUILD.md for the
full regression check):

```
greedy   wins  62.48%      counter  wins  55.72%
inferrer wins  57.48%      inferrer wins  53.77%
```

Re-run stage 5 and print its tables (results are in RESULTS.md R-12):

```bash
scripts/run_stage5.sh          # about 70 core-minutes at the default size
python3 tools/stage5_tables.py
```

## Build requirements

- A C++17 compiler (developed with g++ on Linux) and POSIX threads.
- A POSIX shell with `xargs` and `nproc` for `scripts/run_stage5.sh`.
- No libraries beyond the standard library.

Details and troubleshooting are in [BUILD.md](BUILD.md).

## Project structure

```
src/triominoes_sim.cpp     The whole simulator: engine, players, experiments, self-test
scripts/run_stage5.sh      Batch of 29 rule-variation runs for stage 5
results/results.csv        Every logged figure from stages 1–4 (append-only)
results/reports/           Text reports of the runs, by stage
results/stage5/            Stage 5 reports and per-run CSVs
results/stage5_results.csv The stage 5 CSVs merged
archive/instrumented/      One-off instrumented builds behind two ad hoc findings
tools/check_xrefs.py       Checks that every ID referenced in the documents is defined
tools/stage5_tables.py     Prints the RESULTS.md R-12 tables from the stage 5 CSVs
*.md                       Project documents (see below)
```

## What has been found so far

Full tables are in [RESULTS.md](RESULTS.md); the assertions and what would
refute them are in [CLAIMS.md](CLAIMS.md).

- Skill matters and stacks: each player on the ladder beats the one below it (C-001).
- Thinking several turns ahead is worth more than any rule of thumb (C-008).
- Opponents' hands are far from a random sample of the unseen tiles (C-002).
- Holding a triple back loses points for every triple (C-005).
- The endgame is small; the game is decided in the middle (C-010).
- The findings hold under three different rule books (C-011), which differ in
  play through their opening rule and draw limit only (C-020, proposed).
- The draw penalty and the game length set how much skill counts (C-021,
  proposed).

## Documentation

- [CLAUDE.md](CLAUDE.md) — handoff for AI development sessions; read this first
- [Features](FEATURES.md) — what the simulator does
- [Claims](CLAIMS.md) — what the study asserts, with falsification conditions
- [Results](RESULTS.md) — result tables with their sources (project extension, D-017)
- [Roadmap](ROADMAP.md) — the eight stages and their status
- [Architecture](ARCHITECTURE.md) — how the simulator is put together
- [Decisions](DECISIONS.md) — why it is the way it is
- [Specification](SPEC.md) — board model, rules, players, statistics, file formats
- [Attack vectors](ATTACK_VECTORS.md) — how the study could be wrong
- [Bugs](BUGS.md) and [Improvements](IMPROVEMENTS.md)
- [Build instructions](BUILD.md)
- [Changelog](CHANGELOG.md)

The documents follow the Development Documentation Standard, revision
2026-05-21 (github.com/Darian-Frey/project-scaffold).

## License

Not yet chosen; see D-018. Until a licence is added, all rights are reserved by
the author.
