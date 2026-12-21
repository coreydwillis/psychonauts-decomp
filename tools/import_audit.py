#!/usr/bin/env python3
"""Audit import thunks and statically linked runtime helpers against the PE.

Checks every map row named ``dll!symbol`` against the import table, lists every
``jmp dword ptr [IAT]`` thunk in ``.text`` (mapped or not) and reports the
import calls made by the rows that issue #21 classifies as compiler runtime.

    python3 tools/import_audit.py Psychonauts.exe engine/functions.csv [--json build/imports.json]

Only addresses, sizes, names and import names are printed. Nothing from the
executable's code bytes is written out.
"""
import argparse
import bisect
import csv
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

JMP_IAT = b"\xff\x25"
CALL_IAT = b"\xff\x15"
THUNK_SIZE = 6

# Statically linked VC++ 2008 runtime pieces at the end of .text. The names are
# the CRT's own; the evidence that supports each one is in docs/runtime-imports.md.
RUNTIME = {
    0x6ED080: "_ftol2_sse",
    0x6ED1D6: "_onexit",
    0x6ED272: "_onexit$finally",
    0x6ED27B: "atexit",
    0x6ED2F0: "_allmul",
    0x6ED330: "_chkstk",
    0x6ED480: "__tmainCRTStartup",
    0x6ED79F: "WinMainCRTStartup",
    0x6ED7C0: "_allshr",
    0x6ED7F0: "_alldiv",
    0x6EDB4C: "__SEH_prolog4",
    0x6EDB91: "__SEH_epilog4",
    0x6EDC90: "_ValidateImageBase",
    0x6EDCD0: "_FindPESection",
    0x6EDD20: "_IsNonwritableInCurrentImage",
    0x6EDE5E: "__security_init_cookie",
}


def import_name(dll, imp):
    return f"{dll.lower()}!{imp.name.decode() if imp.name else f'ord_{imp.ordinal}'}"


def load(path, check_reference=True):
    import pefile
    from native_index import load_reference
    if check_reference:
        _, pe = load_reference(Path(path))   # both pinned hashes must match
    else:
        pe = pefile.PE(str(path))
    base = pe.OPTIONAL_HEADER.ImageBase
    iat = {}
    for entry in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
        for imp in entry.imports:
            iat[imp.address] = import_name(entry.dll.decode(), imp)
    text = next(s for s in pe.sections if s.Name.rstrip(b"\0") == b".text")
    return pe, base, iat, base + text.VirtualAddress, text.get_data()[:text.Misc_VirtualSize]


def same_import(actual, name):
    """DLL names compare case-insensitively, symbols exactly."""
    if not actual:
        return False
    a_dll, _, a_sym = actual.partition("!")
    n_dll, _, n_sym = name.partition("!")
    return a_dll == n_dll.lower() and a_sym == n_sym


def candidates(iat, text_va, data):
    """Every ``ff 25 <IAT slot>`` byte sequence, whether or not it is an instruction."""
    found = {}
    start = 0
    while True:
        i = data.find(JMP_IAT, start)
        if i < 0 or i + THUNK_SIZE > len(data):
            return found
        slot = int.from_bytes(data[i + 2:i + 6], "little")
        if slot in iat:
            found[text_va + i] = iat[slot]
        start = i + 1


def instruction_starts(data, text_va, sweeps):
    """Addresses decoded by a linear sweep from each (start, end) pair."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.skipdata = False
    starts = set()
    for start, end in sweeps:
        pos = start
        while pos < end:
            ins = next(md.disasm(data[pos - text_va:pos - text_va + 16], pos), None)
            if ins is None:
                break                       # undecodable: stop, later candidates stay rejected
            starts.add(pos)
            pos += ins.size
    return starts


def thunks(iat, text_va, data, boundaries):
    """Candidates that a decoder reaches as instructions.

    ``boundaries`` is a sorted list of addresses known to start instructions (the map's
    row starts). Each candidate is accepted only if a linear sweep from the nearest
    boundary at or before it decodes an instruction exactly at the candidate.
    """
    found = candidates(iat, text_va, data)
    sweeps = []
    for va in found:
        i = bisect.bisect_right(boundaries, va) - 1
        start = boundaries[i] if i >= 0 else text_va
        sweeps.append((start, va + 1))
    starts = instruction_starts(data, text_va, sweeps)
    return {va: name for va, name in found.items() if va in starts}


def import_calls(pe, base, iat, thunk_map, va, size):
    """Import names reached by direct calls/jumps inside one mapped row."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    names = []
    for ins in md.disasm(pe.get_data(va - base, size), va):
        if ins.mnemonic not in ("call", "jmp"):
            continue
        op = ins.op_str
        if op.startswith("dword ptr [0x"):
            name = iat.get(int(op[op.index("[") + 1:-1], 16))
        elif op.startswith("0x"):
            name = thunk_map.get(int(op, 16))
        else:
            name = None
        if name and name not in names:
            names.append(name)
    return names


def read_map(path):
    with open(path, newline="", encoding="utf-8") as stream:
        return {int(r["address"], 16): r for r in csv.DictReader(stream)}


def audit(exe, csv_path, check_reference=True):
    pe, base, iat, text_va, data = load(exe, check_reference)
    rows = read_map(csv_path)
    raw = candidates(iat, text_va, data)
    # Row starts are instruction starts, and so is the first byte after each row
    # (the previous function ended there; padding decodes as int3).
    boundaries = sorted({va for va in rows} | {va + int(r["size"]) for va, r in rows.items()})
    thunk_map = thunks(iat, text_va, data, boundaries)
    named = []
    for va, row in sorted(rows.items()):
        if ".dll!" not in row["name"].lower():
            continue
        actual = thunk_map.get(va)
        named.append(dict(address=f"{va:#010x}", size=int(row["size"]), name=row["name"],
                          status=row["status"] or "", target=actual or "",
                          verified=int(row["size"]) == THUNK_SIZE and same_import(actual, row["name"])))
    starts = sorted(rows)
    unmapped = [va for va in thunk_map if va not in rows]
    covered = []
    for va in unmapped:
        i = bisect.bisect_right(starts, va) - 1
        if i >= 0 and va < starts[i] + int(rows[starts[i]]["size"]):
            covered.append(va)
    runtime = []
    for va, name in sorted(RUNTIME.items()):
        row = rows.get(va)
        size = int(row["size"]) if row else 0
        runtime.append(dict(address=f"{va:#010x}", size=size, name=name,
                            mapped=row is not None, status=(row or {}).get("status", ""),
                            imports=import_calls(pe, base, iat, thunk_map, va, size) if size else []))
    by_dll = {}
    for name in thunk_map.values():
        dll = name.split("!")[0]
        by_dll[dll] = by_dll.get(dll, 0) + 1
    return dict(imports=len(iat), thunks=len(thunk_map),
                rejected=sorted(f"{va:#010x}" for va in raw if va not in thunk_map), mapped_thunks=len(thunk_map) - len(unmapped),
                unmapped_thunks=len(unmapped) - len(covered), thunks_inside_rows=len(covered),
                thunks_by_dll=dict(sorted(by_dll.items())),
                entry=f"{base + pe.OPTIONAL_HEADER.AddressOfEntryPoint:#010x}",
                named_rows=named, runtime=runtime)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("exe")
    parser.add_argument("map", nargs="?", default=str(Path(__file__).resolve().parents[1] / "engine/functions.csv"))
    parser.add_argument("--json", help="write the full report here (keep it under build/)")
    args = parser.parse_args(argv)
    report = audit(args.exe, args.map)   # rejects any executable but the pinned reference
    bad = [r for r in report["named_rows"] if not r["verified"]]
    print(f"Imports {report['imports']}, jmp [IAT] thunks {report['thunks']} "
          f"({len(report['rejected'])} byte matches rejected), "
          f"mapped {report['mapped_thunks']}, unmapped {report['unmapped_thunks']}, "
          f"inside other rows {report['thunks_inside_rows']}")
    print(f"Named import rows {len(report['named_rows'])}, verified "
          f"{len(report['named_rows']) - len(bad)}, mismatched {len(bad)}")
    for row in bad:
        print("  MISMATCH", row["address"], row["name"], "->", row["target"] or "not a thunk")
    print(f"Entry point {report['entry']}")
    for row in report["runtime"]:
        flag = "" if row["mapped"] else " (not a map row)"
        print(f"  {row['address']} {row['size']:4} {row['name']}{flag}: {', '.join(row['imports']) or '-'}")
    if args.json:
        out = Path(args.json)
        if out.resolve() == Path(args.exe).resolve():
            raise SystemExit("refusing to write the report over the executable")
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps(report, indent=1) + "\n", encoding="utf-8")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
