/* Runtime for translated code: guest memory, calls, and native replacements for imports. */
#ifndef PSY_RECOMP_RUNTIME_H
#define PSY_RECOMP_RUNTIME_H

#include <stddef.h>
#include "cpu.h"

typedef struct { u32 va; GuestFn fn; } RcFunction;
typedef struct { u32 va; u32 import; } RcThunk;
typedef struct { u32 slot; const char *dll, *name; } RcImport;
typedef struct { const char *file; u32 base, entry, crc; } RcModule;

/* Written by translate.py. Each list ends with a zero entry. */
extern const u32 rc_entry;
extern const u32 rc_exe_crc;        /* CRC-32 of the translated executable */
extern const RcFunction rc_functions[];
extern const RcThunk rc_thunks[];
extern const RcImport rc_imports[];
extern const RcModule rc_modules[];  /* the sound DLLs, if there were any */

/* Guest address space. Address 0 up to RC_IMAGE_BASE stays unmapped to catch null pointers. */
#define RC_HEAP_BASE 0x10000000u
#define RC_HEAP_END  0xC0000000u
#define RC_HOST_BASE 0xF0000000u   /* pretend addresses of native functions */
#define RC_STACK_SIZE 0x100000u

typedef struct { const char *dll, *name; GuestFn fn; } RcShim;

void rc_init(void);
void rc_load_image(const u8 *data, size_t size, u32 va);
void rc_map(u32 va, u32 size);
/* Bind the import table. Imports without a shim trap, by name, when they are called. */
void rc_bind_imports(const RcShim *const *lists);
/* Guest address that calls fn. The name is only for messages. */
u32 rc_host_function(const char *name, GuestFn fn);
/* Replace a translated function for indirect calls. Use --override for direct ones. */
void rc_replace(u32 va, GuestFn fn);

extern u8 *rc_mem;
#define GPTR(T, va) ((T *)(rc_mem + (u32)(va)))
static inline const char *gstr(u32 va) { return va ? (const char *)rc_mem + va : NULL; }

/* Guest heap. Thread safe because only one guest thread runs at a time. */
u32 gmalloc(u32 size);
u32 gmemalign(u32 align, u32 size);
void gfree(u32 va);
u32 grealloc(u32 va, u32 size);
u32 gsize(u32 va);
u32 gstrdup(const char *s);

/* Threads. One lock covers all guest code. Release it around anything that waits. */
void rc_lock(void);
void rc_unlock(void);
void rc_yield(void);
Cpu *rc_cpu(void);
Cpu *rc_new_cpu(u32 stack_size);
void rc_free_cpu(Cpu *c);
/* Call a guest function from native code with 32-bit arguments. Returns eax. */
u32 rc_invoke(Cpu *c, u32 va, int argc, const u32 *argv);

void rc_log(const char *format, ...);
_Noreturn void rc_fatal(Cpu *c, const char *format, ...);

/* Shim helpers. Arguments start after the return address. */
#define ARG(i) rd32(c, c->sp.e + 4 + 4 * (i))
#define ARGF(i) rdf32(c, c->sp.e + 4 + 4 * (i))
#define ARGD(i) rdf64(c, c->sp.e + 4 + 4 * (i))
#define ARGP(T, i) (ARG(i) ? GPTR(T, ARG(i)) : NULL)
#define ARGS(i) gstr(ARG(i))
/* Return from a shim, popping n arguments (stdcall) or none (cdecl). */
#ifdef RC_CHECK
#define RET_STD(n, v) do { c->a.e = (u32)(v); c->returned_to = rd32(c, c->sp.e); c->sp.e += 4 + 4 * (n); return; } while (0)
#else
#define RET_STD(n, v) do { c->a.e = (u32)(v); c->sp.e += 4 + 4 * (n); return; } while (0)
#endif
#define RET_C(v) RET_STD(0, v)
#define RET_FP(v) do { double rc_v = (v); fpush(c, rc_v); RET_STD(0, c->a.e); } while (0)

#endif
