#!/usr/bin/env python3
"""Print the stage 5 tables behind RESULTS.md R-12 from the per-run CSVs.

Reads results/stage5/<run>.csv (written by scripts/run_stage5.sh) and prints,
as Markdown:

  1. the tile-set table: 56 against 76 tiles under each preset;
  2. the opening table: the default against the three opening variations;
  3. the rule-sensitivity table: each variation's six ladder win rates and its
     main table statistics, as differences from the default run
     (tiles56_wikipedia), with any ladder pairing that moves by more than three
     standard errors, or changes sides, flagged.

The standard error of a difference is sqrt(se_a^2 + se_b^2). The runs share
their seeds and so their deals, which makes the two figures positively
correlated, so this overstates the true error and the flag is conservative.

Usage:  python3 tools/stage5_tables.py [--flags-only]
"""
import csv
import math
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
DIR = ROOT / "results" / "stage5"
BASE = "tiles56_wikipedia"

PAIRS = [
    ("greedy_vs_random", "greedy/random"),
    ("counter_vs_greedy", "counter/greedy"),
    ("inferrer_vs_greedy", "inferrer/greedy"),
    ("inferrer_vs_counter", "inferrer/counter"),
    ("planner(flex=5;decay=0.5)_vs_greedy", "planner/greedy"),
    ("planner(flex=5;decay=0.5)_vs_inferrer", "planner/inferrer"),
]
TABLE = [
    ("hexagons_per_round", "hexagons", 1, "{:.3f}"),
    ("bridges_per_round", "bridges", 1, "{:.3f}"),
    ("blocked_round_rate", "blocked", 100, "{:.2f}%"),
    ("opener_top_score_rate", "opener top", 100, "{:.2f}%"),
    ("opener_points_per_round", "opener pts", 1, "{:.1f}"),
    ("other_points_per_round", "other pts", 1, "{:.1f}"),
    ("tiles_drawn_per_round", "drawn", 1, "{:.2f}"),
    ("failed_turns_per_round", "failed turns", 1, "{:.3f}"),
    ("turns_per_round", "turns", 1, "{:.2f}"),
]


def load(name):
    rows = {}
    with open(DIR / f"{name}.csv", newline="") as f:
        for r in csv.DictReader(f):
            key = r["metric"] if r["experiment"] in ("skill", "selfplay") else None
            if key:
                rows[(r["experiment"], key)] = (float(r["value"]), float(r["stderr"]), int(r["n"]))
    return rows


def win(rows, pair):
    return rows[("skill", f"{pair}:hero_win_rate")]


def stat(rows, metric):
    return rows[("selfplay", metric)]


def noplay(rows):
    """Mean of the "next player has no play" rate over all twelve seats of the ladder."""
    vals = [v for (e, m), (v, s, n) in rows.items() if e == "skill" and m.endswith("_move")]
    return sum(vals) / len(vals)


def stuck(rows):
    """Mean stuck rate over the six triples, and the highest stuck rate of any tile."""
    trip = [rows[("selfplay", f"stuck_rate:{d}-{d}-{d}")][0] for d in range(6)]
    allv = [(v, m.split(":")[1]) for (e, m), (v, s, n) in rows.items() if m.startswith("stuck_rate:")]
    top = max(allv)
    return sum(trip) / 6, top


def pct(v, s):
    return f"{100 * v:.2f} ± {100 * s:.2f}"


def runs():
    return sorted(p.stem for p in DIR.glob("*.csv"))


def tile_table(data):
    print("### Tile set\n")
    head = ["Run"] + [n for _, n in PAIRS] + ["no play", "hexagons", "bridges", "blocked",
                                              "triples stuck", "most stuck"]
    print("| " + " | ".join(head) + " |")
    print("|" + "---|" * len(head))
    for preset in ("wikipedia", "goliath", "pressman"):
        for t in (56, 76):
            name = f"tiles{t}_{preset}"
            r = data[name]
            cells = [name] + [pct(*win(r, p)[:2]) for p, _ in PAIRS]
            cells.append(f"{100 * noplay(r):.2f}%")
            for m in ("hexagons_per_round", "bridges_per_round"):
                v, s, _ = stat(r, m)
                cells.append(f"{v:.3f} ± {s:.3f}")
            v, s, _ = stat(r, "blocked_round_rate")
            cells.append(pct(v, s))
            mean, (tv, tn) = stuck(r)
            cells.append(f"{100 * mean:.1f}%")
            cells.append(f"{tn} {100 * tv:.1f}%")
            print("| " + " | ".join(cells) + " |")
    print()


def opening_table(data):
    print("### Opening\n")
    head = ["Run", "opener top score", "opener pts", "other pts", "gap", "greedy/random",
            "planner/inferrer"]
    print("| " + " | ".join(head) + " |")
    print("|" + "---|" * len(head))
    for name in (BASE, "open_no_bonus", "open_random", "open_big_bonus"):
        r = data[name]
        top = stat(r, "opener_top_score_rate")
        o = stat(r, "opener_points_per_round")
        x = stat(r, "other_points_per_round")
        gap = o[0] - x[0]
        gse = math.hypot(o[1], x[1])
        cells = [name, pct(*top[:2]), f"{o[0]:.1f} ± {o[1]:.1f}", f"{x[0]:.1f} ± {x[1]:.1f}",
                 f"{gap:+.1f} ± {gse:.1f}", pct(*win(r, PAIRS[0][0])[:2]),
                 pct(*win(r, PAIRS[5][0])[:2])]
        print("| " + " | ".join(cells) + " |")
    print()


def sensitivity_table(data, flags_only):
    base = data[BASE]
    print("### Rule sensitivity (differences from the default run)\n")
    head = ["Run"] + [n for _, n in PAIRS] + [n for _, n, _, _ in TABLE]
    if not flags_only:
        print("| " + " | ".join(head) + " |")
        print("|" + "---|" * len(head))
    flags = []
    for name in runs():
        if name == BASE:
            continue
        r = data[name]
        cells = [name]
        for p, label in PAIRS:
            v, s, _ = win(r, p)
            bv, bs, _ = win(base, p)
            d = v - bv
            se = math.hypot(s, bs)
            z = d / se
            mark = ""
            if (v - 0.5) * (bv - 0.5) < 0:
                mark = " **R**"
                flags.append((name, label, "reverses", v, s, bv, z))
            elif abs(z) > 3:
                mark = " **\\***"
                flags.append((name, label, "moves", v, s, bv, z))
            cells.append(f"{100 * d:+.2f}{mark}")
        for m, label, scale, fmt in TABLE:
            v = stat(r, m)[0] * scale
            bv = stat(base, m)[0] * scale
            cells.append(("{:+.3f}" if scale == 1 else "{:+.2f}").format(v - bv))
        if not flags_only:
            print("| " + " | ".join(cells) + " |")
    print()
    print("Flagged pairings (|difference| > 3 combined standard errors, or a change of side):\n")
    for name, label, kind, v, s, bv, z in flags:
        print(f"- {name}: {label} {kind}: {pct(v, s)} against {100 * bv:.2f} (z = {z:+.1f})")
    if not flags:
        print("- none")
    print()


def main():
    flags_only = "--flags-only" in sys.argv
    data = {n: load(n) for n in runs()}
    if not flags_only:
        tile_table(data)
        opening_table(data)
    sensitivity_table(data, flags_only)


if __name__ == "__main__":
    main()
