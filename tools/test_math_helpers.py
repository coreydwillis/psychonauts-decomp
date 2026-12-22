#!/usr/bin/env python3
"""Original/rebuilt EMatrix::TransformVector, Color::operator/= and
EMeshEntity::IsCurrentAction against independent expectations.

TransformVector applies the rotation rows of a 4x4 matrix and ignores the
translation row; Color::operator/= multiplies four floats by one reciprocal;
IsCurrentAction compares its argument with the int at +0xb0. Original and
rebuilt results must agree bit for bit and match the model computed here.
Synthetic memory only; this is not gameplay verification.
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
THIS, ARG, OUT = DATA, DATA+0x100, DATA+0x200
TARGETS = {
    'EMatrix::TransformVector': ('entity_mesh', '?TransformVector@EMatrix@@QBE?AUVector3@@ABU2@@Z', 0x004137f0),
    'Color::operator/=': ('color', '??_0Color@@QAEAAU0@M@Z', 0x005061a0),
    'EMeshEntity::IsCurrentAction': ('action_table', '?IsCurrentAction@EMeshEntity@@QAE_NH@Z', 0x00441bf0),
}
SPECIAL = [0.0, -0.0, 1.0, -1.5, 0.1, 3.0e38, -3.0e38, 1.0e-38, 1.0e-45, math.inf, -math.inf, math.nan]


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def r32(x):
    try:
        return f32(x)
    except OverflowError:
        return math.copysign(math.inf, x)


def same(got, want):
    """Exact float32 agreement, sign of zero included; any NaN matches NaN."""
    if math.isnan(want):
        return math.isnan(got)
    return bits(got)==bits(want)


def model(name, case):
    if name=='EMatrix::TransformVector':
        m, v = case['matrix'], case['vector']
        # x87 keeps each component's sum in extended precision; one rounding.
        return [r32(v[0]*m[0][j] + v[1]*m[1][j] + v[2]*m[2][j]) for j in range(3)]
    if name=='Color::operator/=':
        d = case['divisor']
        inv = math.copysign(math.inf, d) if d==0 else r32(1.0/d)
        return [r32(c*inv) for c in case['color']]
    return [int(case['index']==case['current'])]


def execute(pe, code, address, name, case):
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
    sp = STACK+0x8000
    if name=='EMatrix::TransformVector':
        uc.mem_write(THIS, b''.join(struct.pack('<4f', *row) for row in case['matrix']))
        uc.mem_write(ARG, struct.pack('<3f', *case['vector']))
        args, pops = [OUT, ARG], 8
    elif name=='Color::operator/=':
        uc.mem_write(THIS, struct.pack('<4f', *case['color']))
        args, pops = [bits(case['divisor'])], 4
    else:
        uc.mem_write(THIS+0xb0, struct.pack('<i', case['current']))
        args, pops = [case['index'] & 0xffffffff], 4
    before = bytes(uc.mem_read(DATA, 0x300))
    uc.mem_write(sp, struct.pack('<%dI' % (len(args)+1), STOP, *args))
    saved = {UC_X86_REG_EBP:0x12345678, UC_X86_REG_EBX:0x23456789,
        UC_X86_REG_ESI:0x3456789a, UC_X86_REG_EDI:0x456789ab}
    for reg, value in saved.items():
        uc.reg_write(reg, value)
    uc.reg_write(UC_X86_REG_ECX, THIS)
    uc.reg_write(UC_X86_REG_ESP, sp)
    uc.emu_start(start, STOP, count=10000)
    assert uc.reg_read(UC_X86_REG_EIP)==STOP
    assert uc.reg_read(UC_X86_REG_ESP)==sp+4+pops
    assert all(uc.reg_read(reg)==value for reg, value in saved.items())
    eax = uc.reg_read(UC_X86_REG_EAX)
    after = bytes(uc.mem_read(DATA, 0x300))
    if name=='EMatrix::TransformVector':
        assert eax==OUT
        assert after[:0x200]==before[:0x200] and after[0x20c:]==before[0x20c:]
        return after[0x200:0x20c], None
    if name=='Color::operator/=':
        assert eax==THIS
        assert after[0x10:]==before[0x10:]
        return after[:0x10], None
    assert after==before
    return b'', eax & 0xff


def scenarios(name):
    rng = random.Random(0x4d617468)
    special = [f32(x) for x in SPECIAL]
    def rand():
        return f32(rng.uniform(-1, 1)*10.0**rng.randint(-6, 6))
    if name=='EMatrix::TransformVector':
        identity = [[1.0, 0, 0, 0], [0, 1.0, 0, 0], [0, 0, 1.0, 0], [7.0, -8.0, 9.0, 1.0]]
        for x, y in itertools.product(special, repeat=2):
            yield dict(matrix=identity, vector=[x, y, 1.0])
            yield dict(matrix=[[x, y, 0.5, 0], [y, 1.0, x, 0], [2.0, x, y, 0], [x, y, x, y]], vector=[1.0, -2.0, 0.25])
        for _ in range(500):
            yield dict(matrix=[[rand() for _ in range(4)] for _ in range(4)], vector=[rand() for _ in range(3)])
    elif name=='Color::operator/=':
        for d, c in itertools.product(special, special):
            yield dict(color=[c, 255.0, 0.5, -c], divisor=d)
        for d in (255.0, 1.0, 2.0, 3.0, 128.0, 0.1):
            for _ in range(40):
                yield dict(color=[f32(rng.uniform(0, 255)) for _ in range(4)], divisor=d)
        for _ in range(300):
            yield dict(color=[rand() for _ in range(4)], divisor=rand())
    else:
        values = [-1, 0, 1, 2, 0x7fffffff, -0x80000000, 0xff, 0x100]
        for index, current in itertools.product(values, repeat=2):
            yield dict(index=index, current=current)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('exe', type=Path)
    ap.add_argument('--report', type=Path, default=ROOT/'build/math-helpers/behavior.json')
    args = ap.parse_args()
    if not any(args.report.resolve().is_relative_to(ROOT/d) for d in ('build','.local')):
        ap.error('report must stay under ignored build/ or .local/')
    raw, pe = load_reference(args.exe)
    objects, cases = {}, []
    for name, (obj, symbol, address) in TARGETS.items():
        path = ROOT/'build/game'/(obj+'.obj')
        objects[path.name] = hashlib.sha256(path.read_bytes()).hexdigest()
        function = [f for f in ObjFile(str(path)).functions if f.name==symbol]
        assert len(function)==1 and not list(function[0].relocs()), name
        for i, case in enumerate(scenarios(name)):
            original = execute(pe, None, address, name, case)
            rebuilt = execute(pe, bytes(function[0].code), address, name, case)
            assert original==rebuilt, (name, i, case)
            memory, flag = original
            got = struct.unpack('<%df' % (len(memory)//4), memory) if memory else [flag]
            want = model(name, case)
            if memory:
                assert all(same(g, w) for g, w in zip(got, want)), (name, i, case, got, want)
            else:
                assert list(got)==want, (name, i, case, got, want)
            cases.append(dict(function=name, case=i, passed=True))
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(dict(binary_sha256=hashlib.sha256(raw).hexdigest(),
        object_sha256=objects, scope=__doc__, cases=cases), indent=2)+'\n')
    print('Passed %d math helper differential cases' % len(cases))


if __name__=='__main__':
    main()
