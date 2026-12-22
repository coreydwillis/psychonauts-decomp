#!/usr/bin/env python3
"""Differential lost-device tests of dynamic vertex buffers, with a mocked Direct3D device."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_HOOK_CODE, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_ESP, UC_X86_REG_EAX

from checkbaseline import REFERENCE_SHA1
from coff import ObjFile

COMPILED, HEAP, STUBS, STACK = 0x1000000, 0x2000000, 0x2100000, 0x3000000
RETURN = STUBS + 0xff0
RENDERER, OWNER, DEVICE, OLD_BUFFER, NEW_BUFFER, ELEMENT = [HEAP + 0x1000 * i for i in range(6)]
DEVICE_VTABLE, BUFFER_VTABLE = HEAP + 0x6000, HEAP + 0x7000
RELEASE, CREATE = STUBS, STUBS + 0x10
SYMBOLS = {"?g_vertexSizes@@3QBHB": 0x71c970, "?g_vertexFormats@@3QBKB": 0x71ca20,
           "?g_renderer@@3PAUERenderer@@A": 0x7914a8}
DYNAMIC, SIZE, BUFFER_FIELD = 2, 0x24, 0x20
FAILURE = 0x8876086c    # D3DERR_INVALIDCALL


def relocate(fn):
    code = bytearray(fn.code)
    for off, size, name, typ in fn.relocs():
        assert size == 4 and typ == 6, (name, typ)
        value = SYMBOLS[name] + struct.unpack_from("<I", code, off)[0]
        struct.pack_into("<I", code, off, value)
    return bytes(code)


def execute(image, base, starts, compiled, element, create_result):
    """Runs the functions in order on one element. Returns the calls made and the element."""
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    uc.mem_map(base, (len(image) + 0xfff) & ~0xfff)
    uc.mem_write(base, image)
    for address, size in [(COMPILED, 0x1000), (HEAP, 0x10000), (STUBS, 0x1000), (STACK, 0x10000)]:
        uc.mem_map(address, size)
    for address, code in compiled:
        uc.mem_write(address, code)

    def put(address, *values):
        uc.mem_write(address, struct.pack("<%dI" % len(values), *values))

    put(SYMBOLS["?g_renderer@@3PAUERenderer@@A"], RENDERER)
    put(RENDERER + 0x24, OWNER)
    put(OWNER + 4, DEVICE)
    put(DEVICE, DEVICE_VTABLE)
    put(OLD_BUFFER, BUFFER_VTABLE)
    put(NEW_BUFFER, BUFFER_VTABLE)
    put(BUFFER_VTABLE + 8, RELEASE)
    put(DEVICE_VTABLE + 0x68, CREATE)
    uc.mem_write(RELEASE, b"\xc2\x04\x00")
    uc.mem_write(CREATE, b"\xc2\x1c\x00")
    uc.mem_write(ELEMENT, element)
    trace = []

    def stub(uc, address, size, user):
        esp = uc.reg_read(UC_X86_REG_ESP)
        if address == RELEASE:
            trace.append(["release", *struct.unpack("<I", uc.mem_read(esp + 4, 4))])
            uc.reg_write(UC_X86_REG_EAX, 0)
        elif address == CREATE:
            args = struct.unpack("<7I", uc.mem_read(esp + 4, 28))
            trace.append(["create", *args])
            if create_result == 0:
                put(args[5], NEW_BUFFER)
            uc.reg_write(UC_X86_REG_EAX, create_result)

    uc.hook_add(UC_HOOK_CODE, stub, begin=STUBS, end=STUBS + 0xfff)
    for start in starts:
        esp = STACK + 0x8000
        put(esp, RETURN)
        uc.reg_write(UC_X86_REG_ESP, esp)
        uc.reg_write(UC_X86_REG_ECX, ELEMENT)
        uc.emu_start(start, RETURN, count=1000)
        assert uc.reg_read(UC_X86_REG_ESP) == esp + 4
    return trace, bytes(uc.mem_read(ELEMENT, SIZE))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("exe", type=Path)
    ap.add_argument("--report", type=Path, default=Path("build/vertex-buffer-reset.json"))
    args = ap.parse_args()
    data = args.exe.read_bytes()
    assert hashlib.sha1(data).hexdigest() == REFERENCE_SHA1
    root = Path(__file__).resolve().parent.parent
    pe = pefile.PE(data=data)
    image, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
    with (root / "engine/functions.csv").open() as f:
        rows = {r["name"]: int(r["address"], 16) for r in csv.DictReader(f)}
    names = ["OnDeviceLost", "OnDeviceReset"]
    original = {n: rows["EPoolElement0x24::" + n] for n in names}
    rebuilt = {n: COMPILED + 0x400 * i for i, n in enumerate(names)}
    funcs = {f.name: f for f in ObjFile(str(root / "build/game/gpu_buffers.obj")).functions}
    compiled = [(rebuilt[n], relocate(funcs["?%s@EPoolElement0x24@@QAEXXZ" % n])) for n in names]

    def table(symbol, index):
        return struct.unpack_from("<I", image, SYMBOLS[symbol] - base + 4 * index)[0]

    cases = []
    for calls in (names[:1], names[1:], names):
        for flags in (0, DYNAMIC, DYNAMIC | 1, 0xfffffffd):
            for vertex_format in range(22):
                for capacity in (1, 1000):
                    for result in (0, FAILURE):
                        buffer = 0 if calls == names[1:] else OLD_BUFFER
                        element = struct.pack("<9I", 0x80000001, vertex_format, flags, capacity, 0, 0, 0, 0, buffer)
                        old = execute(image, base, [original[n] for n in calls], [], element, result)
                        new = execute(image, base, [rebuilt[n] for n in calls], compiled, element, result)
                        # independent of both: what each step has to do
                        trace = []
                        if flags & DYNAMIC:
                            if names[0] in calls:
                                trace.append(["release", OLD_BUFFER])
                                buffer = 0
                            if names[1] in calls:
                                size = capacity * table("?g_vertexSizes@@3QBHB", vertex_format)
                                trace.append(["create", DEVICE, size, 0x208,
                                              table("?g_vertexFormats@@3QBKB", vertex_format), 0,
                                              ELEMENT + BUFFER_FIELD, 0])
                                # OB-008: a failure is ignored and leaves no buffer
                                buffer = NEW_BUFFER if result == 0 else buffer
                        expected = trace, element[:BUFFER_FIELD] + struct.pack("<I", buffer)
                        case = {"calls": calls, "flags": flags, "format": vertex_format,
                                "capacity": capacity, "create_result": result}
                        assert old == new == expected, (case, old, new, expected)
                        cases.append(dict(case, passed=True))
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps({"scope": "isolated functions with a mocked Direct3D device",
                                       "binary_sha256": hashlib.sha256(data).hexdigest(),
                                       "cases": cases}, indent=2) + "\n")
    print("Passed %d lost-device original-vs-reconstructed x86 cases" % len(cases))


if __name__ == "__main__":
    main()
