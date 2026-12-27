/* The mixer has to give the sound driver the states OpenAL would, or music stops or never ends. */
#include "no_guest.h"
#include "sound.h"
#include <stdio.h>

static Cpu *c;

static u32 call(const char *name, int argc, const u32 *argv) {
    static const RcShim *const lists[] = {sound_shims, music_shims, kernel_shims};
    for (int l = 0; l < 3; l++)
        for (const RcShim *s = lists[l]; s->name; s++) {
            if (strcmp(s->name, name)) continue;
            u32 sp = c->sp.e;
            for (int i = argc; i--;) push32(c, argv[i]);
            push32(c, 0);
            s->fn(c);
            u32 left = sp - c->sp.e;
            EXPECT(left == 0 || left == 4 * (u32)argc, "%s left the stack pointer %d bytes off", name, (int)left);
            c->sp.e = sp;
            return c->a.e;
        }
    EXPECT(false, "%s has no replacement", name);
    return 0;
}
#define CALL(name, ...) call(name, sizeof (u32[]){__VA_ARGS__} / 4, (u32[]){__VA_ARGS__})

static u32 bits(float f) { u32 v; memcpy(&v, &f, 4); return v; }
static u32 get(u32 source, u32 what) {
    static u32 at;
    if (!at) at = gmalloc(4);
    CALL("alGetSourcei", source, what, at);
    return rd32(c, at);
}
static u32 make(const char *name) { u32 at = gmalloc(4); CALL(name, 1, at); return rd32(c, at); }

/* The loudest sample on each side of the next frames. */
static void listen(int frames, float *left, float *right) {
    static float out[2 * 48000];
    *left = *right = 0;
    sound_mix(out, frames);
    for (int i = 0; i < frames; i++) {
        *left = fmaxf(*left, fabsf(out[2 * i]));
        *right = fmaxf(*right, fabsf(out[2 * i + 1]));
    }
}

static int ticks;
static void tick(Cpu *c) { ticks += ARG(2) == 7; RET_STD(5, 0); }
static int reads;
static void read_nothing(Cpu *c) { reads++; RET_C(0); }

int main(void) {
    rc_init();
    rc_lock();
    c = rc_new_cpu(RC_STACK_SIZE);
    float left, right;

    /* a second of a tone, 8000 Hz so that it has to be resampled */
    u32 tone = gmalloc(16000), buffer = make("alGenBuffers"), source = make("alGenSources");
    for (u32 i = 0; i < 8000; i++) *GPTR(s16, tone + 2 * i) = (s16)(16384 * sin(i * 0.3));
    CALL("alBufferData", buffer, 0x1101, tone, 16000, 8000);
    CALL("alSourcei", source, 0x1009, buffer);
    EXPECT(get(source, 0x1010) == 0x1011, "a new source isn't in its first state");
    CALL("alSourcePlay", source);
    listen(24000, &left, &right);
    EXPECT(fabsf(left - 0.354f) < 0.01f && fabsf(right - 0.354f) < 0.01f, "a sound in the middle is %f and %f loud", left, right);
    EXPECT(get(source, 0x1010) == 0x1012, "the source stopped early");
    CALL("alDeleteBuffers", 1, tone);   /* not a buffer number */
    EXPECT(call("alGetError", 0, NULL) == 0xA001, "deleting something else gave no error");
    listen(25000, &left, &right);
    EXPECT(get(source, 0x1010) == 0x1014, "the source didn't stop at the end");
    listen(1000, &left, &right);
    EXPECT(left == 0 && right == 0, "a stopped source is heard");

    /* to the right of a listener who looks along -z, and twice as far as the reference distance */
    u32 v = gmalloc(12);
    float place[3] = {2, 0, 0};
    memcpy(GPTR(u8, v), place, 12);
    CALL("alSourcefv", source, 0x1004, v);
    CALL("alSourcei", source, 0x1007, 1);
    CALL("alSourcePlay", source);
    listen(48000, &left, &right);
    EXPECT(right > 0.24f && right < 0.26f && left < 0.05f, "a sound on the right is %f and %f loud", left, right);
    listen(48000, &left, &right);
    EXPECT(get(source, 0x1010) == 0x1012 && right > 0.24f, "a looping sound stopped");
    CALL("alSourcef", source, 0x100A, bits(0));
    listen(4800, &left, &right);
    listen(4800, &left, &right);
    EXPECT(right == 0, "a silent source is heard");
    CALL("alSourcePause", source);
    EXPECT(get(source, 0x1010) == 0x1013, "the source isn't paused");
    CALL("alSourceStop", source);
    CALL("alSourcei", source, 0x1009, 0);

    /* a stream: buffers are given back once they were played, and running out stops it */
    u32 stream = make("alGenSources"), two = gmalloc(8), back = gmalloc(8);
    CALL("alGenBuffers", 2, two);
    for (u32 i = 0; i < 2; i++) CALL("alBufferData", rd32(c, two + 4 * i), 0x1103, tone, 16000, 48000);
    CALL("alSourceQueueBuffers", stream, 2, two);
    CALL("alSourcePlay", stream);
    listen(2000, &left, &right);
    EXPECT(get(stream, 0x1016) == 0, "a buffer was finished early");
    EXPECT(fabsf(left - 0.5f) < 0.01f, "a stereo sound is %f loud", left);
    CALL("alSourceUnqueueBuffers", stream, 1, back);
    EXPECT(call("alGetError", 0, NULL) == 0xA003, "a buffer in use was given back");
    listen(3000, &left, &right);
    EXPECT(get(stream, 0x1016) == 1, "%u buffers are finished, not 1", get(stream, 0x1016));
    CALL("alSourceUnqueueBuffers", stream, 1, back);
    EXPECT(rd32(c, back) == rd32(c, two), "another buffer came back");
    listen(4000, &left, &right);
    EXPECT(get(stream, 0x1010) == 0x1014 && get(stream, 0x1016) == 1, "the stream didn't run out");
    CALL("alDeleteBuffers", 1, two + 4);
    EXPECT(call("alGetError", 0, NULL) == 0xA004, "deleted a buffer that is queued");
    CALL("alSourceUnqueueBuffers", stream, 1, back);
    CALL("alDeleteBuffers", 2, two);
    EXPECT(call("alGetError", 0, NULL) == 0, "could not delete the stream's buffers");

    /* IMA ADPCM: one block that starts at 1000, goes up by the first step, then stays within a step of it */
    u32 block = gmalloc(36), ima = make("alGenBuffers");
    memset(GPTR(u8, block), 0, 36);
    wr16(c, block, 1000);
    wr8(c, block + 4, 0x07);        /* first code: 7 + 3 + 1 + 0 = 11 up */
    CALL("alBufferData", ima, 0x1300, block, 36, 48000);
    EXPECT(call("alGetError", 0, NULL) == 0, "ADPCM was refused");
    CALL("alSourcei", stream, 0x1009, ima);
    CALL("alSourcePlay", stream);
    float out[8];
    sound_mix(out, 4);
    EXPECT(fabsf(out[0] / 0.7071f * 32768 - 1000) < 1, "ADPCM starts at %f", out[0] / 0.7071f * 32768);
    EXPECT(fabsf(out[2] / 0.7071f * 32768 - 1011) < 1, "ADPCM goes on with %f", out[2] / 0.7071f * 32768);

    /* the engine opens music through callbacks; a file with nothing in it is an error, not a crash */
    u32 none = rc_host_function("read", read_nothing), name = gmalloc(720);
    EXPECT((s32)CALL("ov_open_callbacks", 5, name, 0, 0, none, 0, 0, 0) < 0, "an empty file is music");
    EXPECT(reads > 0, "the file was never read");
    CALL("ov_clear", name);

    u32 timer = CALL("timeSetEvent", 5, 0, rc_host_function("tick", tick), 7, 1);
    CALL("Sleep", 200);
    EXPECT(ticks > 5 && ticks < 60, "%d ticks in 200 ms", ticks);
    EXPECT(CALL("timeKillEvent", timer) == 0, "could not stop the timer");
    int before = ticks;
    CALL("Sleep", 50);
    EXPECT(ticks == before, "a stopped timer still runs");
    puts(failures ? "failed" : "ok");
    return failures != 0;
}
