#!/usr/bin/env python3
"""Run the game's own functions as translated C and in an emulator, and compare.

Only functions that never reach an import or an indirect call can run alone. Arguments are
random numbers and pointers to random data. Prints addresses and register values, not code.
"""
import argparse
import collections
import multiprocessing
from pathlib import Path
import random
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from capstone import x86_const as X  # noqa: E402
from emit import mnemonic  # noqa: E402
import harness  # noqa: E402
from image import Image, Program, map_starts  # noqa: E402
from translate import ROOT, private_directory, translate  # noqa: E402

ARENA, ARENA_SIZE = 0x30000000, 0x8000
AVOID = {'cpuid', 'rdtsc', 'int3', 'retf', 'pushfd', 'popfd'}


def standalone(program):
    """Functions whose every call stays inside other standalone functions."""
    calls, good = {}, set()
    for start, fn in program.functions.items():
        out, ok = set(), not fn.bad
        for ins in fn.insns.values():
            m = mnemonic(ins)
            op = ins.operands[0] if ins.operands else None
            if m in AVOID or (op is not None and any(
                    o.type == X.X86_OP_MEM and o.mem.segment == X.X86_REG_FS for o in ins.operands)):
                ok = False
            if m == 'call' or m[0] == 'j' and op is not None:
                if op.type == X.X86_OP_IMM:
                    t = op.imm & 0xFFFFFFFF
                    if t not in fn.insns:
                        out.add(t)
                elif ins.address not in fn.tables:
                    ok = False
        calls[start] = out
        if ok:
            good.add(start)
    while True:
        drop = {s for s in good if not calls[s] <= good}
        if not drop:
            return sorted(good)
        good -= drop


def arena(rng):
    """Data that looks like objects: pointers back into the arena, floats and small numbers."""
    words = []
    for _ in range(ARENA_SIZE // 4):
        k = rng.random()
        if k < .35:
            words.append(ARENA + rng.randrange(0, ARENA_SIZE - 0x1000, 16))
        elif k < .75:
            words.append(struct.unpack('<I', struct.pack('<f', rng.uniform(-100, 100)))[0])
        else:
            words.append(rng.choice([0, 1, 2, rng.randrange(64)]))
    return struct.pack('<%dI' % len(words), *words)


def check(job):
    image, library, starts, seed, runs = job
    data = [(va, data, size) for name, va, data, size, _ in image.sections if name in ('.data', '.dflua')]
    pair = harness.Pair(image, library, [(ARENA, ARENA_SIZE)])
    pair.regions += [(va, size) for va, _, size in data]
    reset = [(va, d + bytes(size - len(d))) for va, d, size in data]
    counts, failures = collections.Counter(), []
    for start in starts:
        rng = random.Random(seed ^ start)
        finished = 0
        for _ in range(runs):
            pointer = lambda: ARENA + rng.randrange(0, ARENA_SIZE - 0x1000, 16)
            regs = {'ecx': pointer(), 'eax': rng.getrandbits(32), 'edx': rng.getrandbits(32), 'ebp': 0}
            args = b''.join(struct.pack('<I', pointer()) if rng.random() < .6 else
                            struct.pack('<f', rng.uniform(-10, 10)) if rng.random() < .5 else
                            struct.pack('<I', rng.randrange(16)) for _ in range(12))
            esp = harness.STACK + harness.STACK_SIZE - 0x1000
            memory = [(harness.STACK, bytes(harness.STACK_SIZE)), (esp + 4, args), (ARENA, arena(rng)), *reset]
            result = pair.run(start, regs, memory, limit=100000)
            if result is None:
                continue
            finished += 1
            if result:
                failures.append((start, result))
                break
        counts['ran' if finished else 'could not run'] += 1
    return counts, failures


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('exe')
    ap.add_argument('--out', default=str(ROOT / 'build' / 'recomp' / 'compare'))
    ap.add_argument('--runs', type=int, default=6)
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('--jobs', type=int, default=multiprocessing.cpu_count())
    args = ap.parse_args()
    out = private_directory(args.out)
    image = Image.from_pe(args.exe)
    program = Program(image, map_starts(ROOT / 'engine' / 'functions.csv'))
    program.discover()
    translate(program, out)
    starts = standalone(program)
    library = harness.build(out)
    jobs = [(image, library, starts[i::args.jobs * 4], args.seed, args.runs) for i in range(args.jobs * 4)]
    counts, failures = collections.Counter(), []
    with multiprocessing.get_context('spawn').Pool(args.jobs, maxtasksperchild=1) as pool:
        for c, f in pool.imap_unordered(check, jobs, chunksize=1):
            counts += c
            failures += f
    print('%d functions can run alone: %d ran, %d always faulted, %d differ'
          % (len(starts), counts['ran'], counts['could not run'], len(failures)))
    for start, result in sorted(failures):
        print('0x%08x: %s' % (start, '; '.join(result[:4])))
    raise SystemExit(bool(failures))


if __name__ == '__main__':
    main()
