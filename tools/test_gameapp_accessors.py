#!/usr/bin/env python3
"""Original/rebuilt GameApp camera and render-channel accessors against
independent expectations.

GetCameraByIndex returns m_cameras + index * 0xab0, GetChannel returns
this + 0x8c98 + index * 0x40, GetCamera reads the camera of channel 0,
GetRenderCamera and SetRenderCamera read and write the pointer at +0x8c90.
Synthetic memory only; this is not gameplay verification.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX,
    UC_X86_REG_ECX, UC_X86_REG_EDI, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP)
from coff import ObjFile
from native_index import load_reference
from test_diagnostics import relocate

ROOT = Path(__file__).resolve().parents[1]
CODE, GAME, STACK, STOP = 0x1000000, 0x2000000, 0x3000000, 0x4000000
GAME_SIZE = 0x10000
GET_CHANNEL = 0x004fa580
TARGETS = {
    'GameApp::GetCameraByIndex': ('?GetCameraByIndex@GameApp@@QAEPAUECamera@@H@Z', 0x004fa560),
    'GameApp::GetChannel': ('?GetChannel@GameApp@@QAEPAUERenderChannel@@I@Z', 0x004fa580),
    'GameApp::GetCamera': ('?GetCamera@GameApp@@QAEPAUECamera@@XZ', 0x004fa5a0),
    'GameApp::GetRenderCamera': ('?GetRenderCamera@GameApp@@QAEPAUECamera@@XZ', 0x0050e570),
    'GameApp::SetRenderCamera': ('?SetRenderCamera@GameApp@@QAEXPAUECamera@@@Z', 0x0050e550),
}
INDICES = [0, 1, 2, 5, 11, 12, 0x3fffff, 0x7fffffff, 0x80000000, 0xffffffff]
POINTERS = [0, 1, 0x12345678, 0x80000000, 0xfffffff0, 0xffffffff]


def expected(name, case):
    if name=='GameApp::GetCameraByIndex':
        return (case['cameras'] + case['index']*0xab0) & 0xffffffff, None
    if name=='GameApp::GetChannel':
        return (GAME + 0x8c98 + (case['index'] << 6)) & 0xffffffff, None
    if name=='GameApp::GetCamera':
        return case['channel0'], None
    if name=='GameApp::GetRenderCamera':
        return case['render'], None
    return None, case['camera']


def execute(pe, code, address, name, case):
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    image, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
    uc.mem_map(base, (len(image)+4095)&~4095)
    uc.mem_write(base, image)
    start = address
    if code is not None:
        uc.mem_map(CODE, 0x1000)
        uc.mem_write(CODE, code)
        start = CODE
    for region, size in ((GAME, GAME_SIZE), (STACK, 0x10000), (STOP, 0x1000)):
        uc.mem_map(region, size)
    uc.mem_write(GAME, b'\xa5'*GAME_SIZE)
    uc.mem_write(GAME+0x8c8c, struct.pack('<III', case.get('cameras', 0), case.get('render', 0), 0xa5a5a5a5))
    uc.mem_write(GAME+0x8c98, struct.pack('<I', case.get('channel0', 0)))
    before = bytes(uc.mem_read(GAME, GAME_SIZE))
    sp = STACK+0x8000
    if name in ('GameApp::GetCameraByIndex', 'GameApp::GetChannel'):
        args = [case['index']]
    elif name=='GameApp::SetRenderCamera':
        args = [case['camera']]
    else:
        args = []
    uc.mem_write(sp, struct.pack('<%dI' % (len(args)+1), STOP, *args))
    saved = {UC_X86_REG_EBP:0x12345678, UC_X86_REG_EBX:0x23456789,
        UC_X86_REG_ESI:0x3456789a, UC_X86_REG_EDI:0x456789ab}
    for reg, value in saved.items():
        uc.reg_write(reg, value)
    uc.reg_write(UC_X86_REG_ECX, GAME)
    uc.reg_write(UC_X86_REG_ESP, sp)
    uc.emu_start(start, STOP, count=10000)
    assert uc.reg_read(UC_X86_REG_EIP)==STOP
    assert uc.reg_read(UC_X86_REG_ESP)==sp+4+4*len(args)
    assert all(uc.reg_read(reg)==value for reg, value in saved.items())
    after = bytes(uc.mem_read(GAME, GAME_SIZE))
    if name=='GameApp::SetRenderCamera':
        assert after[:0x8c90]==before[:0x8c90] and after[0x8c94:]==before[0x8c94:]
        return None, struct.unpack_from('<I', after, 0x8c90)[0]
    assert after==before
    return uc.reg_read(UC_X86_REG_EAX), None


def scenarios(name):
    if name=='GameApp::GetCameraByIndex':
        for cameras in (0, 0x5000000, 0xfffff000):
            for index in INDICES:
                yield dict(cameras=cameras, index=index)
    elif name=='GameApp::GetChannel':
        for index in INDICES:
            yield dict(index=index)
    elif name=='GameApp::GetCamera':
        for pointer in POINTERS:
            yield dict(channel0=pointer)
    elif name=='GameApp::GetRenderCamera':
        for pointer in POINTERS:
            yield dict(render=pointer)
    else:
        for old in POINTERS[:3]:
            for pointer in POINTERS:
                yield dict(render=old, camera=pointer)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('exe', type=Path)
    ap.add_argument('--report', type=Path, default=ROOT/'build/gameapp-accessors/behavior.json')
    args = ap.parse_args()
    if not any(args.report.resolve().is_relative_to(ROOT/d) for d in ('build','.local')):
        ap.error('report must stay under ignored build/ or .local/')
    raw, pe = load_reference(args.exe)
    path = ROOT/'build/game/gameapp.obj'
    functions = {f.name: f for f in ObjFile(str(path)).functions}
    cases = []
    for name, (symbol, address) in TARGETS.items():
        function = functions[symbol]
        # GetCamera calls GetChannel; bind that call to the original body.
        code = relocate(function, CODE, {TARGETS['GameApp::GetChannel'][0]: GET_CHANNEL})
        for i, case in enumerate(scenarios(name)):
            original = execute(pe, None, address, name, case)
            rebuilt = execute(pe, code, address, name, case)
            assert original==rebuilt==expected(name, case), (name, i, case, original, rebuilt)
            cases.append(dict(function=name, case=i, passed=True))
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(dict(binary_sha256=hashlib.sha256(raw).hexdigest(),
        object_sha256={path.name: hashlib.sha256(path.read_bytes()).hexdigest()}, scope=__doc__, cases=cases), indent=2)+'\n')
    print('Passed %d GameApp accessor differential cases' % len(cases))


if __name__=='__main__':
    main()
