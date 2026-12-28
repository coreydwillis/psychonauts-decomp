"""Turn decoded x86 instructions into C."""
from capstone import x86_const as X

CF, ZF, SF, OF, PF = 1, 2, 4, 8, 16
ALL = 31
FLAG_NAMES = ((CF, 'cf'), (ZF, 'zf'), (SF, 'sf'), (OF, 'of'), (PF, 'pf'))

REGS = {}
for _i, _n in enumerate(('a', 'c', 'd', 'b')):
    _u = _n.upper()
    REGS[getattr(X, 'X86_REG_E%sX' % _u)] = 'c->%s.e' % _n
    REGS[getattr(X, 'X86_REG_%sX' % _u)] = 'c->%s.x' % _n
    REGS[getattr(X, 'X86_REG_%sL' % _u)] = 'c->%s.b.l' % _n
    REGS[getattr(X, 'X86_REG_%sH' % _u)] = 'c->%s.b.h' % _n
for _n in ('sp', 'bp', 'si', 'di'):
    REGS[getattr(X, 'X86_REG_E%s' % _n.upper())] = 'c->%s.e' % _n
    REGS[getattr(X, 'X86_REG_%s' % _n.upper())] = 'c->%s.x' % _n
XMMS = {getattr(X, 'X86_REG_XMM%d' % i): 'c->xmm[%d]' % i for i in range(8)}

CONDITIONS = {
    'o': (OF, 'of'), 'no': (OF, '!of'), 'b': (CF, 'cf'), 'ae': (CF, '!cf'),
    'e': (ZF, 'zf'), 'ne': (ZF, '!zf'), 'be': (CF | ZF, '(cf | zf)'),
    'a': (CF | ZF, '!(cf | zf)'), 's': (SF, 'sf'), 'ns': (SF, '!sf'),
    'p': (PF, 'pf'), 'np': (PF, '!pf'), 'l': (SF | OF, '(sf != of)'),
    'ge': (SF | OF, '(sf == of)'), 'le': (ZF | SF | OF, '(zf | (sf != of))'),
    'g': (ZF | SF | OF, '!(zf | (sf != of))'),
}

ARITH = {'add', 'sub', 'cmp', 'neg', 'adc', 'sbb', 'and', 'or', 'xor', 'test', 'imul', 'mul'}
SHIFTS = {'shl', 'shr', 'sar', 'rcr', 'shrd', 'shld', 'sal'}


class Unsupported(Exception):
    pass


def mnemonic(ins):
    """Mnemonic without the prefix capstone adds to it."""
    return ins.mnemonic.split()[-1]


def is_float(ins):
    return 0xD8 <= ins.opcode[0] <= 0xDF


def flag_use(ins):
    m = mnemonic(ins)
    if is_float(ins):
        return 0
    if m in ('adc', 'sbb', 'rcr'):
        return CF
    if m == 'pushfd':
        return ALL
    if m[0] == 'j' and m not in ('jmp', 'jecxz', 'jcxz'):
        return CONDITIONS[m[1:]][0]
    if m.startswith('set'):
        return CONDITIONS[m[3:]][0]
    if m.startswith('cmov'):
        return CONDITIONS[m[4:]][0]
    return 0


def flag_kill(ins):
    """Flags that never survive the instruction."""
    m = mnemonic(ins)
    if m in ARITH or m in ('call', 'ret', 'popfd'):
        return ALL
    if m in ('inc', 'dec'):
        return ALL & ~CF
    if m in ('cmpsb', 'cmpsd', 'scasb'):
        return 0 if ins.prefix[0] else ALL
    if m in SHIFTS and m != 'rcr' and ins.operands[-1].type == X.X86_OP_IMM \
            and ins.operands[-1].imm & 31:
        return ALL
    return 0


def liveness(fn, successors):
    """Flags needed after each instruction, and on entry to the function."""
    before = {va: 0 for va in fn.insns}
    after = dict(before)
    order = sorted(fn.insns, reverse=True)
    changed = True
    while changed:
        changed = False
        for va in order:
            ins = fn.insns[va]
            out = 0
            for s in successors(ins):
                out |= before.get(s, 0)
            new = flag_use(ins) | (out & ~flag_kill(ins))
            after[va] = out
            if new != before[va]:
                before[va] = new
                changed = True
    return after, before.get(fn.start, 0)


class Emitter:
    """Emits one function. `program` supplies functions, thunks and imports."""

    def __init__(self, program):
        self.p = program
        self.unsupported = []
        self.called = set()

    # Operands ----------------------------------------------------------------
    def address(self, op):
        mem = op.mem
        parts = []
        if mem.segment == X.X86_REG_FS:
            parts.append('c->fs')
        elif mem.segment not in (0, X.X86_REG_DS, X.X86_REG_SS, X.X86_REG_ES, X.X86_REG_CS):
            raise Unsupported('segment')
        if mem.base:
            parts.append(REGS[mem.base])
        if mem.index:
            parts.append(REGS[mem.index] + ('' if mem.scale == 1 else ' * %du' % mem.scale))
        if mem.disp or not parts:
            parts.append('0x%xu' % (mem.disp & 0xFFFFFFFF))
        return ' + '.join(parts)

    def get(self, op, size=None):
        size = size or op.size
        if op.type == X.X86_OP_REG:
            if op.reg not in REGS:
                raise Unsupported('register')
            return REGS[op.reg]
        if op.type == X.X86_OP_IMM:
            return '0x%xu' % (op.imm & ((1 << 8 * size) - 1))
        if size not in (1, 2, 4):
            raise Unsupported('operand size')
        return 'rd%d(c, %s)' % (size * 8, self.address(op))

    def put(self, op, value):
        if op.type == X.X86_OP_REG:
            cast = {1: '(u8)', 2: '(u16)', 4: ''}[op.size]
            if op.reg not in REGS:
                raise Unsupported('register')
            return '%s = %s(%s);' % (REGS[op.reg], cast, value)
        if op.size not in (1, 2, 4):
            raise Unsupported('operand size')
        return 'wr%d(c, %s, %s);' % (op.size * 8, self.address(op),
                                     value if op.size == 4 else '(u%d)(%s)' % (op.size * 8, value))

    # Control flow --------------------------------------------------------------
    def tail(self, va):
        if va in self.p.thunks:
            return '{ %s return; }' % self.import_call(self.p.thunks[va])
        self.called.add(va)
        return '{ RC_TAIL sub_%08x(c); }' % va

    def goto(self, fn, va):
        return 'goto L%08x;' % va if va in fn.insns else self.tail(va)

    def import_call(self, slot):
        if self.p.image.imports[slot][1] == '_setjmp3':
            return '{ int v = _setjmp(*rc_setjmp_prepare(c)); rc_setjmp_done(c, v); }'
        return 'rc_import(c, %du);' % self.p.import_index[slot]

    def call(self, ins, op):
        back = ins.address + ins.size
        if op.type == X.X86_OP_IMM:
            va = op.imm & 0xFFFFFFFF
            if va in self.p.thunks:
                return 'push32(c, 0x%08xu); %s' % (back, self.import_call(self.p.thunks[va]))
            if va not in self.p.functions:
                raise Unsupported('call target')
            self.called.add(va)
            body = 'push32(c, 0x%08xu); sub_%08x(c);' % (back, va)
        elif (op.type == X.X86_OP_MEM and not op.mem.base and not op.mem.index and
              op.mem.disp & 0xFFFFFFFF in self.p.image.imports):
            return 'push32(c, 0x%08xu); %s' % (back, self.import_call(op.mem.disp & 0xFFFFFFFF))
        else:
            body = '{ u32 t = %s; push32(c, 0x%08xu); rc_call(c, t); }' % (self.get(op), back)
        return body + ' RC_RETURNED(0x%08xu);' % back

    # Flags ---------------------------------------------------------------------
    @staticmethod
    def result_flags(live, bits):
        out = ''
        if live & ZF:
            out += ' zf = r == 0;'
        if live & SF:
            out += ' sf = r >> %d;' % (bits - 1)
        if live & PF:
            out += ' pf = rc_parity(r);'
        return out

    def arith(self, ins, m, live):
        ops = ins.operands
        dst = ops[0]
        bits = dst.size * 8
        mask = '' if bits == 32 else ' & 0x%xu' % ((1 << bits) - 1)
        a = self.get(dst)
        b = self.get(ops[1], dst.size) if len(ops) > 1 else None
        if m == 'xor' and dst.type == ops[1].type == X.X86_OP_REG and dst.reg == ops[1].reg:
            return self.put(dst, '0u') + ''.join(
                ' %s = %d;' % (n, f in (ZF, PF)) for f, n in FLAG_NAMES if live & f)
        sym = {'add': '+', 'sub': '-', 'cmp': '-', 'and': '&', 'test': '&', 'or': '|', 'xor': '^'}
        if not live:
            if m in ('cmp', 'test'):
                return '/* flags unused */'
            if m == 'neg':
                return self.put(dst, '0u - %s' % a)
            if m in sym:
                return self.put(dst, '%s %s %s' % (a, sym[m], b))
        s = '{ u32 a = %s' % a
        top = bits - 1
        if m == 'neg':
            s += ', r = (0u - a)%s;' % mask
            cf, of = 'a != 0', '(a & r) >> %d' % top
        elif m in ('adc', 'sbb'):
            s += ', b = %s, k = cf, r = (a %s b %s k)%s;' % (b, *('++' if m == 'adc' else '--'), mask)
            if m == 'adc':
                cf = '((u64)a + b + k) >> %d' % bits
                of = '((a ^ r) & (b ^ r)) >> %d' % top
            else:
                cf = '(u64)a < (u64)b + k'
                of = '((a ^ b) & (a ^ r)) >> %d' % top
        else:
            s += ', b = %s, r = (a %s b)%s;' % (b, sym[m], mask)
            if m == 'add':
                cf, of = 'r < a', '((a ^ r) & (b ^ r)) >> %d' % top
            elif m in ('sub', 'cmp'):
                cf, of = 'a < b', '((a ^ b) & (a ^ r)) >> %d' % top
            else:
                cf = of = '0'
        if live & CF:
            s += ' cf = %s;' % cf
        if live & OF:
            s += ' of = (%s) & 1;' % of
        s += self.result_flags(live, bits)
        if m not in ('cmp', 'test'):
            s += ' ' + self.put(dst, 'r')
        return s + ' }'

    def shift(self, ins, m, live):
        dst, count = ins.operands[0], ins.operands[-1]
        bits = dst.size * 8
        n = self.get(count, 1)
        s = '{ u32 n = %s & 31; if (n) { u32 a = %s, r;' % (n, self.get(dst))
        mask = '(u32)' if bits == 32 else '0x%xu & (u32)' % ((1 << bits) - 1)
        if m in ('shl', 'sal'):
            s += ' u64 w = (u64)a << n; r = %sw;' % mask
            cf, of = '(w >> %d) & 1' % bits, '((w >> %d) ^ (w >> %d)) & 1' % (bits, bits - 1)
        elif m == 'shr':
            s += ' r = a >> n;'
            cf, of = '(a >> (n - 1)) & 1', 'a >> %d' % (bits - 1)
        elif m == 'sar':
            s += ' s32 v = (s%d)a; r = %s(v >> n);' % (bits, mask)
            cf, of = '(v >> (n - 1)) & 1', '0'
        elif m in ('shrd', 'shld') and bits == 32:
            other = self.get(ins.operands[1])
            if m == 'shrd':
                s += ' u64 w = ((u64)%s << 32) | a; r = (u32)(w >> n);' % other
                cf = '(w >> (n - 1)) & 1'
            else:
                s += ' u64 w = ((u64)a << 32) | %s; r = (u32)((w << n) >> 32);' % other
                cf = '(a >> (32 - n)) & 1'
            of = '(a ^ r) >> 31'
        elif m == 'rcr' and bits == 32:
            s += (' u64 w = ((u64)cf << 32) | a; u64 z = (w >> n) | (w << (33 - n)); r = (u32)z;'
                  ' u32 k = (z >> 32) & 1;')
            if live & OF:
                s += ' of = ((r >> 31) ^ (r >> 30)) & 1;'
            return s + ' cf = k; %s } }' % self.put(dst, 'r')
        else:
            raise Unsupported(m)
        if live & CF:
            s += ' cf = %s;' % cf
        if live & OF:
            s += ' of = %s;' % of
        return s + self.result_flags(live, bits) + ' %s } }' % self.put(dst, 'r')

    def multiply(self, ins, m, live):
        ops = ins.operands
        carry = lambda expr: ''.join(' %s = %s;' % (n, expr) for f, n in FLAG_NAMES
                                     if live & f & (CF | OF))
        # The remaining flags are undefined after a multiply.
        if len(ops) == 1:
            if ops[0].size != 4:
                raise Unsupported('narrow multiply')
            v = self.get(ops[0])
            if m == 'mul':
                return ('{ u64 w = (u64)c->a.e * %s; c->a.e = (u32)w; c->d.e = (u32)(w >> 32);%s }'
                        % (v, carry('c->d.e != 0')))
            return ('{ s64 w = (s64)(s32)c->a.e * (s32)%s; c->a.e = (u32)w; c->d.e = (u32)((u64)w >> 32);%s }'
                    % (v, carry('w != (s32)w')))
        dst, a, b = ops[0], ops[-2], ops[-1]
        if dst.size != 4:
            raise Unsupported('narrow multiply')
        a, b = self.get(a, 4), self.get(b, 4)
        if not live & (CF | OF):
            return self.put(dst, '%s * %s' % (a, b))
        return '{ s64 w = (s64)(s32)%s * (s32)%s;%s %s }' % (a, b, carry('w != (s32)w'),
                                                             self.put(dst, '(u32)w'))

    # x87 -------------------------------------------------------------------------
    def x87(self, ins):
        """Decode from the bytes. Assemblers disagree on fsub/fsubr operand order."""
        esc, modrm = ins.opcode[0], ins.modrm
        reg, i = (modrm >> 3) & 7, modrm & 7
        operate = lambda k, a, b: {0: '%s + %s' % (a, b), 1: '%s * %s' % (a, b),
                                   4: '%s - %s' % (a, b), 5: '%s - %s' % (b, a),
                                   6: '%s / %s' % (a, b), 7: '%s / %s' % (b, a)}[k]
        if modrm < 0xC0:
            at = self.address(next(o for o in ins.operands if o.type == X.X86_OP_MEM))
            if esc in (0xD8, 0xDA, 0xDC, 0xDE):
                v = {0xD8: '(double)rdf32(c, %s)', 0xDA: '(double)(s32)rd32(c, %s)',
                     0xDC: 'rdf64(c, %s)', 0xDE: '(double)(s16)rd16(c, %s)'}[esc] % at
                if reg == 2:
                    return 'fcompare(c, ST(0), %s);' % v
                if reg == 3:
                    return '{ double v = %s; fcompare(c, ST(0), v); fpop(c); }' % v
                return 'ST(0) = %s;' % operate(reg, 'ST(0)', v)
            simple = {
                (0xD9, 0): 'fpush(c, rdf32(c, %s));', (0xD9, 2): 'wrf32(c, %s, (float)ST(0));',
                (0xD9, 3): 'wrf32(c, %s, (float)fpop(c));', (0xD9, 5): 'c->fcw = rd16(c, %s);',
                (0xD9, 7): 'wr16(c, %s, c->fcw);',
                (0xDB, 0): 'fpush(c, (s32)rd32(c, %s));',
                (0xDB, 2): 'wr32(c, %s, f_to_i32(fround(c, ST(0))));',
                (0xDB, 3): 'wr32(c, %s, f_to_i32(fround(c, fpop(c))));',
                (0xDD, 0): 'fpush(c, rdf64(c, %s));', (0xDD, 2): 'wrf64(c, %s, ST(0));',
                (0xDD, 3): 'wrf64(c, %s, fpop(c));', (0xDD, 7): 'wr16(c, %s, fstatus(c));',
                (0xDF, 0): 'fpush(c, (s16)rd16(c, %s));',
                (0xDF, 2): 'wr16(c, %s, f_to_i16(fround(c, ST(0))));',
                (0xDF, 3): 'wr16(c, %s, f_to_i16(fround(c, fpop(c))));',
                (0xDF, 5): 'fpush(c, (double)(s64)rd64(c, %s));',
                (0xDF, 7): 'wr64(c, %s, f_to_i64(fround(c, fpop(c))));',
            }.get((esc, reg))
            if not simple:
                raise Unsupported('x87 memory form')
            return simple % at
        if esc == 0xD8:
            if reg in (2, 3):
                return 'fcompare(c, ST(0), ST(%d));%s' % (i, ' fpop(c);' if reg == 3 else '')
            return 'ST(0) = %s;' % operate(reg, 'ST(0)', 'ST(%d)' % i)
        if esc in (0xDC, 0xDE) and reg not in (2, 3):
            # In these two groups the encodings of the plain and reversed forms are swapped.
            k = {4: 5, 5: 4, 6: 7, 7: 6}.get(reg, reg)
            return 'ST(%d) = %s;%s' % (i, operate(k, 'ST(%d)' % i, 'ST(0)'),
                                       ' fpop(c);' if esc == 0xDE else '')
        whole = {
            (0xDE, 0xD9): 'fcompare(c, ST(0), ST(1)); fpop(c); fpop(c);',
            (0xDA, 0xE9): 'fcompare(c, ST(0), ST(1)); fpop(c); fpop(c);',
            (0xDF, 0xE0): 'c->a.x = fstatus(c);', (0xDB, 0xE2): ';',
            (0xDB, 0xE3): 'c->fcw = 0x37F; c->fcc = 0; c->top = 0;',
            (0xD9, 0xE0): 'ST(0) = -ST(0);', (0xD9, 0xE1): 'ST(0) = fabs(ST(0));',
            (0xD9, 0xE4): 'fcompare(c, ST(0), 0.0);',
            (0xD9, 0xE8): 'fpush(c, 1.0);', (0xD9, 0xEB): 'fpush(c, 3.14159265358979323846);',
            (0xD9, 0xEE): 'fpush(c, 0.0);', (0xD9, 0xFA): 'ST(0) = sqrt(ST(0));',
            (0xD9, 0xFC): 'ST(0) = fround(c, ST(0));',
            (0xD9, 0xFE): 'ST(0) = sin(ST(0));', (0xD9, 0xFF): 'ST(0) = cos(ST(0));',
        }.get((esc, modrm))
        if whole:
            return whole
        group = {
            (0xD9, 0): '{ double v = ST(%d); fpush(c, v); }',
            (0xD9, 1): '{ double v = ST(0); ST(0) = ST(%d); ST(%d) = v; }',
            (0xDD, 0): '/* ffree st(%d) */', (0xDD, 2): 'ST(%d) = ST(0);',
            (0xDD, 3): 'ST(%d) = ST(0); fpop(c);', (0xDD, 4): 'fcompare(c, ST(0), ST(%d));',
            (0xDD, 5): 'fcompare(c, ST(0), ST(%d)); fpop(c);',
        }.get((esc, reg))
        if not group:
            raise Unsupported('x87 register form')
        return group % ((i,) * group.count('%d'))

    # SSE -------------------------------------------------------------------------
    def sse(self, ins, m):
        if len(ins.operands) < 2:
            raise Unsupported(m)
        dst, src = ins.operands[0], ins.operands[1]
        d = XMMS.get(dst.reg) if dst.type == X.X86_OP_REG else None
        s = XMMS.get(src.reg) if src.type == X.X86_OP_REG else None
        lanes = lambda text: ' '.join(text.replace('$', str(i)) for i in range(4))
        full = s or ('rdxmm(c, %s)' % self.address(src) if src.type == X.X86_OP_MEM else None)
        if m in ('movaps', 'movups', 'movapd'):
            return '%s = %s;' % (d, full) if d else 'wrxmm(c, %s, %s);' % (self.address(dst), s)
        if m == 'movss':
            if d and s:
                return '%s.u[0] = %s.u[0];' % (d, s)
            if d:
                return '{ Xmm v = {{0}}; v.u[0] = rd32(c, %s); %s = v; }' % (self.address(src), d)
            return 'wr32(c, %s, %s.u[0]);' % (self.address(dst), s)
        if m in ('movlps', 'movhps'):
            half = 0 if m == 'movlps' else 1
            if d and not s:
                return '%s.d[%d] = rdf64(c, %s);' % (d, half, self.address(src))
            if s and not d:
                return 'wrf64(c, %s, %s.d[%d]);' % (self.address(dst), s, half)
        if m in ('addps', 'mulps', 'subps', 'divps') and d:
            sign = {'a': '+', 'm': '*', 's': '-', 'd': '/'}[m[0]]
            return '{ Xmm v = %s; %s }' % (full, lanes('%s.f[$] %s= v.f[$];' % (d, sign)))
        if m in ('addss', 'mulss', 'subss', 'divss') and d:
            sign = {'a': '+', 'm': '*', 's': '-', 'd': '/'}[m[0]]
            v = s + '.f[0]' if s else 'rdf32(c, %s)' % self.address(src)
            return '%s.f[0] %s= %s;' % (d, sign, v)
        if m == 'cmpltps' and d:
            return '{ Xmm v = %s; %s }' % (full, lanes('%s.u[$] = %s.f[$] < v.f[$] ? ~0u : 0u;' % (d, d)))
        if m == 'shufps' and d:
            k = ins.operands[2].imm
            return ('{ Xmm v = %s, w = %s; w.u[0] = %s.u[%d]; w.u[1] = %s.u[%d]; w.u[2] = v.u[%d]; '
                    'w.u[3] = v.u[%d]; %s = w; }'
                    % (full, d, d, k & 3, d, k >> 2 & 3, k >> 4 & 3, k >> 6 & 3, d))
        if m == 'unpcklps' and d:
            return ('{ Xmm v = %s, w; w.u[0] = %s.u[0]; w.u[1] = v.u[0]; w.u[2] = %s.u[1]; '
                    'w.u[3] = v.u[1]; %s = w; }' % (full, d, d, d))
        if m == 'movmskps' and s:
            return self.put(dst, ' | '.join('(%s.u[%d] >> 31) << %d' % (s, i, i) for i in range(4)))
        if m == 'cvttsd2si':
            v = s + '.d[0]' if s else 'rdf64(c, %s)' % self.address(src)
            return self.put(dst, 'f_to_i32(trunc(%s))' % v)
        raise Unsupported(m)

    # Everything else ---------------------------------------------------------------
    def strings(self, ins, m, live):
        size = {'b': 1, 'w': 2, 'd': 4}[m[-1]]
        rep = ins.prefix[0]
        if m[:4] in ('movs', 'stos'):
            if rep == 0xF2:
                raise Unsupported('repne')
            helper = 'rc_%s(c, %s, %d);' % (m[:4], 'c->c.e' if rep else '1', size)
            return helper + (' c->c.e = 0;' if rep else '')
        step = '%d' % size
        bits = size * 8
        if m[:4] == 'cmps':
            load = 'a = rd%d(c, c->si.e); b = rd%d(c, c->di.e); c->si.e += k; c->di.e += k;' % (bits, bits)
        elif m[:4] == 'scas':
            load = 'a = %s; b = rd%d(c, c->di.e); c->di.e += k;' % (
                {1: 'c->a.b.l', 2: 'c->a.x', 4: 'c->a.e'}[size], bits)
        else:
            raise Unsupported(m)
        flags = self.arith_flags(live, bits)
        setup = '{ u32 a = 0, b = 0, k = c->df ? -%su : %su;' % (step, step)
        if not rep:
            return '%s %s%s }' % (setup, load, flags)
        stop = 'a != b' if rep == 0xF3 else 'a == b'
        return ('%s if (c->c.e) { do { %s c->c.e--; } while (c->c.e && !(%s));%s } }'
                % (setup, load, stop, flags))

    def arith_flags(self, live, bits):
        s = ' { u32 r = (a - b)%s;' % ('' if bits == 32 else ' & 0x%xu' % ((1 << bits) - 1))
        if live & CF:
            s += ' cf = a < b;'
        if live & OF:
            s += ' of = (((a ^ b) & (a ^ r)) >> %d) & 1;' % (bits - 1)
        return s + self.result_flags(live, bits) + ' (void)r; }'

    def instruction(self, fn, ins, live):
        m = mnemonic(ins)
        ops = ins.operands
        va = ins.address
        if is_float(ins):
            return self.x87(ins)
        if m == 'mov':
            return self.put(ops[0], self.get(ops[1], ops[0].size))
        if m == 'push':
            if ops[0].type != X.X86_OP_IMM and ops[0].size != 4:
                raise Unsupported('16-bit push')
            return 'push32(c, %s);' % self.get(ops[0], 4)
        if m == 'pop':
            if ops[0].size != 4:
                raise Unsupported('16-bit pop')
            if ops[0].type == X.X86_OP_MEM:
                return '{ u32 v = pop32(c); %s }' % self.put(ops[0], 'v')
            return '{ u32 v = pop32(c); %s = v; }' % REGS[ops[0].reg]
        if m == 'lea':
            return self.put(ops[0], self.address(ops[1]))
        if m == 'call':
            return self.call(ins, ops[0])
        if m == 'ret':
            return 'RC_RET(%du);' % (ops[0].imm & 0xFFFF if ops else 0)
        if m == 'jmp':
            if ops[0].type == X.X86_OP_IMM:
                return self.goto(fn, ops[0].imm & 0xFFFFFFFF)
            if fn.tables.get(va):
                if ops[0].mem.base:
                    raise Unsupported('jump table with base')
                cases = ' '.join('case %d: %s' % (i, self.goto(fn, t))
                                 for i, t in enumerate(fn.tables[va]))
                return ('switch (%s) { %s default: rc_trap(c, 0x%08xu, "jump table index"); return; }'
                        % (REGS[ops[0].mem.index], cases, va))
            return '{ u32 t = %s; RC_TAIL_CALL(t); }' % self.get(ops[0])
        if m in ('jecxz',):
            return 'if (!c->c.e) %s' % self.goto(fn, ops[0].imm & 0xFFFFFFFF)
        if m[0] == 'j':
            return 'if (%s) %s' % (self.condition(ins, m[1:]), self.goto(fn, ops[0].imm & 0xFFFFFFFF))
        if m.startswith('set'):
            return self.put(ops[0], self.condition(ins, m[3:]))
        if m.startswith('cmov'):
            return 'if (%s) %s' % (CONDITIONS[m[4:]][1], self.put(ops[0], self.get(ops[1])))
        if m in ('imul', 'mul'):
            return self.multiply(ins, m, live)
        if m in ARITH:
            return self.arith(ins, m, live)
        if m in SHIFTS:
            return self.shift(ins, m, live)
        if m in ('inc', 'dec'):
            bits = ops[0].size * 8
            s = '{ u32 r = (%s %s 1u)%s;' % (self.get(ops[0]), '+' if m == 'inc' else '-',
                                             '' if bits == 32 else ' & 0x%xu' % ((1 << bits) - 1))
            if live & OF:
                s += ' of = r == 0x%xu;' % ((1 << bits - 1) - (m == 'dec'))
            return s + self.result_flags(live, bits) + ' %s }' % self.put(ops[0], 'r')
        if m == 'not':
            return self.put(ops[0], '~%s' % self.get(ops[0]))
        if m in ('movzx', 'movsx'):
            v = self.get(ops[1])
            return self.put(ops[0], v if m == 'movzx' else '(u32)(s32)(s%d)%s' % (ops[1].size * 8, v))
        if m == 'cdq':
            return 'c->d.e = (u32)((s32)c->a.e >> 31);'
        if m == 'cwde':
            return 'c->a.e = (u32)(s32)(s16)c->a.x;'
        if m in ('div', 'idiv'):
            if ops[0].size != 4:
                raise Unsupported('narrow divide')
            return 'rc_%s32(c, %s, 0x%08xu);' % (m, self.get(ops[0]), va)
        if m == 'xchg':
            return '{ u32 a = %s, b = %s; %s %s }' % (self.get(ops[0]), self.get(ops[1]),
                                                      *self.swap(ops))
        if m == 'leave':
            return 'c->sp.e = c->bp.e; { u32 v = pop32(c); c->bp.e = v; }'
        if m == 'cld':
            return 'c->df = 0;'
        if m == 'std':
            return 'c->df = 1;'
        if m == 'rol' and not live and ops[0].size == 4 and ops[1].type == X.X86_OP_IMM:
            n = ops[1].imm & 31
            return '{ u32 a = %s; %s }' % (self.get(ops[0]),
                                           self.put(ops[0], '(a << %d | a >> %d)' % (n, 32 - n) if n else 'a'))
        if m in ('nop', 'pause', 'wait'):
            return ';'
        if m == 'int3':
            return 'rc_trap(c, 0x%08xu, "int3"); return;' % va
        if m == 'rdtsc':
            return '{ u64 t = rc_tsc(); c->a.e = (u32)t; c->d.e = (u32)(t >> 32); }'
        if m == 'cpuid':
            return 'rc_cpuid(c);'
        if m == 'pushfd':
            return ('push32(c, 0x202u | c->other_flags | cf | pf << 2 | zf << 6 | sf << 7 | '
                    'c->df << 10 | of << 11);')
        if m == 'popfd':
            return ('{ u32 v = pop32(c); cf = v & 1; pf = v >> 2 & 1; zf = v >> 6 & 1; sf = v >> 7 & 1; '
                    'c->df = v >> 10 & 1; of = v >> 11 & 1; c->other_flags = v & 0x200000u; }')
        if m[:4] in ('movs', 'stos', 'cmps', 'scas') and len(m) == 5 and \
                ins.opcode[0] in range(0xA4, 0xB0):
            return self.strings(ins, m, live)
        return self.sse(ins, m)

    def condition(self, ins, code):
        """The condition of a jump or set, which a plugin may turn into always true."""
        choice = self.p.choices.get(ins.address)
        return '(%s || rc_choices & %du)' % (CONDITIONS[code][1], choice) if choice else CONDITIONS[code][1]

    def swap(self, ops):
        if ops[0].type == X.X86_OP_MEM:
            # Store to memory first, while its address registers are still unchanged.
            return self.put(ops[0], 'b'), self.put(ops[1], 'a')
        return self.put(ops[1], 'a'), self.put(ops[0], 'b')

    def successors(self, fn):
        def result(ins):
            m = mnemonic(ins)
            nxt = ins.address + ins.size
            if m in ('ret', 'int3', 'retf'):
                return ()
            if m == 'jmp':
                if ins.operands[0].type == X.X86_OP_IMM:
                    return (ins.operands[0].imm & 0xFFFFFFFF,)
                return fn.tables.get(ins.address, ())
            if m[0] == 'j':
                return (nxt, ins.operands[0].imm & 0xFFFFFFFF)
            return (nxt,)
        return result

    def function(self, fn):
        if fn.start in self.p.library:
            return 'void sub_%08x(Cpu *restrict c) {\n    RC_ENTER(0x%08xu);\n    %s\n    RC_RET(0u);\n}\n' % (
                fn.start, fn.start, self.p.library[fn.start])
        live, entry = liveness(fn, self.successors(fn))
        lines = []
        order = sorted(fn.insns)
        labels = {t for t in fn.labels if t in fn.insns}
        if order[0] != fn.start:
            lines.append('    goto L%08x;' % fn.start)
            labels.add(fn.start)
        body = []
        if entry:
            # Nor can a caller pass them in.
            ins = fn.insns[fn.start]
            self.unsupported.append((fn.start, ins.mnemonic, ins.op_str, 'flags used on entry'))
            lines.insert(0, '    rc_trap(c, 0x%08xu, "flags used on entry"); return;' % fn.start)
        for i, va in enumerate(order):
            ins = fn.insns[va]
            try:
                text = self.instruction(fn, ins, live[va])
            except (Unsupported, KeyError) as e:
                self.unsupported.append((va, ins.mnemonic, ins.op_str, str(e)))
                text = 'rc_trap(c, 0x%08xu, "unsupported instruction: %s"); return;' % (va, ins.mnemonic)
            if va in self.p.skips:
                if live[va]:
                    raise ValueError('the flags of 0x%08x are used, so nothing can turn it off' % va)
                text = 'if (!(rc_choices & %du)) { %s }' % (self.p.skips[va], text)
            body.append((va, text))
            m = mnemonic(ins)
            nxt = va + ins.size
            if va in self.p.switches:
                self.called.add(nxt)
                body[-1] = (va, text + ' rc_new_stack(c, sub_%08x);' % nxt)
                continue
            if m == 'call' and live[va]:
                # Flags are local to a C function, so a callee can't hand them back.
                self.unsupported.append((va, ins.mnemonic, ins.op_str, 'flags used after the call'))
                body[-1] = (va, text + ' rc_trap(c, 0x%08xu, "flags returned by a call"); return;' % va)
            following = order[i + 1] if i + 1 < len(order) else None
            if m not in ('ret', 'jmp', 'int3', 'retf') and following != nxt:
                if nxt in fn.insns:
                    labels.add(nxt)
                    body.append((None, 'goto L%08x;' % nxt))
                elif nxt in self.p.functions or nxt in self.p.thunks:
                    body.append((None, self.tail(nxt)))
                else:
                    body.append((None, 'rc_trap(c, 0x%08xu, "ran off translated code"); return;' % nxt))
        for va, text in body:
            if va in labels:
                lines.append('L%08x:;' % va)
            lines.append('    ' + text)
        used = {n for f, n in FLAG_NAMES
                if any(flag_use(i) & f or live[v] & f for v, i in fn.insns.items())}
        text = '\n'.join(lines)
        used |= {n for _, n in FLAG_NAMES if ' %s = ' % n in text or '= %s,' % n in text}
        if fn.start in self.p.questions:
            pops = {i.operands[0].imm & 0xFFFF if i.operands else 0 for i in fn.insns.values() if mnemonic(i) == 'ret'}
            if len(pops) != 1:
                raise ValueError('sub_%08x returns in more than one way, so nothing can answer for it' % fn.start)
            text = '    if (rc_answer && rc_answer(c, 0x%08xu)) RC_RET(%du);\n%s' % (fn.start, pops.pop(), text)
        declared = '    u32 %s;\n' % ', '.join(n + ' = 0' for _, n in FLAG_NAMES if n in used) if used else ''
        return 'void sub_%08x(Cpu *restrict c) {\n%s    RC_ENTER(0x%08xu);\n%s\n}\n' % (
            fn.start, declared, fn.start, text)
