#!/usr/bin/env python3
"""Original/rebuilt Vector3 helpers against independent float expectations.

Covers operator+=, operator-=, operator*=, Cross, Dot, LengthSq, the scalar-first
operator* and DistanceSq
with ordinary, signed-zero, huge, tiny, infinite and NaN components. Original and
rebuilt results must agree bit for bit, and each must agree with a float32 model
computed here. Synthetic memory only; this is not gameplay verification.
"""
import argparse
import hashlib
import itertools
import json
import math
from pathlib import Path
import random
import struct
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX,
    UC_X86_REG_ECX, UC_X86_REG_EDI, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP)
from coff import ObjFile
from native_index import load_reference

ROOT = Path(__file__).resolve().parents[1]
CODE, DATA, STACK, STOP = 0x1000000, 0x2000000, 0x3000000, 0x2100000
A, B, OUT, SPILL = DATA, DATA+0x40, DATA+0x80, DATA+0xc0
# name: (mangled symbol, original address, convention)
TARGETS = {
    'operator+=': ('??YVector3@@QAEAAU0@ABU0@@Z', 0x004130b0, 'compound'),
    'operator-=': ('??ZVector3@@QAEAAU0@ABU0@@Z', 0x00413100, 'compound'),
    # Inline in engine.h, so taken from matrix.obj rather than vector3.obj.
    'Cross': ('?Cross@Vector3@@QBE?AU1@ABU1@@Z', 0x00418a10, 'cross'),
    'operator*': ('??D@YA?AUVector3@@MABU0@@Z', 0x004135c0, 'scale'),
    'DistanceSq': ('?DistanceSq@@YAMABUVector3@@0@Z', 0x00401850, 'distance'),
    'Dot': ('?Dot@Vector3@@QBEMABU1@@Z', 0x00401900, 'dot'),
    'LengthSq': ('?LengthSq@Vector3@@QBEMXZ', 0x00422a10, 'lengthsq'),
    'operator*=': ('??XVector3@@QAEAAU0@M@Z', 0x00413150, 'scaleassign'),
}
INLINE = {'Cross', 'operator*'}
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
SPECIAL = [0.0, -0.0, 1.0, -1.5, 0.1, 3.0e38, -3.0e38, 1.0e-38, 1.0e-45, math.inf, -math.inf, math.nan]


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def model(name, a, b, s):
    """Expected float32 results. x87 keeps extended precision inside one
    expression, so each component is computed in double and rounded once."""
    def r(x):
        try:
            return f32(x)
        except OverflowError:
            return math.copysign(math.inf, x)
    if name=='operator+=':
        return [r(a[i]+b[i]) for i in range(3)]
    if name=='operator-=':
        return [r(a[i]-b[i]) for i in range(3)]
    if name=='Cross':
        return [r(a[1]*b[2]-a[2]*b[1]), r(a[2]*b[0]-a[0]*b[2]), r(a[0]*b[1]-a[1]*b[0])]
    if name=='operator*':
        return [r(s*b[i]) for i in range(3)]
    if name=='Dot':
        return [r(a[0]*b[0]+a[1]*b[1]+a[2]*b[2])]
    if name=='LengthSq':
        return [r(a[0]*a[0]+a[1]*a[1]+a[2]*a[2])]
    if name=='operator*=':
        return [r(a[i]*s) for i in range(3)]
    d = [a[i]-b[i] for i in range(3)]
    return [r(d[0]*d[0]+d[1]*d[1]+d[2]*d[2])]


def close3(a, b, tol=1e-5):
    return all(math.isclose(x, y, rel_tol=tol, abs_tol=tol) for x, y in zip(a, b))


def close(got, want):
    """Exact float32 agreement, sign of zero included; any NaN matches NaN."""
    if math.isnan(want):
        return math.isnan(got)
    return bits(got)==bits(want)


def execute(pe, code, address, convention, a, b, s):
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    if code is None:
        image, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
        uc.mem_map(base, (len(image)+4095)&~4095)
        uc.mem_write(base, image)
        start = address
    else:
        uc.mem_map(CODE, 0x1000)
        uc.mem_write(CODE, code)
        start = CODE
    for region in (DATA, STACK, STOP):
        uc.mem_map(region, 0x10000)
    uc.mem_write(DATA, b'\xa5'*0x10000)
    uc.mem_write(STACK, b'\x5a'*0x10000)
    uc.mem_write(A, struct.pack('<3f', *a))
    uc.mem_write(B, struct.pack('<3f', *b))
    # Return lands on `fstp dword [SPILL]` so a float result in st(0) is visible.
    uc.mem_write(STOP, b'\xd9\x1d'+struct.pack('<I', SPILL)+b'\xf4')
    sp = STACK+0x8000
    if convention=='compound':
        args, pops = [B], 4
        uc.reg_write(UC_X86_REG_ECX, A)
    elif convention=='cross':
        args, pops = [OUT, B], 8
        uc.reg_write(UC_X86_REG_ECX, A)
    elif convention=='scale':
        args, pops = [OUT, bits(s), B], 0
    elif convention=='dot':
        args, pops = [B], 4
        uc.reg_write(UC_X86_REG_ECX, A)
    elif convention=='lengthsq':
        args, pops = [], 0
        uc.reg_write(UC_X86_REG_ECX, A)
    elif convention=='scaleassign':
        args, pops = [bits(s)], 4
        uc.reg_write(UC_X86_REG_ECX, A)
    else:
        args, pops = [A, B], 0
    uc.mem_write(sp, struct.pack('<%dI' % (len(args)+1), STOP, *args))
    saved = {UC_X86_REG_EBP:0x12345678, UC_X86_REG_EBX:0x23456789,
        UC_X86_REG_ESI:0x3456789a, UC_X86_REG_EDI:0x456789ab}
    for reg, value in saved.items():
        uc.reg_write(reg, value)
    uc.reg_write(UC_X86_REG_ESP, sp)
    end = STOP+6 if convention in ('distance', 'dot', 'lengthsq') else STOP
    uc.emu_start(start, end, count=10000)
    assert uc.reg_read(UC_X86_REG_EIP)==end
    assert uc.reg_read(UC_X86_REG_ESP)==sp+4+pops
    assert all(uc.reg_read(reg)==value for reg, value in saved.items())
    eax = uc.reg_read(UC_X86_REG_EAX)
    if convention in ('compound', 'scaleassign'):
        assert eax==A
        raw = bytes(uc.mem_read(A, 12))
        assert bytes(uc.mem_read(B, 12))==struct.pack('<3f', *b)
    elif convention in ('cross', 'scale'):
        assert eax==OUT
        raw = bytes(uc.mem_read(OUT, 12))
        assert bytes(uc.mem_read(A, 12))==struct.pack('<3f', *a)
        assert bytes(uc.mem_read(B, 12))==struct.pack('<3f', *b)
    else:
        assert bytes(uc.mem_read(A, 12))==struct.pack('<3f', *a)
        assert bytes(uc.mem_read(B, 12))==struct.pack('<3f', *b)
        raw = bytes(uc.mem_read(SPILL, 4))
    return raw


def scenarios():
    special = [f32(x) for x in SPECIAL]
    rng = random.Random(0x56656333)
    for a, b, s in itertools.product(VECTORS, VECTORS, SCALARS[:2]):
        yield list(a), list(b), s
    for s, b in itertools.product(SCALARS, VECTORS):
        yield [1.0, 2.0, 3.0], list(b), s
    for x, y in itertools.product(special, repeat=2):
        yield [x, 1.0, y], [y, x, -2.0], x
    for _ in range(600):
        def v():
            return [f32(rng.uniform(-1, 1)*10.0**rng.randint(-6, 6)) for _ in range(3)]
        yield v(), v(), f32(rng.uniform(-100, 100))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('exe', type=Path)
    ap.add_argument('--report', type=Path, default=ROOT/'build/vector3/behavior.json')
    args = ap.parse_args()
    if not any(args.report.resolve().is_relative_to(ROOT/d) for d in ('build','.local')):
        ap.error('report must stay under ignored build/ or .local/')
    raw, pe = load_reference(args.exe)
    paths = [ROOT/'build/game/vector3.obj', ROOT/'build/game/matrix.obj']
    own, inline = ({f.name: f for f in ObjFile(str(p)).functions} for p in paths)
    cases = []
    for name, (symbol, address, convention) in TARGETS.items():
        function = (inline if name in INLINE else own)[symbol]
        assert not list(function.relocs()), name
        for i, (a, b, s) in enumerate(scenarios()):
            original = execute(pe, None, address, convention, a, b, s)
            rebuilt = execute(pe, bytes(function.code), address, convention, a, b, s)
            assert original==rebuilt, (name, i, a, b, s)
            got = struct.unpack('<%df' % (len(original)//4), original)
            want = model(name, a, b, s)
            assert all(close(g, w) for g, w in zip(got, want)), (name, i, a, b, s, got, want)
            cases.append(dict(function=name, case=i, passed=True))
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(dict(binary_sha256=hashlib.sha256(raw).hexdigest(),
        object_sha256={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}, scope=__doc__, cases=cases),indent=2)+'\n')
    print('Passed %d Vector3 differential cases' % len(cases))


if __name__=='__main__':
    main()
