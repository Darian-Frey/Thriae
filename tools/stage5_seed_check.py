#!/usr/bin/env python3
"""Compare a fresh-seed rerun of stage 5 with the seed 1 run (RESULTS.md R-13).

Reads results/stage5/<run>.csv (seed 1) and results/stage5_seed<S>/<run>.csv
(written by `scripts/run_stage5.sh <games> <jobs> <S>`) and prints, as Markdown:

  1. the fresh-seed ladder of every run, with the change from seed 1 and its
     z, and the largest |z| over all of them;
  2. the figures each of C-011 and C-018 to C-021 cites, under both seeds;
  3. which of those claims' falsification conditions fire on the fresh seed.

A seed must be far from 1 to be fresh: game g is played from seed + g, so seed
2 shares all but one deal with seed 1 (BUG-011). The table experiment adds
0x1000000 to the seed, so a seed also overlaps seed 1 near 1 ± 0x1000000. The
script refuses a seed within a million games of either unless given --allow-near.

The z of a seed-to-seed change uses sqrt(se_1^2 + se_2^2), which is right here
because the two seeds share no deals. Differences between runs of one seed
share their deals and are positively correlated, so the same formula overstates
their error (as in tools/stage5_tables.py).

Usage:  python3 tools/stage5_seed_check.py [seed] [--allow-near]   (default seed 100000000)
"""
import csv
import math
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent / "results"
BASE = "tiles56_wikipedia"
PAIRS = [
    ("greedy_vs_random", "greedy/random"),
    ("counter_vs_greedy", "counter/greedy"),
    ("inferrer_vs_greedy", "inferrer/greedy"),
    ("inferrer_vs_counter", "inferrer/counter"),
    ("planner(flex=5;decay=0.5)_vs_greedy", "planner/greedy"),
    ("planner(flex=5;decay=0.5)_vs_inferrer", "planner/inferrer"),
]
COUNTING = [1, 2, 4]  # counter, inferrer, planner against greedy
MINOR = ["empty_penalty_0", "hexagon_60_70", "two_side_40", "blocked_fewest", "blocked_subtract"]


def load(folder, name):
    rows = {}
    with open(ROOT / folder / f"{name}.csv", newline="") as f:
        for r in csv.DictReader(f):
            rows[(r["experiment"], r["metric"])] = (float(r["value"]), float(r["stderr"]))
    return rows


def win(rows, i):
    return rows[("skill", f"{PAIRS[i][0]}:hero_win_rate")]


def stat(rows, metric):
    return rows[("selfplay", metric)]


def pct(x):
    return f"{x[0] * 100:.2f} ± {x[1] * 100:.2f}"


def lead(rows):
    o, t = stat(rows, "opener_points_per_round"), stat(rows, "other_points_per_round")
    return o[0] - t[0], math.hypot(o[1], t[1])


def widest(X, a, b):
    """The ladder pairing on which runs a and b differ most, in points."""
    return max((((win(X[b], i)[0] - win(X[a], i)[0]) * 100, PAIRS[i][1]) for i in range(6)),
               key=lambda t: abs(t[0]))


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    seed = args[0] if args else "100000000"
    near = min(abs(int(seed) - 1 - k * 0x1000000) for k in (-1, 0, 1)) <= 1_000_000
    if near and "--allow-near" not in sys.argv:
        sys.exit(f"seed {seed} is near seed 1 and shares its deals (BUG-011); pass --allow-near to compare anyway")
    folder = f"stage5_seed{seed}"
    runs = sorted(p.stem for p in (ROOT / folder).glob("*.csv"))
    runs = [BASE] + [n for n in runs if n != BASE]
    S1 = {n: load("stage5", n) for n in runs}
    S2 = {n: load(folder, n) for n in runs}
    fired = []

    print(f"## Ladder under seed {seed}, and the change from seed 1 (z)\n")
    print("| Run | " + " | ".join(l for _, l in PAIRS) + " |")
    print("|---" * 7 + "|")
    top = (0.0, "")
    for n in runs:
        cells = []
        for i in range(6):
            a, b = win(S1[n], i), win(S2[n], i)
            z = (b[0] - a[0]) / math.hypot(a[1], b[1])
            if abs(z) > abs(top[0]):
                top = (z, f"{n}, {PAIRS[i][1]}")
            cells.append(f"{b[0] * 100:.2f} ({z:+.1f})")
        print(f"| {n} | " + " | ".join(cells) + " |")
    ses = [win(S2[n], i)[1] * 100 for n in runs for i in range(6)]
    print(f"\nStandard errors {min(ses):.2f} to {max(ses):.2f}. Largest seed-to-seed |z|: "
          f"{abs(top[0]):.2f} ({top[1]}), of {6 * len(runs)}.\n")

    for lab, X in (("seed 1", S1), (f"seed {seed}", S2)):
        print(f"## {lab}\n")
        print("C-018, opening (lead in points a round; opener top-score rate):")
        for n in (BASE, "open_no_bonus", "open_random", "open_big_bonus"):
            g, ge = lead(X[n])
            print(f"  {n:18s} lead {g:+6.2f} ± {ge:.2f}   top {pct(stat(X[n], 'opener_top_score_rate'))}")
        d, nb, r = lead(X[BASE])[0], lead(X["open_no_bonus"])[0], lead(X["open_random"])[0]
        print(f"  split: bonus {d - nb:.2f}, highest triple opens {nb - r:.2f}, moving first {r:.2f}")

        print("C-019, 76 tiles against 56 (counting players: change in points against greedy):")
        for pr in ("wikipedia", "goliath", "pressman"):
            a, b = X[f"tiles56_{pr}"], X[f"tiles76_{pr}"]
            rel = lambda m: (stat(b, m)[0] / stat(a, m)[0] - 1) * 100
            gr = (win(b, 0)[0] - win(a, 0)[0]) * 100
            cnt = " ".join(f"{(win(b, i)[0] - win(a, i)[0]) * 100:+.2f}" for i in COUNTING)
            print(f"  {pr:9s} blocked {stat(a, 'blocked_round_rate')[0] * 100:.2f} -> "
                  f"{pct(stat(b, 'blocked_round_rate'))}; hexagons {rel('hexagons_per_round'):+.0f}%; "
                  f"bridges {rel('bridges_per_round'):+.0f}%; greedy/random {gr:+.2f}; counting {cnt}")

        print("C-020, two rules (largest ladder gap in points):")
        for a, b in (("open_random", "tiles56_goliath"), ("draws_unlimited", "tiles56_pressman")):
            g = widest(X, a, b)
            print(f"  {a} against {b}: {g[0]:+.2f} ({g[1]})")
        for n in MINOR:
            g = widest(X, BASE, n)
            print(f"  {n} against default: {g[0]:+.2f} ({g[1]})")

        print("C-021, levers (largest move from the default, each pairing):")
        for i in range(6):
            mv = sorted(((win(X[n], i)[0] - win(X[BASE], i)[0]) * 100, n) for n in runs if n != BASE)
            print(f"  {PAIRS[i][1]:16s} down {mv[0][0]:+.2f} {mv[0][1]:18s} up {mv[-1][0]:+.2f} {mv[-1][1]}")
        for n in ("draw_penalty_0", BASE, "draw_penalty_10", "target_200", "target_800"):
            print(f"  planner/greedy {n:18s} {pct(win(X[n], 4))}")
        print(f"  inferrer/counter draw_penalty_0 {pct(win(X['draw_penalty_0'], 3))}\n")

    # Falsification conditions, on the fresh seed (CLAIMS.md).
    X = S2
    for n in ("tiles56_wikipedia", "tiles56_pressman", "tiles56_goliath"):
        for i in range(6):
            if win(X[n], i)[0] - 0.5 < 0.018:
                fired.append(f"C-011 (statement margin): {n} {PAIRS[i][1]} {pct(win(X[n], i))}")
    if lead(X["open_random"])[0] > 5 or stat(X["open_random"], "opener_top_score_rate")[0] > 0.53 \
            or lead(X["open_no_bonus"])[0] > 12:
        fired.append("C-018")
    for pr in ("wikipedia", "goliath", "pressman"):
        a, b = X[f"tiles56_{pr}"], X[f"tiles76_{pr}"]
        if stat(b, "blocked_round_rate")[0] > 0.05:
            fired.append(f"C-019: blocked rounds {pr}")
        for i in COUNTING:
            if (win(b, i)[0] - win(a, i)[0]) / math.hypot(win(a, i)[1], win(b, i)[1]) > 3:
                fired.append(f"C-019: {pr} {PAIRS[i][1]} rises by more than 3 se")

    def z3(a, b):
        return any(abs(win(X[b], i)[0] - win(X[a], i)[0]) / math.hypot(win(X[a], i)[1], win(X[b], i)[1]) > 3
                   for i in range(6))
    if z3("open_random", "tiles56_goliath") or z3("draws_unlimited", "tiles56_pressman"):
        fired.append("C-020: a preset and its single rule differ by more than 3 se")
    for n in MINOR:
        if z3(BASE, n):
            fired.append(f"C-020: {n} moves a pairing by more than 3 se")
    v = lambda n: win(X[n], 4)[0]
    if not (v("draw_penalty_0") < v(BASE) < v("draw_penalty_10")):
        fired.append("C-021: planner/greedy not monotone in the draw penalty")
    if not (v("target_200") < v(BASE) < v("target_800")):
        fired.append("C-021: planner/greedy not monotone in the target")
    for n in runs:
        if not n.startswith("draw_penalty") and n != BASE and abs(v(n) - v(BASE)) > abs(v("draw_penalty_10") - v(BASE)):
            fired.append(f"C-021: {n} moves planner/greedy more than draw_penalty_10")
    print(f"## Falsification conditions that fire under seed {seed}\n")
    print("\n".join(f"- {x}" for x in fired) if fired else "- none")


if __name__ == "__main__":
    main()
