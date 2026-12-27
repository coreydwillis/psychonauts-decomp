"""Run the same x86 function as translated C and in an emulator, and compare the results."""
import ctypes
import math
import os
from pathlib import Path
import struct
import subprocess
import sys

import unicorn
from unicorn import x86_const as U

HERE = Path(__file__).resolve().parent
STACK, STACK_SIZE = 0x20000000, 0x10000
RETURN = 0x0BAD0000
FCW = 0x027F  # the C runtime's default: 53-bit precision, round to nearest

REGS = ('eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi')
UC_REGS = [getattr(U, 'UC_X86_REG_' + r.upper()) for r in REGS]


class Cpu(ctypes.Structure):
    """Mirrors the start of Cpu in runtime/cpu.h, built without RC_CHECK."""
    _fields_ = [('regs', ctypes.c_uint32 * 8), ('mem', ctypes.c_void_p), ('fs', ctypes.c_uint32),
                ('df', ctypes.c_uint32), ('other', ctypes.c_uint32), ('top', ctypes.c_uint32),
                ('fcw', ctypes.c_uint16), ('fcc', ctypes.c_uint16), ('st', ctypes.c_double * 8),
                ('xmm', ctypes.c_uint32 * 32)]


def compiler():
    return os.environ.get('CC', 'cc')


def build(directory, sources=None):
    """Compile translated files and the runtime into a library, several files at a time."""
    directory = Path(directory)
    sources = sources or sorted(directory.glob('guest_*.c'))
    sources = list(sources) + [HERE / 'runtime' / name for name in ('runtime.c', 'modules.c', 'paths.c')]
    flags = ['-O1', '-w', '-fPIC', '-fno-strict-aliasing', '-I', str(HERE / 'runtime'), '-I', str(directory)]
    objects, running = [], []
    for s in sources:
        o = directory / (s.stem + '.o')
        objects.append(str(o))
        if o.exists() and o.stat().st_mtime > max(s.stat().st_mtime,
                                                  (HERE / 'runtime' / 'cpu.h').stat().st_mtime):
            continue
        running.append(subprocess.Popen([compiler(), *flags, '-c', str(s), '-o', str(o)]))
        if len(running) >= (os.cpu_count() or 1):
            if running.pop(0).wait():
                raise RuntimeError('compile failed')
    if any(p.wait() for p in running):
        raise RuntimeError('compile failed')
    library = directory / ('guest' + ('.dylib' if sys.platform == 'darwin' else '.so'))
    subprocess.run([compiler(), '-shared', '-o', str(library), *objects, '-lm', '-lpthread'], check=True)
    return library


class Pair:
    """The same image loaded into the translated library and into the emulator."""

    def __init__(self, image, library, regions):
        # regions: [(va, size)] of writable memory that both sides use and compare
        self.lib = ctypes.CDLL(str(library))
        self.lib.rc_init()
        self.mem = ctypes.c_void_p.in_dll(self.lib, 'rc_mem').value
        self.lib.rc_call.argtypes = [ctypes.POINTER(Cpu), ctypes.c_uint32]
        self.uc = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        low = min(va for _, va, *_ in image.sections) & ~0xFFF
        high = max(va + max(size, len(data)) for _, va, data, size, _ in image.sections)
        self.map(low, high - low)
        for _, va, data, _, _ in image.sections:
            self.write(va, data)
        for va, size in regions:
            self.map(va, size)
        self.map(STACK, STACK_SIZE)
        self.map(RETURN, 0x1000)
        self.regions = [(va, size) for va, size in regions] + [(STACK, STACK_SIZE)]

    def map(self, va, size):
        self.uc.mem_map(va & ~0xFFF, ((va & 0xFFF) + size + 0xFFF) & ~0xFFF)
        self.lib.rc_map(ctypes.c_uint32(va), ctypes.c_uint32(size))

    def write(self, va, data):
        data = bytes(data)
        self.uc.mem_write(va, data)
        ctypes.memmove(self.mem + va, data, len(data))

    def run(self, va, regs, memory=(), limit=200000):
        """Returns None if the emulator could not finish, else a list of differences."""
        for at, data in memory:
            self.write(at, data)
        esp = STACK + STACK_SIZE - 0x1000
        regs = dict(regs, esp=esp)
        self.write(esp, struct.pack('<I', RETURN))
        uc = self.uc
        uc.reg_write(U.UC_X86_REG_FPCW, FCW)
        uc.reg_write(U.UC_X86_REG_FPSW, 0)
        uc.reg_write(U.UC_X86_REG_FPTAG, 0xFFFF)
        uc.reg_write(U.UC_X86_REG_EFLAGS, 2)
        cpu = Cpu(mem=self.mem, fcw=FCW)
        for i, r in enumerate(REGS):
            uc.reg_write(UC_REGS[i], regs.get(r, 0))
            cpu.regs[i] = regs.get(r, 0)
        try:
            uc.emu_start(va, RETURN, count=limit)
        except unicorn.UcError:
            return None
        if uc.reg_read(U.UC_X86_REG_EIP) != RETURN:
            return None
        self.lib.rc_call(ctypes.byref(cpu), va)
        out = []
        for i, r in enumerate(REGS):
            want = uc.reg_read(UC_REGS[i])
            if want != cpu.regs[i]:
                out.append('%s %08x, expected %08x' % (r, cpu.regs[i], want))
        top = uc.reg_read(U.UC_X86_REG_FPSW) >> 11 & 7
        if top != cpu.top:
            out.append('x87 top %d, expected %d' % (cpu.top, top))
        if uc.reg_read(U.UC_X86_REG_FPCW) & 0xF00 != cpu.fcw & 0xF00:
            out.append('x87 control word %04x' % cpu.fcw)
        if top == cpu.top:
            tags = uc.reg_read(U.UC_X86_REG_FPTAG)
            for i in range((8 - top) % 8):  # values the function left on the stack
                if tags >> 2 * (top + i) & 3 == 3:
                    continue  # empty
                want, got = extended(*uc.reg_read(getattr(U, 'UC_X86_REG_FP%d' % (top + i)))), cpu.st[top + i]
                if want != got and not (want != want and got != got):
                    out.append('st(%d) %r, expected %r' % (i, got, want))
        if (uc.reg_read(U.UC_X86_REG_EFLAGS) >> 10 & 1) != cpu.df:
            out.append('direction flag %d' % cpu.df)
        for at, size in self.regions:
            want, got = bytes(uc.mem_read(at, size)), ctypes.string_at(self.mem + at, size)
            if want != got:
                for i in range(0, size, 4):
                    if want[i:i + 4] != got[i:i + 4] and not same_nan(want[i:i + 4], got[i:i + 4]):
                        out.append('[%08x] %s, expected %s' % (at + i, got[i:i + 4].hex(), want[i:i + 4].hex()))
                        if len(out) > 8:
                            return out
        return out


def extended(mantissa, exponent):
    """An 80-bit x87 value as a double."""
    sign, exponent = -1.0 if exponent & 0x8000 else 1.0, exponent & 0x7FFF
    if exponent == 0x7FFF:
        return sign * math.inf if mantissa << 1 & (1 << 64) - 1 == 0 else math.nan
    try:
        return sign * math.ldexp(mantissa, exponent - 16383 - 63)
    except OverflowError:
        return sign * math.inf


def same_nan(a, b):
    """NaN sign and payload depend on the host. Covers floats and the top half of doubles."""
    x, y = (struct.unpack('<I', v)[0] & 0x7FFFFFFF for v in (a, b))
    return min(x, y) > 0x7F800000 and (x >= 0x7FF80000) == (y >= 0x7FF80000)
