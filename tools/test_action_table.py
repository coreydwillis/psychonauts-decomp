#!/usr/bin/env python3
"""Action-table lookups and actor action switching against independent expectations.

All thirteen reconstructed bodies run together on synthetic tables. Wrapper cases
mock the main switch (0x00440c70); dedicated switch cases execute it with the real
lookups and step-advance wrapper. The single-step dispatcher (0x00441240) and the
actor's virtual slot 0x24 are always mocks that record arguments, clobber volatile
registers and return scripted results. Real ActionFile parsing, animation,
Lua callbacks, notifications, timing and gameplay are excluded.
"""
import argparse
import hashlib
import itertools
import json
from pathlib import Path
import random
import struct

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX,
    UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EDI, UC_X86_REG_EIP,
    UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_EFLAGS)

from coff import ObjFile
from native_index import load_reference
from objmatch import demangle
from test_diagnostics import relocate

ROOT = Path(__file__).resolve().parents[1]
CODE, HEAP, STACK, STOP = 0x1000000, 0x2000000, 0x3000000, 0x2100000
SIZE = 0x8000
TABLE, ROWS, MATRIX, INSTRUCTIONS = HEAP+0x100, HEAP+0x200, HEAP+0x400, HEAP+0x1000
NAMES, QUERY, ACTOR, STEP, STATE = HEAP+0x2000, HEAP+0x3000, HEAP+0x4000, HEAP+0x5000, HEAP+0x5100
EMPTY_STRING, INIT_STRING = 0x703d3d, 0x70438c
CURSOR, VTABLE, VIRTUAL = HEAP+0x5200, HEAP+0x5300, STOP+0x200
DEBUG_CHANNELS = 0x7957b8
GLOBALS = {'?g_debugChannels@@3PAUEDebugChannel@@A': DEBUG_CHANNELS,
    '?g_actionIdleGeneral@@3HA': 0x77e958, '?g_actionJump@@3HA': 0x77e968,
    '?g_actionMovement@@3HA': 0x77e99c, '?g_actionStand@@3HA': 0x77e9ec}
STRINGS = {b'': EMPTY_STRING, b'Init': INIT_STRING}
ORIGINAL = {
    'EActionCursor::EActionCursor': (0x407b70, 4),
    'EActionTable::GetRow': (0x407cf0, 4),
    'EActionTable::GetName': (0x407d30, 4),
    'EActionTable::FindAction': (0x407d70, 4),
    'EActionTable::GetEntryTransition': (0x407e20, 4),
    'EActionTable::GetExitTransition': (0x407e50, 4),
    'EActionTable::GetTransition': (0x407e80, 8),
    'EMeshEntity::GetActionState': (0x440ac0, 4),
    'EMeshEntity::ChangeAction': (0x440b30, 16),
    'EMeshEntity::SetNewActionState': (0x440bb0, 16),
    'EMeshEntity::SetNewAction': (0x440c00, 8),
    'EMeshEntity::AdvanceStep': (0x441b00, 8),
    'EMeshEntity::SwitchAction': (0x440c70, 12),
}
MOCKS = {'EMeshEntity::SwitchAction': (0x440c70, 12), 'EMeshEntity::ExecuteStep': (0x441240, 8)}
NAME_SETS = [
    [b'Idle', b'Walk', b'Run', b'Jump', b'Fall', b'Land', b'Talk', b'Wave'],
    [b'Idle', b'idle', b'Idle', b'', b'Id', b'IdleLong'],
    [b'A'],
    [],
]
QUERIES = [b'Idle', b'idle', b'IDLE', b'Walk', b'Wave', b'', b'Id', b'IdleLong', b'IdleLonger',
           b'Missing', b'A', b'Ru', b'Runs', b'Talk']


def put(memory, address, value, fmt='<I'):
    struct.pack_into(fmt, memory, address-HEAP, value & 0xffffffff if fmt == '<I' else value)


def get(memory, address):
    return struct.unpack_from('<I', memory, address-HEAP)[0]


def build_table(names, flags=0x15, matrix=None, entry=0, exit_=0, count=None):
    """Synthetic table memory; returns (memory, name pointers)."""
    memory = bytearray(b'\xa5'*SIZE)
    count = len(names) if count is None else count
    put(memory, TABLE, (count << 5) | flags)
    put(memory, TABLE+4, 0x11111111)
    put(memory, TABLE+8, ROWS)
    put(memory, TABLE+0xc, MATRIX)
    put(memory, TABLE+0x10, 0x22222222)
    put(memory, TABLE+0x14, 0x33333333)
    put(memory, TABLE+0x18, INSTRUCTIONS)
    struct.pack_into('<HH', memory, TABLE+0x1c-HEAP, entry, exit_)
    pointers, cursor = [], NAMES
    for i, name in enumerate(names):
        memory[cursor-HEAP:cursor-HEAP+len(name)+1] = name+b'\0'
        pointers.append(cursor)
        put(memory, ROWS+8*i, cursor)
        put(memory, ROWS+8*i+4, 0x44440000+i)
        cursor += 0x20
    for i, value in enumerate(matrix or []):
        struct.pack_into('<H', memory, MATRIX+2*i-HEAP, value)
    return memory, pointers


class Runner:
    def __init__(self, pe, obj, rebuilt, real_switch=False):
        self.uc = uc = Uc(UC_ARCH_X86, UC_MODE_32)
        image, base = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
        uc.mem_map(base, (len(image)+4095) & ~4095)
        uc.mem_write(base, image)
        for address, size in [(CODE, 0x4000), (HEAP, SIZE), (STACK, 0x10000), (STOP, 0x1000)]:
            uc.mem_map(address, size)
        self.entries = {name: (CODE+i*0x400 if rebuilt else va)
                        for i, (name, (va, _)) in enumerate(ORIGINAL.items())}
        self.mocks = {name: va for name, (va, _) in MOCKS.items()
                      if not (real_switch and name == 'EMeshEntity::SwitchAction')}
        if not real_switch:
            self.entries['EMeshEntity::SwitchAction'] = MOCKS['EMeshEntity::SwitchAction'][0]
        for name, va in self.mocks.items():
            uc.mem_write(va, b'\xc2'+struct.pack('<H', MOCKS[name][1]))
        uc.mem_write(VIRTUAL, b'\xc3')
        if rebuilt:
            functions = {demangle(f.name): f for f in obj.functions if demangle(f.name) in self.entries}
            symbols = {}
            for f in functions.values():
                for _, _, symbol, _ in f.relocs():
                    name = demangle(symbol)
                    if name in self.entries:
                        symbols[symbol] = self.entries[name]
                    elif name in MOCKS:
                        symbols[symbol] = MOCKS[name][0]
                    elif symbol in GLOBALS:
                        symbols[symbol] = GLOBALS[symbol]
            referenced = {symbol for f in functions.values() for _, _, symbol, _ in f.relocs()}
            for sym in obj.symbols:
                name = obj.qualified(sym)
                if sym.name.startswith('$SG') and sym.section > 0 and name in referenced:
                    # Compiled-out debug format strings are never referenced.
                    data = obj.section(sym.section).data
                    text = data[sym.value:data.index(b'\0', sym.value)]
                    assert pe.get_data(STRINGS[text]-base, len(text)+1) == text+b'\0'
                    symbols[name] = STRINGS[text]
            for name, va in self.entries.items():
                if name in functions and va not in self.mocks.values():
                    uc.mem_write(va, relocate(functions[name], va, symbols))
        uc.hook_add(UC_HOOK_CODE, self.callback, begin=0x440000, end=0x442000)
        uc.hook_add(UC_HOOK_CODE, self.callback, begin=VIRTUAL, end=VIRTUAL)

    def callback(self, uc, address, size, user):
        sp = uc.reg_read(UC_X86_REG_ESP)
        arg = lambda n: struct.unpack('<I', uc.mem_read(sp+4*n, 4))[0]
        if address == VIRTUAL:
            self.trace.append(['virtual', uc.reg_read(UC_X86_REG_ECX)])
            result = 0
        elif address == self.mocks.get('EMeshEntity::SwitchAction'):
            self.trace.append(['switch', uc.reg_read(UC_X86_REG_ECX), arg(1), arg(2), arg(3)])
            result = self.s.get('switch_result', 1)
        elif address == MOCKS['EMeshEntity::ExecuteStep'][0]:
            step = arg(1)
            instruction, elapsed = struct.unpack('<II', uc.mem_read(step, 8))
            where = step if HEAP <= step < HEAP+SIZE else 'stack'
            self.trace.append(['execute', uc.reg_read(UC_X86_REG_ECX), where, arg(2), instruction, elapsed])
            script = self.s['script']
            calls = sum(1 for event in self.trace if event[0] == 'execute')
            result, effect = script[min(calls-1, len(script)-1)]
            if effect == 'clear':
                uc.mem_write(step, struct.pack('<I', 0))
            elif effect == 'elapsed':
                uc.mem_write(step+4, struct.pack('<I', 7))
            elif effect == 'retarget':
                uc.mem_write(ACTOR+0xb0, struct.pack('<I', self.s['retarget'] & 0xffffffff))
        else:
            return
        uc.reg_write(UC_X86_REG_EAX, 0xabcdef00 | result)
        uc.reg_write(UC_X86_REG_ECX, 0x87654321)
        uc.reg_write(UC_X86_REG_EDX, 0xfedcba98)

    def run(self, s, memory, this, args):
        uc = self.uc
        self.s, self.trace = s, []
        uc.mem_write(HEAP, bytes(memory))
        for address, value in s.get('globals', {}).items():
            uc.mem_write(int(address, 16), struct.pack('<I', value & 0xffffffff))
        uc.mem_write(STACK, b'\x5a'*0x10000)
        sp = STACK+0x8000
        uc.mem_write(sp, struct.pack('<%dI' % (len(args)+1), STOP, *[a & 0xffffffff for a in args]))
        saved = {UC_X86_REG_EBP: 0x12345678, UC_X86_REG_EBX: 0x23456789,
                 UC_X86_REG_ESI: 0x3456789a, UC_X86_REG_EDI: 0x456789ab}
        for reg, value in saved.items():
            uc.reg_write(reg, value)
        uc.reg_write(UC_X86_REG_EAX, 0x11223344)
        uc.reg_write(UC_X86_REG_EDX, 0x55667788)
        uc.reg_write(UC_X86_REG_ECX, this)
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 2)
        uc.emu_start(self.entries[s['function']], STOP, count=20000)
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == sp+4+ORIGINAL[s['function']][1]
        assert all(uc.reg_read(reg) == value for reg, value in saved.items())
        return bytes(uc.mem_read(HEAP, SIZE)), self.trace, uc.reg_read(UC_X86_REG_EAX)


def find(names, query):
    return next((i for i, name in enumerate(names) if name == query), 0xffff)


def table_cases():
    """Lookups on the table object; expectations come from Python list semantics."""
    for names, query in itertools.product(NAME_SETS, QUERIES):
        memory, _ = build_table(names)
        memory[QUERY-HEAP:QUERY-HEAP+len(query)+1] = query+b'\0'
        yield (dict(function='EActionTable::FindAction', names=[n.decode() for n in names],
                    query=query.decode()), memory, TABLE, [QUERY], 0xffff, find(names, query))
    for names, index in itertools.product(NAME_SETS, list(range(10))+[0xffff]):
        memory, pointers = build_table(names)
        for high in (0, 0xabcd0000):
            row = ROWS+8*index if index < len(names) else 0
            name = pointers[index] if index < len(names) else 0
            base = dict(names=[n.decode() for n in names], index=index, high=high)
            yield dict(base, function='EActionTable::GetRow'), memory, TABLE, [high | index], None, row
            yield dict(base, function='EActionTable::GetName'), memory, TABLE, [high | index], None, name
    rng = random.Random(0x407e80)
    for count, flags in itertools.product((0, 1, 4, 9), (0, 0x1f)):
        matrix = [rng.choice([0xffff, rng.randrange(0, 0x40), rng.randrange(0x40, 0xffff)])
                  for _ in range(count*count)]
        memory, _ = build_table([b'x']*count, flags, matrix, entry=count-1 if count else 0, exit_=0)
        for source, target in itertools.product(list(range(count+2))+[0xffff], list(range(count+2))+[0xffff]):
            valid = source < count and target < count
            value = matrix[source*count+target] if valid else 0xffff
            want = 0 if value == 0xffff else INSTRUCTIONS+24*value
            base = dict(count=count, flags=flags, source=source, target=target)
            yield (dict(base, function='EActionTable::GetTransition'), memory, TABLE,
                   [0x12340000 | source, 0x56780000 | target], None, want)
        entry = count-1 if count else 0
        for target in list(range(count+2))+[0xffff]:
            for kind, start in (('Entry', entry), ('Exit', 0)):
                valid = start < count and target < count
                value = matrix[start*count+target] if valid else 0xffff
                want = 0 if value == 0xffff else INSTRUCTIONS+24*value
                yield (dict(function='EActionTable::Get%sTransition' % kind, count=count, flags=flags,
                            start=start, target=target), memory, TABLE, [0x9abc0000 | target], None, want)


def actor_memory(names, table, current):
    memory, pointers = build_table(names)
    put(memory, ACTOR+0xac, TABLE if table else 0)
    put(memory, ACTOR+0xb0, current)
    memory[QUERY-HEAP:QUERY-HEAP+8] = b'Walk\0\0\0\0'
    memory[STATE-HEAP:STATE-HEAP+6] = b'State\0'
    return memory, pointers


def actor_cases():
    names = NAME_SETS[0]
    for table, current, index in itertools.product((False, True), (0, 3, 7, 0x10000), (-1, 0, 1, 7, 8, 0x10001)):
        memory, pointers = actor_memory(names, table, current)
        resolved = (current if index == -1 else index) & 0xffff
        want = pointers[resolved] if table and resolved < len(names) else 0
        yield (dict(function='EMeshEntity::GetActionState', table=table, current=current, index=index),
               memory, ACTOR, [index], None, want, [])
    for table, current, query, flag, result in itertools.product(
            (False, True), (1, 0xffff, 0x10001), (b'Walk', b'Missing', b'walk'), (0, 1), (0, 1)):
        memory, _ = actor_memory(names, table, current)
        memory[QUERY-HEAP:QUERY-HEAP+len(query)+1] = query+b'\0'
        index = find(names, query)
        trace, want = [], 0
        if table:
            if current == index:
                want = 1
            elif index != 0xffff:
                trace, want = [['switch', ACTOR, index, flag, 0]], result
        yield (dict(function='EMeshEntity::SetNewAction', table=table, current=current,
                    query=query.decode(), flag=flag, switch_result=result),
               memory, ACTOR, [QUERY, 0xffffff00 | flag], 0xff, want, trace)
    for table, current, query, debug, flag, state in itertools.product(
            (False, True), (1, 0xffff), (b'Walk', b'Missing'), (0, 1), (0, 1), (0, STATE)):
        memory, _ = actor_memory(names, table, current)
        memory[QUERY-HEAP:QUERY-HEAP+len(query)+1] = query+b'\0'
        index = find(names, query)
        trace, want = [], 0
        if table:
            if index == current:
                want = 1
            else:
                trace, want = [['switch', ACTOR, index, flag, state]], 1
        yield (dict(function='EMeshEntity::SetNewActionState', table=table, current=current,
                    query=query.decode(), debug=debug, flag=flag, state=state),
               memory, ACTOR, [QUERY, debug, 0xffffff00 | flag, state], 0xff, want, trace)
    for table, current, index, debug, flag, state in itertools.product(
            (False, True), (2, -1), (2, 5, -1, 0x10002), (0, 1, 0x100), (0, 1), (0, STATE)):
        memory, _ = actor_memory(names, table, current)
        if index == current:
            trace, want = [], 1
        else:
            trace, want = [['switch', ACTOR, index & 0xffffffff, flag, state]], 1
        yield (dict(function='EMeshEntity::ChangeAction', table=table, current=current, index=index,
                    debug=debug, flag=flag, state=state),
               memory, ACTOR, [index, debug, 0xffffff00 | flag, state], 0xff, want, trace)


def step_memory(opcodes, flags, start, elapsed):
    memory = bytearray(b'\xa5'*SIZE)
    for i, (opcode, flag) in enumerate(zip(opcodes, flags)):
        put(memory, INSTRUCTIONS+24*i, opcode)
        memory[INSTRUCTIONS+24*i+0x10-HEAP] = flag
    put(memory, STEP, 0 if start is None else INSTRUCTIONS+24*start)
    put(memory, STEP+4, elapsed)
    return memory


def expected_step(opcodes, flags, start, elapsed, flag, script):
    """Expected step state from the observed instruction semantics."""
    memory = step_memory(opcodes, flags, start, elapsed)
    position, trace = start, []
    while position is not None:
        if opcodes[position] == 8:
            position, elapsed = None, 0
            put(memory, STEP, 0)
            put(memory, STEP+4, 0)
            return memory, trace, 0
        trace.append(['execute', ACTOR, STEP, flag, INSTRUCTIONS+24*position, elapsed])
        result, effect = script[min(len(trace)-1, len(script)-1)]
        if effect == 'clear':
            position = None
            put(memory, STEP, 0)
        elif effect == 'elapsed':
            elapsed = 7
            put(memory, STEP+4, 7)
        if not result:
            if position is None:
                return memory, trace, 0
            waits = opcodes[position] == 1 and flags[position] & 1 and flags[position] & 2 and elapsed
            return memory, trace, 1 if waits else 0
        if position is None:
            return memory, trace, 0
        position, elapsed = position+1, 0
        put(memory, STEP, INSTRUCTIONS+24*position)
        put(memory, STEP+4, 0)
        if opcodes[position] == 8:
            position = None
            put(memory, STEP, 0)
    return memory, trace, 0


def step_cases():
    programs = [([8], [0]), ([1, 8], [3]), ([2, 1, 8], [0, 3]), ([1, 1, 1, 8], [1, 2, 3]),
                ([3, 4, 5, 1, 8], [0, 0, 0, 0xff])]
    scripts = [[(1, None)], [(0, None)], [(0, 'elapsed')], [(1, None), (0, 'elapsed')],
               [(0, 'clear')], [(1, 'clear')], [(1, None), (1, None), (0, None)]]
    for (opcodes, flags), script, start, elapsed, flag in itertools.product(
            programs, scripts, (None, 0, 1), (0, 3), (0, 1)):
        flags = flags+[0]*(len(opcodes)-len(flags))
        if start is not None and start >= len(opcodes):
            continue
        memory = step_memory(opcodes, flags, start, elapsed)
        want_memory, trace, want = expected_step(opcodes, flags, start, elapsed, flag, script)
        yield (dict(function='EMeshEntity::AdvanceStep', opcodes=opcodes, flags=flags, start=start,
                    elapsed=elapsed, flag=flag, script=script),
               memory, ACTOR, [STEP, 0xffffff00 | flag], 0xff, want, trace, want_memory)


SWITCH_NAMES = [b'Idle', b'Init', b'Walk', b'Run', b'Lock']
ENTRY_ACTION, EXIT_ACTION = 4, 3


def switch_memory(names, table, current, locked, matrix):
    memory, _ = build_table(names, matrix=matrix, entry=ENTRY_ACTION, exit_=EXIT_ACTION)
    for i in range(len(names)):
        put(memory, ROWS+8*i+4, 0x44440000 | (i in locked))
    for k in range(16):
        put(memory, INSTRUCTIONS+48*k, 2)
        memory[INSTRUCTIONS+48*k+0x10-HEAP] = 0
        put(memory, INSTRUCTIONS+48*k+24, 8)
    put(memory, ACTOR, VTABLE)
    put(memory, VTABLE+0x24, VIRTUAL)
    put(memory, ACTOR+0xac, TABLE if table else 0)
    put(memory, ACTOR+0xb0, current)
    put(memory, ACTOR+0xbc, CURSOR)
    return memory


def expected_switch(s, names, matrix, memory):
    """Expected actor/cursor state, built from the observed switching rules."""
    memory, trace, calls = bytearray(memory), [], [0]
    count = len(names)

    def transition(source, target):
        source, target = source & 0xffff, target & 0xffff
        if source >= count or target >= count or matrix[source*count+target] == 0xffff:
            return 0
        return INSTRUCTIONS+24*matrix[source*count+target]

    def execute(instruction, flag, where):
        # Each program is one opcode-2 instruction followed by opcode 8.
        trace.append(['execute', ACTOR, where, flag, instruction, 0])
        calls[0] += 1
        result, effect = s['script'][min(calls[0]-1, len(s['script'])-1)]
        assert result == 1
        if effect == 'retarget':
            put(memory, ACTOR+0xb0, s['retarget'])

    current = lambda: struct.unpack_from('<i', memory, ACTOR+0xb0-HEAP)[0]
    index = s['index']
    if not s['table']:
        return memory, trace, 0
    if current() == -1:
        init = find(names, b'Init')
        put(memory, ACTOR+0xb0, 0 if init == 0xffff else init)
    if current() == index:
        return memory, trace, 1
    if index == -1:
        return memory, trace, 0
    if current() in s['locked']:
        return memory, trace, 0
    target = transition(current(), index)
    if not target:
        return memory, trace, 0
    put(memory, CURSOR, target)
    put(memory, CURSOR+4, 0)
    memory[CURSOR+8-HEAP] = 0
    # The 12-byte struct copy also carries the temporary's padding (stack fill 0x5a).
    memory[CURSOR+9-HEAP:CURSOR+12-HEAP] = b'\x5a'*3
    previous = current()
    exit_ = transition(EXIT_ACTION, current())
    if exit_:
        execute(exit_, 1, 'stack')
    if current() != previous:
        return memory, trace, 1
    put(memory, ACTOR+0xb4, current())
    put(memory, ACTOR+0xb0, index)
    put(memory, ACTOR+0xb8, s['state'])
    entry = transition(ENTRY_ACTION, current())
    if entry:
        execute(entry, 1, 'stack')
    trace.append(['virtual', ACTOR])
    if s['flag'] and current() == index:
        execute(target, 0, CURSOR)
        put(memory, CURSOR, 0)
        put(memory, CURSOR+4, 0)
    return memory, trace, 1


def switch_cases():
    rng = random.Random(0x440c70)
    count = len(SWITCH_NAMES)
    matrices = [[rng.choice([0xffff, 2*rng.randrange(16)]) for _ in range(count*count)] for _ in range(2)]
    matrices.append([2*((i*7) % 16) for i in range(count*count)])
    for names, table, current, index, flag, debug, locked, retarget, state, m in itertools.product(
            (SWITCH_NAMES, [b'Idle', b'Walk', b'Run', b'Jog', b'Lock']), (True, False),
            (-1, 0, 2, 4), (-1, 0, 2, 3), (0, 1), (0, 1), ((), (2,)), (None, 1), (0, STATE), range(3)):
        if not table and (m or locked or retarget is not None or debug):
            continue
        matrix = matrices[m]
        memory = switch_memory(names, table, current, locked, matrix)
        script = [(1, 'retarget'), (1, None)] if retarget is not None else [(1, None)]
        s = dict(function='EMeshEntity::SwitchAction', names=[n.decode() for n in names], table=table,
                 current=current, index=index, flag=flag, debug=debug, locked=list(locked),
                 retarget=retarget, state=state, matrix=m, script=script,
                 globals={hex(DEBUG_CHANNELS+11*8): debug, '0x77e958': 0, '0x77e968': 2,
                          '0x77e99c': 3, '0x77e9ec': -1})
        want_memory, trace, want = expected_switch(s, names, matrix, memory)
        yield s, memory, ACTOR, [index, 0xffffff00 | flag, state], 0xff, want, trace, want_memory

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('exe', type=Path)
    ap.add_argument('--object', type=Path, default=ROOT/'build/game/action_table.obj')
    ap.add_argument('--report', type=Path, required=True)
    args = ap.parse_args()
    if not any(args.report.resolve().is_relative_to(ROOT/d) for d in ('build', '.local')):
        ap.error('private output required')
    raw, pe = load_reference(args.exe)
    obj = ObjFile(str(args.object))
    assert {demangle(f.name) for f in obj.functions} >= ORIGINAL.keys()
    runners = [Runner(pe, obj, rebuilt) for rebuilt in (False, True)]
    cases = []

    def check(s, memory, this, call, mask, want, trace=(), want_memory=None):
        for runner in runners:
            after, calls, value = runner.run(s, memory, this, call)
            if mask is not None:
                value &= mask
            assert value == want, (s, hex(value), hex(want), runner.entries[s['function']])
            assert calls == list(trace), (s, calls, trace)
            want_bytes = bytes(want_memory if want_memory is not None else memory)
            assert after == want_bytes, (s, 'heap', [hex(HEAP+i) for i in range(SIZE)
                                                     if after[i] != want_bytes[i]][:16])
        cases.append(dict(s, passed=True))

    for s, memory, this, call, mask, want in table_cases():
        check(s, memory, this, call, mask, want)
    for case in actor_cases():
        check(*case)
    for case in step_cases():
        check(*case)
    runners = [Runner(pe, obj, rebuilt, real_switch=True) for rebuilt in (False, True)]
    for case in switch_cases():
        check(*case)
    # Constructor: writes three fields and returns this.
    for table in (0, TABLE, 0xffffffff):
        memory = bytearray(b'\xa5'*SIZE)
        want_memory = bytearray(memory)
        put(want_memory, STEP, table)
        put(want_memory, STEP+4, 0)
        want_memory[STEP+8-HEAP] = 0
        check(dict(function='EActionCursor::EActionCursor', table=table), memory, STEP, [table],
              None, STEP, (), want_memory)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(dict(binary_sha256=hashlib.sha256(raw).hexdigest(),
        object_sha256={args.object.name: hashlib.sha256(args.object.read_bytes()).hexdigest()},
        scope=__doc__, cases=cases, mocks=list(MOCKS), exclusions=['ActionFile parsing',
        'single-step dispatcher body', 'virtual OnActionChanged body', 'animation', 'Lua callbacks',
        'timing', 'gameplay']), indent=2)+'\n')
    print('Passed %d action-table differential cases' % len(cases))


if __name__ == '__main__':
    main()
