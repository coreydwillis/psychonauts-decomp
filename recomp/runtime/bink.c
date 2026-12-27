/*
 * Bink video and sound decoder, adapted from FFmpeg 7.1 (bink.c, binkdsp.c and binkaudio.c in libavcodec, bink.c
 * in libavformat) and cut down to the one version of the format that the game uses.
 * Copyright (c) 2007-2011 Peter Ross
 * Copyright (c) 2009 Konstantin Shishkov
 * Copyright (c) 2009 Daniel Verkamp
 *
 * This file is free software: you can redistribute it and/or modify it under the terms of the GNU Lesser
 * General Public License as published by the Free Software Foundation, either version 2.1 of the License,
 * or (at your option) any later version. It comes without any warranty.
 */
#include "bink.h"
#include "bink_tables.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Bits, lowest first ------------------------------------------------------------------- */
enum { PADDING = 8 };       /* readable bytes after the data */
typedef struct { const uint8_t *data; size_t at, end; } Bits;

static uint32_t peek(const Bits *b) {
    uint64_t v;
    if (b->at >= b->end) return 0;
    memcpy(&v, b->data + b->at / 8, 8);
    return (uint32_t)(v >> b->at % 8);
}
static uint32_t get(Bits *b, int n) {
    uint32_t v = n ? peek(b) & (0xFFFFFFFFu >> (32 - n)) : 0;
    b->at += (size_t)n;
    return v;
}
static size_t left(const Bits *b) { return b->at < b->end ? b->end - b->at : 0; }
static void align32(Bits *b) { b->at = (b->at + 31) & ~(size_t)31; }
static int with_sign(Bits *b, int v) { return get(b, 1) ? -v : v; }

/* Video -------------------------------------------------------------------------------- */
typedef struct { int code; uint8_t values[16]; } Tree;

/* Each plane keeps its values in lists by kind, filled one row of blocks at a time. */
enum { TYPES, BIG_TYPES, COLORS, PATTERNS, MOTION_X, MOTION_Y, INTRA_DC, INTER_DC, RUNS, LISTS };
typedef struct {
    int length_bits;
    Tree tree;
    uint8_t *data, *end, *filled, *read;    /* filled is NULL after the plane's last value */
} List;

enum { SKIP, BIG, MOTION, RUN, RESIDUE, INTRA, FILL, INTER, PATTERN, RAW };

/* Sound: overlapping blocks of 2048 samples */
enum { BLOCK = 2048, OVERLAP = BLOCK / 16, MAX_BANDS = 25 };
typedef struct {
    bool started;
    int bands, edges[MAX_BANDS + 1];
    float previous[2][OVERLAP];
} Track;

struct Bink {
    BinkInfo info;
    FILE *file;
    const uint8_t *memory;
    size_t memory_size;
    uint32_t *offsets;          /* of each frame, and the end */
    uint8_t *packet;
    uint32_t next;

    uint8_t *planes[2][3];      /* this frame and the last one: Y, U, V */
    int current, stride[3];
    List lists[LISTS];
    Tree high[16];
    int last_high;

    Track tracks[BINK_TRACKS];
    float turn[BLOCK][2], half_turn[BLOCK][2];
    uint8_t codes[16][128][2];  /* value and length for the next 7 bits */
};

static void make_codes(Bink *k) {
    for (int t = 0; t < 16; t++)
        for (int v = 0; v < 16; v++)
            for (int i = tree_bits[t][v]; i < 128; i += 1 << tree_lengths[t][v])
                k->codes[t][i][0] = (uint8_t)v, k->codes[t][i][1] = tree_lengths[t][v];
}

static int get_code(const Bink *k, Bits *b, const Tree *t) {
    const uint8_t *code = k->codes[t->code][peek(b) & 127];
    b->at += code[1];
    return t->values[code[0]];
}

static void read_tree(Bits *b, Tree *t) {
    t->code = (int)get(b, 4);
    uint8_t one[16], two[16], *in = one, *out = two;
    for (int i = 0; i < 16; i++) in[i] = (uint8_t)i;
    if (t->code && get(b, 1)) {
        /* the first few values, then the others in order */
        bool used[16] = {false};
        int n = (int)get(b, 3) + 1;
        for (int i = 0; i < n; i++) used[in[i] = (uint8_t)get(b, 4)] = true;
        for (int i = 0; i < 16 && n < 16; i++)
            if (!used[i]) in[n++] = (uint8_t)i;
    } else if (t->code) {
        /* a merge sort's choices */
        for (int rounds = (int)get(b, 2), size = 1; rounds >= 0; rounds--, size *= 2) {
            for (int at = 0; at < 16; at += 2 * size) {
                const uint8_t *x = in + at, *y = x + size, *x_end = y, *y_end = y + size;
                uint8_t *to = out + at;
                while (x < x_end && y < y_end) *to++ = get(b, 1) ? *y++ : *x++;
                while (x < x_end) *to++ = *x++;
                while (y < y_end) *to++ = *y++;
            }
            uint8_t *swap = in; in = out; out = swap;
        }
    }
    memcpy(t->values, in, 16);
}

static int log2_of(int v) { int n = 0; while (v >>= 1) n++; return n; }

static void start_lists(Bink *k, Bits *b, int width, int blocks) {
    List *l = k->lists;
    l[TYPES].length_bits = l[INTRA_DC].length_bits = l[INTER_DC].length_bits = l[MOTION_X].length_bits =
        l[MOTION_Y].length_bits = log2_of((width + 7) / 8 + 511) + 1;
    l[BIG_TYPES].length_bits = log2_of((width + 7) / 8 / 2 + 511) + 1;
    l[COLORS].length_bits = log2_of(blocks * 64 + 511) + 1;
    l[PATTERNS].length_bits = log2_of(blocks * 8 + 511) + 1;
    l[RUNS].length_bits = log2_of(blocks * 48 + 511) + 1;
    for (int i = 0; i < LISTS; i++) {
        if (i == COLORS) {
            for (int j = 0; j < 16; j++) read_tree(b, &k->high[j]);
            k->last_high = 0;
        }
        if (i != INTRA_DC && i != INTER_DC) read_tree(b, &l[i].tree);
        l[i].filled = l[i].read = l[i].data;
    }
}

/* How many values follow: 0 when the list still has some, or when it is finished. */
static uint32_t more(Bits *b, List *l) {
    if (!l->filled || l->filled > l->read) return 0;
    uint32_t n = get(b, l->length_bits);
    if (!n) l->filled = NULL;
    return n;
}

static int read_value(Bink *k, Bits *b, int kind) {
    const Tree *t = &k->lists[kind].tree;
    if (kind == COLORS) {
        k->last_high = get_code(k, b, &k->high[k->last_high]);
        return k->last_high << 4 | get_code(k, b, t);
    }
    int v = get_code(k, b, t);
    if (kind == PATTERNS) v |= get_code(k, b, t) << 4;
    if ((kind == MOTION_X || kind == MOTION_Y) && v) v = with_sign(b, v);
    return v;
}

static bool fill_list(Bink *k, Bits *b, int kind) {
    static const uint8_t repeats[4] = {4, 8, 12, 32};
    List *l = &k->lists[kind];
    uint32_t n = more(b, l);
    if (!n) return true;
    if (n > (uint32_t)(l->end - l->filled) || !left(b)) return false;
    uint8_t *end = l->filled + n;
    if (kind != PATTERNS && get(b, 1)) {        /* all the same */
        int v = kind == COLORS ? read_value(k, b, kind) : (int)get(b, 4);
        if ((kind == MOTION_X || kind == MOTION_Y) && v) v = with_sign(b, v);
        memset(l->filled, v, n);
        l->filled = end;
        return true;
    }
    for (int last = 0; l->filled < end;) {
        int v = read_value(k, b, kind);
        if (kind <= BIG_TYPES && v >= 12) {
            int times = repeats[v - 12];
            if (end - l->filled < times) return false;
            memset(l->filled, last, (size_t)times);
            l->filled += times;
        } else *l->filled++ = (uint8_t)(last = v);
    }
    return true;
}

static bool fill_dc(Bink *k, Bits *b, int kind) {
    List *l = &k->lists[kind];
    int n = (int)more(b, l);
    if (!n) return true;
    if (n > (l->end - l->filled) / 2 || !left(b)) return false;
    int v = (int)get(b, kind == INTER_DC ? 10 : 11);
    if (kind == INTER_DC && v) v = with_sign(b, v);
    for (int i = 0, bits = 0; i < n; i++, l->filled += 2) {
        if (i % 8 == 1) bits = (int)get(b, 4);
        int change = i ? (int)get(b, bits) : 0;
        if (change) v += with_sign(b, change);
        if (v < -32768 || v > 32767) return false;
        memcpy(l->filled, &(int16_t){(int16_t)v}, 2);
    }
    return true;
}

static int next_byte(Bink *k, int kind) { return *k->lists[kind].read++; }
static int next_dc(Bink *k, int kind) {
    int16_t v;
    memcpy(&v, k->lists[kind].read, 2);
    k->lists[kind].read += 2;
    return v;
}

/* Which of a block's 64 places have a value is sent as a tree over groups of four. */
typedef struct { int at[128], mode[128], start, end; } Places;
static void add_place(Places *p, int at, int mode) { p->at[p->end] = at; p->mode[p->end++] = mode; }
static void split_place(Places *p, int i) {
    p->mode[i] = 2;
    for (int j = 1; j <= 3; j++) add_place(p, p->at[i] + 4 * j, 2);
}

static bool read_dct(Bits *b, int32_t *block, const int32_t quant[16][64]) {
    Places p = {.start = 64, .end = 64};
    int found[64], n = 0;
    add_place(&p, 4, 0), add_place(&p, 24, 0), add_place(&p, 44, 0);
    add_place(&p, 1, 3), add_place(&p, 2, 3), add_place(&p, 3, 3);
    for (int bits = (int)get(b, 4) - 1; bits >= 0; bits--)
        for (int i = p.start; i < p.end;) {
            int at = p.at[i], mode = p.mode[i];
            if (!(at | mode) || !get(b, 1)) { i++; continue; }
            if (mode == 1) { split_place(&p, i); continue; }
            if (mode == 0) p.at[i] = at + 4, p.mode[i] = 1;
            else p.at[i] = p.mode[i] = 0, i++;
            for (int j = 0; j < (mode == 3 ? 1 : 4); j++, at++) {
                if (mode != 3 && get(b, 1)) { p.at[--p.start] = at; p.mode[p.start] = 3; continue; }
                if (n == 64) return false;
                block[scan_order[at]] = with_sign(b, bits ? (int)get(b, bits) | 1 << bits : 1);
                found[n++] = at;
            }
        }
    const int32_t *q = quant[get(b, 4)];
    block[0] = (int32_t)((uint32_t)block[0] * (uint32_t)q[0]) >> 11;
    for (int i = 0; i < n; i++) {
        int32_t *v = &block[scan_order[found[i]]];
        *v = (int32_t)((uint32_t)*v * (uint32_t)q[found[i]]) >> 11;
    }
    return true;
}

static void read_residue(Bits *b, int16_t *block) {
    Places p = {.start = 64, .end = 64};
    int found[64], n = 0, budget = (int)get(b, 7);
    add_place(&p, 4, 0), add_place(&p, 24, 0), add_place(&p, 44, 0), add_place(&p, 0, 2);
    for (int mask = 1 << get(b, 3); mask; mask >>= 1) {
        for (int i = 0; i < n; i++) {
            if (!get(b, 1)) continue;
            int16_t *v = &block[found[i]];
            *v = (int16_t)(*v + (*v < 0 ? -mask : mask));
            if (--budget < 0) return;
        }
        for (int i = p.start; i < p.end;) {
            int at = p.at[i], mode = p.mode[i];
            if (!(at | mode) || !get(b, 1)) { i++; continue; }
            if (mode == 1) { split_place(&p, i); continue; }
            if (mode == 0) p.at[i] = at + 4, p.mode[i] = 1;
            else p.at[i] = p.mode[i] = 0, i++;
            for (int j = 0; j < (mode == 3 ? 1 : 4); j++, at++) {
                if (mode != 3 && get(b, 1)) { p.at[--p.start] = at; p.mode[p.start] = 3; continue; }
                if (n == 64) return;
                found[n++] = scan_order[at];
                block[scan_order[at]] = (int16_t)with_sign(b, mask);
                if (--budget < 0) return;
            }
        }
    }
}

static int scaled(int x, int y) { return (int32_t)((uint32_t)x * (uint32_t)y) >> 11; }
static void idct_line(const int32_t *in, int32_t *out, int step) {
    int s[8];
    for (int i = 0; i < 8; i++) s[i] = in[i * step];
    int a0 = s[0] + s[4], a1 = s[0] - s[4], a2 = s[2] + s[6], a3 = scaled(2896, s[2] - s[6]);
    int a4 = s[5] + s[3], a5 = s[5] - s[3], a6 = s[1] + s[7], a7 = s[1] - s[7];
    int b0 = a4 + a6, b1 = scaled(3784, a5 + a7), b2 = scaled(-5352, a5) - b0 + b1;
    int b3 = scaled(2896, a6 - a4) - b2, b4 = scaled(2217, a7) + b3 - b1;
    out[0] = a0 + a2 + b0, out[7 * step] = a0 + a2 - b0;
    out[step] = a1 + a3 - a2 + b2, out[6 * step] = a1 + a3 - a2 - b2;
    out[2 * step] = a1 - a3 + a2 + b3, out[5 * step] = a1 - a3 + a2 - b3;
    out[3 * step] = a0 - a2 - b4, out[4 * step] = a0 - a2 + b4;
}
/* Set the pixels, or add to them. Values wrap around, as in the original. */
static void idct(int32_t *block, uint8_t *to, int stride, bool add) {
    int32_t row[8];
    for (int i = 0; i < 8; i++) idct_line(block + i, block + i, 8);
    for (int y = 0; y < 8; y++, to += stride) {
        idct_line(block + 8 * y, row, 1);
        for (int x = 0; x < 8; x++) to[x] = (uint8_t)((add ? to[x] : 0) + ((row[x] + 127) >> 8));
    }
}

static void copy_block(uint8_t *to, const uint8_t *from, int stride) {
    for (int y = 0; y < 8; y++) memcpy(to + y * stride, from + y * stride, 8);
}
static void fill_block(uint8_t *to, int stride, int size, int color) {
    for (int y = 0; y < size; y++) memset(to + y * stride, color, (size_t)size);
}

/* The kinds that don't look at the last frame, which can also be drawn at twice the size. */
static bool plain_block(Bink *k, Bits *b, int type, uint8_t *to, int stride) {
    int32_t dct[64] = {0};
    int color[2];
    switch (type) {
    case RUN: {
        const uint8_t *order = run_patterns[get(b, 4)];
        int i = 0;
        while (i < 63) {
            int n = next_byte(k, RUNS) + 1;
            if (i + n > 64) return false;
            bool same = get(b, 1);
            for (int j = 0, v = 0; j < n; j++, i++) {
                if (!same || !j) v = next_byte(k, COLORS);
                to[(order[i] & 7) + (order[i] >> 3) * stride] = (uint8_t)v;
            }
        }
        if (i == 63) to[(order[63] & 7) + (order[63] >> 3) * stride] = (uint8_t)next_byte(k, COLORS);
        return true;
    }
    case INTRA:
        dct[0] = next_dc(k, INTRA_DC);
        if (!read_dct(b, dct, intra_quant)) return false;
        idct(dct, to, stride, false);
        return true;
    case PATTERN:
        color[0] = next_byte(k, COLORS), color[1] = next_byte(k, COLORS);
        for (int y = 0; y < 8; y++)
            for (int x = 0, v = next_byte(k, PATTERNS); x < 8; x++, v >>= 1) to[x + y * stride] = (uint8_t)color[v & 1];
        return true;
    case RAW:
        for (int y = 0; y < 8; y++, k->lists[COLORS].read += 8) memcpy(to + y * stride, k->lists[COLORS].read, 8);
        return true;
    default:
        return false;
    }
}

static bool decode_plane(Bink *k, Bits *b, int plane) {
    int width = (int)k->info.width >> !!plane, stride = k->stride[plane];
    int wide = ((int)k->info.width + (plane ? 15 : 7)) >> (plane ? 4 : 3);
    int high = ((int)k->info.height + (plane ? 15 : 7)) >> (plane ? 4 : 3);
    const uint8_t *last = k->planes[!k->current][plane];
    long last_place = (wide - 1 + stride * (high - 1)) * 8L;
    start_lists(k, b, width < 8 ? 8 : width, wide);
    for (int y = 0; y < high; y++) {
        for (int i = 0; i < LISTS; i++)
            if (!(i == INTRA_DC || i == INTER_DC ? fill_dc(k, b, i) : fill_list(k, b, i))) return false;
        for (int x = 0; x < wide; x++) {
            long place = 8L * (x + y * stride);
            uint8_t *to = k->planes[k->current][plane] + place;
            int type = next_byte(k, TYPES);
            if (type == BIG) {
                /* 16 by 16. On odd rows and columns it stands for the part that is already drawn. */
                if (!((x | y) & 1)) {
                    uint8_t small[64];
                    type = next_byte(k, BIG_TYPES);
                    if (type == FILL) fill_block(to, stride, 16, next_byte(k, COLORS));
                    else if (!plain_block(k, b, type, small, 8)) return false;
                    else
                        for (int i = 0; i < 256; i++) to[i % 16 + i / 16 * stride] = small[i % 16 / 2 + i / 32 * 8];
                }
                x++;
                continue;
            }
            if (type == SKIP) { copy_block(to, last + place, stride); continue; }
            if (type == FILL) { fill_block(to, stride, 8, next_byte(k, COLORS)); continue; }
            if (type != MOTION && type != RESIDUE && type != INTER) {
                if (!plain_block(k, b, type, to, stride)) return false;
                continue;
            }
            place += (int8_t)next_byte(k, MOTION_X);
            place += (int8_t)next_byte(k, MOTION_Y) * stride;
            if (place < 0 || place > last_place) return false;
            copy_block(to, last + place, stride);
            if (type == RESIDUE) {
                int16_t add[64] = {0};
                read_residue(b, add);
                for (int i = 0; i < 64; i++) to[i % 8 + i / 8 * stride] = (uint8_t)(to[i % 8 + i / 8 * stride] + add[i]);
            } else if (type == INTER) {
                int32_t dct[64] = {0};
                dct[0] = next_dc(k, INTER_DC);
                if (!read_dct(b, dct, inter_quant)) return false;
                idct(dct, to, stride, true);
            }
        }
    }
    align32(b);
    return true;
}

static bool decode_picture(Bink *k, const uint8_t *data, size_t size) {
    Bits b = {data, 32, size * 8};      /* the first four bytes are where the second plane starts */
    k->current = !k->current;
    for (int plane = 0; plane < 3; plane++)
        if (!left(&b) || !decode_plane(k, &b, plane ? 3 - plane : 0)) return false;      /* V comes before U */
    return true;
}

static uint8_t clamp_byte(int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }
void bink_picture(const Bink *k, uint8_t *to, size_t pitch, uint32_t rows) {
    uint8_t *const *p = k->planes[k->current];
    if (rows > k->info.height) rows = k->info.height;
    for (uint32_t y = 0; y < rows; y++, to += pitch) {
        const uint8_t *luma = p[0] + y * (uint32_t)k->stride[0];
        const uint8_t *u = p[1] + y / 2 * (uint32_t)k->stride[1], *v = p[2] + y / 2 * (uint32_t)k->stride[2];
        for (uint32_t x = 0; x < k->info.width; x++) {
            /* BT.601, 16 to 235 */
            int l = 76309 * (luma[x] - 16) + 32768, cb = u[x / 2] - 128, cr = v[x / 2] - 128;
            to[4 * x] = clamp_byte((l + 132201 * cb) >> 16);
            to[4 * x + 1] = clamp_byte((l - 25675 * cb - 53279 * cr) >> 16);
            to[4 * x + 2] = clamp_byte((l + 104597 * cr) >> 16);
            to[4 * x + 3] = 255;
        }
    }
}

/* Sound -------------------------------------------------------------------------------- */
/* An inverse DCT of BLOCK values, through a complex Fourier transform of the same size. */
static void inverse_dct(const Bink *k, const float *in, float *out) {
    float v[BLOCK][2];
    for (int i = 0, r = 0; i < BLOCK; i++) {
        float x = in[i], y = i ? -in[BLOCK - i] : 0;
        v[r][0] = x * k->half_turn[i][0] - y * k->half_turn[i][1];
        v[r][1] = x * k->half_turn[i][1] + y * k->half_turn[i][0];
        int bit = BLOCK / 2;        /* count up with the bits reversed */
        for (; r & bit; bit >>= 1) r ^= bit;
        r |= bit;
    }
    for (int size = 1; size < BLOCK; size *= 2)
        for (int at = 0; at < BLOCK; at += 2 * size)
            for (int i = 0; i < size; i++) {
                const float *w = k->turn[i * (BLOCK / 2 / size)];
                float *a = v[at + i], *b = v[at + i + size];
                float x = b[0] * w[0] - b[1] * w[1], y = b[0] * w[1] + b[1] * w[0];
                b[0] = a[0] - x, b[1] = a[1] - y;
                a[0] += x, a[1] += y;
            }
    for (int i = 0; i < BLOCK / 2; i++) out[2 * i] = v[i][0], out[2 * i + 1] = v[BLOCK - 1 - i][0];
}

static float get_float(Bits *b) {
    int power = (int)get(b, 5);
    float v = ldexpf((float)get(b, 23), power - 23);
    return get(b, 1) ? -v : v;
}

static bool decode_block(const Bink *k, Track *t, Bits *b, float out[2][BLOCK]) {
    static const uint8_t runs[16] = {2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 32, 64};
    const float scale = 1 / (sqrtf(BLOCK) * 32768);
    get(b, 2);
    for (int side = 0; side < 2; side++) {
        float in[BLOCK], quant[MAX_BANDS] = {0};
        if (left(b) < 58 + (size_t)t->bands * 8) return false;
        in[0] = 2 * get_float(b) * scale, in[1] = get_float(b) * scale;
        for (int i = 0; i < t->bands; i++) {
            int v = (int)get(b, 8);
            quant[i] = expf((float)(v < 95 ? v : 95) * 0.15289164787221953823f) * scale;
        }
        float q = quant[0];
        for (int i = 2, band = 0; i < BLOCK;) {
            int end = i + 8 * (get(b, 1) ? runs[get(b, 4)] : 1), bits = (int)get(b, 4);
            if (end > BLOCK) end = BLOCK;
            for (; i < end; i++) {
                while (band < t->bands && t->edges[band] <= i) q = quant[band++];
                int v = (int)get(b, bits);
                in[i] = v ? q * (float)with_sign(b, v) : 0;
            }
        }
        inverse_dct(k, in, out[side]);
        for (int i = 0; i < OVERLAP && t->started; i++) {
            float part = (float)(2 * i + side) / (2 * OVERLAP);
            out[side][i] = t->previous[side][i] * (1 - part) + out[side][i] * part;
        }
        memcpy(t->previous[side], out[side] + BLOCK - OVERLAP, sizeof t->previous[side]);
    }
    t->started = true;
    align32(b);
    return true;
}

static void decode_sound(Bink *k, Track *t, const uint8_t *data, size_t size, BinkSound *sound, void *to) {
    Bits b = {data, 32, size * 8};      /* the first four bytes are the decoded size */
    float sides[2][BLOCK], both[2 * (BLOCK - OVERLAP)];
    while (left(&b) && decode_block(k, t, &b, sides)) {
        for (int i = 0; i < BLOCK - OVERLAP; i++) both[2 * i] = sides[0][i], both[2 * i + 1] = sides[1][i];
        sound(to, both, BLOCK - OVERLAP);
    }
}

/* The file ----------------------------------------------------------------------------- */
static uint32_t u32_at(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

static bool read_at(Bink *k, uint32_t offset, void *to, size_t size) {
    if (k->memory) {
        if (offset > k->memory_size || size > k->memory_size - offset) return false;
        memcpy(to, k->memory + offset, size);
        return true;
    }
    return !fseek(k->file, (long)offset, SEEK_SET) && fread(to, 1, size, k->file) == size;
}

static bool open_header(Bink *k) {
    uint8_t h[44], t[12 * BINK_TRACKS];
    BinkInfo *f = &k->info;
    if (!read_at(k, 0, h, sizeof h) || memcmp(h, "BIKi", 4)) return false;
    uint32_t end = u32_at(h + 4) + 8, largest = 0;
    f->frames = u32_at(h + 8), f->width = u32_at(h + 20), f->height = u32_at(h + 24);
    f->rate = u32_at(h + 28), f->divisor = u32_at(h + 32), f->tracks = u32_at(h + 40);
    /* the flags at 36 are for see-through and black and white videos: the game has none */
    if (!f->frames || f->frames > 1000000 || !f->width || f->width > 4096 || !f->height || f->height > 4096 || !f->rate ||
        !f->divisor || f->tracks > BINK_TRACKS || u32_at(h + 36) || !read_at(k, sizeof h, t, 12 * f->tracks)) return false;
    for (uint32_t i = 0; i < f->tracks; i++) {
        const uint8_t *format = t + 4 * f->tracks + 4 * i;
        f->track_rate[i] = format[0] | (uint32_t)format[1] << 8;
        f->track_id[i] = u32_at(t + 8 * f->tracks + 4 * i);
        if (f->track_rate[i] < 44100 || (format[3] & 0x30) != 0x30) return false;       /* stereo and DCT */
        Track *track = &k->tracks[i];
        int half = (int)(f->track_rate[i] + 1) / 2;
        for (track->bands = 1; track->bands < MAX_BANDS && half > band_edges[track->bands - 1];) track->bands++;
        track->edges[0] = 2;
        for (int j = 1; j < track->bands; j++) track->edges[j] = (band_edges[j - 1] * BLOCK / half) & ~1;
        track->edges[track->bands] = BLOCK;
    }
    uint32_t at = (uint32_t)sizeof h + 12 * f->tracks;
    uint8_t *table = malloc(4 * (size_t)f->frames);
    k->offsets = malloc(4 * ((size_t)f->frames + 1));
    bool ok = table && k->offsets && read_at(k, at, table, 4 * (size_t)f->frames);
    for (uint32_t i = 0; ok && i <= f->frames; i++) {
        k->offsets[i] = i < f->frames ? u32_at(table + 4 * i) & ~1u : end;
        if (!i) continue;
        ok = k->offsets[i] > k->offsets[i - 1] && k->offsets[i] <= end;
        if (ok && k->offsets[i] - k->offsets[i - 1] > largest) largest = k->offsets[i] - k->offsets[i - 1];
    }
    free(table);
    return ok && (k->packet = malloc((size_t)largest + PADDING));
}

static Bink *open_video(FILE *file, const void *memory, size_t memory_size) {
    Bink *k = calloc(1, sizeof *k);
    if (!k) { if (file) fclose(file); return NULL; }
    k->file = file;
    k->memory = memory;
    k->memory_size = memory_size;
    if (!open_header(k)) { bink_close(k); return NULL; }
    /* Room for a block of 16 past the right and bottom edges */
    size_t wide = (k->info.width + 31) & ~15u, high = (k->info.height + 31) & ~15u;
    for (int i = 0; i < 6; i++) {
        int plane = i % 3;
        k->stride[plane] = (int)(wide >> !!plane) + (plane ? 16 : 0);
        size_t size = (size_t)k->stride[plane] * ((high >> !!plane) + 16);
        if (!(k->planes[i / 3][plane] = malloc(size))) { bink_close(k); return NULL; }
        memset(k->planes[i / 3][plane], plane ? 128 : 16, size);
    }
    for (int i = 0; i < LISTS; i++) {
        /* A damaged frame may use values that it didn't send, at most 64 for each block. */
        if (!(k->lists[i].data = calloc(2, wide * high))) { bink_close(k); return NULL; }
        k->lists[i].end = k->lists[i].data + wide * high;
    }
    make_codes(k);
    for (int i = 0; i < BLOCK; i++) {
        double full = 6.283185307179586 * i / BLOCK, half = full / 4;
        k->turn[i][0] = (float)cos(full), k->turn[i][1] = (float)sin(full);
        k->half_turn[i][0] = (float)cos(half), k->half_turn[i][1] = (float)sin(half);
    }
    return k;
}
Bink *bink_open_file(const char *path) {
    FILE *file = fopen(path, "rb");
    return file ? open_video(file, NULL, 0) : NULL;
}
Bink *bink_open_memory(const void *data, size_t size) { return data ? open_video(NULL, data, size) : NULL; }

void bink_close(Bink *k) {
    if (!k) return;
    for (int i = 0; i < 6; i++) free(k->planes[i / 3][i % 3]);
    for (int i = 0; i < LISTS; i++) free(k->lists[i].data);
    free(k->offsets);
    free(k->packet);
    if (k->file) fclose(k->file);
    free(k);
}
const BinkInfo *bink_info(const Bink *k) { return &k->info; }

bool bink_next(Bink *k, int track, BinkSound *sound, void *to) {
    if (k->next >= k->info.frames) return false;
    uint32_t at = k->offsets[k->next], size = k->offsets[k->next + 1] - at;
    k->next++;
    if (!read_at(k, at, k->packet, size)) return false;
    memset(k->packet + size, 0, PADDING);
    const uint8_t *p = k->packet, *end = p + size;
    for (int i = 0; i < (int)k->info.tracks; i++) {
        if (end - p < 4) return false;
        uint32_t bytes = u32_at(p);
        p += 4;
        if (bytes > (size_t)(end - p)) return false;
        if (i == track && bytes > 4) decode_sound(k, &k->tracks[i], p, bytes, sound, to);
        p += bytes;
    }
    return decode_picture(k, p, (size_t)(end - p));
}
