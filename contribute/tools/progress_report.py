"""Render native component coverage from the public function map and triage."""
from collections import defaultdict
import json

from engine_backlog import (GROUPS, MAP, ROOT, TRIAGE, classify, load_triage,
                            read_map, validate_evidence)

LUA_RUNTIME = "Lua runtime"
TABLE = ("| Part | Matched functions | Matched mapped bytes |\n"
         "| --- | ---: | ---: |\n")


def ratio(done, total):
    return f"{done:,} / {total:,} ({done / total:.2%})" if total else "—"


def measure(rows):
    matched = [row for row in rows if row["status"] == "matching"]
    return (ratio(len(matched), len(rows)),
            ratio(sum(int(row["size"]) for row in matched),
                  sum(int(row["size"]) for row in rows)))


def table_row(label, rows):
    functions, size = measure(rows)
    return f"| {label} | {functions} | {size} |\n"


def render(rows, evidence, triage):
    groups = defaultdict(list)
    for address, row in rows.items():
        if row["object"].startswith("lua/"):
            group = LUA_RUNTIME
        else:
            note = evidence["functions"].get(row["address"], {})
            group = classify(address, row, note, triage)[0]
        groups[group].append(row)

    summary = (TABLE + "| Lua game scripts (upstream round trip) | "
               "106,607 / 106,607 (100%) | — |\n"
               + table_row("Native engine", list(rows.values()))
               + table_row("↳ Mapped Lua runtime", groups[LUA_RUNTIME]))
    report = """# Decompilation progress

This breakdown tracks byte-for-byte matching on the [supported Windows build](docs/binary-versions.md).
The Lua game-script result covers 9,955 chunks from the upstream verification.
Native counts come from [the function map](engine/functions.csv).

""" + summary + """
## Provisional coverage by engine area

Each mapped entry contributes to one row below. The Lua runtime row uses assigned
source files. The other rows use the [roadmap inventory rules](docs/engine-backlog.md),
including provisional assignments based on names. The percentages use only the
entries currently assigned to each area. Future identification can change those
denominators. Mapped bytes exclude unmapped code and represent matching coverage.
Playable milestones are tracked in the [roadmap](https://github.com/coreydwillis/psychonauts-decomp/issues/1).

""" + TABLE + table_row("Lua runtime (mapped)", groups[LUA_RUNTIME])

    for number, name in GROUPS.items():
        if number not in (20, 21, 22):
            report += table_row(name, groups[number])

    report += "\n## Entries awaiting classification or boundary review\n\n" + TABLE
    for number in (20, 21, 22):
        report += table_row(GROUPS[number], groups[number])
    pending = [row for row in rows.values() if row["status"] != "matching"]
    pending_bytes = sum(int(row["size"]) for row in pending)
    unclassified_bytes = sum(int(row["size"]) for row in groups[22]
                             if row["status"] != "matching")
    if pending_bytes:
        report += (f"\nUnclassified entries account for "
                   f"{ratio(unclassified_bytes, pending_bytes)} unmatched mapped bytes.\n")
    report += """
## Refresh

After updating the function map or evidence, run:

```sh
python -B contribute/tools/check_doc_totals.py --update
```

CI checks that the report agrees with the committed metadata.
"""
    return report


def report_for_checkout(root=ROOT):
    rows = read_map((root / MAP).read_text(encoding="utf-8"))
    evidence = json.loads((root / "engine/native-evidence.json").read_text(encoding="utf-8"))
    validate_evidence(evidence, set(rows))
    return render(rows, evidence, load_triage(root / TRIAGE, set(rows)))
