/* Ogg Vorbis for the game's sound engine, through the same library its vorbisfile.dll was made from. */
#include "shims.h"

#include <stdlib.h>
#include <vorbis/vorbisfile.h>

#define SHIM(name) static void name(Cpu *c)

/* The engine's OggVorbis_File only serves as a name for one of these. */
typedef struct Decoder {
    struct Decoder *next;
    u32 name, source, callbacks[4];     /* read, seek, close, tell */
    u32 block, info, comment;           /* guest memory */
    OggVorbis_File file;
} Decoder;
static Decoder *decoders;
enum { BLOCK = 4096 };

static size_t on_read(void *to, size_t size, size_t count, void *p) {
    Decoder *d = p;
    size_t want = size * count, got = 0;
    while (got < want) {
        u32 n = (u32)(want - got < BLOCK ? want - got : BLOCK);
        u32 r = rc_invoke(rc_cpu(), d->callbacks[0], 4, (u32[]){d->block, 1, n, d->source});
        if (r > n) r = 0;
        memcpy((char *)to + got, GPTR(u8, d->block), r);
        got += r;
        if (r < n) break;
    }
    return size ? got / size : 0;
}
static int on_seek(void *p, ogg_int64_t offset, int whence) {
    Decoder *d = p;
    return (int)rc_invoke(rc_cpu(), d->callbacks[1], 4, (u32[]){d->source, (u32)offset, (u32)((u64)offset >> 32), (u32)whence});
}
static int on_close(void *p) { Decoder *d = p; return (int)rc_invoke(rc_cpu(), d->callbacks[2], 1, &d->source); }
static long on_tell(void *p) { Decoder *d = p; return (s32)rc_invoke(rc_cpu(), d->callbacks[3], 1, &d->source); }

static Decoder **find(u32 name) {
    Decoder **at = &decoders;
    while (*at && (*at)->name != name) at = &(*at)->next;
    return at;
}
static void forget(Decoder **at) {
    Decoder *d = *at;
    *at = d->next;
    gfree(d->block);
    gfree(d->info);
    if (d->comment) {
        u32 n = *GPTR(u32, d->comment + 8), texts = *GPTR(u32, d->comment);
        for (u32 i = 0; i < n; i++) gfree(*GPTR(u32, texts + 4 * i));
        gfree(texts);
        gfree(*GPTR(u32, d->comment + 4));
        gfree(*GPTR(u32, d->comment + 12));
        gfree(d->comment);
    }
    free(d);
}

SHIM(m_open) {
    Decoder *d = calloc(1, sizeof *d);
    Decoder **old = find(ARG(1));
    if (*old) forget(old);
    d->source = ARG(0);
    d->name = ARG(1);
    for (u32 i = 0; i < 4; i++) d->callbacks[i] = ARG(4 + i);
    d->block = gmalloc(BLOCK);
    d->next = decoders;
    decoders = d;
    ov_callbacks calls = {on_read, d->callbacks[1] ? on_seek : NULL, d->callbacks[2] ? on_close : NULL, d->callbacks[3] ? on_tell : NULL};
    int r = ov_open_callbacks(d, &d->file, ARG(3) ? ARGP(char, 2) : NULL, (s32)ARG(3), calls);
    if (r) forget(find(d->name));
    RET_C(r);
}
SHIM(m_clear) {
    Decoder **d = find(ARG(0));
    if (*d) { ov_clear(&(*d)->file); forget(find(ARG(0))); }
    RET_C(0);
}
SHIM(m_info) {
    Decoder *d = *find(ARG(0));
    vorbis_info *i = d ? ov_info(&d->file, (s32)ARG(1)) : NULL;
    if (!i) RET_C(0);
    if (!d->info) d->info = gmalloc(32);
    u32 v[8] = {(u32)i->version, (u32)i->channels, (u32)i->rate, (u32)i->bitrate_upper, (u32)i->bitrate_nominal, (u32)i->bitrate_lower};
    memcpy(GPTR(u8, d->info), v, sizeof v);
    RET_C(d->info);
}
SHIM(m_comment) {
    Decoder *d = *find(ARG(0));
    vorbis_comment *v = d ? ov_comment(&d->file, (s32)ARG(1)) : NULL;
    if (!v) RET_C(0);
    if (!d->comment) {
        u32 n = (u32)v->comments, texts = gmalloc(4 * n + 4), lengths = gmalloc(4 * n + 4);
        for (u32 i = 0; i < n; i++) {
            wr32(c, texts + 4 * i, gstrdup(v->user_comments[i]));
            wr32(c, lengths + 4 * i, (u32)v->comment_lengths[i]);
        }
        wr32(c, texts + 4 * n, 0);
        d->comment = gmalloc(16);
        wr32(c, d->comment, texts);
        wr32(c, d->comment + 4, lengths);
        wr32(c, d->comment + 8, n);
        wr32(c, d->comment + 12, gstrdup(v->vendor ? v->vendor : ""));
    }
    RET_C(d->comment);
}
SHIM(m_pcm_total) {
    Decoder *d = *find(ARG(0));
    s64 n = d ? ov_pcm_total(&d->file, (s32)ARG(1)) : OV_EINVAL;
    c->d.e = (u32)((u64)n >> 32);
    RET_C(n);
}
SHIM(m_read) {
    Decoder *d = *find(ARG(0));
    int section = 0;
    long n = d ? ov_read(&d->file, ARGP(char, 1), (s32)ARG(2), (s32)ARG(3), (s32)ARG(4), (s32)ARG(5), &section) : OV_EINVAL;
    if (ARG(6)) wr32(c, ARG(6), (u32)section);
    RET_C(n);
}

const RcShim music_shims[] = {
    {"VORBISFILE", "ov_open_callbacks", m_open}, {"VORBISFILE", "ov_clear", m_clear}, {"VORBISFILE", "ov_info", m_info},
    {"VORBISFILE", "ov_comment", m_comment}, {"VORBISFILE", "ov_pcm_total", m_pcm_total}, {"VORBISFILE", "ov_read", m_read},
    {0, 0, 0}};
