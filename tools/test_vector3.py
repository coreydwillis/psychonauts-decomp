#!/usr/bin/env python3
"""Original-binary behavioral checks for the five Vector3 helpers in src/game/vector3.cpp."""
import argparse
import json
import math
from pathlib import Path
import struct
import sys

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_ESP

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from native_index import load_reference  # noqa: E402

SENTINEL = 0x003F0000
FLOAT_RET_STUB = 0x003F0020
FLOAT_RET_DONE = 0x003F0026
FLOAT_OUT = 0x00340030
STACK_BASE = 0x00300000
STACK_SIZE = 0x00020000
SCRATCH = 0x00340000

VA_ADD_EQ = 0x004130B0
VA_SUB_EQ = 0x00413100
VA_CROSS = 0x00418A10
VA_SCALAR_MUL = 0x004135C0
VA_DIST_SQ = 0x00401850

VECTORS = [
    (0.0, 0.0, 0.0),
    (1.0, 0.0, 0.0),
    (0.0, 1.0, 0.0),
    (0.0, 0.0, 1.0),
    (-1.5, 2.25, -3.75),
    (4.5, -0.5, 8.0),
    (10.0, 20.0, 30.0),
]
SCALARS = [0.0, 1.0, -1.0, 0.5, -2.5, 4.0]


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def make_uc(pe):
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    img = bytes(pe.get_memory_mapped_image())
    size = (len(img) + 0xFFF) & ~0xFFF
    uc.mem_map(base, size)
    uc.mem_write(base, img)
    uc.mem_map(STACK_BASE, STACK_SIZE)
    uc.mem_map(SCRATCH, 0x10000)
    uc.mem_map(SENTINEL, 0x1000)
    # fstp dword ptr [FLOAT_OUT] (D9 1D <addr32>)
    uc.mem_write(FLOAT_RET_STUB, b"\xd9\x1d" + struct.pack("<I", FLOAT_OUT))
    return uc


def write_vec(uc, addr, v):
    uc.mem_write(addr, struct.pack("<3f", *v))


def read_vec(uc, addr):
    return struct.unpack("<3f", uc.mem_read(addr, 12))


def call_fn(uc, va, ecx=0, args=(), ret_va=SENTINEL, stop_va=SENTINEL):
    sp = STACK_BASE + STACK_SIZE - 0x200
    for arg in reversed(args):
        sp -= 4
        uc.mem_write(sp, struct.pack("<I", arg))
    sp -= 4
    uc.mem_write(sp, struct.pack("<I", ret_va))
    uc.reg_write(UC_X86_REG_ESP, sp)
    uc.reg_write(UC_X86_REG_ECX, ecx)
    uc.emu_start(va, stop_va)
    return uc.reg_read(UC_X86_REG_EAX)


def close3(a, b, tol=1e-5):
    return all(math.isclose(x, y, rel_tol=tol, abs_tol=tol) for x, y in zip(a, b))


def run_suite(exe_path):
    _, pe = load_reference(Path(exe_path))
    uc = make_uc(pe)
    passed = 0

    for a in VECTORS:
        for b in VECTORS:
            # 1. Vector3::operator+=
            write_vec(uc, SCRATCH, a)
            write_vec(uc, SCRATCH + 16, b)
            ret = call_fn(uc, VA_ADD_EQ, ecx=SCRATCH, args=(SCRATCH + 16,))
            got = read_vec(uc, SCRATCH)
            exp = tuple(f32(x + y) for x, y in zip(a, b))
            assert ret == SCRATCH and close3(got, exp), (a, b, got, exp)
            passed += 1

            # 2. Vector3::operator-=
            write_vec(uc, SCRATCH, a)
            write_vec(uc, SCRATCH + 16, b)
            ret = call_fn(uc, VA_SUB_EQ, ecx=SCRATCH, args=(SCRATCH + 16,))
            got = read_vec(uc, SCRATCH)
            exp = tuple(f32(x - y) for x, y in zip(a, b))
            assert ret == SCRATCH and close3(got, exp), (a, b, got, exp)
            passed += 1

            # 3. Vector3::Cross
            write_vec(uc, SCRATCH, a)
            write_vec(uc, SCRATCH + 16, b)
            ret = call_fn(uc, VA_CROSS, ecx=SCRATCH, args=(SCRATCH + 32, SCRATCH + 16))
            got = read_vec(uc, SCRATCH + 32)
            exp = (
                f32(a[1] * b[2] - a[2] * b[1]),
                f32(a[2] * b[0] - a[0] * b[2]),
                f32(a[0] * b[1] - a[1] * b[0]),
            )
            assert ret == SCRATCH + 32 and close3(got, exp), (a, b, got, exp)
            passed += 1

            # 4. DistanceSq
            write_vec(uc, SCRATCH, a)
            write_vec(uc, SCRATCH + 16, b)
            call_fn(uc, VA_DIST_SQ, args=(SCRATCH, SCRATCH + 16),
                    ret_va=FLOAT_RET_STUB, stop_va=FLOAT_RET_DONE)
            got_d = struct.unpack("<f", uc.mem_read(FLOAT_OUT, 4))[0]
            exp_d = f32((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2 + (a[2] - b[2]) ** 2)
            assert math.isclose(got_d, exp_d, rel_tol=1e-5, abs_tol=1e-5), (a, b, got_d, exp_d)
            passed += 1

    # 5. operator*(float, const Vector3 &)
    for s in SCALARS:
        s_bits = struct.unpack("<I", struct.pack("<f", s))[0]
        for v in VECTORS:
            write_vec(uc, SCRATCH + 16, v)
            ret = call_fn(uc, VA_SCALAR_MUL, args=(SCRATCH + 32, s_bits, SCRATCH + 16))
            got = read_vec(uc, SCRATCH + 32)
            exp = tuple(f32(s * c) for c in v)
            assert ret == SCRATCH + 32 and close3(got, exp), (s, v, got, exp)
            passed += 1

    return dict(schema_version=1, suite="test_vector3", passed=passed, success=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("exe", help="path to hash-verified Psychonauts.exe")
    args = ap.parse_args()
    res = run_suite(args.exe)
    print(json.dumps(res, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
