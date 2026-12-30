/* Direct3D 9 as the game calls it: objects with 32-bit method tables, state, and copies of
 * texture and buffer memory. Drawing goes to the backend in gpu_*.c. */
#include "d3d9.h"
#include "hooks.h"
#include "window.h"

#include <stdio.h>
#include <stdlib.h>

#define METHOD(name) static void name(Cpu *c)
#define OK 0
#define INVALID_CALL 0x8876086Cu
#define SMALLER(a, b) ((a) < (b) ? (a) : (b))
#define NOT_AVAILABLE 0x8876086Au

static u32 tables[K_KINDS];
static State now;
static Object *device, *direct3d, *back_buffer, *auto_depth;
static u32 present_parameters[14];
u32 gpu_frame = 1;

/* Objects ----------------------------------------------------------------------- */
static Object **objects;
static u32 object_count, object_free;

static Object *new_object(enum Kind kind) {
    u32 i = object_free;
    if (i) object_free = (u32)(uintptr_t)objects[i];
    else {
        if (!(object_count & 1023)) objects = realloc(objects, sizeof *objects * (object_count + 1024));
        if (!object_count) object_count = 1;
        i = object_count++;
    }
    Object *o = objects[i] = calloc(1, sizeof *o);
    o->kind = kind;
    o->refs = 1;
    o->va = gmalloc(16);
    *GPTR(u32, o->va) = tables[kind];
    *GPTR(u32, o->va + 4) = i;
    return o;
}
static Object *object(u32 va) { return va ? objects[rd32(&(Cpu){.mem = rc_mem}, va + 4)] : NULL; }
#define THIS object(ARG(0))

static void destroy(Object *o);
/* The game often releases something right after giving it to the device, which then keeps it. */
static void destroy_unused(Object *o) {
    if (o->refs <= 0 && !o->bound && o != device && o != direct3d) destroy(o);
}
static void bind(Object **place, Object *o) {
    Object *old = *place;
    if (o) o->bound++;
    *place = o;
    if (old) { old->bound--; destroy_unused(old); }
}
static void destroy(Object *o) {
    if (o->kind == K_SURFACE && o->owns_texture) {
        Object *t = o->texture;
        t->refs--;
        destroy_unused(t);
    }
    if (o->gpu) gpu_release(o);
    for (int f = 0; f < 6; f++)
        for (int l = 0; l < 14; l++) gfree(o->level[f][l].memory);
    gfree(o->memory);
    free(o->code);
    u32 i = *GPTR(u32, o->va + 4);
    gfree(o->va);
    free(o);
    objects[i] = (Object *)(uintptr_t)object_free;
    object_free = i;
}

METHOD(o_QueryInterface) { if (ARG(2)) wr32(c, ARG(2), 0); RET_STD(3, E_NOINTERFACE); }
METHOD(o_AddRef) { RET_STD(1, ++THIS->refs); }
METHOD(o_Release) {
    Object *o = THIS;
    s32 left = --o->refs;
    destroy_unused(o);
    RET_STD(1, left < 0 ? 0 : left);
}
METHOD(o_GetDevice) { device->refs++; wr32(c, ARG(1), device->va); RET_STD(2, OK); }
METHOD(o_ok1) { RET_STD(1, OK); }
METHOD(o_ok2) { RET_STD(2, OK); }
METHOD(o_ok3) { RET_STD(3, OK); }

/* Formats -------------------------------------------------------------------------- */
static bool blocks(u32 f) { return f == FMT_DXT1 || f == FMT_DXT3 || f == FMT_DXT5; }
static u32 pixel_bytes(u32 f) {
    switch (f) {
    case FMT_A8: case FMT_L8: return 1;
    case FMT_R8G8B8: return 3;
    case FMT_R5G6B5: case FMT_X1R5G5B5: case FMT_A1R5G5B5: case FMT_A4R4G4B4: case FMT_A8L8: case FMT_V8U8:
    case FMT_D16: return 2;
    case FMT_A8R8G8B8: case FMT_X8R8G8B8: case FMT_X8L8V8U8: case FMT_Q8W8V8U8: case FMT_D24S8: case FMT_D24X8:
        return 4;
    default: return 0;
    }
}
u32 format_pitch(u32 f, u32 w) {
    if (blocks(f)) return (w + 3) / 4 * (f == FMT_DXT1 ? 8 : 16);
    return (w * pixel_bytes(f) + 3) & ~3u;
}
u32 format_rows(u32 f, u32 h) { return blocks(f) ? (h + 3) / 4 : h; }
int vertices_for(u32 type, u32 n) {
    static const int each[] = {0, 1, 2, 1, 3, 1, 1}, more[] = {0, 0, 0, 1, 0, 2, 2};
    return type < 7 ? (int)n * each[type] + more[type] : 0;
}
static bool usable(u32 f, u32 usage) {
    if (f == FMT_D24S8 || f == FMT_D24X8 || f == FMT_D16) return (usage & USAGE_DEPTH) || !usage;
    if (usage & USAGE_DEPTH) return false;
    if (usage & USAGE_TARGET) return f == FMT_A8R8G8B8 || f == FMT_X8R8G8B8;
    return blocks(f) || (pixel_bytes(f) && f != FMT_R8G8B8);
}

/* IDirect3D9 ----------------------------------------------------------------------------- */
static const u16 modes[][2] = {{640, 480}, {800, 600}, {1024, 768}, {1280, 720}, {1280, 800}, {1440, 900},
                               {1680, 1050}, {1920, 1080}, {1920, 1200}, {2560, 1440}, {2560, 1600}, {3840, 2160}};
#define MODES (sizeof modes / sizeof *modes)
static void put_mode(Cpu *c, u32 to, u32 w, u32 h) {
    wr32(c, to, w); wr32(c, to + 4, h); wr32(c, to + 8, 60); wr32(c, to + 12, FMT_X8R8G8B8);
}
METHOD(d_GetAdapterCount) { RET_STD(1, 1); }
METHOD(d_GetAdapterIdentifier) {
    memset(ARGP(u8, 3), 0, 1100);
    strcpy(ARGP(char, 3), "recomp");
    strcpy(ARGP(char, 3) + 512, "SDL_GPU");
    wr32(c, ARG(3) + 1056, 0x106B);
    RET_STD(4, OK);
}
METHOD(d_GetAdapterModeCount) { RET_STD(3, ARG(2) == FMT_X8R8G8B8 ? MODES : 0); }
METHOD(d_EnumAdapterModes) {
    if (ARG(3) >= MODES || ARG(2) != FMT_X8R8G8B8) RET_STD(5, INVALID_CALL);
    put_mode(c, ARG(4), modes[ARG(3)][0], modes[ARG(3)][1]);
    RET_STD(5, OK);
}
METHOD(d_GetAdapterDisplayMode) {
    int w, h;
    window_screen_size(&w, &h);
    put_mode(c, ARG(2), (u32)w, (u32)h);
    RET_STD(3, OK);
}
METHOD(d_CheckDeviceType) { RET_STD(6, usable(ARG(4), USAGE_TARGET) ? OK : NOT_AVAILABLE); }
METHOD(d_CheckDeviceFormat) { RET_STD(7, ARG(5) != 4 && usable(ARG(6), ARG(4) & 3) ? OK : NOT_AVAILABLE); }
/* Asked before there is a device. The backend uses fewer where the graphics card has to. */
METHOD(d_CheckDeviceMultiSampleType) {
    if (ARG(6)) wr32(c, ARG(6), 1);
    RET_STD(7, ARG(5) == 0 || ARG(5) == 2 || ARG(5) == 4 || ARG(5) == 8 ? OK : NOT_AVAILABLE);
}
METHOD(d_CheckDepthStencilMatch) { RET_STD(6, usable(ARG(5), USAGE_DEPTH) ? OK : NOT_AVAILABLE); }
METHOD(d_CheckDeviceFormatConversion) { RET_STD(5, OK); }
METHOD(d_GetAdapterMonitor) { RET_STD(2, 0x10000); }

static void put_caps(Cpu *c, u32 to) {
    const float big = 1e10f;
    u32 v[76] = {
        [0] = 1, [2] = 0x00020000, [3] = 0xE0000000 | 0x20000000, [4] = 0x320, [5] = 0x80000001, [6] = 1,
        [7] = 0x0019AEF0 | 0x10000, [8] = 0x00022EF2, [9] = 0x07732191 & ~0x00100000u, [10] = 0xFF, [11] = 0x3FFF,
        [12] = 0x3FFF, [13] = 0xFF, [14] = 0x00084208, [15] = 0x0001ECC5 & ~0x2000u, [16] = 0x07030700,
        [17] = 0x07030700, [19] = 0x3F, [21] = 0x1F, [22] = 4096, [23] = 4096, [25] = 8192, [26] = 4096, [27] = 16,
        [34] = 0x1FF, [35] = 0x00100008, [36] = 0x03FEFFFF, [37] = 8, [38] = 8, [39] = 0x37B, [40] = 8, [41] = 6,
        [42] = 4, [45] = 0xFFFFF, [46] = 0xFFFFFF, [47] = 8, [48] = 255, [49] = 0xFFFE0200, [50] = 256,
        [51] = 0xFFFF0200, [53] = 0x51, [58] = 1, [59] = 0x3FF, [60] = 1, [61] = 0x03000300, [62] = 1, [64] = 12,
        [65] = 1, [68] = 12, [70] = 96, [72] = 0xFFFF, [73] = 0xFFFF};
    static const float guard[] = {-1e10f, -1e10f, 1e10f, 1e10f};
    const float point = 256, one = 65504;
    memcpy(&v[28], &big, 4);
    memcpy(&v[29], guard, 16);
    memcpy(&v[44], &point, 4);
    memcpy(&v[52], &one, 4);
    memcpy(GPTR(u8, to), v, sizeof v);
    (void)c;
}
METHOD(d_GetDeviceCaps) { put_caps(c, ARG(3)); RET_STD(4, OK); }

/* Textures and surfaces --------------------------------------------------------------------- */
static Object *new_texture(enum Kind kind, u32 w, u32 h, u32 levels, u32 usage, u32 format, u32 pool) {
    Object *t = new_object(kind);
    u32 full = 1;
    while ((w > h ? w : h) >> full) full++;
    t->width = w;
    t->height = h;
    t->levels = !levels || levels > full ? full : levels;
    if (t->levels > 14) t->levels = 14;
    t->usage = usage;
    t->format = format;
    t->pool = pool;
    for (int f = 0; f < (kind == K_CUBE ? 6 : 1); f++)
        for (u32 i = 0; i < t->levels; i++) {
            Level *l = &t->level[f][i];
            l->width = w >> i ? w >> i : 1;
            l->height = h >> i ? h >> i : 1;
            l->pitch = format_pitch(format, l->width);
            l->size = l->pitch * format_rows(format, l->height);
        }
    return t;
}
static Object *new_surface(Object *texture, u32 face, u32 level, bool owns) {
    Object *s = new_object(K_SURFACE);
    s->texture = texture;
    s->face = face;
    s->at = level;
    s->owns_texture = true;
    if (!owns) texture->refs++;
    return s;
}
static u32 lock_level(Object *t, u32 face, u32 level, const s32 *rect, u32 flags, u32 *pitch) {
    Level *l = &t->level[face][level];
    if (!l->memory) {
        l->memory = gmalloc(l->size);
        memset(GPTR(u8, l->memory), 0, l->size);
    }
    if (!(flags & 0x10)) l->dirty = t->dirty = true; /* D3DLOCK_READONLY */
    *pitch = l->pitch;
    if (!rect) return l->memory;
    u32 row = format_rows(t->format, (u32)rect[1]);
    return l->memory + row * l->pitch +
           (blocks(t->format) ? format_pitch(t->format, (u32)rect[0]) : (u32)rect[0] * pixel_bytes(t->format));
}
static u32 do_lock(Cpu *c, Object *t, u32 face, u32 level, u32 out, u32 rect, u32 flags) {
    u32 pitch;
    if (level >= t->levels) return INVALID_CALL;
    u32 at = lock_level(t, face, level, rect ? GPTR(s32, rect) : NULL, flags, &pitch);
    wr32(c, out, pitch);
    wr32(c, out + 4, at);
    return OK;
}
static void put_desc(Cpu *c, u32 to, Object *t, u32 level) {
    u32 v[8] = {t->format, 1, t->usage, t->pool, 0, 0, t->level[0][level].width, t->level[0][level].height};
    memcpy(GPTR(u8, to), v, sizeof v);
    (void)c;
}
METHOD(t_GetType) { RET_STD(1, THIS->kind == K_CUBE ? 5 : THIS->kind == K_SURFACE ? 1 : 3); }
METHOD(t_GetLevelCount) { RET_STD(1, THIS->levels); }
METHOD(t_GetLevelDesc) { put_desc(c, ARG(2), THIS, ARG(1)); RET_STD(3, OK); }
METHOD(t_GetSurfaceLevel) { wr32(c, ARG(2), new_surface(THIS, 0, ARG(1), false)->va); RET_STD(3, OK); }
METHOD(t_LockRect) { RET_STD(5, do_lock(c, THIS, 0, ARG(1), ARG(2), ARG(3), ARG(4))); }
METHOD(q_GetCubeMapSurface) { wr32(c, ARG(3), new_surface(THIS, ARG(1), ARG(2), false)->va); RET_STD(4, OK); }
METHOD(q_LockRect) { RET_STD(6, do_lock(c, THIS, ARG(1), ARG(2), ARG(3), ARG(4), ARG(5))); }

METHOD(s_GetContainer) { wr32(c, ARG(2), 0); RET_STD(3, E_NOINTERFACE); }
METHOD(s_GetDesc) { put_desc(c, ARG(1), THIS->texture, THIS->at); RET_STD(2, OK); }
METHOD(s_LockRect) {
    Object *s = THIS, *t = s->texture;
    if (t->usage & USAGE_TARGET && ARG(3) & 0x10) {
        u32 pitch, at = lock_level(t, s->face, s->at, NULL, 0x10, &pitch);
        gpu_read(s, GPTR(u8, at), pitch);
    }
    RET_STD(4, do_lock(c, t, s->face, s->at, ARG(1), ARG(2), ARG(3)));
}

/* A whole number from the launcher, or `usual` when it isn't set. */
static u32 setting(const char *name, u32 usual) {
    const char *text = getenv(name);
    int n = text ? atoi(text) : 0;
    return n > 0 ? (u32)n : usual;
}
/* Shadows and blurred pictures are drawn to small textures, which the launcher can have made larger. They are
 * known by their size, as in Brain Tumbler's library for Windows (d3d9_proxy.cpp). */
static void enlarge(u32 *w, u32 *h) {
    static const u16 blurred[][2] = {{160, 120}, {320, 240}, {80, 60}, {32, 32}};
    if (*w == *h && (*w == 128 || *w == 64)) {
        u32 by = SMALLER(setting("PSY_GFX_SHADOW_RES", 1), 2048 / *w);
        *w *= by;
        *h *= by;
        return;
    }
    for (size_t i = 0; i < sizeof blurred / sizeof *blurred; i++)
        if (*w == blurred[i][0] && *h == blurred[i][1]) {
            u32 by = SMALLER(setting("PSY_GFX_BLUR_QUALITY", 1), 8);
            *w *= by;
            *h *= by;
            return;
        }
}
METHOD(v_CreateTexture) {
    u32 format = ARG(5), width = ARG(1), height = ARG(2);
    if (!usable(format, ARG(4) & 3)) { rc_log("CreateTexture: format %u is not supported", format); RET_STD(9, INVALID_CALL); }
    if (ARG(4) & USAGE_TARGET && ARG(3) <= 1) enlarge(&width, &height);
    wr32(c, ARG(7), new_texture(K_TEXTURE, width, height, ARG(3), ARG(4), format, ARG(6))->va);
    RET_STD(9, OK);
}
METHOD(v_CreateCubeTexture) {
    if (!usable(ARG(4), ARG(3) & 3)) RET_STD(8, INVALID_CALL);
    wr32(c, ARG(6), new_texture(K_CUBE, ARG(1), ARG(1), ARG(2), ARG(3), ARG(4), ARG(5))->va);
    RET_STD(8, OK);
}
METHOD(v_CreateVolumeTexture) { RET_STD(10, NOT_AVAILABLE); }
METHOD(v_CreateTarget) { /* CreateRenderTarget and CreateDepthStencilSurface have the same arguments */
    u32 usage = usable(ARG(3), USAGE_DEPTH) ? USAGE_DEPTH : USAGE_TARGET;
    Object *t = new_texture(K_TEXTURE, ARG(1), ARG(2), 1, usage, ARG(3), 0);
    t->samples = ARG(4) > 1 ? ARG(4) : 0;
    wr32(c, ARG(7), new_surface(t, 0, 0, true)->va);
    RET_STD(9, OK);
}
METHOD(v_CreateOffscreenPlainSurface) {
    wr32(c, ARG(5), new_surface(new_texture(K_TEXTURE, ARG(1), ARG(2), 1, 0, ARG(3), ARG(4)), 0, 0, true)->va);
    RET_STD(7, OK);
}

/* Copy between levels in memory: whole surfaces or a rectangle to a point. */
static void copy_memory(Object *from, const s32 *rect, Object *to, const s32 *point) {
    Object *a = from->texture, *b = to->texture;
    u32 pa, pb;
    Level *la = &a->level[from->face][from->at];
    s32 all[4] = {0, 0, (s32)la->width, (s32)la->height}, zero[4] = {0};
    if (!rect) rect = all;
    if (point) memcpy(zero, point, 8);
    u32 src = lock_level(a, from->face, from->at, rect, 0x10, &pa), dst = lock_level(b, to->face, to->at, zero, 0, &pb);
    u32 bytes = blocks(a->format) ? format_pitch(a->format, (u32)(rect[2] - rect[0]))
                                  : (u32)(rect[2] - rect[0]) * pixel_bytes(a->format);
    u32 rows = format_rows(a->format, (u32)(rect[3] - rect[1]));
    for (u32 y = 0; y < rows; y++) memcpy(GPTR(u8, dst + y * pb), GPTR(u8, src + y * pa), bytes);
}
METHOD(v_UpdateSurface) {
    copy_memory(object(ARG(1)), ARGP(s32, 2), object(ARG(3)), ARGP(s32, 4));
    RET_STD(5, OK);
}
METHOD(v_UpdateTexture) {
    Object *a = object(ARG(1)), *b = object(ARG(2));
    for (int f = 0; f < 6; f++)
        for (u32 l = 0; l < a->levels && l < b->levels; l++)
            if (a->level[f][l].memory) {
                u32 pitch, to = lock_level(b, (u32)f, l, NULL, 0, &pitch);
                memcpy(GPTR(u8, to), GPTR(u8, a->level[f][l].memory), a->level[f][l].size);
            }
    RET_STD(3, OK);
}
METHOD(v_GetRenderTargetData) {
    Object *to = object(ARG(2));
    u32 pitch, at = lock_level(to->texture, to->face, to->at, NULL, 0, &pitch);
    RET_STD(3, gpu_read(object(ARG(1)), GPTR(u8, at), pitch) ? OK : INVALID_CALL);
}
METHOD(v_StretchRect) {
    gpu_copy(object(ARG(1)), ARGP(s32, 2), object(ARG(3)), ARGP(s32, 4), ARG(5) == 2);
    RET_STD(6, OK);
}

/* Vertex and index buffers --------------------------------------------------------------------- */
static Object *new_buffer(enum Kind kind, u32 size, u32 usage, u32 format) {
    Object *b = new_object(kind);
    b->size = size;
    b->usage = usage;
    b->format = format;
    b->memory = gmalloc(size);
    memset(GPTR(u8, b->memory), 0, size);
    b->version = 1;
    b->changed_frame = gpu_frame;
    return b;
}
METHOD(v_CreateVertexBuffer) { wr32(c, ARG(5), new_buffer(K_VERTICES, ARG(1), ARG(2), 0)->va); RET_STD(7, OK); }
METHOD(v_CreateIndexBuffer) { wr32(c, ARG(5), new_buffer(K_INDICES, ARG(1), ARG(2), ARG(3))->va); RET_STD(7, OK); }
METHOD(b_Lock) {
    Object *b = THIS;
    u32 from = ARG(1);
    if (from > b->size) RET_STD(5, INVALID_CALL);
    if (!(ARG(4) & 0x10)) {
        b->version++;
        b->changed_frame = gpu_frame;
    }
    wr32(c, ARG(3), b->memory + from);
    RET_STD(5, OK);
}
METHOD(b_GetDesc) {
    Object *b = THIS;
    bool vb = b->kind == K_VERTICES;
    u32 v[6] = {vb ? 100 : b->format, vb ? 6 : 7, b->usage, b->pool, b->size, 0};
    memcpy(ARGP(u8, 1), v, vb ? 24 : 20);
    RET_STD(2, OK);
}

/* Declarations and shaders ------------------------------------------------------------------------ */
METHOD(v_CreateVertexDeclaration) {
    Object *d = new_object(K_DECL);
    for (u32 at = ARG(1); rd16(c, at) != 0xFF && d->element_count < 32; at += 8)
        memcpy(&d->elements[d->element_count++], GPTR(u8, at), 8);
    wr32(c, ARG(2), d->va);
    RET_STD(3, OK);
}
static Object *fvf_declaration(u32 fvf) {
    static Object *cache[64];
    static u32 keys[64];
    int i = 0;
    for (; i < 64 && cache[i]; i++) if (keys[i] == fvf) return cache[i];
    if (i == 64) rc_fatal(rc_cpu(), "too many vertex formats");
    Object *d = cache[i] = new_object(K_DECL);
    d->refs = 1 << 30;
    keys[i] = fvf;
    u32 at = 0;
#define ADD(t, u, n, bytes) (d->elements[d->element_count++] = (Element){0, (u16)at, t, 0, u, n}, at += (bytes))
    switch (fvf & 0xE) {
    case 2: ADD(2, 0, 0, 12); break;
    case 4: ADD(3, 9, 0, 16); break;            /* already on the screen */
    default: rc_fatal(rc_cpu(), "vertex format %x", fvf);
    }
    if (fvf & 0x10) ADD(2, 3, 0, 12);
    if (fvf & 0x20) ADD(0, 4, 0, 4);
    if (fvf & 0x40) ADD(4, 10, 0, 4);
    if (fvf & 0x80) ADD(4, 10, 1, 4);
    for (u32 t = 0; t < (fvf >> 8 & 15); t++) {
        u32 n = fvf >> (16 + 2 * t) & 3;        /* 0: two floats, 1: three, 2: four, 3: one */
        static const u8 types[] = {1, 2, 3, 0}, sizes[] = {8, 12, 16, 4};
        ADD(types[n], 5, (u8)t, sizes[n]);
    }
    return d;
}
METHOD(v_SetVertexDeclaration) { bind(&now.decl, object(ARG(1))); RET_STD(2, OK); }
METHOD(v_SetFVF) { if (ARG(1)) bind(&now.decl, fvf_declaration(ARG(1))); RET_STD(2, OK); }

static Object *new_shader(Cpu *c, enum Kind kind, u32 code) {
    /* The end marker can't appear inside an instruction, but can inside a comment. */
    u32 n = 1;
    for (u32 token; (token = rd32(c, code + 4 * n)) != 0x0000FFFF; n++)
        if ((token & 0xFFFF) == 0xFFFE) n += token >> 16 & 0x7FFF;
    Object *s = new_object(kind);
    s->code_size = 4 * (n + 1);
    s->code = malloc(s->code_size);
    memcpy(s->code, GPTR(u8, code), s->code_size);
    gpu_add_shader(s);
    return s;
}
METHOD(v_CreateVertexShader) { wr32(c, ARG(2), new_shader(c, K_VSHADER, ARG(1))->va); RET_STD(3, OK); }
METHOD(v_CreatePixelShader) { wr32(c, ARG(2), new_shader(c, K_PSHADER, ARG(1))->va); RET_STD(3, OK); }
METHOD(v_SetVertexShader) { bind(&now.vshader, object(ARG(1))); RET_STD(2, OK); }
METHOD(v_SetPixelShader) { bind(&now.pshader, object(ARG(1))); RET_STD(2, OK); }
METHOD(h_GetFunction) {
    Object *s = THIS;
    if (ARG(1)) memcpy(ARGP(u8, 1), s->code, s->code_size);
    wr32(c, ARG(2), s->code_size);
    RET_STD(3, OK);
}
METHOD(v_SetVertexShaderConstantF) {
    if (ARG(1) + ARG(3) > 256) RET_STD(4, INVALID_CALL);
    memcpy(now.vconst[ARG(1)], ARGP(u8, 2), 16 * ARG(3));
    now.vconst_version++;
    RET_STD(4, OK);
}
METHOD(v_SetPixelShaderConstantF) {
    if (ARG(1) + ARG(3) > 32) RET_STD(4, INVALID_CALL);
    memcpy(now.pconst[ARG(1)], ARGP(u8, 2), 16 * ARG(3));
    now.pconst_version++;
    RET_STD(4, OK);
}

/* State --------------------------------------------------------------------------------------------- */
static void reset_state(void) {
    static const u32 render[][2] = {
        {7, 1}, {8, 3}, {9, 2}, {14, 1}, {16, 1}, {19, 2}, {20, 1}, {22, 3}, {23, 4}, {25, 8}, {36, 0}, {37, 0x3F800000},
        {38, 0x3F800000}, {53, 1}, {54, 1}, {55, 1}, {56, 8}, {58, ~0u}, {59, ~0u}, {60, ~0u}, {136, 1}, {137, 1},
        {141, 1}, {142, 1}, {145, 1}, {146, 2}, {154, 0x3F800000}, {155, 0x3F800000}, {158, 0x3F800000},
        {161, 1}, {162, ~0u}, {166, 0x43800000},
        {166, 0x42800000}, {168, 15}, {171, 1}, {186, 8}, {187, 1}, {188, 1}, {189, 8}, {190, 15}, {191, 15},
        {192, 15}, {193, ~0u}, {207, 2}, {208, 1}, {209, 1}};
    static const u32 sampler[14] = {[1] = 1, [2] = 1, [3] = 1, [5] = 1, [6] = 1, [10] = 1};
    memset(now.render, 0, sizeof now.render);
    for (size_t i = 0; i < sizeof render / sizeof *render; i++) now.render[render[i][0]] = render[i][1];
    memset(now.stage, 0, sizeof now.stage);
    for (int i = 0; i < 8; i++) {
        now.stage[i][1] = i ? 1 : 4;    /* COLOROP */
        now.stage[i][2] = now.stage[i][5] = 2;
        now.stage[i][3] = now.stage[i][6] = 1;
        now.stage[i][4] = i ? 1 : 2;    /* ALPHAOP */
        now.stage[i][11] = (u32)i;
    }
    for (int i = 0; i < 16; i++) memcpy(now.sampler[i], sampler, sizeof sampler);
    for (int i = 0; i < 16; i++) bind(&now.texture[i], NULL);
    for (int i = 0; i < 8; i++) bind(&now.stream[i].buffer, NULL);
    bind(&now.indices, NULL);
    bind(&now.decl, NULL);
    bind(&now.vshader, NULL);
    bind(&now.pshader, NULL);
    bind(&now.target, back_buffer);
    bind(&now.depth, auto_depth);
    Level *l = &back_buffer->texture->level[0][0];
    now.viewport = (Viewport){0, 0, l->width, l->height, 0, 1};
    now.scissor[0] = now.scissor[1] = 0;
    now.scissor[2] = (s32)l->width;
    now.scissor[3] = (s32)l->height;
}
METHOD(v_SetRenderState) { if (ARG(1) < 256) now.render[ARG(1)] = ARG(2); RET_STD(3, OK); }
METHOD(v_GetRenderState) { wr32(c, ARG(2), ARG(1) < 256 ? now.render[ARG(1)] : 0); RET_STD(3, OK); }
METHOD(v_SetTextureStageState) { if (ARG(1) < 8 && ARG(2) < 33) now.stage[ARG(1)][ARG(2)] = ARG(3); RET_STD(4, OK); }
METHOD(v_GetTextureStageState) { wr32(c, ARG(3), ARG(1) < 8 && ARG(2) < 33 ? now.stage[ARG(1)][ARG(2)] : 0); RET_STD(4, OK); }
METHOD(v_SetSamplerState) { if (ARG(1) < 16 && ARG(2) < 14) now.sampler[ARG(1)][ARG(2)] = ARG(3); RET_STD(4, OK); }
METHOD(v_GetSamplerState) { wr32(c, ARG(3), ARG(1) < 16 && ARG(2) < 14 ? now.sampler[ARG(1)][ARG(2)] : 0); RET_STD(4, OK); }
METHOD(v_SetTexture) { if (ARG(1) < 16) bind(&now.texture[ARG(1)], object(ARG(2))); RET_STD(3, OK); }
METHOD(v_GetTexture) {
    Object *t = ARG(1) < 16 ? now.texture[ARG(1)] : NULL;
    if (t) t->refs++;
    wr32(c, ARG(2), t ? t->va : 0);
    RET_STD(3, OK);
}
METHOD(v_SetStreamSource) {
    if (ARG(1) < 8) {
        bind(&now.stream[ARG(1)].buffer, object(ARG(2)));
        now.stream[ARG(1)].offset = ARG(3);
        now.stream[ARG(1)].stride = ARG(4);
    }
    RET_STD(5, OK);
}
METHOD(v_SetIndices) { bind(&now.indices, object(ARG(1))); RET_STD(2, OK); }
METHOD(v_SetViewport) { memcpy(&now.viewport, ARGP(u8, 1), 24); RET_STD(2, OK); }
METHOD(v_GetViewport) { memcpy(ARGP(u8, 1), &now.viewport, 24); RET_STD(2, OK); }
METHOD(v_SetScissorRect) { memcpy(now.scissor, ARGP(u8, 1), 16); RET_STD(2, OK); }
METHOD(v_GetScissorRect) { memcpy(ARGP(u8, 1), now.scissor, 16); RET_STD(2, OK); }
METHOD(v_SetTransform) { /* Only the fixed-function pipeline reads these. */ RET_STD(3, OK); }

METHOD(v_SetRenderTarget) {
    if (ARG(1)) RET_STD(3, ARG(2) ? INVALID_CALL : OK);
    bind(&now.target, object(ARG(2)));
    Level *l = &now.target->texture->level[0][now.target->at];
    now.viewport = (Viewport){0, 0, l->width, l->height, 0, 1};
    now.scissor[0] = now.scissor[1] = 0;
    now.scissor[2] = (s32)l->width;
    now.scissor[3] = (s32)l->height;
    RET_STD(3, OK);
}
METHOD(v_GetRenderTarget) {
    if (ARG(1)) { wr32(c, ARG(2), 0); RET_STD(3, 0x88760866u); }
    now.target->refs++;
    wr32(c, ARG(2), now.target->va);
    RET_STD(3, OK);
}
METHOD(v_SetDepthStencilSurface) { bind(&now.depth, object(ARG(1))); RET_STD(2, OK); }
METHOD(v_GetDepthStencilSurface) {
    if (now.depth) now.depth->refs++;
    wr32(c, ARG(1), now.depth ? now.depth->va : 0);
    RET_STD(2, now.depth ? OK : 0x88760866u);
}
METHOD(v_GetBackBuffer) { back_buffer->refs++; wr32(c, ARG(4), back_buffer->va); RET_STD(5, OK); }

/* Drawing ---------------------------------------------------------------------------------------------- */
METHOD(v_Clear) {
    gpu_clear(&now, ARG(3), ARG(4), ARGF(5), ARG(6), (int)ARG(1), ARGP(s32, 2));
    RET_STD(7, OK);
}
METHOD(v_DrawPrimitive) {
    Draw d = {.type = ARG(1), .base_vertex = (s32)ARG(2), .primitives = ARG(3)};
    d.vertices = (u32)vertices_for(d.type, d.primitives);
    d.vertex_range = d.vertices;
    gpu_draw(&now, &d);
    RET_STD(4, OK);
}
METHOD(v_DrawIndexedPrimitive) {
    Draw d = {.type = ARG(1), .base_vertex = (s32)ARG(2), .min_index = ARG(3), .vertex_range = ARG(4),
              .first_index = ARG(5), .primitives = ARG(6), .indexed = true};
    d.vertices = (u32)vertices_for(d.type, d.primitives);
    gpu_draw(&now, &d);
    RET_STD(7, OK);
}
METHOD(v_DrawPrimitiveUP) {
    Draw d = {.type = ARG(1), .primitives = ARG(2), .user_vertices = ARGP(void, 3), .user_stride = ARG(4)};
    d.vertices = d.vertex_range = (u32)vertices_for(d.type, d.primitives);
    gpu_draw(&now, &d);
    bind(&now.stream[0].buffer, NULL);
    RET_STD(5, OK);
}
METHOD(v_DrawIndexedPrimitiveUP) {
    Draw d = {.type = ARG(1), .min_index = ARG(2), .vertex_range = ARG(3), .primitives = ARG(4), .indexed = true,
              .user_indices = ARGP(void, 5), .user_index_size = ARG(6) == FMT_INDEX32 ? 4 : 2,
              .user_vertices = ARGP(void, 7), .user_stride = ARG(8)};
    d.vertices = (u32)vertices_for(d.type, d.primitives);
    gpu_draw(&now, &d);
    bind(&now.stream[0].buffer, NULL);
    bind(&now.indices, NULL);
    RET_STD(9, OK);
}
METHOD(v_Present) {
    window_pump();
    plugin_frame(c, back_buffer->texture->width, back_buffer->texture->height);
    gpu_present(back_buffer);
    gpu_frame++;
    rc_yield();
    RET_STD(5, OK);
}

/* Queries: always finished, everything visible. */
METHOD(v_CreateQuery) {
    if (ARG(2)) wr32(c, ARG(2), new_object(K_QUERY)->va);
    if (ARG(2)) object(rd32(c, ARG(2)))->format = ARG(1);
    RET_STD(3, OK);
}
METHOD(y_GetType) { RET_STD(1, THIS->format); }
METHOD(y_GetDataSize) { RET_STD(1, 4); }
METHOD(y_GetData) { if (ARG(1) && ARG(2) >= 4) wr32(c, ARG(1), 1000); RET_STD(4, OK); }

/* The device itself ------------------------------------------------------------------------------------- */
static void open_buffers(Cpu *c, u32 parameters) {
    memcpy(present_parameters, GPTR(u8, parameters), sizeof present_parameters);
    int w = (int)present_parameters[0], h = (int)present_parameters[1];
    if (!w || !h) {
        window_client_size(&w, &h);
        wr32(c, parameters, (u32)w);
        wr32(c, parameters + 4, (u32)h);
    }
    window_set_client_size(w, h);
    u32 format = present_parameters[2] ? present_parameters[2] : FMT_X8R8G8B8;
    wr32(c, parameters + 8, format);
    Object *old = back_buffer, *old_depth = auto_depth;
    back_buffer = new_surface(new_texture(K_TEXTURE, (u32)w, (u32)h, 1, USAGE_TARGET, format, 0), 0, 0, true);
    auto_depth = present_parameters[9]
        ? new_surface(new_texture(K_TEXTURE, (u32)w, (u32)h, 1, USAGE_DEPTH, present_parameters[10], 0), 0, 0, true) : NULL;
    /* The launcher's number goes before the game's setting, as in Brain Tumbler's library for Windows. */
    u32 samples = setting("PSY_GFX_MSAA", present_parameters[4] > 1 ? present_parameters[4] : 0);
    back_buffer->texture->samples = samples;
    if (auto_depth) auto_depth->texture->samples = samples;
    /* The state still points at the old ones until reset_state(). */
    if (old) { old->refs = 0; destroy_unused(old); }
    if (old_depth) { old_depth->refs = 0; destroy_unused(old_depth); }
}
METHOD(d_CreateDevice) {
    if (device) rc_fatal(c, "a second Direct3D device");
    device = new_object(K_DEVICE);
    open_buffers(c, ARG(5));
    if (!gpu_open(back_buffer)) RET_STD(7, NOT_AVAILABLE);
    reset_state();
    wr32(c, ARG(6), device->va);
    RET_STD(7, OK);
}
METHOD(v_Reset) {
    open_buffers(c, ARG(1));
    gpu_resize((int)back_buffer->texture->width, (int)back_buffer->texture->height);
    reset_state();
    RET_STD(2, OK);
}
METHOD(v_GetDeviceCaps) { put_caps(c, ARG(1)); RET_STD(2, OK); }
METHOD(v_GetDirect3D) { direct3d->refs++; wr32(c, ARG(1), direct3d->va); RET_STD(2, OK); }
METHOD(v_GetDisplayMode) {
    put_mode(c, ARG(2), back_buffer->texture->width, back_buffer->texture->height);
    RET_STD(3, OK);
}
METHOD(v_GetAvailableTextureMem) { RET_STD(1, 512u << 20); }
METHOD(v_ShowCursor) { RET_STD(2, 0); }
METHOD(v_SetCursorPosition) { RET_STD(4, 0); }
METHOD(v_SetCursorProperties) { RET_STD(4, OK); }
static u16 gamma_ramp[768];
static bool gamma_set;
METHOD(v_SetGammaRamp) {
    memcpy(gamma_ramp, ARGP(u8, 3), sizeof gamma_ramp);
    gamma_set = true;
    /* The game's own ramp for normal brightness ends a little below white. That isn't worth a darker picture. */
    bool plain = true;
    for (int i = 0; i < 768; i++) plain = plain && abs((int)gamma_ramp[i] - (i & 255) * 257) <= 257;
    gpu_gamma(plain ? NULL : gamma_ramp);
    RET_STD(4, OK);
}
METHOD(v_GetGammaRamp) {
    for (u32 i = 0; i < 768; i++) wr16(c, ARG(2) + 2 * i, gamma_set ? gamma_ramp[i] : (u16)((i & 255) * 257));
    RET_STD(3, OK);
}
METHOD(v_ValidateDevice) { wr32(c, ARG(1), 1); RET_STD(2, OK); }

/* D3DX ---------------------------------------------------------------------------------------------------- */
METHOD(D3DXCreateBuffer) {
    Object *b = new_object(K_XBUFFER);
    b->size = ARG(0);
    b->memory = gmalloc(b->size);
    memset(GPTR(u8, b->memory), 0, b->size);
    wr32(c, ARG(1), b->va);
    RET_STD(2, OK);
}
/* Fill the smaller levels of a texture from `source`, halving each time. */
METHOD(D3DXFilterTexture) {
    Object *t = object(ARG(0));
    u32 bytes = pixel_bytes(t->format), from = ARG(2) == ~0u ? 0 : ARG(2);
    bool simple = bytes == 4 || t->format == FMT_L8 || t->format == FMT_A8 || t->format == FMT_A8L8;
    if (!simple || t->usage & (USAGE_TARGET | USAGE_DEPTH)) {
        rc_log("D3DXFilterTexture: format %x is not supported", t->format);
        RET_STD(4, INVALID_CALL);
    }
    for (int f = 0; f < (t->kind == K_CUBE ? 6 : 1); f++)
        for (u32 i = from + 1; i < t->levels; i++) {
            const Level *a = &t->level[f][i - 1], *b = &t->level[f][i];
            u32 pitch_a, pitch_b;
            const u8 *in = GPTR(u8, lock_level(t, (u32)f, i - 1, NULL, 0x10, &pitch_a));
            u8 *out = GPTR(u8, lock_level(t, (u32)f, i, NULL, 0, &pitch_b));
            u32 right = a->width > 1 ? bytes : 0, down = a->height > 1 ? pitch_a : 0;
            for (u32 y = 0; y < b->height; y++)
                for (u32 x = 0; x < b->width * bytes; x++) {
                    const u8 *p = in + (down ? 2 * y : 0) * pitch_a + (right ? 2 * (x / bytes) * bytes : 0) + x % bytes;
                    out[y * pitch_b + x] = (u8)((p[0] + p[right] + p[down] + p[right + down] + 2) / 4);
                }
        }
    RET_STD(4, OK);
}
/* The game ships every shader compiled, in WorkResource/VertexShaders/cache and PixelShaders/fpo.
 * It only gets here when one of those files is missing. */
METHOD(D3DXAssembleShader) { rc_log("a compiled shader is missing"); if (ARG(5)) wr32(c, ARG(5), 0); if (ARG(6)) wr32(c, ARG(6), 0); RET_STD(7, E_FAIL); }
METHOD(D3DXCompileShader) { rc_log("a compiled shader is missing"); if (ARG(7)) wr32(c, ARG(7), 0); if (ARG(8)) wr32(c, ARG(8), 0); if (ARG(9)) wr32(c, ARG(9), 0); RET_STD(10, E_FAIL); }

/* Constant tables. A handle is the guest address of an entry in a copy of the table that the
 * compiler left in a comment at the start of the shader. */
METHOD(D3DXGetShaderConstantTable) {
    u32 code = ARG(0), found = 0, size = 0;
    for (u32 at = code + 4; !found && (rd32(c, at) & 0xFFFF) == 0xFFFE;) {
        size = (rd32(c, at) >> 16 & 0x7FFF) * 4;
        if (size > 32 && rd32(c, at + 4) == 0x42415443) found = at + 8; /* "CTAB" */
        at += 4 + size;
    }
    wr32(c, ARG(1), 0);
    if (!found) RET_STD(2, 0x88760B59u);
    Object *t = new_object(K_XTABLE);
    t->size = size - 4;
    t->memory = gmalloc(t->size);
    t->usage = rd32(c, code) >> 16;     /* 0xFFFF for a pixel shader */
    memcpy(GPTR(u8, t->memory), GPTR(u8, found), t->size);
    wr32(c, ARG(1), t->va);
    RET_STD(2, OK);
}
METHOD(z_GetDesc) {
    Object *t = THIS;
    wr32(c, ARG(1), t->memory + rd32(c, t->memory + 4));
    wr32(c, ARG(1) + 4, rd32(c, t->memory + 8));
    wr32(c, ARG(1) + 8, rd32(c, t->memory + 12));
    RET_STD(2, OK);
}
METHOD(z_GetConstant) {
    Object *t = THIS;
    if (ARG(1) || ARG(2) >= rd32(c, t->memory + 12)) RET_STD(3, 0);
    RET_STD(3, t->memory + rd32(c, t->memory + 16) + 20 * ARG(2));
}
METHOD(z_GetConstantByName) {
    Object *t = THIS;
    u32 name = ARG(2);
    for (u32 i = 0; !ARG(1) && i < rd32(c, t->memory + 12); i++) {
        u32 k = t->memory + rd32(c, t->memory + 16) + 20 * i;
        if (!strcmp(gstr(t->memory + rd32(c, k)), gstr(name))) RET_STD(3, k);
    }
    RET_STD(3, 0);
}
/* Fill the constant's registers from floats, `width` of them per register. */
static void set_constant(Cpu *c, Object *t, u32 k, const float *from, u32 count, u32 width) {
    u32 set = rd16(c, k + 4), index = rd16(c, k + 6), registers = rd16(c, k + 8);
    if (set != 2) rc_fatal(c, "shader constant %s is not a float", gstr(t->memory + rd32(c, k)));
    bool pixel = t->usage == 0xFFFF;
    for (u32 i = 0; i * width < count && i < registers && index + i < (pixel ? 32u : 256u); i++) {
        float *to = pixel ? now.pconst[index + i] : now.vconst[index + i];
        for (u32 j = 0; j < 4; j++) to[j] = j < width && i * width + j < count ? from[i * width + j] : 0;
    }
    if (pixel) now.pconst_version++; else now.vconst_version++;
}
METHOD(z_SetFloat) { float v = ARGF(3); set_constant(c, THIS, ARG(2), &v, 1, 1); RET_STD(4, OK); }
static void set_array(Cpu *c, u32 count, u32 scale) {
    /* Type information: class, type, rows, columns as 16-bit values. */
    Object *t = THIS;
    u32 k = ARG(2), type = t->memory + rd32(c, k + 12), columns = rd16(c, type + 6);
    set_constant(c, t, k, ARGP(float, 3), count * scale, scale == 4 ? 4 : columns);
}
METHOD(z_SetFloatArray) { set_array(c, ARG(4), 1); RET_STD(5, OK); }
METHOD(z_SetVector) { set_array(c, 1, 4); RET_STD(4, OK); }
METHOD(z_SetVectorArray) { set_array(c, ARG(4), 4); RET_STD(5, OK); }
METHOD(z_SetValue) { set_array(c, ARG(4) / 4, 1); RET_STD(5, OK); }

/* The maths is shared with the native engine, in src/platform/d3dx9_math_compat.cpp. */
float *recomp_d3dx(int which, void *out, const void *a, const void *b, const void *d, const float *f);
#define P(i) ARGP(void, i)
METHOD(x_Vec4Transform) { recomp_d3dx(0, P(0), P(1), P(2), NULL, NULL); RET_STD(3, ARG(0)); }
METHOD(x_QuaternionMultiply) { recomp_d3dx(1, P(0), P(1), P(2), NULL, NULL); RET_STD(3, ARG(0)); }
METHOD(x_QuaternionRotationMatrix) { recomp_d3dx(2, P(0), P(1), NULL, NULL, NULL); RET_STD(2, ARG(0)); }
METHOD(x_MatrixRotationQuaternion) { recomp_d3dx(3, P(0), P(1), NULL, NULL, NULL); RET_STD(2, ARG(0)); }
METHOD(x_MatrixInverse) { RET_STD(3, recomp_d3dx(4, P(0), P(1), P(2), NULL, NULL) ? ARG(0) : 0); }
METHOD(x_MatrixReflect) { recomp_d3dx(5, P(0), P(1), NULL, NULL, NULL); RET_STD(2, ARG(0)); }
METHOD(x_MatrixOrthoRH) { float f[4] = {ARGF(1), ARGF(2), ARGF(3), ARGF(4)}; recomp_d3dx(6, P(0), 0, 0, 0, f); RET_STD(5, ARG(0)); }
METHOD(x_MatrixPerspectiveFovRH) { float f[4] = {ARGF(1), ARGF(2), ARGF(3), ARGF(4)}; recomp_d3dx(7, P(0), 0, 0, 0, f); RET_STD(5, ARG(0)); }
METHOD(x_MatrixLookAtRH) { recomp_d3dx(8, P(0), P(1), P(2), P(3), NULL); RET_STD(4, ARG(0)); }

METHOD(x_GetBufferPointer) { RET_STD(1, THIS->memory); }
METHOD(x_GetBufferSize) { RET_STD(1, THIS->size); }

#define UNKNOWN {"QueryInterface", o_QueryInterface}, {"AddRef", o_AddRef}, {"Release", o_Release}
#define RESOURCE UNKNOWN, {"GetDevice", o_GetDevice}, {"SetPrivateData", 0}, {"GetPrivateData", 0}, \
    {"FreePrivateData", 0}, {"SetPriority", o_ok2}, {"GetPriority", o_ok1}, {"PreLoad", o_ok1}, {"GetType", t_GetType}
#define N(name) {#name, 0}
#define M(name) {#name, v_##name}
static const ComMethod d3d_methods[] = {UNKNOWN, N(RegisterSoftwareDevice), {"GetAdapterCount", d_GetAdapterCount},
    {"GetAdapterIdentifier", d_GetAdapterIdentifier}, {"GetAdapterModeCount", d_GetAdapterModeCount},
    {"EnumAdapterModes", d_EnumAdapterModes}, {"GetAdapterDisplayMode", d_GetAdapterDisplayMode},
    {"CheckDeviceType", d_CheckDeviceType}, {"CheckDeviceFormat", d_CheckDeviceFormat},
    {"CheckDeviceMultiSampleType", d_CheckDeviceMultiSampleType},
    {"CheckDepthStencilMatch", d_CheckDepthStencilMatch},
    {"CheckDeviceFormatConversion", d_CheckDeviceFormatConversion}, {"GetDeviceCaps", d_GetDeviceCaps},
    {"GetAdapterMonitor", d_GetAdapterMonitor}, {"CreateDevice", d_CreateDevice}};
static const ComMethod device_methods[] = {UNKNOWN,
    {"TestCooperativeLevel", o_ok1}, M(GetAvailableTextureMem), {"EvictManagedResources", o_ok1}, M(GetDirect3D),
    M(GetDeviceCaps), M(GetDisplayMode), N(GetCreationParameters), M(SetCursorProperties), M(SetCursorPosition),
    M(ShowCursor), N(CreateAdditionalSwapChain), N(GetSwapChain), N(GetNumberOfSwapChains), M(Reset), M(Present),
    M(GetBackBuffer), N(GetRasterStatus), N(SetDialogBoxMode), M(SetGammaRamp), M(GetGammaRamp), M(CreateTexture),
    M(CreateVolumeTexture), M(CreateCubeTexture), M(CreateVertexBuffer), M(CreateIndexBuffer),
    {"CreateRenderTarget", v_CreateTarget}, {"CreateDepthStencilSurface", v_CreateTarget}, M(UpdateSurface),
    M(UpdateTexture), M(GetRenderTargetData), N(GetFrontBufferData), M(StretchRect), N(ColorFill),
    M(CreateOffscreenPlainSurface), M(SetRenderTarget), M(GetRenderTarget), M(SetDepthStencilSurface),
    M(GetDepthStencilSurface), {"BeginScene", o_ok1}, {"EndScene", o_ok1}, M(Clear), M(SetTransform),
    N(GetTransform), N(MultiplyTransform), M(SetViewport), M(GetViewport), {"SetMaterial", o_ok2}, N(GetMaterial),
    {"SetLight", o_ok3}, N(GetLight), {"LightEnable", o_ok3}, N(GetLightEnable), {"SetClipPlane", o_ok3},
    N(GetClipPlane), M(SetRenderState), M(GetRenderState), N(CreateStateBlock), N(BeginStateBlock),
    N(EndStateBlock), N(SetClipStatus), N(GetClipStatus), M(GetTexture), M(SetTexture), M(GetTextureStageState),
    M(SetTextureStageState), M(GetSamplerState), M(SetSamplerState), M(ValidateDevice), N(SetPaletteEntries),
    N(GetPaletteEntries), N(SetCurrentTexturePalette), N(GetCurrentTexturePalette), M(SetScissorRect),
    M(GetScissorRect), {"SetSoftwareVertexProcessing", o_ok2}, N(GetSoftwareVertexProcessing),
    {"SetNPatchMode", o_ok2}, N(GetNPatchMode), M(DrawPrimitive), M(DrawIndexedPrimitive), M(DrawPrimitiveUP),
    M(DrawIndexedPrimitiveUP), N(ProcessVertices), M(CreateVertexDeclaration), M(SetVertexDeclaration),
    N(GetVertexDeclaration), M(SetFVF), N(GetFVF), M(CreateVertexShader), M(SetVertexShader), N(GetVertexShader),
    M(SetVertexShaderConstantF), N(GetVertexShaderConstantF), N(SetVertexShaderConstantI),
    N(GetVertexShaderConstantI), N(SetVertexShaderConstantB), N(GetVertexShaderConstantB), M(SetStreamSource),
    N(GetStreamSource), {"SetStreamSourceFreq", o_ok3}, N(GetStreamSourceFreq), M(SetIndices), N(GetIndices),
    M(CreatePixelShader), M(SetPixelShader), N(GetPixelShader), M(SetPixelShaderConstantF),
    N(GetPixelShaderConstantF), N(SetPixelShaderConstantI), N(GetPixelShaderConstantI), N(SetPixelShaderConstantB),
    N(GetPixelShaderConstantB), N(DrawRectPatch), N(DrawTriPatch), N(DeletePatch), M(CreateQuery)};
#define BASE_TEXTURE RESOURCE, {"SetLOD", o_ok2}, {"GetLOD", o_ok1}, {"GetLevelCount", t_GetLevelCount}, \
    {"SetAutoGenFilterType", o_ok2}, N(GetAutoGenFilterType), {"GenerateMipSubLevels", o_ok1}, \
    {"GetLevelDesc", t_GetLevelDesc}
static const ComMethod texture_methods[] = {BASE_TEXTURE, {"GetSurfaceLevel", t_GetSurfaceLevel},
    {"LockRect", t_LockRect}, {"UnlockRect", o_ok2}, {"AddDirtyRect", o_ok2}};
static const ComMethod cube_methods[] = {BASE_TEXTURE, {"GetCubeMapSurface", q_GetCubeMapSurface},
    {"LockRect", q_LockRect}, {"UnlockRect", o_ok3}, {"AddDirtyRect", o_ok3}};
static const ComMethod surface_methods[] = {RESOURCE, {"GetContainer", s_GetContainer}, {"GetDesc", s_GetDesc},
    {"LockRect", s_LockRect}, {"UnlockRect", o_ok1}, N(GetDC), N(ReleaseDC)};
static const ComMethod buffer_methods[] = {RESOURCE, {"Lock", b_Lock}, {"Unlock", o_ok1}, {"GetDesc", b_GetDesc}};
static const ComMethod decl_methods[] = {UNKNOWN, {"GetDevice", o_GetDevice}, N(GetDeclaration)};
static const ComMethod shader_methods[] = {UNKNOWN, {"GetDevice", o_GetDevice}, {"GetFunction", h_GetFunction}};
static const ComMethod query_methods[] = {UNKNOWN, {"GetDevice", o_GetDevice}, {"GetType", y_GetType},
    {"GetDataSize", y_GetDataSize}, {"Issue", o_ok2}, {"GetData", y_GetData}};
static const ComMethod xbuffer_methods[] = {UNKNOWN, {"GetBufferPointer", x_GetBufferPointer},
    {"GetBufferSize", x_GetBufferSize}};
static const ComMethod xtable_methods[] = {UNKNOWN, {"GetBufferPointer", x_GetBufferPointer},
    {"GetBufferSize", x_GetBufferSize}, {"GetDesc", z_GetDesc}, N(GetConstantDesc), N(GetSamplerIndex),
    {"GetConstant", z_GetConstant}, {"GetConstantByName", z_GetConstantByName}, N(GetConstantElement),
    N(SetDefaults), {"SetValue", z_SetValue}, N(SetBool), N(SetBoolArray), N(SetInt), N(SetIntArray),
    {"SetFloat", z_SetFloat}, {"SetFloatArray", z_SetFloatArray}, {"SetVector", z_SetVector},
    {"SetVectorArray", z_SetVectorArray}, N(SetMatrix), N(SetMatrixArray), N(SetMatrixPointerArray),
    N(SetMatrixTranspose), N(SetMatrixTransposeArray), N(SetMatrixTransposePointerArray)};
_Static_assert(sizeof d3d_methods / sizeof(ComMethod) == 17, "IDirect3D9");
_Static_assert(sizeof device_methods / sizeof(ComMethod) == 119, "IDirect3DDevice9");
_Static_assert(sizeof texture_methods / sizeof(ComMethod) == 22, "IDirect3DTexture9");
_Static_assert(sizeof surface_methods / sizeof(ComMethod) == 17, "IDirect3DSurface9");
_Static_assert(sizeof buffer_methods / sizeof(ComMethod) == 14, "IDirect3DVertexBuffer9");

METHOD(Direct3DCreate9) {
#define TABLE(kind, list) tables[kind] = com_table(list, sizeof list / sizeof *list)
    if (!direct3d) {
        TABLE(K_D3D, d3d_methods); TABLE(K_DEVICE, device_methods); TABLE(K_TEXTURE, texture_methods);
        TABLE(K_CUBE, cube_methods); TABLE(K_SURFACE, surface_methods); TABLE(K_VERTICES, buffer_methods);
        TABLE(K_DECL, decl_methods); TABLE(K_VSHADER, shader_methods); TABLE(K_QUERY, query_methods);
        TABLE(K_XBUFFER, xbuffer_methods); TABLE(K_XTABLE, xtable_methods);
        tables[K_INDICES] = tables[K_VERTICES];
        tables[K_PSHADER] = tables[K_VSHADER];
        direct3d = new_object(K_D3D);
    }
    RET_STD(1, direct3d->va);
}

#define X(name) {"D3DX9_40", "D3DX" #name, x_##name}
const RcShim d3d_shims[] = {
    {"D3D9", "Direct3DCreate9", Direct3DCreate9}, {"D3DX9_40", "D3DXCreateBuffer", D3DXCreateBuffer},
    {"D3DX9_40", "D3DXFilterTexture", D3DXFilterTexture}, {"D3DX9_40", "D3DXAssembleShader", D3DXAssembleShader},
    {"D3DX9_40", "D3DXCompileShader", D3DXCompileShader},
    {"D3DX9_40", "D3DXGetShaderConstantTable", D3DXGetShaderConstantTable},
    X(Vec4Transform), X(QuaternionMultiply), X(QuaternionRotationMatrix), X(MatrixRotationQuaternion),
    X(MatrixInverse), X(MatrixReflect), X(MatrixOrthoRH), X(MatrixPerspectiveFovRH), X(MatrixLookAtRH),
    {0, 0, 0}};
