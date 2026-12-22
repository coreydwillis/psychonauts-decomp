#!/usr/bin/env python3
"""Assign provisional queues to unclassified engine entries (#24) as a batch in engine/triage.json.

    python3 tools/native_index.py Psychonauts.exe          # builds build/native-index
    python3 tools/triage.py Psychonauts.exe [--rounds 3]

Evidence, strongest first:

1. vtable: the entry is a slot in the vtable of a class named by the executable's RTTI,
   and every class that uses the slot maps to the same queue.
2. strings: the string literals it references match a queue's keywords.
3. neighbors / calls (repeated for --rounds): both adjacent map rows already have the
   same queue, or at least two thirds (and at least two) of its classified callers and
   callees do. Imports, runtime, boundary rows and callees with more than 50 callers
   (generic helpers) do not vote.

Only unmatched rows that `contribute/tools/engine_backlog.py` would leave in #22 are
assigned; entries already in another batch of the manifest are kept and vote as known.
Each entry records the queue, the basis (with the round for propagated rows) and a short
evidence note: class names, keyword matches and addresses, never code bytes or whole
string literals. Assignments are provisional routing, not identifications. Rerunning
replaces only this tool's batch.
"""
import argparse
import collections
import csv
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "contribute/tools"))

BATCH = "batch-04"
DESCRIPTION = ("Automatic pass by tools/triage.py: RTTI vtable slots, referenced-string keywords, "
               "then caller/callee and neighbour agreement for up to three rounds.")
# Matched rows vote for their object file's queue.
OBJECT_ROUTES = [
    (14, "sound"), (13, "camera|render|particles|water"),
    (12, "collision|trigger|trampoline|tightrope|trapeze|rope|ladder|superjump|mmgravity"),
    (11, "mover|navigation|splinepath|powers|braintank|bubble|freeze"),
    (15, "playercontrol|input|savegame"), (23, "dialog|debugmenu"), (7, "anim|skeleton"),
    (10, "mesh"), (9, "resource|file|buffered|win32"), (8, "^lua/|script|luafunc"),
]
NO_VOTE = {5, 20, 21, 22}
MAX_VOTER_CALLERS = 50

# RTTI class name -> queue, first match wins.
CLASS_ROUTES = [
    (13, r"Particle|Distribution|Emitter|Trail|HLSL|VSInclude"),
    (23, r"Page$|Widget|Sheet$|Popup$|Button$|CheckBox$|Selector$|Slider$|Grid$|Boundary$"
         r"|^EBubble(Layout|RadialGrid|MultiRadialGrid)$|HUDCounter|ArrowHead|PSICards"
         r"|RankCounter|UserItems|TextHelper|SplashScreen|MapRenderWindow|WidgetMenu"),
    (15, r"ControlHandler$|Settings(List)?$"),
    (14, r"Sound"),
    (9, r"File|Reader$|Writer$|Stream$|Package"),
    (10, r"^EMesh$|MeshFrag|^EMeshEntity$|BlendShape|Instancable"),
    (7, r"Affector$"),
    (12, r"Physics|^ERB|^ETrigger|Tightrope|Trapeze|Trampoline|Rope|MMGravity"),
    (11, r"^EEntity$|Player|Mover|Knapsack|Firestarting|Invisibility|PsiBlast|Telekinesis|ThoughtBubble"),
]
# Referenced string literal -> queue, first match per string wins.
STRING_ROUTES = [
    (23, r"Menu|Journal|^/GL[A-Z]{2}\d{3}TO/$|Sayline|Oatmeal|Textures[\\/]UI|MenuUI|FPS =|Font"
         r"|Credits|Tutorial|DialogChoice|HUD"),
    (15, r"SavedGame|Autosave|Settings\.ini|^saved\.|^stats\.|\.plb$|[\\/]levels[\\/]|levelScript"
         r"|LevelScript|Controller|Rumble"),
    (7, r"\.jan$|Anims[/\\]|J(End)?_\d+$|Anim"),
    (14, r"Sound|\.wav$|Babble|SayLine|Audio"),
    (13, r"Camera|[Rr]eflection|Particle|Texture|\.tga$|\.dds$|Shader|Fog|Light"),
    (11, r"Telekinesis|Invisibility|Clairvoyance|PsiBlast|Shield|HeldItem|Inventory|Psack|Dart"
         r"|Figment|^player\.|Levitat|TK[A-Z]|Raz"),
    (8, r"^gLSO$|m_pScriptObject|^self$|Lua|Script"),
]


def first_route(routes, text):
    for issue, pattern in routes:
        match = re.search(pattern, text)
        if match:
            return issue, match.group(0)
    return None, None


def object_queue(obj):
    return first_route([(i, p) for i, p in OBJECT_ROUTES], obj)[0]


def vtable_slots(pe):
    """{function va: [(class, slot), ...]} from RTTI complete object locators."""
    base = pe.OPTIONAL_HEADER.ImageBase
    image = pe.get_memory_mapped_image()
    sections = {s.Name.rstrip(b"\0").decode(): (base + s.VirtualAddress, base + s.VirtualAddress + s.Misc_VirtualSize)
                for s in pe.sections}

    def u32(va):
        return struct.unpack_from("<I", image, va - base)[0]

    def inside(va, name):
        lo, hi = sections[name]
        return lo <= va < hi

    descriptors = {base + m.start() - 8: m.group(1).decode()
                   for m in re.finditer(rb"\.\?A[VU]([A-Za-z0-9_@?$]+)@@\0", image)}
    lo, hi = sections[".rdata"]
    locators = {va: descriptors[u32(va + 12)] for va in range(lo, hi - 20, 4)
                if u32(va) == 0 and u32(va + 12) in descriptors and inside(u32(va + 16), ".rdata")}
    slots = collections.defaultdict(list)
    for va in range(lo, hi - 4, 4):
        cls = locators.get(u32(va))
        if cls is None:
            continue
        p, index = va + 4, 0
        while p < hi and inside(u32(p), ".text"):
            slots[u32(p)].append((cls, index))
            p += 4
            index += 1
    return slots


def referenced_strings(pe, md, va, size):
    from capstone import x86
    base = pe.OPTIONAL_HEADER.ImageBase
    found = []
    for ins in md.disasm(pe.get_data(va - base, size), va):
        for op in ins.operands:
            if op.type == x86.X86_OP_IMM and 0x700000 <= op.imm < 0x797000:
                try:
                    raw = pe.get_data(op.imm - base, 96).split(b"\0")[0]
                except Exception:
                    continue
                if len(raw) >= 4 and all(32 <= c < 127 for c in raw):
                    found.append(raw.decode("latin-1"))
    return found


def triage(rows, evidence, records, pe, rounds, existing=None):
    import capstone
    import engine_backlog as eb
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    known, open_rows = {}, []
    for va, row in rows.items():
        if row["status"] == "matching":
            continue
        issue, _ = eb.classify(va, row, evidence["functions"].get(row["address"], {}), existing or {})
        if issue == 22:
            open_rows.append(va)
        else:
            known[va] = issue
    # matched rows vote through their object file
    for va, row in rows.items():
        if row["status"] == "matching" and row["object"]:
            issue = object_queue(row["object"])
            if issue:
                known[va] = issue
    result = {}
    slots = vtable_slots(pe)
    for va in open_rows:
        uses = slots.get(va)
        if not uses:
            continue
        queues = {first_route(CLASS_ROUTES, cls)[0] for cls, _ in uses}
        if len(queues) == 1 and None not in queues:
            cls, slot = min(uses, key=lambda u: (len(u[0]), u[0]))
            more = f" and {len(uses) - 1} more" if len(uses) > 1 else ""
            result[va] = (queues.pop(), "vtable", f"slot {slot} of {cls}{more}")
    for va in open_rows:
        size = int(rows[va]["size"])
        if va in result or size > 20000:
            continue
        votes, why = collections.Counter(), {}
        for text in referenced_strings(pe, md, va, size):
            issue, word = first_route(STRING_ROUTES, text)
            if issue:
                votes[issue] += 1
                why.setdefault(issue, word)
        if votes:
            (top, n), = votes.most_common(1)
            if n > sum(votes.values()) - n:
                result[va] = (top, "strings", f"{n} string(s) matching '{why[top]}'")
    known.update({va: v[0] for va, v in result.items()})
    starts = sorted(rows)
    index = {va: i for i, va in enumerate(starts)}
    callers = {r["va"]: {c["function_va"] for c in r["callers"]} for r in records}
    callees = {r["va"]: {c["target_va"] for c in r["callees"] if c.get("target_va")} for r in records}
    for round_no in range(1, rounds + 1):
        new = {}
        for va in open_rows:
            if va in known:
                continue
            i = index[va]
            before = known.get(starts[i - 1]) if i else None
            after = known.get(starts[i + 1]) if i + 1 < len(starts) else None
            if before and before == after and before not in NO_VOTE:
                new[va] = (before, f"neighbors r{round_no}",
                           f"between {starts[i - 1]:#010x} and {starts[i + 1]:#010x}")
                continue
            votes = collections.Counter(known[x] for x in callers[va] | callees[va]
                                        if x in known and x != va and known[x] not in NO_VOTE
                                        and len(callers.get(x, ())) <= MAX_VOTER_CALLERS)
            if votes:
                (top, n), = votes.most_common(1)
                total = sum(votes.values())
                if n >= 2 and 3 * n >= 2 * total:
                    new[va] = (top, f"calls r{round_no}", f"{n} of {total} classified callers and callees")
        if not new:
            break
        for va, value in new.items():
            known[va] = value[0]
            result[va] = value
    return result


def main(argv=None):
    import engine_backlog as eb
    from native_index import load_evidence, load_reference
    from native_workflow import REFERENCE_SHA256, sha, validate_cache
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("exe")
    parser.add_argument("--rounds", type=int, choices=(1, 2, 3), default=3)
    args = parser.parse_args(argv)
    _, pe = load_reference(Path(args.exe))
    raw = (ROOT / eb.MAP).read_bytes()
    rows = eb.read_map(raw.decode())
    evidence_raw = (ROOT / "engine/native-evidence.json").read_bytes()
    evidence = load_evidence(evidence_raw)
    records = validate_cache(ROOT / "build/native-index", {
        "binary_sha256": REFERENCE_SHA256, "csv_sha256": sha(raw),
        "evidence_sha256": sha(evidence_raw), "tool_sha256": sha((ROOT / "tools/native_index.py").read_bytes())})
    manifest_path = ROOT / eb.TRIAGE
    manifest = (json.loads(manifest_path.read_text(encoding="utf-8")) if manifest_path.exists()
                else {"schema_version": 1, "batches": {}, "entries": {}})
    entries = {a: e for a, e in manifest["entries"].items() if e.get("batch") != BATCH}
    existing = eb.load_triage(manifest_path, set(rows)) if manifest_path.exists() else {}
    existing = {va: e for va, e in existing.items() if e.get("batch") != BATCH}
    result = triage(rows, evidence, records, pe, args.rounds, existing)
    for va, (issue, basis, note) in result.items():
        entries[f"{va:#010x}"] = {"issue": issue, "batch": BATCH, "basis": basis, "evidence": note}
    manifest["batches"][BATCH] = {"issue": 24, "description": DESCRIPTION, "count": len(result),
                                  "bytes": sum(int(rows[va]["size"]) for va in result)}
    manifest["entries"] = dict(sorted(entries.items()))
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    counts = collections.Counter(v[0] for v in result.values())
    print(f"Assigned {len(result)} entries:", dict(sorted(counts.items())))
    print("By basis:", dict(collections.Counter(v[1].split()[0] for v in result.values())))
    return 0


if __name__ == "__main__":
    sys.exit(main())
