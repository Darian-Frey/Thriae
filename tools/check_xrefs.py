#!/usr/bin/env python3
"""Check the cross-references between the project documents.

Every ID of the form F-NNN, C-NNN, D-NNN, AV-NNN, BUG-NNN, IMP-NNN or R-NN that
is mentioned anywhere in the Markdown documents must be defined by a heading
in its home document. That is an error if it fails.

Links that go one way only (A's entry mentions B, but B's entry does not
mention A) are listed as notes, not errors: the documentation standard asks
for both directions, but a mention in passing does not always deserve a reply.

Usage:  python3 tools/check_xrefs.py [--quiet]
Exit status is 1 if any referenced ID is undefined, otherwise 0.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
HOME = {
    "F": "FEATURES.md",
    "C": "CLAIMS.md",
    "D": "DECISIONS.md",
    "AV": "ATTACK_VECTORS.md",
    "BUG": "BUGS.md",
    "IMP": "IMPROVEMENTS.md",
    "R": "RESULTS.md",
}
ID = re.compile(r"(?<![A-Za-z0-9-])(BUG|IMP|AV|F|C|D|R)-(\d{2,3})(?![0-9])")
HEADING = re.compile(r"^#{2,3}\s+(BUG|IMP|AV|F|C|D|R)-(\d{2,3})\b")


def main() -> int:
    quiet = "--quiet" in sys.argv
    docs = sorted(p for p in ROOT.glob("*.md"))
    defined = {}   # id -> file
    mentions = {}  # id -> set of ids mentioned inside that entry
    used = {}      # id -> set of files that mention it
    for path in docs:
        current = None
        for line in path.read_text(encoding="utf-8").splitlines():
            h = HEADING.match(line)
            if h:
                current = f"{h.group(1)}-{h.group(2)}"
                if HOME[h.group(1)] == path.name:
                    if current in defined:
                        print(f"error: {current} is defined twice")
                        return 1
                    defined[current] = path.name
                    mentions[current] = set()
                else:
                    current = None
            elif line.startswith("## ") or line.startswith("# "):
                current = None
            for m in ID.finditer(line):
                ref = f"{m.group(1)}-{m.group(2)}"
                used.setdefault(ref, set()).add(path.name)
                if current and ref != current:
                    mentions[current].add(ref)

    missing = sorted(r for r in used if r not in defined)
    for ref in missing:
        print(f"error: {ref} is referenced in {', '.join(sorted(used[ref]))} but not defined")

    one_way = []
    for a, refs in sorted(mentions.items()):
        for b in sorted(refs):
            if b in mentions and a not in mentions[b] and not a.startswith("R-") and not b.startswith("R-"):
                one_way.append((a, b))
    if not quiet:
        for a, b in one_way:
            print(f"note: {a} mentions {b}, but {b} does not mention {a}")
    counts = ", ".join(
        f"{sum(1 for d in defined if d.split('-')[0] == k)} {k}" for k in HOME
    )
    print(f"{len(defined)} entries defined ({counts}); {len(missing)} undefined; "
          f"{len(one_way)} one-way links")
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
