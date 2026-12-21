#!/usr/bin/env python3
"""Check whether large mapped ranges are one function body.

From the start of each range, follow control flow (conditional and direct
jumps, jump tables) without leaving the range, and report how many bytes are
reachable code, how many returns and prologues it has and who calls it.

    python3 tools/range_audit.py Psychonauts.exe [--min 10000] [ADDRESS ...]

Only the pinned reference executable is accepted. Prints addresses and counts only;
no code bytes.
"""
import argparse
import csv
import re
import struct
import sys
from pathlib import Path

PROLOGUE = b"\x55\x8b\xec"            # push ebp; mov ebp, esp
HOTPATCH = b"\x8b\xff" + PROLOGUE     # mov edi, edi; push ebp; mov ebp, esp


def follow(md, pe, base, va, size):
    """Return {address: length} of instructions reachable from va inside the range."""
    from capstone import x86
    end = va + size
    data = pe.get_data(va - base, size)
    seen, work, returns, indirect = {}, [va], 0, 0
    while work:
        p = work.pop()
        while va <= p < end and p not in seen:
            ins = next(md.disasm(data[p - va:p - va + 16], p), None)
            if ins is None:
                break
            seen[p] = ins.size
            m = ins.mnemonic
            if m in ("ret", "retn"):
                returns += 1
                break
            if m == "int3":
                break
            if m.startswith("j") or m.startswith("loop"):
                op = ins.operands[0]
                if op.type == x86.X86_OP_IMM:
                    if va <= op.imm < end:
                        work.append(op.imm)
                    if m == "jmp":
                        break
                else:
                    indirect += 1
                    if op.type == x86.X86_OP_MEM and op.mem.index and op.mem.disp:
                        for k in range(1024):
                            try:
                                target = pe.get_dword_at_rva(op.mem.disp - base + 4 * k)
                            except Exception:
                                break
                            if not va <= target < end:
                                break
                            work.append(target)
                    break
            p += ins.size
    return seen, returns, indirect


def direct_callers(text, text_va, targets, boundaries=None):
    """Near calls to each target.

    A raw ``e8`` byte only counts when a linear decode from the nearest boundary at
    or before it (a map row start) lands on it, so immediates and data are skipped.
    Without boundaries every ``e8`` byte is reported (used by the unit tests).
    """
    found = {t: [] for t in targets}
    for i in range(len(text) - 5):
        if text[i] == 0xE8:
            target = text_va + i + 5 + struct.unpack_from("<i", text, i + 1)[0]
            if target in found:
                found[target].append(text_va + i)
    if boundaries is None:
        return found
    import bisect
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for target, sites in found.items():
        kept = []
        for site in sites:
            pos = boundaries[max(bisect.bisect_right(boundaries, site) - 1, 0)]
            while pos < site:
                ins = next(md.disasm(text[pos - text_va:pos - text_va + 16], pos), None)
                if ins is None:
                    break
                pos += ins.size
            if pos == site:
                kept.append(site)
        found[target] = kept
    return found


def audit(exe, csv_path, addresses, minimum):
    import capstone
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from native_index import load_reference
    _, pe = load_reference(Path(exe))     # both pinned hashes must match
    base = pe.OPTIONAL_HEADER.ImageBase
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    with open(csv_path, newline="", encoding="utf-8") as stream:
        rows = {int(r["address"], 16): r for r in csv.DictReader(stream)}
    picks = addresses or [va for va, r in rows.items() if int(r["size"]) >= minimum]
    text = next(s for s in pe.sections if s.Name.rstrip(b"\0") == b".text")
    text_data = text.get_data()[:text.Misc_VirtualSize]
    callers = direct_callers(text_data, base + text.VirtualAddress, picks, sorted(rows))
    sections = [(base + s.VirtualAddress, base + s.VirtualAddress + s.Misc_VirtualSize,
                 s.Name.rstrip(b"\0").decode()) for s in pe.sections]
    report = []
    for va in sorted(picks):
        size = int(rows[va]["size"])
        data = pe.get_data(va - base, size)
        seen, returns, indirect = follow(md, pe, base, va, size)
        code = sum(seen.values())
        prologues = [va + m.start() for m in re.finditer(re.escape(PROLOGUE), data)
                     if (va + m.start()) % 16 == 0]
        hotpatch = [va + m.start() for m in re.finditer(re.escape(HOTPATCH), data)]
        entries = sorted(set(prologues) | set(hotpatch))
        starts_here = entries == [va] or (hotpatch == [va] and prologues in ([], [va + 2]))
        verdict = "one body" if code >= 0.99 * size and returns == 1 and starts_here else "needs review"
        report.append(dict(address=f"{va:#010x}", size=size,
                           section=next(n for lo, hi, n in sections if lo <= va < hi),
                           aligned=va % 16 == 0, code_bytes=code, returns=returns,
                           indirect_jumps=indirect, aligned_prologues=len(prologues),
                           hotpatch_prologues=len(hotpatch),
                           callers=[f"{c:#010x}" for c in callers[va]], verdict=verdict))
    return report


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("exe")
    parser.add_argument("addresses", nargs="*", help="hex start addresses (default: all rows >= --min)")
    parser.add_argument("--map", default=str(Path(__file__).resolve().parents[1] / "engine/functions.csv"))
    parser.add_argument("--min", type=int, default=10000)
    args = parser.parse_args(argv)
    report = audit(args.exe, args.map, [int(a, 16) for a in args.addresses], args.min)
    for r in report:
        print(f"{r['address']} {r['size']:6} {r['section']:8} code {r['code_bytes']}/{r['size']} "
              f"ret {r['returns']} prologues {r['aligned_prologues']}+{r['hotpatch_prologues']} "
              f"callers {len(r['callers'])}: {r['verdict']}")
    return 0 if all(r["verdict"] == "one body" for r in report) else 1


if __name__ == "__main__":
    sys.exit(main())
