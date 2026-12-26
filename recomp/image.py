"""Read the owned PE image and find the code to translate."""
import bisect
import csv
import hashlib
import struct
import zlib

import capstone
from capstone import x86_const as X
import pefile

REFERENCE_SHA256 = 'cec69da17e9a5a385f88b8667f9370bf25198a12604a4c251459f68ca077a7e3'

# DIOBJECTDATAFORMAT arrays that the linker placed inside .text.
# See docs/runtime-imports.md.
DATA_IN_TEXT = [(0x006EB9A0, 0x006ECCD0)]

PADDING = (0x00, 0x90, 0xCC)


class Image:
    """A 32-bit image at its fixed base, with executable ranges and imports."""

    def __init__(self, base, entry, sections, imports, data_in_text=()):
        # sections: [(name, va, bytes, virtual size, executable)]
        self.base, self.entry = base, entry
        self.sections = sections
        self.imports = imports  # IAT slot -> (dll, name)
        self.code = [(va, va + len(data)) for _, va, data, _, x in sections if x]
        self.data_in_text = list(data_in_text)

    crc = 0     # of the executable file, so the runtime can tell that it has the same one

    @classmethod
    def from_pe(cls, path):
        raw = open(path, 'rb').read()
        digest = hashlib.sha256(raw).hexdigest()
        if digest != REFERENCE_SHA256:
            raise SystemExit('unsupported Psychonauts.exe (SHA-256 %s)\nexpected %s'
                             % (digest, REFERENCE_SHA256))
        pe = pefile.PE(data=raw)
        base = pe.OPTIONAL_HEADER.ImageBase
        sections = [('headers', base, raw[:pe.OPTIONAL_HEADER.SizeOfHeaders],
                     pe.OPTIONAL_HEADER.SizeOfHeaders, False)]
        for s in pe.sections:
            data = s.get_data()[:max(s.Misc_VirtualSize, 0)]
            sections.append((s.Name.rstrip(b'\0').decode(), base + s.VirtualAddress, data,
                             s.Misc_VirtualSize, bool(s.Characteristics & 0x20000000)))
        imports = {}
        for lib in pe.DIRECTORY_ENTRY_IMPORT:
            dll = lib.dll.decode().rsplit('.', 1)[0].upper()
            for imp in lib.imports:
                name = imp.name.decode() if imp.name else 'ord_%d' % imp.ordinal
                imports[imp.address] = (dll, name)
        image = cls(base, base + pe.OPTIONAL_HEADER.AddressOfEntryPoint, sections, imports,
                    DATA_IN_TEXT)
        image.crc = zlib.crc32(raw)
        return image

    def read(self, va, size):
        for _, start, data, _, _ in self.sections:
            if start <= va and va + size <= start + len(data):
                return data[va - start:va - start + size]
        return None

    def u32(self, va):
        data = self.read(va, 4)
        return struct.unpack('<I', data)[0] if data else None

    def is_code(self, va):
        return (any(a <= va < b for a, b in self.code) and
                not any(a <= va < b for a, b in self.data_in_text))


def map_starts(path):
    """Function starts from engine/functions.csv."""
    with open(path, newline='') as f:
        return [int(row['address'], 16) for row in csv.DictReader(f)]


class Function:
    def __init__(self, start):
        self.start = start
        self.insns = {}      # va -> CsInsn
        self.labels = set()  # jump targets inside the function
        self.tables = {}     # va of an indexed jump -> list of targets
        self.bad = []        # addresses that did not decode


class Program:
    def __init__(self, image, starts, switches=()):
        """switches: instructions that move esp to another stack for good. What follows each one
        becomes a function of its own as well, because it needs a new C stack to run on."""
        self.image = image
        self.switches = set(switches)
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True
        self.starts = sorted({s for s in starts if image.is_code(s)} | {image.entry})
        self.known = set(self.starts)
        self.functions = {}
        self.thunks = {}     # va of "jmp dword ptr [IAT slot]" -> slot
        self.covered = bytearray()
        self.cover_base = min(a for a, _ in image.code)
        self.covered = bytearray(max(b for _, b in image.code) - self.cover_base)

    # Discovery ---------------------------------------------------------------
    def thunk(self, va):
        code = self.image.read(va, 6)
        if code and code[:2] == b'\xff\x25':
            slot = struct.unpack('<I', code[2:])[0]
            if slot in self.image.imports:
                return slot
        return None

    def add(self, va):
        if va not in self.known and self.image.is_code(va):
            self.known.add(va)
            bisect.insort(self.starts, va)
            return True
        return False

    def end_of(self, start):
        i = bisect.bisect_right(self.starts, start)
        section_end = next(b for a, b in self.image.code if a <= start < b)
        return min(self.starts[i], section_end) if i < len(self.starts) else section_end

    def discover(self, progress=lambda done: None):
        """Find every function. Calls progress with how much is done, from 0 to 1."""
        queue = list(self.starts)
        while queue:
            while queue:
                start = queue.pop()
                if start in self.functions or start in self.thunks:
                    continue
                slot = self.thunk(start)
                if slot:
                    self.thunks[start] = slot
                    self.covered[start - self.cover_base:start - self.cover_base + 6] = b'\1' * 6
                    continue
                queue += self.trace(start)
                progress(min(1, (len(self.functions) + len(self.thunks)) / len(self.starts)))
            queue += self.sweep_pointers()
            for va in self.switches:
                rest = va + next(fn.insns[va].size for fn in self.functions.values() if va in fn.insns)
                if rest not in self.functions:
                    queue += self.trace(rest)

    def trace(self, start):
        """Follow every path from start. Returns function starts found on the way."""
        fn = self.functions[start] = Function(start)
        end = self.end_of(start)
        found, work = [], [start]

        def target(va):
            if start <= va < end:
                fn.labels.add(va)
                work.append(va)
            elif self.add(va):
                found.append(va)

        while work:
            va = work.pop()
            while va not in fn.insns:
                if not start <= va < end:
                    if self.add(va):
                        found.append(va)
                    break
                code = self.image.read(va, 15) or self.image.read(va, 1) or b''
                if len(code) == 1:
                    code = b''.join(self.image.read(va + i, 1) or b'' for i in range(15))
                ins = next(self.md.disasm(code, va, 1), None)
                if ins is None:
                    fn.bad.append(va)
                    break
                fn.insns[va] = ins
                at = va - self.cover_base
                self.covered[at:at + ins.size] = b'\1' * ins.size
                m = ins.mnemonic
                nxt = va + ins.size
                op = ins.operands[0] if ins.operands else None
                if m in ('ret', 'int3', 'hlt', 'ud2'):
                    break
                if m == 'call' and op.type == X.X86_OP_IMM:
                    if self.add(op.imm & 0xFFFFFFFF):
                        found.append(op.imm & 0xFFFFFFFF)
                elif m == 'jmp':
                    if op.type == X.X86_OP_IMM:
                        target(op.imm & 0xFFFFFFFF)
                    elif op.type == X.X86_OP_MEM and op.mem.index and op.mem.scale == 4:
                        fn.tables[va] = self.table(op.mem.disp & 0xFFFFFFFF, start, end)
                        for t in fn.tables[va]:
                            target(t)
                    break
                elif m[0] == 'j' or m.startswith('loop'):
                    target(op.imm & 0xFFFFFFFF)
                    # A label after the branch is not needed; it falls through.
                va = nxt
        return found

    def table(self, base, start, end):
        out = []
        while True:
            t = self.image.u32(base + 4 * len(out))
            if t is None or not start <= t < end:
                break
            # The table itself follows the code; a target can't be inside it.
            if base <= t < base + 4 * len(out) + 4:
                break
            out.append(t)
        return out

    def sweep_pointers(self):
        """Add code addresses stored in data or used as immediates that nothing covers yet."""
        found = []

        def consider(va):
            if (va not in self.known and self.image.is_code(va) and
                    not self.covered[va - self.cover_base] and self.plausible(va)):
                if self.add(va):
                    found.append(va)

        for _, start, data, _, executable in self.image.sections[1:]:
            if executable:
                continue
            for i in range(0, len(data) - 3, 4):
                consider(struct.unpack_from('<I', data, i)[0])
        for fn in list(self.functions.values()):
            for ins in fn.insns.values():
                if ins.imm_size == 4:
                    for op in ins.operands:
                        if op.type == X.X86_OP_IMM:
                            consider(op.imm & 0xFFFFFFFF)
        return found

    def plausible(self, va):
        """True if a straight run from va decodes to a return or jump."""
        before = self.image.read(va - 1, 1)
        if before and not self.covered[va - 1 - self.cover_base] and before[0] not in PADDING \
                and before[0] != 0xC3:
            return False
        code = self.image.read(va, 4096) or self.image.read(va, 16) or b''
        for ins in self.md.disasm(code, va):
            if ins.mnemonic in ('ret', 'jmp'):
                return True
            if ins.mnemonic in ('int3', 'hlt', 'in', 'out', 'insb', 'outsb', 'arpl', 'bound'):
                return False
        return False
