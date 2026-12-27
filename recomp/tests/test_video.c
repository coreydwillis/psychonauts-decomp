/* Plays a small video made here: three frames of plain color with a steady level as sound. The game reads what BinkOpen
 * returns without checking it, so a video that can't be played has to end at once, not crash or play for ever. */
#include "bink.h"
#include "no_guest.h"
#include "sound.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static Cpu *c;
static u32 call(const char *name, int argc, const u32 *argv) {
    for (const RcShim *s = video_shims; s->name; s++) {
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
#define CALL(name, ...) call(name, sizeof (u32[]){__VA_ARGS__} / 4, (u32[]){__VA_ARGS__})

/* Making the video ------------------------------------------------------------------------ */
static u8 file[8192];
static u32 at;      /* in bits */
static u32 last_plane;      /* where the last color of the last frame starts, in bytes */
static void put(u32 value, int bits) {
    for (int i = 0; i < bits; i++, at++) file[at / 8] |= (u8)((i < 32 ? value >> i & 1 : 0) << at % 8);
}
static void align(void) { at = (at + 31) & ~31u; }

/* The same color in every block, or the last picture again. */
enum { SAME = 0, FILL = 6 };
static void put_plane(u32 blocks, int type, u32 color) {
    put(0, 23 * 4);                                     /* codes: every value is just four bits */
    for (u32 row = 0; row < blocks; row++) {
        put(blocks, 10), put(1, 1), put((u32)type, 4);  /* block types, all alike */
        if (!row) put(0, 10);                           /* no double size blocks */
        if (type == FILL) put(blocks, 10), put(1, 1), put(color >> 4, 4), put(color & 15, 4);
        else if (!row) put(0, 10);
        if (!row) put(0, 60);                           /* no patterns, motion, DCT or runs */
    }
    align();
}
static void put_sound(u32 level) {
    u32 size_at = at;
    put(0, 32), put(0, 32);
    for (int block = 0; block < 4; block++) {
        put(0, 2);
        for (int side = 0; side < 2; side++) {
            put(18, 5), put(level, 23), put(0, 1);      /* the level: this / 32 */
            put(0, 29);
            put(0, 25 * 8);
            for (int i = 0; i < 4; i++) put(1 | 15 << 1, 5), put(0, 4);     /* nothing at any pitch */
        }
        align();
    }
    u32 end = at;
    at = size_at, put((end - size_at) / 8 - 4, 32), at = end;
}
static void make_video(void) {
    static const u32 header[] = {32, 32, 20, 1, 0, 2, 0, 0};    /* size, frames per second, flags, tracks */
    memcpy(file, "BIKi", 4);
    at = 8 * 8, put(3, 32);
    at = 20 * 8;
    for (int i = 0; i < 8; i++) put(header[i], 32);
    put(44100 | 0x7000u << 16, 32), put(44100 | 0x7000u << 16, 32), put(0, 32), put(1, 32);
    u32 table = at, y[] = {81, 0, 145}, u[] = {90, 0, 54}, v[] = {240, 0, 34};      /* red, nothing new, green */
    at += 3 * 32;
    for (int frame = 0; frame < 3; frame++) {
        u32 start = at;
        at = table + 32 * (u32)frame, put(start / 8, 32), at = start;
        put_sound(5931642);         /* 0.25 */
        put_sound(5931642 / 2);
        put(0, 32);
        int type = frame == 1 ? SAME : FILL;
        put_plane(4, type, y[frame]), put_plane(2, type, v[frame]);
        last_plane = at / 8;
        put_plane(2, type, u[frame]);
    }
    u32 end = at;
    at = 32, put(end / 8 - 8, 32), at = end;
}

static u32 picture(u32 video) {
    enum { PITCH = 32 * 4 + 64 };
    static u32 pixels;
    if (!pixels) pixels = gmalloc(PITCH * 32 + 4);
    memset(GPTR(u8, pixels), 0x55, PITCH * 32 + 4);
    CALL("_BinkCopyToBuffer@28", video, pixels, PITCH, 32, 0, 0, 0x80000003u);
    u32 first = rd32(c, pixels), last = rd32(c, pixels + PITCH * 31 + 31 * 4);
    EXPECT(first == last, "the corners differ: %08x and %08x", first, last);
    EXPECT(rd32(c, pixels + PITCH * 32) == 0x55555555u && rd32(c, pixels + 32 * 4) == 0x55555555u, "wrote past the picture");
    return first;
}

static float level(void) {
    float out[2 * 256];
    sound_mix(out, 256);
    return out[2 * 200 + 1];
}

static void play(u32 language, float expected) {
    enum { FROM_MEMORY = 0x04000000 };
    u32 data = gmalloc(sizeof file), id = gmalloc(4);
    memcpy(GPTR(u8, data), file, sizeof file);
    wr32(c, id, language);
    CALL("_BinkSetSoundTrack@8", 1, id);
    u32 video = CALL("_BinkOpen@8", data, FROM_MEMORY);
    EXPECT(rd32(c, video) == 32 && rd32(c, video + 4) == 32 && rd32(c, video + 8) == 3, "wrong size or length");
    EXPECT(rd32(c, video + 0xF0) == 2 && CALL("_BinkGetTrackID@8", video, 1) == 1, "wrong sound tracks");
    EXPECT(level() == 0, "sound before the first frame");
    static const u32 colors[] = {0xFFFE0000u, 0xFFFE0000u, 0xFF00FF01u};
    for (u32 frame = 1; frame <= 3; frame++) {
        u32 since = clock_ms(), took;
        while (CALL("_BinkWait@4", video)) if (clock_ms() - since > 5000) { EXPECT(false, "frame %u never came", frame); break; }
        took = clock_ms() - since;
        EXPECT(frame == 1 ? took < 20 : took > 20, "frame %u came after %u ms", frame, took);
        CALL("_BinkDoFrame@4", video);
        u32 color = picture(video);
        EXPECT(color == colors[frame - 1], "frame %u is %08x", frame, color);
        if (frame == 2) {
            float full = level();
            EXPECT(fabsf(full - expected) < 0.001f, "the sound is at %f, not %f", full, expected);
            CALL("_BinkSetVolume@12", video, 0, 16384);
            EXPECT(fabsf(level() - full / 2) < 0.001f, "half volume isn't half");
        }
        if (frame < 3) CALL("_BinkNextFrame@4", video);
    }
    EXPECT(rd32(c, video + 12) == 3, "it ended on frame %u", rd32(c, video + 12));
    CALL("_BinkClose@4", video);
    EXPECT(level() == 0, "sound after the end");
    gfree(data);
    gfree(id);
}

/* A missing file is one black frame. */
static void missing(void) {
    u32 name = gstrdup("no such video.bik"), video = CALL("_BinkOpen@8", name, 0);
    EXPECT(video && rd32(c, video) && rd32(c, video + 4), "the missing video has no size");
    EXPECT(rd32(c, video + 12) == rd32(c, video + 8), "its first frame isn't the last");
    EXPECT(rd32(c, video + 20) && rd32(c, video + 24), "its frame rate divides by zero");
    EXPECT(rd32(c, video + 0xF0) == 0, "it has sound tracks");
    EXPECT(CALL("_BinkWait@4", video) == 0, "its frame is never due");
    CALL("_BinkDoFrame@4", video);
    u32 pixel = gmalloc(640 * 4 * 2);
    CALL("_BinkCopyToBuffer@28", video, pixel, 640 * 4, 2, 0, 0, 0x80000003u);
    EXPECT(rd32(c, pixel) == 0xFF000000u, "it is %08x, not black", rd32(c, pixel));
    CALL("_BinkClose@4", video);
    CALL("_BinkClose@4", 0);
}

/* Damage to a video must not reach outside its own memory. */
static void damaged(void) {
    static u8 good[sizeof file];
    memcpy(good, file, sizeof file);
    srand(1);
    for (int i = 0; i < 300; i++) {
        for (int j = 0; j < 20; j++) file[80 + (u32)rand() % (at / 8 - 80)] = (u8)rand();
        u32 data = gmalloc(sizeof file);
        memcpy(GPTR(u8, data), file, sizeof file);
        u32 video = CALL("_BinkOpen@8", data, 0x04000000);
        for (u32 frame = 0; frame < rd32(c, video + 8); frame++) CALL("_BinkDoFrame@4", video), CALL("_BinkNextFrame@4", video);
        CALL("_BinkClose@4", video);
        gfree(data);
        memcpy(file, good, sizeof file);
    }
}

static void no_sound(void *to, const float *stereo, int frames) { (void)to, (void)stereo, (void)frames; }

/* A video that stops early: nothing past its end may be read, and a frame that isn't all there is damaged. */
static void cut_short(void) {
    enum { TABLE = 44 + 12 * 2 };
    u32 size = at / 8, ends[3] = {0, 0, size};
    memcpy(ends, file + TABLE + 4, 8);
    for (u32 keep = 0; keep <= size; keep++) {
        u8 *part = malloc(keep + 1);
        memcpy(part, file, keep);
        Bink *b = bink_open_memory(part, keep);
        EXPECT((b != NULL) == (keep >= TABLE + 4 * 3), "%u bytes of a video %s", keep, b ? "opened" : "didn't open");
        for (int frame = 0; b && frame < 3; frame++)
            EXPECT(bink_next(b, 0, no_sound, NULL) == (keep >= ends[frame]), "frame %d of %u bytes is wrong", frame + 1, keep);
        bink_close(b);
        free(part);
    }
    /* The last frame says it ends before its last color */
    u8 *part = malloc(size);
    memcpy(part, file, size);
    u32 end = last_plane - 8;
    memcpy(part + 4, &end, 4);
    Bink *b = bink_open_memory(part, size);
    EXPECT(b && bink_next(b, 0, no_sound, NULL) && bink_next(b, 0, no_sound, NULL), "the whole frames are damaged");
    EXPECT(b && !bink_next(b, 0, no_sound, NULL), "a frame without its last color is whole");
    bink_close(b);
    free(part);
}

int main(void) {
    setenv("SDL_AUDIO_DRIVER", "none", 1);      /* this test takes the sound itself */
    path_init(".", ".");
    rc_init();
    rc_lock();
    c = rc_new_cpu(RC_STACK_SIZE);
    make_video();
    play(0, 0.25f);
    play(1, 0.125f);
    missing();
    damaged();
    cut_short();
    puts(failures ? "failed" : "ok");
    return failures != 0;
}
