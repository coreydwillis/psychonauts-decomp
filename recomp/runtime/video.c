/* The Bink functions the game plays its videos with. bink.c decodes them. */
#include "shims.h"
#include "bink.h"
#include "hooks.h"
#include "sound.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>

#define SHIM(name) static void name(Cpu *c)

/* What the game reads from the structure that BinkOpen returns, as offsets. Frames count from 1. */
enum { WIDTH = 0, HEIGHT = 4, FRAMES = 8, FRAME = 12, RATE = 20, DIVISOR = 24, TRACKS = 0xF0, BYTES = 0x100 };
enum { FROM_MEMORY = 0x04000000 };      /* BinkOpen's first argument is the video, not its name */
enum { RING = 1 << 18 };                /* stereo frames of sound to keep; a video sends about a second early */

typedef struct Video {
    struct Video *next;
    u32 name;                   /* the game's structure */
    Bink *bink;                 /* NULL for a video that can't be opened */
    int track;                  /* -1 for none */
    u32 decoded;                /* frames */
    double rate, start;         /* of the sound; when the first frame was shown, 0 before that */
    float gain, ring[RING][2];
    long written;               /* sound frames */
    double played;
} Video;
static Video *videos;
static u32 wanted_track;        /* the language, or none */
static bool want_sound = true;

/* The game's threads hold the guest lock and the thread that plays sound does not, so they share this one. */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

static Video **find(u32 name) {
    Video **at = &videos;
    while (*at && (*at)->name != name) at = &(*at)->next;
    return at;
}

/* The picture follows the clock, and the sound follows the picture. A sound device's own clock is a little off, so play
 * up to half a percent faster or slower to stay together, and jump only when the two are far apart. */
void video_mix(float *out, int frames) {
    pthread_mutex_lock(&lock);
    for (Video *v = videos; v; v = v->next) {
        if (!v->start || v->track < 0) continue;
        double due = (now() - v->start) * v->rate;
        if (fabs(due - v->played) > v->rate / 5) v->played = due;
        double step = v->rate / SOUND_RATE * (1 + fmax(-0.005, fmin(0.005, (due - v->played) / v->rate / 10)));
        for (int i = 0; i < frames; i++, v->played += step) {
            long at = (long)v->played;
            if (at < 1 || at + 2 >= v->written || at - 1 < v->written - RING) continue;
            for (int k = 0; k < 2; k++)
                out[2 * i + k] += v->gain * sound_between(v->ring[(at - 1) % RING][k], v->ring[at % RING][k],
                                                          v->ring[(at + 1) % RING][k], v->ring[(at + 2) % RING][k],
                                                          (float)(v->played - (double)at));
        }
    }
    pthread_mutex_unlock(&lock);
}

static void add_sound(void *to, const float *stereo, int frames) {
    Video *v = to;
    pthread_mutex_lock(&lock);
    for (int i = 0; i < frames; i++, v->written++) memcpy(v->ring[v->written % RING], stereo + 2 * i, sizeof v->ring[0]);
    pthread_mutex_unlock(&lock);
}

SHIM(v_BinkSetSoundTrack) {
    want_sound = ARG(0) != 0;
    if (want_sound) wanted_track = rd32(c, ARG(1));
    RET_STD(2, 1);
}

SHIM(v_BinkOpen) {
    char path[1024];
    Video *v = calloc(1, sizeof *v);
    if (!v) rc_fatal(c, "out of memory for a video");
    bool hidden = !(ARG(1) & FROM_MEMORY) && plugin_hides_file(ARGS(0));
    if (ARG(1) & FROM_MEMORY) {
        /* The game doesn't say how long it is. Reading up to the end of the heap is safe. */
        bool in_heap = ARG(0) >= RC_HEAP_BASE && ARG(0) < RC_HEAP_END;
        v->bink = in_heap ? bink_open_memory(ARGP(u8, 0), RC_HEAP_END - ARG(0)) : NULL;
    }
    else if (ARG(0) && !hidden && path_resolve(ARGP(char, 0), path, sizeof path, false)) v->bink = bink_open_file(path);
    /* The game doesn't check that a video opened, so give it one that ends after a single black frame. */
    static const BinkInfo black = {.width = 640, .height = 480, .frames = 1, .rate = 30, .divisor = 1};
    const BinkInfo *f = v->bink ? bink_info(v->bink) : &black;
    if (!v->bink && !hidden) rc_log("can't play the video %s", ARG(1) & FROM_MEMORY || !ARG(0) ? "in memory" : ARGP(char, 0));
    v->gain = 1;
    v->track = -1;
    for (u32 i = 0; i < f->tracks && want_sound; i++)
        if (f->track_id[i] == wanted_track && v->track < 0) v->track = (int)i, v->rate = f->track_rate[i];
    if (v->track >= 0) sound_open();

    v->name = gmalloc(BYTES);
    memset(GPTR(u8, v->name), 0, BYTES);
    wr32(c, v->name + WIDTH, f->width);
    wr32(c, v->name + HEIGHT, f->height);
    wr32(c, v->name + FRAMES, f->frames);
    wr32(c, v->name + FRAME, 1);
    wr32(c, v->name + RATE, f->rate);
    wr32(c, v->name + DIVISOR, f->divisor);
    wr32(c, v->name + TRACKS, f->tracks);
    pthread_mutex_lock(&lock);
    v->next = videos;
    videos = v;
    pthread_mutex_unlock(&lock);
    RET_STD(2, v->name);
}

SHIM(v_BinkClose) {
    pthread_mutex_lock(&lock);
    Video **at = find(ARG(0)), *v = *at;
    if (v) *at = v->next;
    pthread_mutex_unlock(&lock);
    if (v) {
        bink_close(v->bink);
        gfree(v->name);
        free(v);
    }
    RET_STD(1, 0);
}

SHIM(v_BinkGetTrackID) {
    const Video *v = *find(ARG(0));
    RET_STD(2, v && v->bink && ARG(1) < bink_info(v->bink)->tracks ? bink_info(v->bink)->track_id[ARG(1)] : 0);
}

/* 32768 is as recorded. The game only ever has one track open, so the track's ID is not needed. */
SHIM(v_BinkSetVolume) {
    Video *v = *find(ARG(0));
    s32 volume = (s32)ARG(2);
    pthread_mutex_lock(&lock);
    if (v) v->gain = (float)(volume < 0 ? 0 : volume > 65536 ? 65536 : volume) / 32768;
    pthread_mutex_unlock(&lock);
    RET_STD(3, 0);
}

/* 0 when the next frame is due. The game asks again and again, so rest a little before saying no. */
SHIM(v_BinkWait) {
    Video *v = *find(ARG(0));
    if (!v || !v->start) RET_STD(1, 0);
    double early = v->start + (double)(rd32(c, ARG(0) + FRAME) - 1) * rd32(c, ARG(0) + DIVISOR) / rd32(c, ARG(0) + RATE) - now();
    if (early < -0.5) {
        /* The game was held up, by a moved window or a sleeping computer. Go on from here, don't race to catch up. */
        pthread_mutex_lock(&lock);
        v->start -= early;
        pthread_mutex_unlock(&lock);
    }
    if (early <= 0) RET_STD(1, 0);
    struct timespec t = {0, early < 0.002 ? (long)(early * 1e9) : 2000000};
    rc_unlock();
    nanosleep(&t, NULL);
    rc_lock();
    RET_STD(1, 1);
}

SHIM(v_BinkDoFrame) {
    Video *v = *find(ARG(0));
    if (v && v->bink && v->decoded < rd32(c, ARG(0) + FRAME)) {
        if (!bink_next(v->bink, v->track, add_sound, v)) rc_log("frame %u of a video is damaged", v->decoded + 1);
        v->decoded++;
    }
    if (v && !v->start) {
        pthread_mutex_lock(&lock);
        v->start = now();
        pthread_mutex_unlock(&lock);
    }
    RET_STD(1, 0);
}

SHIM(v_BinkNextFrame) {
    u32 frame = rd32(c, ARG(0) + FRAME);
    if (frame < rd32(c, ARG(0) + FRAMES)) wr32(c, ARG(0) + FRAME, frame + 1);
    RET_STD(1, 0);
}

/* video, to, pitch, rows, left, top, format. The game always asks for 32 bits a pixel. */
SHIM(v_BinkCopyToBuffer) {
    const Video *v = *find(ARG(0));
    u32 pitch = ARG(2), rows = ARG(3);
    u8 *to = ARGP(u8, 1);
    if (!v || !to) RET_STD(7, 0);
    to += ARG(5) * pitch + ARG(4) * 4;
    if (v->bink) bink_picture(v->bink, to, pitch, rows);
    else
        for (u32 y = 0; y < rows; y++)
            for (u32 x = 0; x < rd32(c, ARG(0) + WIDTH); x++) memcpy(to + y * pitch + 4 * x, &(u32){0xFF000000u}, 4);
    RET_STD(7, 0);
}

SHIM(v_nothing) { RET_STD(1, 0); }
SHIM(v_BinkSetSoundSystem) { RET_STD(2, 1); }

const RcShim video_shims[] = {
    {"BINKW32", "_BinkSetSoundSystem@8", v_BinkSetSoundSystem}, {"BINKW32", "_BinkOpenDirectSound@4", v_nothing},
    {"BINKW32", "_BinkSetSoundTrack@8", v_BinkSetSoundTrack}, {"BINKW32", "_BinkOpen@8", v_BinkOpen},
    {"BINKW32", "_BinkClose@4", v_BinkClose}, {"BINKW32", "_BinkGetTrackID@8", v_BinkGetTrackID},
    {"BINKW32", "_BinkSetVolume@12", v_BinkSetVolume}, {"BINKW32", "_BinkWait@4", v_BinkWait},
    {"BINKW32", "_BinkDoFrame@4", v_BinkDoFrame}, {"BINKW32", "_BinkNextFrame@4", v_BinkNextFrame},
    {"BINKW32", "_BinkCopyToBuffer@28", v_BinkCopyToBuffer},
    {NULL, NULL, NULL},
};
