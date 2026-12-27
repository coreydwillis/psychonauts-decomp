/* The OpenAL functions the game's sound driver uses, and the mixer behind them. */
#include "shims.h"
#include "sound.h"

#include <pthread.h>
#include <stdlib.h>
#include <strings.h>

#define SHIM(name) static void name(Cpu *c)

enum {
    AL_SOURCE_RELATIVE = 0x202, AL_CONE_INNER_ANGLE = 0x1001, AL_CONE_OUTER_ANGLE, AL_PITCH, AL_POSITION, AL_DIRECTION,
    AL_VELOCITY, AL_LOOPING, AL_BUFFER = 0x1009, AL_GAIN, AL_MIN_GAIN = 0x100D, AL_MAX_GAIN, AL_ORIENTATION,
    AL_SOURCE_STATE, AL_INITIAL, AL_PLAYING, AL_PAUSED, AL_STOPPED, AL_BUFFERS_QUEUED, AL_BUFFERS_PROCESSED,
    AL_REFERENCE_DISTANCE = 0x1020, AL_ROLLOFF_FACTOR, AL_CONE_OUTER_GAIN, AL_MAX_DISTANCE,
    AL_FORMAT_MONO8 = 0x1100, AL_FORMAT_MONO16, AL_FORMAT_STEREO8, AL_FORMAT_STEREO16,
    AL_FORMAT_MONO_IMA4 = 0x1300, AL_FORMAT_STEREO_IMA4,
    AL_INVALID_NAME = 0xA001, AL_INVALID_ENUM, AL_INVALID_VALUE, AL_INVALID_OPERATION, AL_OUT_OF_MEMORY,
    BUFFERS = 4096, SOURCES = 256, QUEUE = 64
};
#define SPEED_OF_SOUND 343.3f

typedef struct { bool used; int channels; u32 rate, frames; s16 *data; } Buffer;
typedef struct {
    bool used, looping, relative;
    u32 state;
    float pitch, gain, min_gain, max_gain, reference, rolloff, max_distance, inner, outer, outer_gain;
    float position[3], velocity[3], direction[3];
    u32 queue[QUEUE], count, at;    /* buffer numbers, and the one that plays */
    u32 frame;                      /* the next one to read from it */
    float between, last[4][2];      /* where the output is between the last frames that were read */
    float level[2];                 /* left and right gain at the end of the last block */
    bool fresh;                     /* no block yet, so there is no level to start from */
} Source;

/* The game's threads hold the guest lock and the thread that plays does not, so they share this one. */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static Buffer buffers[BUFFERS];     /* number 0 is no buffer */
static Source sources[SOURCES];     /* number 0 is no source */
static struct { float gain, position[3], velocity[3], orientation[6]; } listener = {1, {0}, {0}, {0, 0, -1, 0, 1, 0}};
static u32 error;

static void fail(u32 e) { if (!error) error = e; }
static Buffer *buffer(u32 id) { return id && id < BUFFERS && buffers[id].used ? &buffers[id] : NULL; }
static Source *source(u32 id) {
    if (id && id < SOURCES && sources[id].used) return &sources[id];
    fail(AL_INVALID_NAME);
    return NULL;
}
#define LOCKED(what) do { pthread_mutex_lock(&lock); what; pthread_mutex_unlock(&lock); } while (0)

/* Mixer ---------------------------------------------------------------------------- */
static float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static float clamp(float v, float low, float high) { return v < low ? low : v > high ? high : v; }

/* Left and right gain, and how fast to play. Only sounds with one channel have a place in the world. */
static void place(const Source *s, const Buffer *b, float *level, float *step) {
    float gain = s->gain, pan = 0, pitch = s->pitch;
    if (b->channels == 1) {
        float to[3], right[3] = {1, 0, 0};
        for (int i = 0; i < 3; i++) to[i] = s->position[i] - (s->relative ? 0 : listener.position[i]);
        float distance = sqrtf(dot(to, to));
        /* AL_INVERSE_DISTANCE_CLAMPED, the only model the driver sets */
        float d = clamp(distance, s->reference, s->max_distance > s->reference ? s->max_distance : s->reference);
        float below = s->reference + s->rolloff * (d - s->reference);
        if (s->reference > 0 && below > 0) gain *= s->reference / below;
        if (distance > 0) {
            float facing = sqrtf(dot(s->direction, s->direction));
            if (facing > 0 && s->inner < 360) {
                float angle = 2 * 57.29578f * acosf(clamp(-dot(to, s->direction) / (facing * distance), -1, 1));
                float outside = s->outer > s->inner ? clamp((angle - s->inner) / (s->outer - s->inner), 0, 1) : angle > s->inner;
                gain *= 1 + outside * (s->outer_gain - 1);
            }
            if (!s->relative) {
                const float *f = listener.orientation, *u = f + 3;
                float cross[3] = {f[1] * u[2] - f[2] * u[1], f[2] * u[0] - f[0] * u[2], f[0] * u[1] - f[1] * u[0]};
                float length = sqrtf(dot(cross, cross));
                for (int i = 0; i < 3 && length > 0; i++) right[i] = cross[i] / length;
                /* Doppler: how fast the two move along the line between them */
                float ours = clamp(dot(to, listener.velocity) / distance, -SPEED_OF_SOUND, SPEED_OF_SOUND);
                float theirs = clamp(dot(to, s->velocity) / distance, -0.9f * SPEED_OF_SOUND, SPEED_OF_SOUND);
                pitch *= (SPEED_OF_SOUND + ours) / (SPEED_OF_SOUND + theirs);
            }
            pan = dot(to, right) / distance;
        }
    }
    gain = clamp(gain, s->min_gain, s->max_gain) * listener.gain;
    /* A sound from one side is still heard a little on the other. */
    float turn = (1 + 0.9f * pan) * 0.78539816f;
    level[0] = gain * (b->channels == 1 ? cosf(turn) : 1);
    level[1] = gain * (b->channels == 1 ? sinf(turn) : 1);
    *step = clamp(pitch, 0, 16) * (float)b->rate / SOUND_RATE;
}

/* Read one frame and move on: through the queue, and around it when it loops. */
static bool next_frame(Source *s, float *out) {
    for (u32 tries = 0; tries <= s->count; tries++) {
        const Buffer *b = &buffers[s->queue[s->at]];
        if (s->frame < b->frames) {
            const s16 *v = b->data + (size_t)s->frame++ * (size_t)b->channels;
            out[0] = v[0] / 32768.0f;
            out[1] = v[b->channels - 1] / 32768.0f;
            return true;
        }
        if (s->at + 1 == s->count && !s->looping) return false;
        s->at = (s->at + 1) % s->count;
        s->frame = 0;
    }
    return false;
}

static void mix_source(Source *s, float *out, int frames) {
    float level[2], step;
    place(s, &buffers[s->queue[s->at]], level, &step);
    if (s->fresh) memcpy(s->level, level, sizeof level);
    s->fresh = false;
    for (int i = 0; i < frames; i++) {
        for (; s->between >= 1; s->between -= 1) {
            memmove(s->last[0], s->last[1], sizeof s->last[0] * 3);
            if (!next_frame(s, s->last[3])) { s->state = AL_STOPPED; return; }
        }
        float t = s->between, along = (float)(i + 1) / (float)frames;
        for (int k = 0; k < 2; k++) {
            /* a curve through the four frames around this point */
            float a = s->last[0][k], b = s->last[1][k], c = s->last[2][k], d = s->last[3][k];
            float v = b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
            out[2 * i + k] += v * (s->level[k] + (level[k] - s->level[k]) * along);
        }
        s->between += step;
    }
    memcpy(s->level, level, sizeof level);
}

void sound_mix(float *out, int frames) {
    memset(out, 0, sizeof *out * 2 * (size_t)frames);
    pthread_mutex_lock(&lock);
    for (int i = 1; i < SOURCES; i++)
        if (sources[i].used && sources[i].state == AL_PLAYING) mix_source(&sources[i], out, frames);
    pthread_mutex_unlock(&lock);
    for (int i = 0; i < 2 * frames; i++) out[i] = clamp(out[i], -1, 1);
}

/* Buffers ------------------------------------------------------------------------------ */
/* IMA ADPCM. For each channel, a block has a first sample and 64 steps, eight at a time per channel. */
static void decode_ima(const u8 *in, u32 blocks, int channels, s16 *out) {
    static const s16 steps[89] = {
        7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130,
        143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282,
        1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630,
        9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
    static const int moves[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
    for (; blocks--; in += 36 * channels, out += 65 * channels)
        for (int k = 0; k < channels; k++) {
            const u8 *head = in + 4 * k;
            int value = (s16)(head[0] | head[1] << 8), index = head[2] > 88 ? 88 : head[2];
            out[k] = (s16)value;
            for (int i = 0; i < 64; i++) {
                int code = in[4 * channels + i / 8 * 4 * channels + 4 * k + i % 8 / 2] >> (i % 2 * 4) & 15, step = steps[index];
                int change = (step >> 3) + (code & 1 ? step >> 2 : 0) + (code & 2 ? step >> 1 : 0) + (code & 4 ? step : 0);
                value += code & 8 ? -change : change;
                value = value < -32768 ? -32768 : value > 32767 ? 32767 : value;
                index += moves[code & 7];
                index = index < 0 ? 0 : index > 88 ? 88 : index;
                out[(i + 1) * channels + k] = (s16)value;
            }
        }
}

SHIM(al_GenBuffers) {
    u32 n = ARG(0);
    for (u32 i = 0, id = 1; i < n; i++) {
        while (id < BUFFERS && buffers[id].used) id++;
        if (id == BUFFERS) { fail(AL_OUT_OF_MEMORY); break; }
        buffers[id] = (Buffer){.used = true, .channels = 1, .rate = SOUND_RATE};
        wr32(c, ARG(1) + 4 * i, id);
    }
    RET_C(0);
}
static bool queued(u32 id) {
    for (int i = 1; i < SOURCES; i++)
        for (u32 k = 0; sources[i].used && k < sources[i].count; k++) if (sources[i].queue[k] == id) return true;
    return false;
}
SHIM(al_DeleteBuffers) {
    for (u32 i = 0; i < ARG(0); i++) {
        u32 id = rd32(c, ARG(1) + 4 * i);
        if (!id) continue;
        if (!buffer(id)) fail(AL_INVALID_NAME);
        else if (queued(id)) fail(AL_INVALID_OPERATION);
        else { free(buffers[id].data); buffers[id] = (Buffer){0}; }
    }
    RET_C(0);
}
SHIM(al_BufferData) {
    u32 id = ARG(0), format = ARG(1), size = ARG(3), rate = ARG(4);
    const u8 *in = ARGP(u8, 2);
    bool ima = format == AL_FORMAT_MONO_IMA4 || format == AL_FORMAT_STEREO_IMA4;
    int channels = format == AL_FORMAT_STEREO8 || format == AL_FORMAT_STEREO16 || format == AL_FORMAT_STEREO_IMA4 ? 2 : 1;
    if (!buffer(id)) { fail(AL_INVALID_NAME); RET_C(0); }
    if (!ima && (format < AL_FORMAT_MONO8 || format > AL_FORMAT_STEREO16)) { fail(AL_INVALID_ENUM); RET_C(0); }
    if (!rate || rate > 768000 || size > 0x10000000u) { fail(AL_INVALID_VALUE); RET_C(0); }
    if (queued(id)) { fail(AL_INVALID_OPERATION); RET_C(0); }
    bool wide = format == AL_FORMAT_MONO16 || format == AL_FORMAT_STEREO16;
    u32 blocks = size / (36 * (u32)channels), frames = ima ? blocks * 65 : size / ((wide ? 2 : 1) * (u32)channels);
    size_t count = (size_t)frames * (size_t)channels;
    s16 *data = malloc(count * 2 + 2);
    if (!data) { fail(AL_OUT_OF_MEMORY); RET_C(0); }
    if (!in) memset(data, 0, count * 2);
    else if (ima) decode_ima(in, blocks, channels, data);
    else if (wide) memcpy(data, in, count * 2);
    else for (size_t i = 0; i < count; i++) data[i] = (s16)((in[i] - 128) * 256);
    free(buffers[id].data);
    buffers[id] = (Buffer){true, channels, rate, frames, data};
    RET_C(0);
}

/* Sources ------------------------------------------------------------------------------------ */
SHIM(al_GenSources) {
    u32 n = ARG(0);
    for (u32 i = 0, id = 1; i < n; i++) {
        while (id < SOURCES && sources[id].used) id++;
        if (id == SOURCES) { fail(AL_OUT_OF_MEMORY); break; }
        LOCKED(sources[id] = ((Source){.used = true, .state = AL_INITIAL, .pitch = 1, .gain = 1, .max_gain = 1, .reference = 1,
                                       .rolloff = 1, .max_distance = 3.4e38f, .inner = 360, .outer = 360}));
        wr32(c, ARG(1) + 4 * i, id);
    }
    RET_C(0);
}
SHIM(al_DeleteSources) {
    for (u32 i = 0; i < ARG(0); i++) {
        Source *s = source(rd32(c, ARG(1) + 4 * i));
        if (s) LOCKED(s->used = false);
    }
    RET_C(0);
}
static void rewind_source(Source *s) {
    s->at = s->frame = 0;
    memset(s->last, 0, sizeof s->last);
    s->between = 3;                 /* read frames until the first one is where the output starts */
    s->fresh = true;
}
static void play(u32 id) {
    Source *s = source(id);
    if (!s) return;
    pthread_mutex_lock(&lock);
    if (s->state != AL_PAUSED) rewind_source(s);
    s->state = s->count ? AL_PLAYING : AL_STOPPED;
    pthread_mutex_unlock(&lock);
}
SHIM(al_SourcePlay) { play(ARG(0)); RET_C(0); }
SHIM(al_SourcePlayv) {
    for (u32 i = 0; i < ARG(0); i++) play(rd32(c, ARG(1) + 4 * i));
    RET_C(0);
}
SHIM(al_SourcePause) {
    Source *s = source(ARG(0));
    if (s) LOCKED(if (s->state == AL_PLAYING) s->state = AL_PAUSED);
    RET_C(0);
}
SHIM(al_SourceStop) {
    Source *s = source(ARG(0));
    if (s) LOCKED(if (s->state != AL_INITIAL) s->state = AL_STOPPED);
    RET_C(0);
}
SHIM(al_SourceQueueBuffers) {
    Source *s = source(ARG(0));
    for (u32 i = 0; s && i < ARG(1); i++) {
        u32 id = rd32(c, ARG(2) + 4 * i);
        if (!buffer(id)) { fail(AL_INVALID_NAME); break; }
        if (s->count == QUEUE) { fail(AL_OUT_OF_MEMORY); break; }
        LOCKED(s->queue[s->count++] = id);
    }
    RET_C(0);
}
/* Buffers that were played to the end. A source that has stopped is done with all of them. */
static u32 processed(const Source *s) { return s->state == AL_STOPPED ? s->count : s->looping || s->state == AL_INITIAL ? 0 : s->at; }
SHIM(al_SourceUnqueueBuffers) {
    Source *s = source(ARG(0));
    u32 n = ARG(1);
    if (!s) RET_C(0);
    pthread_mutex_lock(&lock);
    if (n > processed(s)) {
        fail(AL_INVALID_VALUE);
    } else {
        for (u32 i = 0; i < n; i++) wr32(c, ARG(2) + 4 * i, s->queue[i]);
        s->count -= n;
        memmove(s->queue, s->queue + n, s->count * sizeof *s->queue);
        s->at = s->at > n ? s->at - n : 0;
    }
    pthread_mutex_unlock(&lock);
    RET_C(0);
}

static float *number(Source *s, u32 what) {
    switch (what) {
    case AL_PITCH: return &s->pitch;
    case AL_GAIN: return &s->gain;
    case AL_MIN_GAIN: return &s->min_gain;
    case AL_MAX_GAIN: return &s->max_gain;
    case AL_REFERENCE_DISTANCE: return &s->reference;
    case AL_ROLLOFF_FACTOR: return &s->rolloff;
    case AL_MAX_DISTANCE: return &s->max_distance;
    case AL_CONE_INNER_ANGLE: return &s->inner;
    case AL_CONE_OUTER_ANGLE: return &s->outer;
    case AL_CONE_OUTER_GAIN: return &s->outer_gain;
    default: fail(AL_INVALID_ENUM); return NULL;
    }
}
static float *vector(Source *s, u32 what) {
    switch (what) {
    case AL_POSITION: return s->position;
    case AL_VELOCITY: return s->velocity;
    case AL_DIRECTION: return s->direction;
    default: fail(AL_INVALID_ENUM); return NULL;
    }
}
static void set_number(Source *s, u32 what, float v) {
    float *to = s ? number(s, what) : NULL;
    if (to && !(v >= 0)) fail(AL_INVALID_VALUE);
    else if (to) LOCKED(*to = v);
}
SHIM(al_Sourcef) { set_number(source(ARG(0)), ARG(1), ARGF(2)); RET_C(0); }
SHIM(al_GetSourcef) {
    Source *s = source(ARG(0));
    float *v = s ? number(s, ARG(1)) : NULL;
    if (v) wrf32(c, ARG(2), *v);
    RET_C(0);
}
static bool finite3(const float *v, int n) {
    for (int i = 0; i < n; i++) if (!isfinite(v[i])) return false;
    return true;
}
SHIM(al_Sourcefv) {
    Source *s = source(ARG(0));
    float *to = s ? vector(s, ARG(1)) : NULL, v[3];
    memcpy(v, ARGP(u8, 2), sizeof v);
    if (to && !finite3(v, 3)) fail(AL_INVALID_VALUE);
    else if (to) LOCKED(memcpy(to, v, sizeof v));
    RET_C(0);
}
SHIM(al_GetSourcefv) {
    Source *s = source(ARG(0));
    float *v = s ? vector(s, ARG(1)) : NULL;
    if (v) memcpy(ARGP(u8, 2), v, 12);
    RET_C(0);
}
SHIM(al_Sourcei) {
    Source *s = source(ARG(0));
    u32 what = ARG(1), v = ARG(2);
    if (!s) RET_C(0);
    if (what == AL_LOOPING) LOCKED(s->looping = v != 0);
    else if (what == AL_SOURCE_RELATIVE) LOCKED(s->relative = v != 0);
    else if (what == AL_BUFFER) {
        pthread_mutex_lock(&lock);
        if (s->state == AL_PLAYING || s->state == AL_PAUSED) fail(AL_INVALID_OPERATION);
        else if (v && !buffer(v)) fail(AL_INVALID_VALUE);
        else { s->queue[0] = v; s->count = v != 0; s->at = s->frame = 0; }
        pthread_mutex_unlock(&lock);
    } else set_number(s, what, (float)(s32)v);
    RET_C(0);
}
SHIM(al_GetSourcei) {
    Source *s = source(ARG(0));
    u32 v = 0;
    if (!s) RET_C(0);
    pthread_mutex_lock(&lock);
    switch (ARG(1)) {
    case AL_SOURCE_STATE: v = s->state; break;
    case AL_BUFFERS_QUEUED: v = s->count; break;
    case AL_BUFFERS_PROCESSED: v = processed(s); break;
    case AL_BUFFER: v = s->count ? s->queue[s->at] : 0; break;
    case AL_LOOPING: v = s->looping; break;
    case AL_SOURCE_RELATIVE: v = s->relative; break;
    default: { float *n = number(s, ARG(1)); if (n) v = f_to_i32(*n); }
    }
    pthread_mutex_unlock(&lock);
    wr32(c, ARG(2), v);
    RET_C(0);
}

/* Listener, device and the rest --------------------------------------------------------------------- */
static float *listener_vector(u32 what, int *n) {
    *n = what == AL_ORIENTATION ? 6 : 3;
    if (what == AL_POSITION) return listener.position;
    if (what == AL_VELOCITY) return listener.velocity;
    if (what == AL_ORIENTATION) return listener.orientation;
    fail(AL_INVALID_ENUM);
    return NULL;
}
SHIM(al_Listenerf) {
    if (ARG(0) != AL_GAIN) fail(AL_INVALID_ENUM);
    else if (!(ARGF(1) >= 0)) fail(AL_INVALID_VALUE);
    else LOCKED(listener.gain = ARGF(1));
    RET_C(0);
}
SHIM(al_GetListenerf) {
    if (ARG(0) == AL_GAIN) wrf32(c, ARG(1), listener.gain);
    else fail(AL_INVALID_ENUM);
    RET_C(0);
}
SHIM(al_Listenerfv) {
    int n;
    float *to = listener_vector(ARG(0), &n), v[6];
    memcpy(v, ARGP(u8, 1), sizeof *v * (size_t)n);
    if (to && !finite3(v, n)) fail(AL_INVALID_VALUE);
    else if (to) LOCKED(memcpy(to, v, sizeof *v * (size_t)n));
    RET_C(0);
}
SHIM(al_GetListenerfv) {
    int n;
    float *v = listener_vector(ARG(0), &n);
    if (v) memcpy(ARGP(u8, 1), v, sizeof *v * (size_t)n);
    RET_C(0);
}
SHIM(al_GetError) { u32 e = error; error = 0; RET_C(e); }
SHIM(al_DistanceModel) { RET_C(0); }
SHIM(al_GetEnumValue) {
    RET_C(!strcmp(ARGS(0), "AL_FORMAT_MONO_IMA4") ? AL_FORMAT_MONO_IMA4 : !strcmp(ARGS(0), "AL_FORMAT_STEREO_IMA4") ? AL_FORMAT_STEREO_IMA4 : 0);
}
SHIM(al_no) { RET_C(0); }       /* no extensions: EAX was a sound card feature */
SHIM(al_yes) { RET_C(1); }
SHIM(alc_OpenDevice) { RET_C(sound_open()); }
SHIM(alc_GetString) { static u32 name; if (!name) name = gstrdup("Default"); RET_C(name); }
SHIM(alc_CloseDevice) { sound_close(); RET_C(1); }

#define A(name) {"OPENAL32", "al" #name, al_##name}
const RcShim sound_shims[] = {
    A(GenBuffers), A(DeleteBuffers), A(BufferData), A(GenSources), A(DeleteSources), A(SourcePlay), A(SourcePlayv),
    A(SourcePause), A(SourceStop), A(SourceQueueBuffers), A(SourceUnqueueBuffers), A(Sourcef), A(GetSourcef), A(Sourcefv),
    A(GetSourcefv), A(Sourcei), A(GetSourcei), A(Listenerf), A(GetListenerf), A(Listenerfv), A(GetListenerfv), A(GetError),
    A(DistanceModel), A(GetEnumValue), {"OPENAL32", "alIsExtensionPresent", al_no}, {"OPENAL32", "alGetProcAddress", al_no},
    {"OPENAL32", "alcOpenDevice", alc_OpenDevice}, {"OPENAL32", "alcCloseDevice", alc_CloseDevice},
    {"OPENAL32", "alcGetString", alc_GetString}, {"OPENAL32", "alcCreateContext", al_yes}, {"OPENAL32", "alcMakeContextCurrent", al_yes},
    {"OPENAL32", "alcGetContextsDevice", al_yes}, {"OPENAL32", "alcDestroyContext", al_no},
    {"OPENAL32", "alcSuspendContext", al_no}, {"OPENAL32", "alcProcessContext", al_no},
    {0, 0, 0}};
