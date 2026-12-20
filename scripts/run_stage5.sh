#!/bin/sh
# Stage 5 of the Triominoes study: game-design tests (ROADMAP Phase 5, F-017).
#
#   scripts/run_stage5.sh [games] [jobs]
#
#   games  games per seating in every run (default 5000)
#   jobs   runs to execute at once (default: number of CPU cores)
#
# Run from anywhere; paths are relative to the repository root. Every run writes
# a text report and a CSV into results/stage5/, and at the end the CSVs are
# merged into results/stage5_results.csv (same format as results/results.csv).
# Each run is single-threaded, so `jobs` cores are used.
#
# Each run is the full ladder (six head-to-heads) plus the all-greedy table,
# under one rule variation. Roughly 2.5 minutes per run per core at 5000 games.
#
# Every variation is relative to the wikipedia preset, the default when stage 5
# was run (2026-12-20). Since D-024 the default is pressman, so each run starts
# from --rules wikipedia; the tile-set runs override it with their own --rules.
set -e
cd "$(dirname "$0")/.."
GAMES=${1:-5000}
JOBS=${2:-$(nproc)}
OUT=results/stage5
BIN=build/triominoes_sim
export GAMES OUT BIN

mkdir -p build "$OUT"
g++ -O2 -ffp-contract=off -std=c++17 -pthread -o "$BIN" src/triominoes_sim.cpp
"$BIN" --selftest

# One run per line: a name, then the options for that run.
xargs -P "$JOBS" -L 1 sh -c \
  'echo "start $0"; "$BIN" --exp all --games "$GAMES" --out "$OUT/$0.csv" --rules wikipedia "$@" > "$OUT/$0.txt" && echo "done  $0"' <<'RUNS'
tiles56_wikipedia   --rules wikipedia --tiles 56
tiles76_wikipedia   --rules wikipedia --tiles 76
tiles56_goliath     --rules goliath --tiles 56
tiles76_goliath     --rules goliath --tiles 76
tiles56_pressman    --rules pressman --tiles 56
tiles76_pressman    --rules pressman --tiles 76
open_no_bonus       --set openBonus=0 --set zeroExtra=0
open_random         --set opening=random
open_big_bonus      --set openBonus=25
draws_1             --set draws=1
draws_5             --set draws=5
draws_unlimited     --set draws=0
draw_penalty_0      --set drawPenalty=0
draw_penalty_10     --set drawPenalty=10
fail_penalty_0      --set failPenalty=0
fail_penalty_25     --set failPenalty=25
empty_penalty_0     --set emptyPenalty=0
bridge_0            --set bridge=0
bridge_80           --set bridge=80
two_side_40         --set twoSide=40
hexagon_0           --set hex1=0 --set hex2=0 --set hex3=0
hexagon_60_70       --set hex2=60 --set hex3=70
hexagon_double      --set hex1=100 --set hex2=200 --set hex3=300
out_bonus_0         --set out=0
out_bonus_50        --set out=50
blocked_fewest      --set blocked=fewest
blocked_subtract    --set blocked=subtract
target_200          --set target=200
target_800          --set target=800
RUNS

# Merge every CSV into one, keeping a single header line.
first=1
: > results/stage5_results.csv
for f in "$OUT"/*.csv; do
  if [ "$first" = 1 ]; then cat "$f" >> results/stage5_results.csv; first=0
  else tail -n +2 "$f" >> results/stage5_results.csv; fi
done
echo "All runs finished. Results are in results/stage5_results.csv ($(wc -l < results/stage5_results.csv) lines)."
