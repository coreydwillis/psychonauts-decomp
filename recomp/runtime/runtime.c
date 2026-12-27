#include "runtime.h"
#include "shims.h"

#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#define CODE_LIMIT 0x00900000u  /* the game ends at 0x80C000 and its sound DLLs follow */
#define IMPORTS 2048
#define HOST_SLOTS 4096
#define HOST_STRIDE 16

u8 *rc_mem;
u32 rc_choices;
bool (*rc_answer)(Cpu *c, u32 va);
static GuestFn code_table[CODE_LIMIT];
static struct { const char *name; GuestFn fn; } host_functions[HOST_SLOTS];
static u32 host_count;
static const char *import_names[IMPORTS];
static GuestFn import_table[IMPORTS];
static pthread_mutex_t guest_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_key_t cpu_key;

/* Messages ----------------------------------------------------------------- */
void rc_log(const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    fputs("[recomp] ", stderr);
    vfprintf(stderr, format, ap);
    fputc('\n', stderr);
    va_end(ap);
}

static void dump(Cpu *c) {
    if (!c) return;
    rc_log("eax %08x ecx %08x edx %08x ebx %08x esp %08x ebp %08x esi %08x edi %08x", c->a.e, c->c.e,
           c->d.e, c->b.e, c->sp.e, c->bp.e, c->si.e, c->di.e);
    /* Frames are linked through ebp in this program, so this is the call stack. */
    u32 frame = c->bp.e;
    for (int i = 0; i < 24 && frame >= RC_HEAP_BASE && frame < RC_HEAP_END && !(frame & 3); i++) {
        u32 next = rd32(c, frame), back = rd32(c, frame + 4);
        rc_log("  called from %08x", back);
        if (next <= frame) break;
        frame = next;
    }
#ifdef RC_CHECK
    fputs("[recomp] last functions entered:", stderr);
    for (u32 i = 0; i < 24 && i < c->history_at; i++)
        fprintf(stderr, " %08x", c->history[(c->history_at - 1 - i) % RC_HISTORY]);
    fputc('\n', stderr);
#endif
}

_Noreturn void rc_fatal(Cpu *c, const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    fputs("[recomp] stopped: ", stderr);
    vfprintf(stderr, format, ap);
    fputc('\n', stderr);
    va_end(ap);
    dump(c);
    fflush(NULL);
    _exit(70);
}

void rc_trap(Cpu *c, u32 va, const char *what) { rc_fatal(c, "%s at %08x", what, va); }
void rc_bad_return(Cpu *c, u32 expected) {
#ifdef RC_CHECK
    rc_fatal(c, "returned to %08x instead of %08x", c->returned_to, expected);
#else
    (void)c, (void)expected;
#endif
}

static void on_signal(int sig, siginfo_t *info, void *context) {
    (void)context;
    u8 *at = info->si_addr;
    Cpu *c = pthread_getspecific(cpu_key);
    if (rc_mem && at >= rc_mem && at < rc_mem + (1ull << 32))
        rc_fatal(c, "signal %d at guest address %08x", sig, (u32)(at - rc_mem));
    rc_fatal(c, "signal %d at host address %p", sig, (void *)at);
}

/* Memory --------------------------------------------------------------------- */
void rc_map(u32 va, u32 size) {
    size_t page = (size_t)sysconf(_SC_PAGESIZE); /* 16 KiB on Apple Silicon */
    u8 *from = rc_mem + (va & ~(u32)(page - 1));
    size_t length = ((rc_mem + va + size) - from + page - 1) & ~(page - 1);
    if (mprotect(from, length, PROT_READ | PROT_WRITE)) {
        perror("mprotect");
        exit(70);
    }
}

void rc_init(void) {
    /* A little more than 4 GiB, so an access that runs past the end faults. */
    void *p = mmap(NULL, (1ull << 32) + 65536, PROT_NONE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED) {
        perror("mmap");
        exit(70);
    }
    rc_mem = p;
    rc_map(RC_HEAP_BASE, RC_HEAP_END - RC_HEAP_BASE);
    pthread_key_create(&cpu_key, NULL);
    for (const RcFunction *f = rc_functions; f->fn; f++) {
        if (f->va >= CODE_LIMIT) rc_fatal(NULL, "translated code at %08x is past the limit", f->va);
        code_table[f->va] = f->fn;
    }

    static u8 signal_stack[65536];
    stack_t alternate = {.ss_sp = signal_stack, .ss_size = sizeof signal_stack};
    sigaltstack(&alternate, NULL);
    struct sigaction action = {.sa_flags = SA_SIGINFO | SA_ONSTACK};
    action.sa_sigaction = on_signal;
    sigaction(SIGSEGV, &action, NULL);
    sigaction(SIGBUS, &action, NULL);
    sigaction(SIGFPE, &action, NULL);
}

void rc_load_image(const u8 *data, size_t size, u32 va) { memcpy(rc_mem + va, data, size); }

/* Heap. Blocks are rounded to a size class and reused from a list per class. The 16 bytes
 * before a block hold its class and requested size. */
#define HEAP_MAGIC 0x5059u
typedef struct { u32 size, capacity, offset; u16 magic, cls; } Header;
static u32 heap_at = RC_HEAP_BASE + 16, heap_free[128];

static u32 class_of(u32 size, u32 *capacity) {
    if (size <= 16) { *capacity = 16; return 0; }
    /* Four steps per power of two keeps waste under a quarter. */
    u32 top = 31 - (u32)__builtin_clz(size - 1), step = 1u << (top - 2);
    u32 part = (size - 1 - (1u << top)) >> (top - 2);
    *capacity = (1u << top) + (part + 1) * step;
    return (top - 3) * 4 + part;
}

u32 gmemalign(u32 align, u32 size) {
    u32 capacity, extra = align > 16 ? align : 0;
    if (size > 0x40000000u) return 0;
    u32 cls = class_of(size + extra, &capacity);
    capacity = (capacity + 15) & ~15u;
    u32 block = heap_free[cls];
    if (block) {
        heap_free[cls] = *GPTR(u32, block);
    } else {
        if (heap_at + capacity + 32 > RC_HEAP_END || heap_at + capacity < heap_at) return 0;
        block = heap_at + 16;
        heap_at = block + capacity;
    }
    u32 at = extra ? (block + align - 1) & ~(align - 1) : block;
    Header *h = GPTR(Header, at - 16);
    h->size = size;
    h->capacity = capacity;
    h->offset = at - block;
    h->magic = HEAP_MAGIC;
    h->cls = (u16)cls;
    return at;
}
u32 gmalloc(u32 size) { return gmemalign(16, size); }

static Header *header(u32 va) {
    Header *h = GPTR(Header, va - 16);
    if (h->magic != HEAP_MAGIC) rc_fatal(rc_cpu(), "bad or freed heap block %08x", va);
    return h;
}
void gfree(u32 va) {
    if (!va) return;
    Header *h = header(va);
    u32 cls = h->cls, block = va - h->offset;
    h->magic = 0;
    *GPTR(u32, block) = heap_free[cls];
    heap_free[cls] = block;
}
u32 gsize(u32 va) { return header(va)->size; }
u32 grealloc(u32 va, u32 size) {
    if (!va) return gmalloc(size);
    if (!size) { gfree(va); return 0; }
    Header *h = header(va);
    if (size <= h->capacity - h->offset) { h->size = size; return va; }
    u32 to = gmalloc(size);
    if (!to) return 0;
    memcpy(GPTR(u8, to), GPTR(u8, va), h->size < size ? h->size : size);
    gfree(va);
    return to;
}
u32 gstrdup(const char *s) {
    u32 n = (u32)strlen(s) + 1, va = gmalloc(n);
    memcpy(GPTR(u8, va), s, n);
    return va;
}

/* Calls ------------------------------------------------------------------------ */
u32 rc_host_function(const char *name, GuestFn fn) {
    for (u32 i = 0; i < host_count; i++)
        if (host_functions[i].fn == fn && !strcmp(host_functions[i].name, name))
            return RC_HOST_BASE + i * HOST_STRIDE;
    if (host_count == HOST_SLOTS) rc_fatal(NULL, "too many native functions");
    host_functions[host_count].name = name;
    host_functions[host_count].fn = fn;
    return RC_HOST_BASE + host_count++ * HOST_STRIDE;
}

void rc_replace(u32 va, GuestFn fn) { code_table[va] = fn; }

void rc_call(Cpu *c, u32 va) {
    if (va < CODE_LIMIT && code_table[va]) { code_table[va](c); return; }
    u32 i = (va - RC_HOST_BASE) / HOST_STRIDE;
    if (va >= RC_HOST_BASE && i < host_count && host_functions[i].fn) { host_functions[i].fn(c); return; }
    if (va >= RC_HOST_BASE && i < host_count) rc_fatal(c, "import %s has no replacement", host_functions[i].name);
    rc_fatal(c, "call to %08x, which is not translated code", va);
}

void rc_import(Cpu *c, u32 index) {
    if (!import_table[index]) rc_fatal(c, "import %s has no replacement (called from %08x)",
                                       import_names[index], rd32(c, c->sp.e));
    import_table[index](c);
}

static void unused_setjmp(Cpu *c) { rc_fatal(c, "setjmp through a pointer"); }

void rc_bind_imports(const RcShim *const *lists) {
    int missing = 0;
    for (u32 i = 0; rc_imports[i].name; i++) {
        const RcImport *imp = &rc_imports[i];
        if (i == IMPORTS) rc_fatal(NULL, "too many imports");
        if (!module_present(imp->slot)) continue;
        import_names[i] = imp->name;
        u32 exported = module_export(imp->dll, imp->name);
        if (exported) {
            import_table[i] = code_table[exported];
            *GPTR(u32, imp->slot) = exported;
            continue;
        }
        GuestFn fn = strcmp(imp->name, "_setjmp3") ? NULL : unused_setjmp;
        for (int l = 0; lists[l] && !fn; l++)
            for (const RcShim *s = lists[l]; s->name && !fn; s++)
                if (!strcmp(s->name, imp->name) && !strcmp(s->dll, imp->dll)) fn = s->fn;
        import_table[i] = fn;
        if (!fn) {
            missing++;
            if (getenv("RECOMP_LIST_MISSING")) rc_log("missing %s!%s", imp->dll, imp->name);
        }
        u32 va = RC_HOST_BASE + host_count * HOST_STRIDE;
        if (host_count == HOST_SLOTS) rc_fatal(NULL, "too many native functions");
        host_functions[host_count].name = imp->name;
        host_functions[host_count++].fn = fn;
        *GPTR(u32, imp->slot) = va;
    }
    for (const RcThunk *t = rc_thunks; t->va; t++) code_table[t->va] = import_table[t->import];
    if (missing) rc_log("%d imports have no replacement yet", missing);
}

void rc_bind_data(const char *dll, const char *name, u32 va) {
    for (u32 i = 0; rc_imports[i].name; i++)
        if (!strcmp(rc_imports[i].name, name) && !strcmp(rc_imports[i].dll, dll)) *GPTR(u32, rc_imports[i].slot) = va;
}

/* Threads ------------------------------------------------------------------------ */
void rc_lock(void) { pthread_mutex_lock(&guest_lock); }
void rc_unlock(void) { pthread_mutex_unlock(&guest_lock); }
void rc_yield(void) {
    struct timespec moment = {0, 1000};
    rc_unlock();
    nanosleep(&moment, NULL); /* unlock alone lets the same thread take the lock again */
    rc_lock();
}
Cpu *rc_cpu(void) { return pthread_getspecific(cpu_key); }

Cpu *rc_new_cpu(u32 stack_size) {
    Cpu *c = calloc(1, sizeof *c);
    u32 stack = gmalloc(stack_size), block = gmalloc(0x1000);
    if (!c || !stack || !block) rc_fatal(NULL, "no memory for a thread with a %u byte stack", stack_size);
    c->mem = rc_mem;
    c->fcw = 0x27F;
    memset(GPTR(u8, block), 0, 0x1000);
    c->fs = block;
    wr32(c, block, 0xFFFFFFFFu);             /* end of the exception handler list */
    wr32(c, block + 4, stack + stack_size);
    wr32(c, block + 8, stack);
    wr32(c, block + 0x18, block);
    c->sp.e = (stack + stack_size - 64) & ~15u;
    pthread_setspecific(cpu_key, c);
    return c;
}
void rc_free_cpu(Cpu *c) {
    gfree(rd32(c, c->fs + 8));
    gfree(c->fs);
    pthread_setspecific(cpu_key, NULL);
    free(c);
}

u32 rc_invoke(Cpu *c, u32 va, int argc, const u32 *argv) {
    u32 sp = c->sp.e;
    for (int i = argc; i--;) push32(c, argv[i]);
    push32(c, 0xDEAD0000u);
    rc_call(c, va);
    c->sp.e = sp; /* correct for both calling conventions */
    return c->a.e;
}

/* setjmp, longjmp and script threads --------------------------------------------------
 *
 * The game gives each running script a stack of its own and moves between them with setjmp and
 * longjmp. It copies jump buffers around and reuses old ones that hold the right values, so a
 * buffer has to mean what its contents say, not where it is. The contents are the same as
 * Microsoft's. The matching C jump buffer is the newest one made for that stack position and
 * return address: anything older at the same position is gone. */
enum { J_EBP, J_EBX, J_EDI, J_ESI, J_ESP, J_EIP, J_HANDLERS, J_WORDS = 16 };
typedef struct Jump { struct Jump *next; u32 esp, eip; jmp_buf host; } Jump;
static Jump *jumps[1024];

static Jump *jump_for(u32 esp, u32 eip, bool create) {
    Jump **list = &jumps[(esp >> 2 ^ eip) & 1023], *j;
    for (j = *list; j; j = j->next)
        if (j->esp == esp && j->eip == eip) return j;
    if (!create) return NULL;
    j = calloc(1, sizeof *j);
    if (!j) rc_fatal(NULL, "out of memory");
    j->esp = esp;
    j->eip = eip;
    j->next = *list;
    return *list = j;
}

/* Entered with the return address pushed, as for any call. */
jmp_buf *rc_setjmp_prepare(Cpu *c) {
    u32 eip = rd32(c, c->sp.e), *buffer = GPTR(u32, ARG(0));
    c->sp.e += 4;
    memset(buffer, 0, 4 * J_WORDS);
    buffer[J_EBP] = c->bp.e;
    buffer[J_EBX] = c->b.e;
    buffer[J_EDI] = c->di.e;
    buffer[J_ESI] = c->si.e;
    buffer[J_ESP] = c->sp.e;
    buffer[J_EIP] = eip;
    buffer[J_HANDLERS] = rd32(c, c->fs);
    return &jump_for(c->sp.e, eip, true)->host;
}
void rc_setjmp_done(Cpu *c, int value) { c->a.e = (u32)value; }

void rc_longjmp(Cpu *c) {
    const u32 *buffer = GPTR(u32, ARG(0));
    u32 value = ARG(1);
    Jump *j = jump_for(buffer[J_ESP], buffer[J_EIP], false);
    if (!j) rc_fatal(c, "longjmp with an unknown buffer at %08x", ARG(0));
    c->bp.e = buffer[J_EBP];
    c->b.e = buffer[J_EBX];
    c->di.e = buffer[J_EDI];
    c->si.e = buffer[J_ESI];
    c->sp.e = buffer[J_ESP];
    wr32(c, c->fs, buffer[J_HANDLERS]);
    _longjmp(j->host, value ? (int)value : 1);
}

/* Call fn(c) on another C stack. It never returns. */
_Noreturn void rc_call_on_stack(void *top, void (*fn)(Cpu *restrict), Cpu *c);
#ifdef __APPLE__
#define SYMBOL(x) "_" x
#else
#define SYMBOL(x) x
#endif
__asm__(".text\n.globl " SYMBOL("rc_call_on_stack") "\n.p2align 4\n" SYMBOL("rc_call_on_stack") ":\n"
#if defined __x86_64__
        "    movq %rdi, %rsp\n    movq %rdx, %rdi\n    xorl %ebp, %ebp\n    callq *%rsi\n    ud2\n"
#elif defined __aarch64__
        "    mov sp, x0\n    mov x0, x2\n    mov x29, xzr\n    mov x30, xzr\n    blr x1\n    brk #1\n"
#else
#error "write rc_call_on_stack for this processor"
#endif
);

void rc_new_stack(Cpu *c, void (*fn)(Cpu *restrict)) {
    /* The game keeps its stacks and gives them to one script after another. When it starts at the
     * top of one again, whatever ran there is over, so its C stack is free too. */
    enum { SIZE = 8 << 20, MOST = 1024 };
    static struct { u32 guest; char *memory; } stacks[MOST];
    static int count;
    int i = 0;
    while (i < count && stacks[i].guest != c->sp.e) i++;
    if (i == count) {
        if (count == MOST) rc_fatal(c, "too many script threads");
        char *memory = mmap(NULL, SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        if (memory == MAP_FAILED || mprotect(memory, 16384, PROT_NONE)) rc_fatal(c, "no memory for a script thread");
        stacks[i].guest = c->sp.e;
        stacks[i].memory = memory;
        count++;
    }
    rc_call_on_stack(stacks[i].memory + SIZE, fn, c);
}

/* Instruction helpers ------------------------------------------------------------------- */
void rc_cpuid(Cpu *c) {
    /* A plain Pentium. The game then uses its x87 code in place of SSE. */
    switch (c->a.e) {
    case 0: c->a.e = 1; c->b.e = 0x756E6547; c->d.e = 0x49656E69; c->c.e = 0x6C65746E; break;
    case 1: c->a.e = 0x543; c->b.e = 0; c->c.e = 0; c->d.e = 0x11; break;
    default: c->a.e = c->b.e = c->c.e = c->d.e = 0;
    }
}
u64 rc_tsc(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (u64)t.tv_sec * 1000000000u + (u64)t.tv_nsec; /* a steady 1 GHz */
}

void rc_movs(Cpu *c, u32 count, u32 size) {
    u32 to = c->di.e, from = c->si.e, bytes = count * size;
    if (c->df) {
        for (u32 i = 0; i < count; i++) memmove(rc_mem + to - i * size, rc_mem + from - i * size, size);
        c->di.e -= bytes;
        c->si.e -= bytes;
        return;
    }
    if (to - from >= bytes) memmove(rc_mem + to, rc_mem + from, bytes);
    else /* The ranges overlap and the copy repeats its own output. */
        for (u32 i = 0; i < count; i++) memmove(rc_mem + to + i * size, rc_mem + from + i * size, size);
    c->di.e += bytes;
    c->si.e += bytes;
}
void rc_stos(Cpu *c, u32 count, u32 size) {
    s32 step = c->df ? -(s32)size : (s32)size;
    if (!c->df && (size == 1 || c->a.e == (c->a.b.l * 0x01010101u))) {
        memset(rc_mem + c->di.e, c->a.b.l, (size_t)count * size);
        c->di.e += count * size;
        return;
    }
    for (; count--; c->di.e += (u32)step) memcpy(rc_mem + c->di.e, &c->a.e, size);
}
