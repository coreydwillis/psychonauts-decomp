/* The game reads what BinkOpen returns without checking it, then draws frames until the last one.
 * A video has to end at once, not crash the game or play for ever. */
#include "no_guest.h"
#include <stdio.h>

static u32 call(Cpu *c, const char *name, int argc, const u32 *argv) {
    for (const RcShim *s = misc_shims; s->name; s++) {
        if (strcmp(s->name, name)) continue;
        u32 sp = c->sp.e;
        for (int i = argc; i--;) push32(c, argv[i]);
        push32(c, 0);
        s->fn(c);
        EXPECT(c->sp.e == sp, "%s left the stack pointer %d bytes off", name, (int)(c->sp.e - sp));
        return c->a.e;
    }
    EXPECT(false, "%s has no replacement", name);
    return 0;
}

int main(void) {
    rc_init();
    rc_lock();
    Cpu *c = rc_new_cpu(RC_STACK_SIZE);
    u32 video = call(c, "_BinkOpen@8", 2, (u32[]){gstrdup("intro.bik"), 0});
    EXPECT(video != 0, "the video didn't open");
    if (!video) return 1;
    u32 width = rd32(c, video), height = rd32(c, video + 4);
    EXPECT(width && height, "the video is %u by %u", width, height);
    EXPECT(rd32(c, video + 0x0C) == rd32(c, video + 8), "the first frame isn't the last");
    EXPECT(rd32(c, video + 0x14) && rd32(c, video + 0x18), "the frame rate divides by zero");
    EXPECT(rd32(c, video + 0xF0) == 0, "the video has sound tracks");
    EXPECT(call(c, "_BinkWait@4", 1, &video) == 0, "the frame is never due");

    u32 pitch = width * 4 + 64, pixels = gmalloc(pitch * height + 4);
    memset(GPTR(u8, pixels), 0x55, pitch * height + 4);
    call(c, "_BinkCopyToBuffer@28", 7, (u32[]){video, pixels, pitch, height, 0, 0, 0x80000003u});
    EXPECT(rd32(c, pixels) == 0xFF000000u, "the first pixel is %08x", rd32(c, pixels));
    EXPECT(rd32(c, pixels + pitch * (height - 1) + 4 * (width - 1)) == 0xFF000000u, "the last pixel isn't black");
    EXPECT(rd32(c, pixels + pitch * height) == 0x55555555u, "wrote past the end of the picture");

    call(c, "_BinkSetVolume@12", 3, (u32[]){video, 0, 0});
    call(c, "_BinkClose@4", 1, &video);
    call(c, "_BinkClose@4", 1, (u32[]){0});
    puts(failures ? "failed" : "ok");
    return failures != 0;
}
