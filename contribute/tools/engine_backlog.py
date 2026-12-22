"""Audit mapped coverage and export the remaining engine work to ignored build/."""
import argparse
import csv
import io
import json
from collections import Counter
from pathlib import Path
import re
import subprocess

from native_workflow import (ROOT, REFERENCE_SHA256, load_evidence, rank, safe_output, sha,
                             validate_cache, validate_evidence)

BASE = "340e67f6c0a1242b70a777710e961d68a94c358f"
MAP = "engine/functions.csv"
TRIAGE = "engine/triage.json"
# Issue numbers identify work queues, not individual assignees.
GROUPS = {
    5: "Action helpers", 6: "Dispatcher", 7: "Animation", 8: "Scripts",
    9: "Resources", 10: "Meshes", 11: "Entities", 12: "Physics",
    13: "Rendering", 14: "Audio", 15: "Input and saves",
    20: "Boundary review", 21: "Imports and runtime", 22: "Unclassified", 23: "UI",
}
# Statically linked VC++ 2008 runtime helpers named in docs/runtime-imports.md.
RUNTIME = {
    "_ftol2_sse", "_onexit", "_onexit$finally", "atexit", "_allmul", "_chkstk",
    "__tmainCRTStartup", "WinMainCRTStartup", "_allshr", "_alldiv", "__SEH_prolog4",
    "__SEH_epilog4", "_ValidateImageBase", "_FindPESection", "_IsNonwritableInCurrentImage",
    "__security_init_cookie",
}
# Provisional routes from docs/native-boyd-actions.md and docs/model-loading-next.md.
TARGETS = {
    0x407D70: 5, 0x407E80: 5, 0x440C00: 5, 0x440BB0: 5, 0x440B30: 5,
    0x440C70: 5, 0x440AC0: 5, 0x407CF0: 5, 0x407D30: 5, 0x407E20: 5,
    0x407E50: 5, 0x407B70: 5, 0x441240: 6, 0x441B00: 6, 0x5EF390: 10,
}
ROUTES = {
    23: "Journal|Text(?!ure|ent)|Sprite|PrintMessage|UI_|DialogChoice|Tutorial|Credits|Font|MapLabel|Collectible|2DLine|StringDims",
    14: "Sound|SayLine|Babble|ISACT",
    13: "Camera|Render|Draw|Color|Shadow|Fog|Glare|Light|MotionBlur|DisplayOptions|Texture|Decal|Video|Aura|PESet",
    12: "Colli|Physics|Ground|Mass|Gravity|Trajectory|Spring|Trigger",
    7: "Anim|Bone|Skeleton|Action",
    10: "Mesh", 8: "Script|SendMessage|Lua", 15: "Controller|Input|Save",
    9: "Resource|Directory|Stream|Package|File|Factory",
    11: "Entit|foreach_lso|Raz|TKClaw|Path|Nav|Orient|Angle|Rotate|Vector|Spline|Position|Player|Object|Rail|Target|Quat|LookAt",
}


def read_map(contents):
    rows = {}
    for row in csv.DictReader(io.StringIO(contents)):
        va = int(row["address"], 16)
        if va in rows or int(row["size"]) <= 0:
            raise ValueError(f"duplicate address or invalid size at {va:#010x}")
        rows[va] = row
    return rows


def check(previous, current):
    lost = [hex(va) for va, row in previous.items() if row["status"] == "matching"
            and (va not in current or current[va]["status"] != "matching"
                 or current[va]["size"] != row["size"])]
    if lost:
        raise ValueError(f"missing or resized matches: {lost}")


def load_triage(path, valid_vas):
    if not path.exists():
        return {}
    data = json.loads(path.read_text(encoding="utf-8"))
    if data.get("schema_version") != 1 or not isinstance(data.get("entries"), dict):
        raise ValueError("invalid triage manifest schema")
    out = {}
    for addr, item in data["entries"].items():
        va = int(addr, 16)
        if va not in valid_vas:
            raise ValueError(f"triage address not in function map: {addr}")
        issue = item.get("issue")
        if issue not in GROUPS or issue == 22:
            raise ValueError(f"invalid triage issue {issue!r} for {addr}")
        if not item.get("batch") or not item.get("basis") or not item.get("evidence"):
            raise ValueError(f"incomplete triage evidence for {addr}")
        out[va] = item
    return out


def classify(va, row, note, triage=None):
    name = row["name"] or note.get("signature") or ""
    if ".dll!" in name.lower():
        return 21, "runtime import" if name.lower().startswith("msvcr") else "DLL import"
    if name in RUNTIME:
        return 21, "static runtime"
    if int(row["size"]) >= 10000:
        return 20, "check extent"
    if va in TARGETS:
        return TARGETS[va], "documented lead"
    for issue, pattern in ROUTES.items():
        if re.search(pattern, name, re.I):
            return issue, "name heuristic"
    if note.get("workflow", {}).get("subsystem", "").startswith("resource"):
        return 9, "evidence"
    if triage and va in triage:
        entry = triage[va]
        return entry["issue"], f"triage:{entry['batch']}:{entry['basis']}"
    return 22, "unclassified"


def inventory(rows, evidence, records, triage=None):
    candidates = {}
    callers = {}
    if records is not None:
        if len(records) != len(rows) or {r["va"] for r in records} != set(rows):
            raise ValueError("native index coverage mismatch")
        candidates = {r["va"]: r for r in rank(records)}
        for record in records:
            callers[record["va"]] = len({c["function_va"] for c in record["callers"]
                                         if rows[c["function_va"]]["status"] != "matching"})
    for va, row in rows.items():
        if row["status"] == "matching":
            continue
        note = evidence["functions"].get(row["address"], {})
        issue, basis = classify(va, row, note, triage=triage)
        candidate = candidates.get(va)
        yield dict(address=row["address"], size=int(row["size"]), origin=row["origin"],
                   name=row["name"] or note.get("signature", ""), group=GROUPS[issue],
                   issue=issue, basis=basis, deferred=bool(note.get("workflow", {}).get("deferred")),
                   unmatched_callers=callers.get(va, ""),
                   unresolved_direct=len(candidate["unknown_dependencies"]) if candidate else "",
                   indirect_sites=candidate["indirect_calls"] if candidate else "")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--index", action="store_true", help="use the local hash-validated native index")
    parser.add_argument("--compare", help="also protect matches from a parent or PR base commit")
    args = parser.parse_args()
    raw = (ROOT / MAP).read_bytes()
    rows = read_map(raw.decode())
    for revision in filter(None, [BASE, args.compare]):
        previous = subprocess.check_output(["git", "show", "--end-of-options", revision + ":" + MAP], cwd=ROOT)
        check(read_map(previous.decode()), rows)
    evidence_raw = (ROOT / "engine/native-evidence.json").read_bytes()
    evidence = load_evidence(evidence_raw)
    validate_evidence(evidence, set(rows))
    triage = load_triage(ROOT / TRIAGE, set(rows))
    records = None
    if args.index:
        records = validate_cache(ROOT / "build/native-index", {
            "binary_sha256": REFERENCE_SHA256, "csv_sha256": sha(raw),
            "evidence_sha256": sha(evidence_raw), "tool_sha256": sha((ROOT / "tools/native_index.py").read_bytes())
        })
    pending = list(inventory(rows, evidence, records, triage=triage))
    total = sum(int(r["size"]) for r in rows.values())
    remaining = sum(r["size"] for r in pending)
    print("Original baseline: 3963/10930 entries, 403495/2935679 bytes")
    print(f"Current: {len(rows)-len(pending)}/{len(rows)} entries, {total-remaining}/{total} bytes")
    print(f"Remaining: {len(pending)} entries, {remaining} bytes", Counter(r["origin"] for r in pending))
    counts = Counter(r["group"] for r in pending)
    sizes = Counter()
    for row in pending:
        sizes[row["group"]] += row["size"]
    for group, size in sizes.most_common():
        print(group, counts[group], size)
    if args.index:
        calls = {r["va"]: r["callees"] for r in records}
        leaves = [r for r in pending if r["issue"] == 22 and not r["name"] and not r["deferred"]
                  and r["origin"] == "pointer" and 32 <= r["size"] <= 256
                  and not calls[int(r["address"], 16)]]
        for row in sorted(leaves, key=lambda r: (-r["unmatched_callers"], r["address"]))[:5]:
            print("Leaf", row["address"], row["size"], row["unmatched_callers"])
    output = ROOT / "build" / ("backlog-indexed.csv" if args.index else "backlog.csv")
    output = safe_output(output)
    output.parent.mkdir(exist_ok=True)
    with output.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=["address", "size", "origin", "name", "group", "issue",
                                                     "basis", "deferred", "unmatched_callers",
                                                     "unresolved_direct", "indirect_sites"])
        writer.writeheader()
        writer.writerows(pending)


if __name__ == "__main__":
    main()
