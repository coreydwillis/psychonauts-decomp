/* Script threads: two run on stacks of their own and take turns with the main one through
 * setjmp and longjmp, as the game's scripts do. */
#include "no_guest.h"
#include <stdio.h>
#include <stdlib.h>

enum { MAIN, FIRST, SECOND };
static u32 buffers;         /* three jump buffers in guest memory */
void rc_longjmp(Cpu *c);
static int turns[3];
static char trace[64];

static void mark(char k) { trace[strlen(trace)] = k; }

/* The shape translated code has: push the arguments and a return address, then the import. */
#define SAVE(c, which, from) \
    (push32(c, 0), push32(c, buffers + 64u * (which)), push32(c, from), \
     _setjmp(*rc_setjmp_prepare(c)) ? 1 : 0)
static _Noreturn void jump(Cpu *c, int which) {
    push32(c, 1);
    push32(c, buffers + 64u * (u32)which);
    push32(c, 0);
    rc_longjmp(c);
    abort();
}

static void script(Cpu *c, int me, u32 from) {
    volatile double kept = me * 1.5;    /* must survive the other stacks running */
    volatile char filler[4096];
    memset((void *)filler, me, sizeof filler);
    for (int i = 0; i < 3; i++) {
        mark((char)('0' + me));
        turns[me]++;
        u32 sp = c->sp.e;
        if (!SAVE(c, me, from)) jump(c, MAIN);
        c->sp.e = sp;
        EXPECT(kept == me * 1.5 && filler[0] == me && filler[4095] == me, "script %d lost its stack", me);
    }
    turns[me] = -1;
    jump(c, MAIN);
}
static void first(Cpu *restrict c) { script(c, FIRST, 0x1000); }
static void second(Cpu *restrict c) { script(c, SECOND, 0x2000); }

int main(void) {
    rc_init();
    rc_lock();
    Cpu *c = rc_new_cpu(RC_STACK_SIZE);
    buffers = gmalloc(3 * 64);
    u32 stack[3] = {0, gmalloc(0x4000) + 0x3FF0, gmalloc(0x4000) + 0x3FF0};
    void (*const start[3])(Cpu *restrict) = {0, first, second};
    volatile u32 sp = c->sp.e;
    for (volatile int round = 0; round < 2; round++) {      /* the second time on used stacks */
        memset(turns, 0, sizeof turns);
        for (volatile int i = 0; turns[FIRST] >= 0 || turns[SECOND] >= 0; i++) {
            int who = 1 + i % 2;
            if (turns[who] < 0) continue;
            if (!SAVE(c, MAIN, 0x3000)) {
                if (turns[who]) jump(c, who);
                c->sp.e = stack[who];
                rc_new_stack(c, start[who]);
            }
            mark('m');
            EXPECT(c->sp.e == sp - 8, "the guest stack pointer came back as %08x", c->sp.e);
            c->sp.e = sp;
        }
    }
    EXPECT(!strcmp(trace, "1m2m1m2m1m2mmm1m2m1m2m1m2mmm"), "ran in the wrong order: %s", trace);

    /* A copy of a jump buffer works like the original. */
    volatile int back = 0;
    if (!SAVE(c, FIRST, 0x4000)) {
        memcpy(GPTR(u8, buffers + 64 * SECOND), GPTR(u8, buffers + 64 * FIRST), 64);
        memset(GPTR(u8, buffers + 64 * FIRST), 0, 64);
        back++;
        jump(c, SECOND);
    }
    EXPECT(back == 1, "came back %d times", back);
    puts(failures ? "failed" : "ok");
    return failures != 0;
}
