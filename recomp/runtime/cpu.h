/* State and helpers used by translated code. Included by every generated file. */
#ifndef PSY_RECOMP_CPU_H
#define PSY_RECOMP_CPU_H

#include <math.h>
#include <setjmp.h>
#include <stdint.h>
#include <string.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "The translated program needs a little-endian host."
#endif

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

typedef union Reg {
    u32 e;
    u16 x;
    struct { u8 l, h; } b;
} Reg;

typedef union Xmm {
    float f[4];
    double d[2];
    u32 u[4];
} Xmm;

#define RC_HISTORY 64

typedef struct Cpu {
    Reg a, c, d, b, sp, bp, si, di;
    u8 *mem;      /* host address of guest address 0 */
    u32 fs;       /* guest address of the thread block */
    u32 df;       /* nonzero when string operations run backwards */
    u32 other_flags;
    u32 top;      /* x87 stack top */
    u16 fcw, fcc; /* x87 control word and condition bits */
    double st[8];
    Xmm xmm[8];
#ifdef RC_CHECK
    u32 returned_to;
    u32 history_at;
    u32 history[RC_HISTORY];
#endif
} Cpu;

typedef void (*GuestFn)(Cpu *);

#if defined(__clang__) || (defined(__GNUC__) && __GNUC__ >= 15)
#define RC_TAIL __attribute__((musttail)) return
#else
#define RC_TAIL return
#endif
#define RC_COLD __attribute__((cold, noinline))

/* Supplied by the runtime. */
void rc_call(Cpu *c, u32 va);                 /* indirect call or jump */
void rc_import(Cpu *c, u32 index);            /* call through the import table */
extern u32 rc_choices;   /* what a plugin has turned on, see plugin.h */
/* True if a plugin has answered in place of the function at va. The answer is in eax. */
extern _Bool (*rc_answer)(Cpu *c, u32 va);
RC_COLD void rc_trap(Cpu *c, u32 va, const char *what);
RC_COLD void rc_bad_return(Cpu *c, u32 expected);
jmp_buf *rc_setjmp_prepare(Cpu *c);
_Noreturn void rc_new_stack(Cpu *c, void (*fn)(Cpu *restrict));
void rc_setjmp_done(Cpu *c, int value);
void rc_cpuid(Cpu *c);
u64 rc_tsc(void);
void rc_movs(Cpu *c, u32 count, u32 size);
void rc_stos(Cpu *c, u32 count, u32 size);

/* Memory. memcpy keeps unaligned access legal and compiles to one instruction. */
#define RC_ACCESS(T, name)                                                       \
    static inline T rd##name(const Cpu *c, u32 a) { T v; memcpy(&v, c->mem + a, sizeof v); return v; } \
    static inline void wr##name(Cpu *c, u32 a, T v) { memcpy(c->mem + a, &v, sizeof v); }
RC_ACCESS(u8, 8)
RC_ACCESS(u16, 16)
RC_ACCESS(u32, 32)
RC_ACCESS(u64, 64)
RC_ACCESS(float, f32)
RC_ACCESS(double, f64)
RC_ACCESS(Xmm, xmm)

static inline void push32(Cpu *c, u32 v) { c->sp.e -= 4; wr32(c, c->sp.e, v); }
static inline u32 pop32(Cpu *c) { u32 v = rd32(c, c->sp.e); c->sp.e += 4; return v; }

#ifdef RC_CHECK
#define RC_ENTER(va) (c->history[c->history_at++ % RC_HISTORY] = (va))
#define RC_RET(n) do { c->returned_to = rd32(c, c->sp.e); c->sp.e += 4 + (n); return; } while (0)
#define RC_RETURNED(va) do { if (c->returned_to != (va)) rc_bad_return(c, va); } while (0)
#else
#define RC_ENTER(va) ((void)0)
#define RC_RET(n) do { c->sp.e += 4 + (n); return; } while (0)
#define RC_RETURNED(va) ((void)0)
#endif

static inline u32 rc_parity(u32 v) { return !__builtin_parity(v & 0xFF); }

/* x87. Registers hold doubles, which is what the C runtime's default control word gives. */
#define ST(i) (c->st[(c->top + (i)) & 7])
static inline void fpush(Cpu *c, double v) { c->top = (c->top - 1) & 7; c->st[c->top] = v; }
static inline double fpop(Cpu *c) { double v = c->st[c->top]; c->top = (c->top + 1) & 7; return v; }

static inline void fcompare(Cpu *c, double a, double b) {
    c->fcc = a != a || b != b ? 0x4500 : a < b ? 0x0100 : a == b ? 0x4000 : 0;
}
static inline u16 fstatus(const Cpu *c) { return (u16)(c->fcc | (c->top << 11)); }

static inline double fround(const Cpu *c, double v) {
    switch ((c->fcw >> 10) & 3) {
    case 0: return nearbyint(v);
    case 1: return floor(v);
    case 2: return ceil(v);
    default: return trunc(v);
    }
}
/* Out of range gives the x86 "indefinite" value. ARM would saturate instead. */
static inline u16 f_to_i16(double v) { return v > -32769.0 && v < 32768.0 ? (u16)(s16)v : 0x8000u; }
static inline u32 f_to_i32(double v) { return v > -2147483649.0 && v < 2147483648.0 ? (u32)(s32)v : 0x80000000u; }
static inline u64 f_to_i64(double v) {
    return v >= -9223372036854775808.0 && v < 9223372036854775808.0 ? (u64)(s64)v : 0x8000000000000000ull;
}

static inline void rc_div32(Cpu *c, u32 v, u32 va) {
    u64 n = ((u64)c->d.e << 32) | c->a.e;
    if (!v || n / v > 0xFFFFFFFFu) { rc_trap(c, va, "divide error"); return; }
    c->a.e = (u32)(n / v);
    c->d.e = (u32)(n % v);
}
static inline void rc_idiv32(Cpu *c, u32 v, u32 va) {
    s64 n = (s64)(((u64)c->d.e << 32) | c->a.e), d = (s32)v, q;
    if (!d || (d == -1 && n == INT64_MIN)) { rc_trap(c, va, "divide error"); return; }
    q = n / d;
    if (q != (s32)q) { rc_trap(c, va, "divide error"); return; }
    c->a.e = (u32)q;
    c->d.e = (u32)(n % d);
}

#endif
