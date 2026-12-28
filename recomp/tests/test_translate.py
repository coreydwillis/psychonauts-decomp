#!/usr/bin/env python3
"""Compare translated code with an emulator on made-up programs. No game files needed."""
import ctypes
import os
from pathlib import Path
import random
import struct
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import harness  # noqa: E402
from image import Image, Program  # noqa: E402
from translate import translate  # noqa: E402

BASE, CODE, DATA = 0x00400000, 0x00401000, 0x00500000
DATA_SIZE = 0x2000
EBX_AT, ESI_AT, EDI_AT = DATA + 0x100, DATA + 0x800, DATA + 0x1000
CF, ZF, SF, OF, PF = 1, 2, 4, 8, 16
NEEDS = [OF, CF, ZF, CF | ZF, SF, PF, SF | OF, ZF | SF | OF]  # by condition code / 2

# Registers the random code may change. ebx, esi and edi point at data; esp is the stack.
FREE = [0, 1, 2, 5]
FREE8 = [0, 1, 2, 4, 5, 6]


class Generator:
    def __init__(self, rng):
        self.r = rng
        self.valid = 0       # flags with a defined value
        self.depth = 0       # values on the x87 stack
        self.out = bytearray()

    def emit(self, *parts):
        for p in parts:
            self.out += bytes([p]) if isinstance(p, int) else p

    def imm32(self):
        r = self.r
        return struct.pack('<I', r.choice([0, 1, 0x7F, 0x80, 0xFF, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF,
                                           r.getrandbits(32)]))

    def rm(self, reg, free=FREE):
        """A register or a [ebx+disp8] operand."""
        if self.r.random() < .3:
            return bytes([0x43 | reg << 3, self.r.randrange(0, 0x78, 4)])
        return bytes([0xC0 | reg << 3 | self.r.choice(free)])

    def alu(self):
        r, k = self.r, self.r.randrange(8)
        if k in (2, 3) and not self.valid & CF:  # adc and sbb read the carry
            k = 0
        form = r.randrange(6)
        if form == 0:
            self.emit(k * 8 + 1, self.rm(r.choice(FREE)))
        elif form == 1:
            self.emit(k * 8 + 3, self.rm(r.choice(FREE)))
        elif form == 2:
            self.emit(0x66, k * 8 + 1, self.rm(r.choice(FREE)))
        elif form == 3:
            self.emit(k * 8, self.rm(r.choice(FREE8), FREE8))
        elif form == 4:
            self.emit(0x81, self.rm(k), self.imm32())
        else:
            self.emit(0x83, self.rm(k), r.getrandbits(8))
        self.valid = 31

    def test(self):
        self.emit(self.r.choice([bytes([0x85]) + self.rm(self.r.choice(FREE)),
                                 bytes([0x84]) + self.rm(self.r.choice(FREE8), FREE8),
                                 bytes([0xF7]) + self.rm(0) + self.imm32()]))
        self.valid = 31

    def unary(self):
        r = self.r
        kind = r.randrange(5)
        if kind == 0:
            self.emit(0xF7, self.rm(3))
            self.valid = 31
        elif kind == 1:
            self.emit(0xF6, self.rm(3, FREE8))
            self.valid = 31
        elif kind == 2:
            self.emit(r.choice([0xF7]), self.rm(2))
        elif kind == 3:
            self.emit(r.choice([0x40, 0x48]) + r.choice(FREE))
            self.valid |= 31 & ~CF
        else:
            self.emit(0xFE, self.rm(r.randrange(2), FREE8))
            self.valid |= 31 & ~CF

    def multiply(self):
        r = self.r
        self.emit(r.choice([bytes([0xF7]) + self.rm(4), bytes([0xF7]) + self.rm(5),
                            b'\x0f\xaf' + self.rm(r.choice(FREE)),
                            b'\x69' + self.rm(r.choice(FREE)) + self.imm32(),
                            b'\x6b' + self.rm(r.choice(FREE)) + bytes([r.getrandbits(8)])]))
        self.valid = CF | OF

    def divide(self):
        r = self.r
        self.emit(0x83, 0xC9, 0x01)                    # or ecx, 1
        if r.random() < .5:
            self.emit(0x31, 0xD2, 0xF7, 0xF1)          # xor edx, edx; div ecx
        else:                                          # an odd eax avoids INT_MIN / -1
            self.emit(0x0D, struct.pack('<I', 1), 0x99, 0xF7, 0xF9)  # or eax, 1; cdq; idiv ecx
        self.valid = 0

    def shift(self):
        r = self.r
        k = r.choice([4, 5, 7])
        op, rm = r.choice([(0xC1, self.rm(k)), (0x66C1, self.rm(k)), (0xC0, self.rm(k, FREE8))])
        n = r.randrange(1, 32 if op == 0xC1 else 8)
        if op > 0xFF:
            self.emit(0x66, 0xC1, rm, n)
        else:
            self.emit(op, rm, n)
        self.valid = 31 if n == 1 else 31 & ~OF

    def shift_cl(self):
        # A zero count keeps the old flags, so they must be defined before and used after.
        r = self.r
        self.emit(0xD3, self.rm(r.choice([4, 5, 7])))
        self.valid &= ~OF

    def double_shift(self):
        r = self.r
        self.emit(0x0F, 0xAC, 0xC0 | r.choice(FREE) << 3 | r.choice(FREE), r.randrange(1, 32))
        self.valid = CF | ZF | SF | PF

    def rotate_carry(self):
        if self.valid & CF:
            self.emit(0xD1, 0xD8 | self.r.choice(FREE))
            self.valid &= ~OF

    def move(self):
        r = self.r
        kind = r.randrange(8)
        if kind == 0:
            self.emit(0x0F, r.choice([0xB6, 0xB7, 0xBE, 0xBF]), 0x43 | r.choice(FREE) << 3, r.randrange(120))
        elif kind == 1:
            self.emit(0x99)
        elif kind == 2:
            self.emit(0x8D, 0x44 | r.choice(FREE) << 3, r.randrange(4) << 6 | r.choice(FREE) << 3 | r.choice(FREE),
                      r.getrandbits(8))
        elif kind == 3:
            self.emit(0x87, self.rm(r.choice(FREE)))
        elif kind == 4:
            self.emit(0x50 | r.choice(FREE), 0x58 | r.choice(FREE))
        elif kind == 5:
            self.emit(0x88, self.rm(r.choice(FREE8), FREE8))
        elif kind == 6:
            self.emit(0xB8 | r.choice(FREE), self.imm32())
        else:
            self.emit(0x8B, self.rm(r.choice(FREE)))

    def condition(self):
        r = self.r
        codes = [i for i in range(16) if NEEDS[i // 2] & ~self.valid == 0]
        if not codes:
            return
        cc = r.choice(codes)
        if r.random() < .6:
            self.emit(0x0F, 0x90 | cc, self.rm(0, FREE8))
        else:
            self.emit(0x70 | cc, 2, 0x89, 0xC0 | r.choice(FREE) << 3 | r.choice(FREE))  # skips the mov

    def strings(self):
        r = self.r
        self.emit(0x51, 0x56, 0x57)                              # push ecx, esi, edi
        self.emit(0xB9, struct.pack('<I', r.randrange(0, 40)))   # mov ecx, n
        if r.random() < .3:
            self.emit(0x8D, 0x7E, r.choice([1, 4, 8]))           # lea edi, [esi+n] (overlaps)
        op = r.choice([0xA4, 0xA5, 0xAB, 0xA6, 0xA7])
        if op in (0xA6, 0xA7):
            self.emit(0x39, 0xC9)                                # cmp ecx, ecx defines the flags
            self.valid = 31
        self.emit(0xF3, op)
        self.emit(0x5F, 0x5E, 0x59)

    # Integer code never sees x87 input or output. NaN signs differ between x86 and ARM,
    # and would otherwise spread into registers.
    def load(self, op, reg):
        kind = 0x280 if op in (0xDD, 0xDC) else 0x200
        return bytes([op, 0x83 | reg << 3]) + struct.pack('<I', kind + self.r.randrange(0, 0x78, 8))

    def store(self, op, reg):
        return bytes([op, 0x83 | reg << 3]) + struct.pack('<I', 0x300 + self.r.randrange(0, 0x78, 8))

    def x87(self):
        r = self.r
        if self.depth < 2 or (self.depth < 6 and r.random() < .3):
            self.emit(r.choice([
                self.load(0xD9, 0), self.load(0xDD, 0), self.load(0xDB, 0), self.load(0xDF, 0),
                bytes([0xD9, 0xE8]), bytes([0xD9, 0xEE])]))
            self.depth += 1
            return
        i = r.randrange(self.depth)
        kind = r.randrange(10)
        ops = [0xC0, 0xC8, 0xE0, 0xE8, 0xF0, 0xF8]
        if kind == 0:
            self.emit(0xD8, r.choice(ops) | i)
        elif kind == 1:
            self.emit(0xDC, r.choice(ops) | i)
        elif kind == 2:
            self.emit(0xDE, r.choice(ops) | max(i, 1))
            self.depth -= 1
        elif kind == 3:
            self.emit(self.load(r.choice([0xD8, 0xDC, 0xDA]), r.choice(ops) >> 3 & 7))
        elif kind == 4:
            self.emit(0xD9, r.choice([0xC8 | i, 0xE0, 0xE1]))
        elif kind == 5:
            self.emit(0xD9, 0xE1, 0xD9, 0xFA)                    # fabs; fsqrt
        elif kind == 6:                                          # compare, then test ah
            self.emit(r.choice([b'\xde\xd9', b'\xda\xe9']), 0xDF, 0xE0,
                      0x25, b'\x00\x47\x00\x00',              # drop the exception bits, which are not kept
                      0xF6, 0xC4, r.choice([0x05, 0x41, 0x44, 0x01]))
            self.depth -= 2
            self.valid = 31
        elif kind == 7:
            self.emit(self.store(r.choice([0xD9, 0xDD]), 3))
            self.depth -= 1
        elif kind == 8:                                          # fistp
            self.emit(self.store(*r.choice([(0xDB, 3), (0xDF, 7), (0xDF, 3)])))
            self.depth -= 1
        else:                                                    # truncate the way VC++ does
            self.emit(0xD9, 0xAB, struct.pack('<I', 0x90), self.store(0xDB, 3),
                      0xD9, 0xAB, struct.pack('<I', 0x94))
            self.depth -= 1

    def program(self, length):
        kinds = [self.alu] * 6 + [self.condition] * 6 + [self.move] * 4 + [self.x87] * 8 + [
            self.test, self.unary, self.unary, self.multiply, self.divide, self.shift, self.shift,
            self.shift_cl, self.double_shift, self.rotate_carry, self.strings]
        for _ in range(length):
            self.r.choice(kinds)()
        while self.depth:
            self.emit(self.store(0xD9, 3))
            self.depth -= 1
        self.emit(0xC3)
        return bytes(self.out)


def image_of(code):
    return Image(BASE, CODE, [('headers', BASE, b'', 0x1000, False), ('.text', CODE, code, len(code), True)], {})


def handwritten():
    """Control flow the random programs don't have: calls, tail calls, tables, recursion."""
    asm = {}
    # sum(n): recursion with a stdcall argument. eax = n + sum(n - 1)
    asm[0x00] = bytes.fromhex('55 8bec 8b4508 85c0 740a 48 50 e8 efffffff 034508'.replace(' ', '')) + \
        bytes.fromhex('5dc20400')
    # call sum(10), leave the result in eax
    asm[0x40] = bytes.fromhex('6a0a e8 b9ffffff c3'.replace(' ', ''))
    # jump table on eax & 3
    table = CODE + 0xC0
    asm[0x80] = bytes.fromhex('83e003 ff2485'.replace(' ', '')) + struct.pack('<I', table) + \
        bytes.fromhex('b801000000c3 b802000000c3 b803000000c3 b804000000c3'.replace(' ', ''))
    first = CODE + 0x8A
    asm[0xC0] = struct.pack('<4I', first, first + 6, first + 12, first + 18)
    # indirect call through a register, then a tail jump to the caller at 0x40
    asm[0xE0] = b'\xb8' + struct.pack('<I', CODE + 0x80) + bytes.fromhex('ffd0') + \
        b'\xe9' + struct.pack('<i', 0x40 - 0xEC)
    # jump through a register to the table above
    asm[0x100] = b'\xb9' + struct.pack('<I', CODE + 0x80) + bytes.fromhex('ffe1')
    # return 1 / 3 on the x87 stack
    asm[0x110] = bytes.fromhex('d9e8d9e8d9e8dec1d9e8dec1def9c3')
    # rotate a constant, and wait, which does nothing
    asm[0x130] = bytes.fromhex('b878563412 9b c1c007 d1c0 c3'.replace(' ', ''))
    size = max(k + len(v) for k, v in asm.items())
    code = bytearray(b'\xcc' * size)
    for at, data in asm.items():
        code[at:at + len(data)] = data
    return bytes(code), [CODE + k for k in (0x00, 0x40, 0x80, 0xE0, 0x100, 0x110, 0x130)]


def math_function(name, takes_registers):
    """The start of one of Microsoft's math functions, which picks SSE2 code and later names itself."""
    code = bytearray(bytes.fromhex('833d00004500007478 83ec08 0fae5c2404 8b442404 25801f0000 3d801f0000 750f d93c24'
                                   '668b0424 6683e07f 6683f87f 8d642408 7548 e9'.replace(' ', '')))
    code += struct.pack('<i', 0x100 - len(code) - 4)        # the SSE2 code
    code += b'\x90' * 0x20 + b'\xba' + struct.pack('<I', CODE + 0x140) + b'\xc3'
    code += b'\xcc' * (0x100 - len(code)) + (b'\x55' if takes_registers else b'\x66') + b'\xc3'
    return bytes(code + b'\xcc' * (0x140 - len(code)) + bytes([len(name)]) + name + b'\0' * 8)


class TranslateTests(unittest.TestCase):
    def pair(self, code, starts, directory):
        image = image_of(code)
        program = Program(image, starts)
        program.discover()
        emitter = translate(program, Path(directory), files=4)
        self.assertEqual(emitter.unsupported, [])
        return harness.Pair(image, harness.build(directory), [(DATA, DATA_SIZE)])

    def data(self, rng):
        floats = [rng.uniform(-1e6, 1e6) if rng.random() < .8 else rng.choice([0.0, 1.0, -1.0, 3e10])
                  for _ in range(DATA_SIZE // 4)]
        block = bytearray(struct.pack('<%df' % len(floats), *floats))
        for i in range(0, 0x80, 8):
            struct.pack_into('<d', block, 0x380 + i, rng.uniform(-1e12, 1e12))
        struct.pack_into('<I', block, 0x190, 0x0E7F)
        struct.pack_into('<I', block, 0x194, 0x027F)
        block[0x1000:0x1100] = block[0x800:0x900]            # so repe cmps runs on
        block[0x1000 + rng.randrange(0x100)] ^= 1
        return bytes(block)

    def test_random_programs(self):
        count = int(os.environ.get('RECOMP_PROGRAMS', '1500'))
        rng = random.Random(int(os.environ.get('RECOMP_SEED', '20261222')))
        code, starts = bytearray(), []
        for _ in range(count):
            starts.append(CODE + len(code))
            code += Generator(rng).program(rng.randrange(5, 60))
            code += b'\xcc' * (-len(code) % 16)
        with tempfile.TemporaryDirectory() as d:
            pair = self.pair(bytes(code), starts, d)
            finished = 0
            for start in starts:
                for _ in range(4):
                    regs = {r: rng.getrandbits(32) for r in ('eax', 'ecx', 'edx', 'ebp')}
                    regs.update(ebx=EBX_AT, esi=ESI_AT, edi=EDI_AT)
                    result = pair.run(start, regs, [(DATA, self.data(rng))])
                    if result is None:
                        continue
                    finished += 1
                    end = code.find(b'\xcc', start - CODE + 1)
                    self.assertEqual(result, [], 'program %08x: %s' % (start, code[start - CODE:end].hex()))
            self.assertGreater(finished, count * 4 * .95)

    def test_control_flow(self):
        code, starts = handwritten()
        with tempfile.TemporaryDirectory() as d:
            pair = self.pair(code, starts, d)
            self.assertEqual(pair.run(starts[1], {}), [])
            for i in range(4):
                self.assertEqual(pair.run(starts[2], {'eax': i}), [])
            for start in starts[3:]:
                self.assertEqual(pair.run(start, {}), [])

    def test_choices(self):
        """A plugin can turn chosen conditions into always true."""
        #      xor eax,eax; cmp ecx,edx; sete al; jne +1; inc eax; ret
        code = bytes.fromhex('31c0 39d1 0f94c0 7501 40 c3')
        program = Program(image_of(code), [CODE], choices={CODE + 4: 1, CODE + 7: 2})
        program.discover()
        with tempfile.TemporaryDirectory() as d:
            translate(program, Path(d), files=1)
            lib = ctypes.CDLL(str(harness.build(d)))
            lib.rc_init()
            lib.rc_map(ctypes.c_uint32(DATA), ctypes.c_uint32(DATA_SIZE))
            lib.rc_call.argtypes = [ctypes.POINTER(harness.Cpu), ctypes.c_uint32]
            for choices, ecx, expected in ((0, 5, 2), (0, 6, 0), (1, 6, 1), (2, 5, 1), (3, 6, 1)):
                ctypes.c_uint32.in_dll(lib, 'rc_choices').value = choices
                cpu = harness.Cpu(mem=ctypes.c_void_p.in_dll(lib, 'rc_mem').value, fcw=harness.FCW)
                cpu.regs[1], cpu.regs[2], cpu.regs[4] = ecx, 5, DATA + 0x100
                lib.rc_call(ctypes.byref(cpu), CODE)
                self.assertEqual(cpu.regs[0], expected, (choices, ecx))

    def test_skips(self):
        """A plugin can turn an instruction off."""
        code = bytes.fromhex('89c8 24fb 40 c3')      # mov eax,ecx; and al,0xFB; inc eax; ret
        program = Program(image_of(code), [CODE], skips={CODE + 2: 4})
        program.discover()
        with tempfile.TemporaryDirectory() as d:
            translate(program, Path(d), files=1)
            lib = ctypes.CDLL(str(harness.build(d)))
            lib.rc_init()
            lib.rc_map(ctypes.c_uint32(DATA), ctypes.c_uint32(DATA_SIZE))
            lib.rc_call.argtypes = [ctypes.POINTER(harness.Cpu), ctypes.c_uint32]
            for choices, expected in ((0, 4), (3, 4), (4, 8)):
                ctypes.c_uint32.in_dll(lib, 'rc_choices').value = choices
                cpu = harness.Cpu(mem=ctypes.c_void_p.in_dll(lib, 'rc_mem').value, fcw=harness.FCW)
                cpu.regs[1], cpu.regs[4] = 7, DATA + 0x100
                lib.rc_call(ctypes.byref(cpu), CODE)
                self.assertEqual(cpu.regs[0], expected, choices)
        # and al,0xFB; jne: its flags decide what comes next
        program = Program(image_of(bytes.fromhex('24fb 7501 40 c3')), [CODE], skips={CODE: 4})
        program.discover()
        with tempfile.TemporaryDirectory() as d, self.assertRaises(ValueError):
            translate(program, Path(d), files=1)

    def test_questions(self):
        """A plugin can answer in place of a function, which then leaves the stack as usual."""
        program = Program(image_of(bytes.fromhex('8b442404 c20c00')), [CODE], questions=[CODE])   # mov eax,[esp+4]; ret 12
        program.discover()
        with tempfile.TemporaryDirectory() as d:
            translate(program, Path(d), files=1)
            lib = ctypes.CDLL(str(harness.build(d)))
            lib.rc_init()
            lib.rc_map(ctypes.c_uint32(DATA), ctypes.c_uint32(DATA_SIZE))
            lib.rc_call.argtypes = [ctypes.POINTER(harness.Cpu), ctypes.c_uint32]
            memory = ctypes.c_void_p.in_dll(lib, 'rc_mem').value
            ctypes.c_uint32.from_address(memory + DATA + 0x104).value = 5
            asked = []

            @ctypes.CFUNCTYPE(ctypes.c_bool, ctypes.POINTER(harness.Cpu), ctypes.c_uint32)
            def answer(cpu, address):
                asked.append(address)
                cpu.contents.regs[0] = 9
                return len(asked) == 1

            for hook, expected in ((None, 5), (answer, 9), (answer, 5)):
                ctypes.c_void_p.in_dll(lib, 'rc_answer').value = hook and ctypes.cast(hook, ctypes.c_void_p).value
                cpu = harness.Cpu(mem=memory, fcw=harness.FCW)
                cpu.regs[4] = DATA + 0x100
                lib.rc_call(ctypes.byref(cpu), CODE)
                self.assertEqual((cpu.regs[0], cpu.regs[4]), (expected, DATA + 0x100 + 16))
            self.assertEqual(asked, [CODE, CODE])

    def test_math_functions_are_replaced(self):
        for name, registers, expected in ((b'log10', True, 'ST(0) = log10(ST(0));'),
                                          (b'pow', True, '{ double y = fpop(c); ST(0) = pow(ST(0), y); }'),
                                          (b'exp', False, 'fpush(c, exp(rdf64(c, c->sp.e + 4u)));')):
            program = Program(image_of(math_function(name, registers)), [CODE])
            program.discover()
            self.assertEqual(program.library.get(CODE), expected)

    def test_override_is_left_out(self):
        code, starts = handwritten()
        program = Program(image_of(code), starts)
        program.discover()
        with tempfile.TemporaryDirectory() as d:
            translate(program, Path(d), files=1, overrides={CODE})
            text = (Path(d) / 'guest_00.c').read_text()
        self.assertNotIn('void sub_%08x(Cpu' % CODE, text)
        self.assertIn('sub_%08x(c)' % CODE, text)


if __name__ == '__main__':
    unittest.main()
