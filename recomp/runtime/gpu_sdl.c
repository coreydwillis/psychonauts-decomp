/* Draws the game's Direct3D 9 calls with SDL_GPU: Metal on macOS, Vulkan elsewhere.
 *
 * Two command buffers are open while a frame is built. One only copies data to the graphics card,
 * the other only draws. The copies are submitted first, so everything a draw needs is there. When
 * the game changes something it has already used in the frame, SDL gives the new data a new place
 * ("cycling"), so earlier draws keep what they had. */
#include "d3d9.h"
#include "shader.h"
#include "window_sdl.h"

#include <stdio.h>
#include <stdlib.h>
#ifndef __APPLE__
#include <shaderc/shaderc.h>
#endif

#define CHECK(x) ((x) ? (void)0 : rc_fatal(NULL, "SDL_GPU: %s: %s", #x, SDL_GetError()))

static SDL_GPUDevice *gpu;
static SDL_GPUCommandBuffer *copies, *draws;
static SDL_GPUCopyPass *copying;
static SDL_GPURenderPass *drawing;
static SDL_GPUTextureFormat depth_format;
static u32 sample_counts;         /* that this card can draw with: a bit for each of 2, 4 and 8 */
static u32 usual_samples = 1;     /* of the back buffer, when the game started */
static SDL_GPUTexture *blank, *blank_cube;
static u32 draw_count;

/* The render pass that is open, or will be when something is drawn. */
static struct {
    Object *color, *depth;      /* textures */
    u32 color_level, color_face;
    u32 clear;                  /* D3DCLEAR_* still to be done */
    SDL_FColor color_value;
    float depth_value;
    u32 stencil_value;
    SDL_GPUGraphicsPipeline *pipeline;
} pass;

static u32 hash(const void *data, size_t size, u32 h) {
    const u8 *p = data;
    for (size_t i = 0; i < size; i++) h = (h ^ p[i]) * 16777619u;
    return h ^ h >> 15;
}

static u64 hash64(const void *data, size_t size) {
    const u8 *p = data;
    u64 h = 14695981039346656037u;
    for (size_t i = 0; i < size; i++) h = (h ^ p[i]) * 1099511628211u;
    return h;
}

/* Everything made once and looked up later: shaders, pipelines and samplers. Keys are plain bytes. */
typedef struct { void *key, *value; size_t size; } Entry;
typedef struct { Entry *entries; u32 room, count; } Cache;
static void **cached(Cache *c, const void *key, size_t size) {
    if (c->count * 2 >= c->room) {
        Cache bigger = {calloc(c->room ? c->room * 2 : 256, sizeof(Entry)), c->room ? c->room * 2 : 256, c->count};
        if (!bigger.entries) abort();
        for (u32 i = 0; i < c->room; i++) {
            if (!c->entries[i].key) continue;
            u32 at = hash(c->entries[i].key, c->entries[i].size, 2166136261u) % bigger.room;
            while (bigger.entries[at].key) at = (at + 1) % bigger.room;
            bigger.entries[at] = c->entries[i];
        }
        free(c->entries);
        *c = bigger;
    }
    u32 at = hash(key, size, 2166136261u) % c->room;
    for (; c->entries[at].key; at = (at + 1) % c->room)
        if (c->entries[at].size == size && !memcmp(c->entries[at].key, key, size)) return &c->entries[at].value;
    c->entries[at] = (Entry){malloc(size), NULL, size};
    if (!c->entries[at].key) abort();
    memcpy(c->entries[at].key, key, size);
    c->count++;
    return &c->entries[at].value;
}

/* Data for the graphics card --------------------------------------------------------------------- */
enum { STREAM = 16 << 20 };
static SDL_GPUBuffer *stream;
static SDL_GPUTransferBuffer *stream_upload, *stream_start;
static u8 *stream_memory;
static u32 stream_used, stream_round;

static void begin_frame(void) {
    if (copies) return;
    CHECK(copies = SDL_AcquireGPUCommandBuffer(gpu));
    CHECK(draws = SDL_AcquireGPUCommandBuffer(gpu));
    CHECK(copying = SDL_BeginGPUCopyPass(copies));
}
static void finish_stream(void) {
    if (!stream_memory) return;
    SDL_UnmapGPUTransferBuffer(gpu, stream_upload);
    stream_memory = NULL;
    if (stream_used) {
        SDL_GPUTransferBufferLocation from = {stream_upload, 0};
        SDL_GPUBufferRegion to = {stream, 0, stream_used};
        SDL_UploadToGPUBuffer(copying, &from, &to, false);
    }
    stream_round++;
    stream_used = 0;
}
/* Space in this frame's shared buffer. */
static u8 *stream_space(u32 size, u32 *offset) {
    begin_frame();
    if ((u64)stream_used + size > STREAM) rc_fatal(NULL, "one draw uses more than %u bytes of vertices", (u32)STREAM);
    if (!stream_memory) {
        CHECK(stream_memory = SDL_MapGPUTransferBuffer(gpu, stream_upload, true));
        /* Move on to a buffer that no earlier frame is using now, before anything is bound to it.
         * The real data follows in finish_stream(). */
        SDL_GPUTransferBufferLocation from = {stream_start, 0};
        SDL_GPUBufferRegion to = {stream, 0, 16};
        SDL_UploadToGPUBuffer(copying, &from, &to, true);
    }
    *offset = stream_used;
    stream_used += (size + 15) & ~15u;
    return stream_memory + *offset;
}
static void submit(bool wait);
/* A draw takes several pieces, which must all fit. If they don't, send what there is and go on. */
static void reserve(u32 size) {
    if (stream_used + size <= STREAM) return;
    submit(false);
    begin_frame();
}

/* A guest vertex or index buffer. Data that changes from frame to frame goes through the shared
 * buffer, and only the part that is drawn. The rest gets a buffer of its own. */
typedef struct {
    SDL_GPUBuffer *own;
    u32 own_version;
    u32 version, round, from, to, offset;   /* what is in the shared buffer */
} Buffer;

static SDL_GPUBufferBinding place(Object *o, u32 from, u32 size) {
    if (!o->gpu && !(o->gpu = calloc(1, sizeof(Buffer)))) abort();
    Buffer *b = o->gpu;
    if (from > o->size) from = o->size;
    if (from + size > o->size) size = o->size - from;
    if (b->own && b->own_version == o->version) return (SDL_GPUBufferBinding){b->own, from};
    if (o->changed_frame + 1 < gpu_frame || size > STREAM / 4) {
        if (!b->own) {
            SDL_GPUBufferCreateInfo info = {.usage = o->kind == K_INDICES ? SDL_GPU_BUFFERUSAGE_INDEX : SDL_GPU_BUFFERUSAGE_VERTEX,
                                            .size = (o->size + 3) & ~3u};
            CHECK(b->own = SDL_CreateGPUBuffer(gpu, &info));
        }
        SDL_GPUTransferBufferCreateInfo info = {.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = o->size};
        SDL_GPUTransferBuffer *t = SDL_CreateGPUTransferBuffer(gpu, &info);
        CHECK(t);
        void *memory = SDL_MapGPUTransferBuffer(gpu, t, false);
        CHECK(memory);
        memcpy(memory, GPTR(u8, o->memory), o->size);
        SDL_UnmapGPUTransferBuffer(gpu, t);
        SDL_GPUTransferBufferLocation source = {t, 0};
        SDL_GPUBufferRegion region = {b->own, 0, o->size};
        SDL_UploadToGPUBuffer(copying, &source, &region, true);
        SDL_ReleaseGPUTransferBuffer(gpu, t);
        b->own_version = o->version;
        return (SDL_GPUBufferBinding){b->own, from};
    }
    if (b->version != o->version || b->round != stream_round + 1 || from < b->from || from + size > b->to) {
        u8 *to = stream_space(size, &b->offset);
        memcpy(to, GPTR(u8, o->memory + from), size);
        b->version = o->version;
        b->round = stream_round + 1;
        b->from = from;
        b->to = from + size;
    }
    return (SDL_GPUBufferBinding){stream, b->offset + from - b->from};
}

/* Textures ------------------------------------------------------------------------------------------- */
static bool is_depth(u32 f) { return f == FMT_D24S8 || f == FMT_D24X8 || f == FMT_D16; }
static SDL_GPUTextureFormat texture_format(u32 f) {
    switch (f) {
    case FMT_DXT1: return SDL_GPU_TEXTUREFORMAT_BC1_RGBA_UNORM;
    case FMT_DXT3: return SDL_GPU_TEXTUREFORMAT_BC2_RGBA_UNORM;
    case FMT_DXT5: return SDL_GPU_TEXTUREFORMAT_BC3_RGBA_UNORM;
    case FMT_V8U8: return SDL_GPU_TEXTUREFORMAT_R8G8_SNORM;
    case FMT_Q8W8V8U8: return SDL_GPU_TEXTUREFORMAT_R8G8B8A8_SNORM;
    default: return is_depth(f) ? depth_format : SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
    }
}
static u32 spread(u32 v, u32 bits) { v &= (1u << bits) - 1; return v * 255 / ((1u << bits) - 1); }
/* One row, to the format above. */
static void convert_row(u32 format, const u8 *from, u8 *to, u32 width, u32 bytes) {
    const u16 *half = (const u16 *)from;
    u32 *out = (u32 *)to;
    for (u32 x = 0; x < width; x++) {
        u32 v;
        switch (format) {
        case FMT_X8R8G8B8: out[x] = ((const u32 *)from)[x] | 0xFF000000; continue;
        case FMT_R5G6B5: v = half[x]; out[x] = 0xFF000000 | spread(v >> 11, 5) << 16 | spread(v >> 5, 6) << 8 | spread(v, 5); continue;
        case FMT_X1R5G5B5: case FMT_A1R5G5B5:
            v = format == FMT_X1R5G5B5 ? half[x] | 0x8000u : half[x];
            out[x] = (v >> 15) * 0xFF000000 | spread(v >> 10, 5) << 16 | spread(v >> 5, 5) << 8 | spread(v, 5);
            continue;
        case FMT_A4R4G4B4: v = half[x]; out[x] = (v >> 12) * 0x11000000 | (v >> 8 & 15) * 0x110000 | (v >> 4 & 15) * 0x1100 | (v & 15) * 0x11; continue;
        case FMT_L8: out[x] = 0xFF000000 | from[x] * 0x10101u; continue;
        case FMT_A8: out[x] = (u32)from[x] << 24; continue;
        case FMT_A8L8: out[x] = (u32)from[2 * x + 1] << 24 | from[2 * x] * 0x10101u; continue;
        default: memcpy(to, from, bytes); return;
        }
    }
}
/* The samples that something is drawn with. */
static u32 samples_of(const Object *t) {
    for (u32 n = 8; n > 1; n /= 2)
        if (n <= t->samples && sample_counts & n) return n;
    return 1;
}
static SDL_GPUSampleCount sample_count(u32 n) {
    return n >= 8 ? SDL_GPU_SAMPLECOUNT_8 : n >= 4 ? SDL_GPU_SAMPLECOUNT_4 : n >= 2 ? SDL_GPU_SAMPLECOUNT_2 : SDL_GPU_SAMPLECOUNT_1;
}
/* A target with several samples has a picture of its own for them. */
static SDL_GPUTexture *many(Object *t) {
    if (!t->many) {
        SDL_GPUTextureCreateInfo info = {
            .type = SDL_GPU_TEXTURETYPE_2D, .format = texture_format(t->format), .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
            .width = t->width, .height = t->height, .layer_count_or_depth = 1, .num_levels = 1,
            .sample_count = sample_count(samples_of(t))};
        CHECK(t->many = SDL_CreateGPUTexture(gpu, &info));
    }
    return t->many;
}
static SDL_GPUTexture *texture(Object *t) {
    begin_frame();
    bool target = t->usage & (USAGE_TARGET | USAGE_DEPTH) || is_depth(t->format);
    if (!t->gpu) {
        SDL_GPUTextureCreateInfo info = {
            .type = t->kind == K_CUBE ? SDL_GPU_TEXTURETYPE_CUBE : SDL_GPU_TEXTURETYPE_2D, .format = texture_format(t->format),
            .usage = is_depth(t->format) ? SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET
                                         : SDL_GPU_TEXTUREUSAGE_SAMPLER | (target ? SDL_GPU_TEXTUREUSAGE_COLOR_TARGET : 0),
            .width = t->width, .height = t->height, .layer_count_or_depth = t->kind == K_CUBE ? 6 : 1, .num_levels = t->levels,
            .sample_count = sample_count(is_depth(t->format) ? samples_of(t) : 1)};
        CHECK(t->gpu = SDL_CreateGPUTexture(gpu, &info));
    }
    if (!t->dirty) return t->gpu;
    t->dirty = false;
    bool blocks = texture_format(t->format) != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
    bool first = !target;       /* a new place for the whole texture, so send all of it */
    for (u32 f = 0; f < (t->kind == K_CUBE ? 6u : 1u); f++)
        for (u32 i = 0; i < t->levels; i++) {
            Level *l = &t->level[f][i];
            if (!l->memory || (target && !l->dirty)) continue;
            l->dirty = false;
            u32 rows = format_rows(t->format, l->height);
            u32 pitch = blocks ? format_pitch(t->format, l->width) : l->width * 4;
            if (t->format == FMT_V8U8) pitch = l->width * 2;
            SDL_GPUTransferBufferCreateInfo info = {.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = pitch * rows};
            SDL_GPUTransferBuffer *b = SDL_CreateGPUTransferBuffer(gpu, &info);
            CHECK(b);
            u8 *to = SDL_MapGPUTransferBuffer(gpu, b, false);
            CHECK(to);
            for (u32 y = 0; y < rows; y++) convert_row(t->format, GPTR(u8, l->memory + y * l->pitch), to + y * pitch, blocks ? 1 : l->width, pitch);
            SDL_UnmapGPUTransferBuffer(gpu, b);
            SDL_GPUTextureTransferInfo from = {.transfer_buffer = b};
            SDL_GPUTextureRegion region = {.texture = t->gpu, .mip_level = i, .layer = f, .w = l->width, .h = l->height, .d = 1};
            SDL_UploadToGPUTexture(copying, &from, &region, first);
            first = false;
            SDL_ReleaseGPUTransferBuffer(gpu, b);
        }
    return t->gpu;
}

static SDL_GPUSampler *sampler(const u32 *s) {
    static Cache cache;
    u32 key[7] = {s[1], s[2], s[3], s[5], s[6], s[7], s[9] << 8 | (s[5] == 3 || s[6] == 3 ? s[10] & 255 : 0)};
    void **v = cached(&cache, key, sizeof key);
    if (*v) return *v;
    /* Border colour is not available, so those use the edge. */
    static const SDL_GPUSamplerAddressMode address[] = {
        SDL_GPU_SAMPLERADDRESSMODE_REPEAT, SDL_GPU_SAMPLERADDRESSMODE_REPEAT, SDL_GPU_SAMPLERADDRESSMODE_MIRRORED_REPEAT,
        SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE};
    static int env_init, env_af, env_trilinear;
    if (!env_init) {
        env_init = 1;
        const char *af = getenv("PSY_GFX_AF");
        if (af) { int n = atoi(af); if (n > 1) env_af = n > 16 ? 16 : n; }
        const char *tri = getenv("PSY_GFX_TRILINEAR");
        if (tri && tri[0] == '1') env_trilinear = 1;
    }
    int aniso = (int)(key[6] & 255);
    if (env_af > aniso && s[6] >= 2) aniso = env_af;
    SDL_GPUSamplerMipmapMode mip_mode = (s[7] >= 2 || (env_trilinear && s[7] >= 1))
        ? SDL_GPU_SAMPLERMIPMAPMODE_LINEAR : SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    SDL_GPUSamplerCreateInfo info = {
        .min_filter = s[6] >= 2 ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST,
        .mag_filter = s[5] >= 2 ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST,
        .mipmap_mode = mip_mode,
        .address_mode_u = address[s[1] < 6 ? s[1] : 1], .address_mode_v = address[s[2] < 6 ? s[2] : 1],
        .address_mode_w = address[s[3] < 6 ? s[3] : 1], .min_lod = (float)s[9],
        .max_lod = s[7] ? 1000 : (float)s[9], .enable_anisotropy = aniso > 1, .max_anisotropy = (float)aniso};
    CHECK(*v = SDL_CreateGPUSampler(gpu, &info));
    return *v;
}

/* Shaders ----------------------------------------------------------------------------------------------- */
typedef struct {
    u32 id;
    u64 code_hash;
    ShaderInfo info;
    u32 *code;
} Program;
enum { MOST_PROGRAMS = 2048 };
static Program *programs[MOST_PROGRAMS];
static u32 program_count;

/* NULL if the driver refuses it. */
static SDL_GPUShader *compile_with_uniforms(const char *source, bool pixel, u32 samplers, u32 uniforms) {
    SDL_GPUShaderCreateInfo info = {.stage = pixel ? SDL_GPU_SHADERSTAGE_FRAGMENT : SDL_GPU_SHADERSTAGE_VERTEX,
                                    .num_samplers = samplers, .num_uniform_buffers = uniforms};
    SDL_GPUShader *s;
#ifdef __APPLE__
    info.format = SDL_GPU_SHADERFORMAT_MSL;
    info.entrypoint = "shade";
    info.code = (const Uint8 *)source;
    info.code_size = strlen(source) + 1;
    s = SDL_CreateGPUShader(gpu, &info);
#else
    static _Thread_local shaderc_compiler_t compiler;   /* one compiler can't be shared by threads */
    if (!compiler) compiler = shaderc_compiler_initialize();
    shaderc_compilation_result_t r = shaderc_compile_into_spv(
        compiler, source, strlen(source), pixel ? shaderc_fragment_shader : shaderc_vertex_shader, "shader", "main", NULL);
    if (shaderc_result_get_compilation_status(r) != shaderc_compilation_status_success) {
        rc_log("shader: %s\n%s", shaderc_result_get_error_message(r), source);
        shaderc_result_release(r);
        return NULL;
    }
    info.format = SDL_GPU_SHADERFORMAT_SPIRV;
    info.entrypoint = "main";
    info.code = (const Uint8 *)shaderc_result_get_bytes(r);
    info.code_size = shaderc_result_get_length(r);
    s = SDL_CreateGPUShader(gpu, &info);
    shaderc_result_release(r);
#endif
    if (!s) rc_log("shader: %s\n%s", SDL_GetError(), source);
    return s;
}

static SDL_GPUShader *compile(const char *source, bool pixel, u32 samplers) {
    return compile_with_uniforms(source, pixel, samplers, 1);
}

/* The game may create the same shader many times, so programs are found by their code. */
static Program *program(Object *o) {
    static Cache cache;
    if (o->gpu) return o->gpu;
    void **v = cached(&cache, o->code, o->code_size);
    if (!*v) {
        Program *p = *v = calloc(1, sizeof *p);
        if (program_count == MOST_PROGRAMS) rc_fatal(NULL, "too many shaders");
        p->code = malloc(o->code_size);
        memcpy(p->code, o->code, o->code_size);
        p->code_hash = hash64(o->code, o->code_size);
        if (!shader_info(p->code, &p->info)) rc_fatal(NULL, "a shader can't be translated: %s", shader_error);
        p->id = program_count;
        programs[program_count++] = p;
    }
    return o->gpu = *v;
}

/* Pipelines ------------------------------------------------------------------------------------------------ */
typedef struct {
    u32 vs, ps;
    ShaderVariant vertex, pixel;
    SDL_GPUVertexAttribute attribute[16];
    u32 stride[8];
    u8 attributes, streams, primitive, target_alpha, depth_target;
    u8 cull, wire, depth_test, depth_write, depth_func, blend, write;
    u8 from, to, op, alpha_from, alpha_to, alpha_op;
    u8 stencil, stencil_two, stencil_mask, stencil_write;
    u8 stencil_ops[8];
    u8 samples, coverage;       /* `coverage`: how many samples a pixel gets depends on its alpha */
    float bias, slope;
} Key;

/* Compiling a shader or a pipeline can take longer than a frame, so threads make them ahead of
 * time where possible. Whoever needs one first makes it, and everyone else waits for that. */
typedef enum { WAITING, MAKING, MADE } Stage;
typedef struct Work {
    Stage stage;
    bool queued;
    void *result;               /* NULL if it could not be made */
    Program *program, *pixel;   /* `pixel` only for a pipeline */
    ShaderVariant variant;      /* for a shader */
    Key key;                    /* for a pipeline */
    struct Work *next;
} Work;
static SDL_Mutex *work_lock;    /* for everything here, and the caches of shaders and pipelines */
static SDL_Condition *work_added, *work_made;
static struct { Work *first, *last; } work_queue[2];    /* known pipelines, then likely shaders */
static SDL_Thread *workers[4];
static bool work_stop;

static void *make_shader(const Work *w);
static void *make_pipeline(const Work *w);
static void *finish(Work *w) {
    SDL_LockMutex(work_lock);
    if (w->stage == WAITING) {
        w->stage = MAKING;
        SDL_UnlockMutex(work_lock);
        void *result = w->pixel ? make_pipeline(w) : make_shader(w);
        SDL_LockMutex(work_lock);
        w->result = result;
        w->stage = MADE;
        SDL_BroadcastCondition(work_made);
    }
    while (w->stage != MADE) SDL_WaitCondition(work_made, work_lock);
    SDL_UnlockMutex(work_lock);
    return w->result;
}
static void prepare(Work *w, int urgency) {
    SDL_LockMutex(work_lock);
    if (w->stage == WAITING && !w->queued) {
        w->queued = true;
        if (work_queue[urgency].first) work_queue[urgency].last->next = w;
        else work_queue[urgency].first = w;
        work_queue[urgency].last = w;
        SDL_SignalCondition(work_added);
    }
    SDL_UnlockMutex(work_lock);
}
static int work(void *unused) {
    (void)unused;
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
    SDL_LockMutex(work_lock);
    while (!work_stop) {
        int from = work_queue[0].first ? 0 : 1;
        Work *w = work_queue[from].first;
        if (!w) { SDL_WaitCondition(work_added, work_lock); continue; }
        work_queue[from].first = w->next;
        if (w->stage != WAITING) continue;
        SDL_UnlockMutex(work_lock);
        finish(w);
        SDL_LockMutex(work_lock);
    }
    SDL_UnlockMutex(work_lock);
    return 0;
}
/* The driver must not be in use while the program's libraries shut down. */
static void stop_workers(void) {
    SDL_LockMutex(work_lock);
    work_stop = true;
    SDL_BroadcastCondition(work_added);
    SDL_UnlockMutex(work_lock);
    for (size_t i = 0; i < SDL_arraysize(workers); i++) SDL_WaitThread(workers[i], NULL);
}
static void start_workers(void) {
    CHECK(work_lock = SDL_CreateMutex());
    CHECK(work_added = SDL_CreateCondition());
    CHECK(work_made = SDL_CreateCondition());
    int count = SDL_clamp(SDL_GetNumLogicalCPUCores() / 2, 1, (int)SDL_arraysize(workers));
    for (int i = 0; i < count; i++) workers[i] = SDL_CreateThread(work, "effects", NULL);
    atexit(stop_workers);
}

static Work *shader_work(Program *p, const ShaderVariant *variant) {
    static Cache cache;
    struct { u32 id; ShaderVariant variant; } key;
    memset(&key, 0, sizeof key);
    key.id = p->id;
    key.variant = *variant;
    SDL_LockMutex(work_lock);
    void **v = cached(&cache, &key, sizeof key);
    Work *w = *v;
    if (!w) {
        CHECK(w = *v = calloc(1, sizeof *w));
        w->program = p;
        w->variant = *variant;
    }
    SDL_UnlockMutex(work_lock);
    return w;
}
static void *make_shader(const Work *w) {
#ifdef __APPLE__
    char *text = shader_source(w->program->code, &w->variant, SHADER_METAL);
#else
    char *text = shader_source(w->program->code, &w->variant, SHADER_GLSL);
#endif
    if (!text) { rc_log("a shader can't be translated: %s", shader_error); return NULL; }
    SDL_GPUShader *s = compile_with_uniforms(text, w->program->info.pixel, (u32)w->program->info.samplers,
                                             w->variant.point ? 2 : 1);
    free(text);
    return s;
}
static Work *pipeline_work(const Key *k, bool *is_new) {
    static Cache cache;
    SDL_LockMutex(work_lock);
    void **v = cached(&cache, k, sizeof *k);
    Work *w = *v;
    *is_new = !w;
    if (!w) {
        CHECK(w = *v = calloc(1, sizeof *w));
        w->program = programs[k->vs];
        w->pixel = programs[k->ps];
        w->key = *k;
    }
    SDL_UnlockMutex(work_lock);
    return w;
}

/* Every pipeline that was drawn with is noted in the save folder and made early the next time.
 * The notes hold the drawing state and a hash of each shader, not the shaders. */
typedef struct { u64 vs, ps; Key key; u64 sum; } Note;
static const char notes_header[16] = "psy effects 2";
static FILE *notes_file;
static Note *notes;
static u32 note_count;

static u64 note_sum(const Note *n) { return hash64(n, offsetof(Note, sum)); }
static void open_notes(void) {
    char path[4096], header[sizeof notes_header] = "";
    if (!path_resolve("effects.cache", path, sizeof path, true)) return;
    FILE *f = fopen(path, "rb");
    if (f) {
        bool ours = fread(header, sizeof header, 1, f) == 1 && !memcmp(header, notes_header, sizeof header);
        for (Note n; ours && fread(&n, sizeof n, 1, f) == 1 && n.sum == note_sum(&n); note_count++) {
            if (!(note_count & (note_count - 1))) CHECK(notes = realloc(notes, (note_count ? note_count * 2 : 1) * sizeof n));
            notes[note_count] = n;
        }
        fclose(f);
    }
    /* Written again so that a damaged end does not stay. */
    notes_file = fopen(path, "wb");
    if (!notes_file) { rc_log("can't write %s", path); return; }
    fwrite(notes_header, sizeof notes_header, 1, notes_file);
    if (note_count) fwrite(notes, sizeof *notes, note_count, notes_file);
    fflush(notes_file);
}
static void note(const Key *k) {
    if (!notes_file) return;
    Note n;
    memset(&n, 0, sizeof n);
    n.vs = programs[k->vs]->code_hash;
    n.ps = programs[k->ps]->code_hash;
    memcpy(&n.key, k, sizeof n.key);
    n.key.vs = n.key.ps = 0;
    n.sum = note_sum(&n);
    fwrite(&n, sizeof n, 1, notes_file);
    fflush(notes_file);
}
static Program *program_with(u64 code_hash) {
    for (u32 i = 0; i < program_count; i++) if (programs[i]->code_hash == code_hash) return programs[i];
    return NULL;
}

/* The game creates all its shaders when it starts, long before most are drawn with. */
void gpu_add_shader(Object *o) {
    u32 before = program_count;
    Program *p = program(o);
    if (program_count == before) return;
    for (u32 i = 0; i < note_count; i++) {
        if (notes[i].vs != p->code_hash && notes[i].ps != p->code_hash) continue;
        if (notes[i].key.samples > 1 && notes[i].key.samples != usual_samples) continue;
        Program *vs = program_with(notes[i].vs), *ps = program_with(notes[i].ps);
        if (!vs || !ps) continue;
        Key k = notes[i].key;
        k.vs = vs->id;
        k.ps = ps->id;
        bool is_new;
        prepare(pipeline_work(&k, &is_new), 0);
    }
    /* What a pipeline needs is not known before it is drawn with, but the shader's own part mostly is. */
    ShaderVariant v = {0};
    if (p->info.pixel) {
        v.alpha_test = 6;       /* the game leaves this on for nearly everything */
        prepare(shader_work(p, &v), 1);
        v.alpha_test = 0;
    } else for (int i = 0; i < p->info.input_count; i++) {
        bool color = p->info.input[i].usage == 10 || (p->info.input[i].usage == 5 && p->info.input[i].index == 6);
        v.input[p->info.input[i].reg] = color ? INPUT_BGRA : INPUT_PLAIN;
    }
    prepare(shader_work(p, &v), 1);
}

static SDL_GPUCompareOp compare(u32 f) {
    return f >= 1 && f <= 8 ? (SDL_GPUCompareOp)(SDL_GPU_COMPAREOP_NEVER + f - 1) : SDL_GPU_COMPAREOP_ALWAYS;
}
static SDL_GPUBlendFactor factor(u32 f, bool target_alpha) {
    static const SDL_GPUBlendFactor map[] = {
        SDL_GPU_BLENDFACTOR_ONE, SDL_GPU_BLENDFACTOR_ZERO, SDL_GPU_BLENDFACTOR_ONE, SDL_GPU_BLENDFACTOR_SRC_COLOR,
        SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR, SDL_GPU_BLENDFACTOR_SRC_ALPHA, SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
        SDL_GPU_BLENDFACTOR_DST_ALPHA, SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA, SDL_GPU_BLENDFACTOR_DST_COLOR,
        SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_COLOR, SDL_GPU_BLENDFACTOR_SRC_ALPHA_SATURATE, SDL_GPU_BLENDFACTOR_SRC_ALPHA,
        SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_GPU_BLENDFACTOR_CONSTANT_COLOR, SDL_GPU_BLENDFACTOR_ONE_MINUS_CONSTANT_COLOR};
    if (!target_alpha && f == 7) return SDL_GPU_BLENDFACTOR_ONE;
    if (!target_alpha && f == 8) return SDL_GPU_BLENDFACTOR_ZERO;
    return map[f < 16 ? f : 0];
}
static SDL_GPUBlendOp blend_op(u32 f) { return f >= 1 && f <= 5 ? (SDL_GPUBlendOp)(SDL_GPU_BLENDOP_ADD + f - 1) : SDL_GPU_BLENDOP_ADD; }
static SDL_GPUStencilOpState stencil_ops(const u8 *o) {
#define OP(x) ((x) >= 1 && (x) <= 8 ? (SDL_GPUStencilOp)(SDL_GPU_STENCILOP_KEEP + (x) - 1) : SDL_GPU_STENCILOP_KEEP)
    return (SDL_GPUStencilOpState){.fail_op = OP(o[0]), .depth_fail_op = OP(o[1]), .pass_op = OP(o[2]), .compare_op = compare(o[3])};
}
static void *make_pipeline(const Work *w) {
    const Key *k = &w->key;
    SDL_GPUShader *vertex = finish(shader_work(w->program, &k->vertex)), *pixel = finish(shader_work(w->pixel, &k->pixel));
    if (!vertex || !pixel) return NULL;
    SDL_GPUVertexBufferDescription buffers[8];
    for (u32 i = 0; i < k->streams; i++)
        buffers[i] = (SDL_GPUVertexBufferDescription){.slot = i, .pitch = k->stride[i],
            .input_rate = k->vertex.point ? SDL_GPU_VERTEXINPUTRATE_INSTANCE : SDL_GPU_VERTEXINPUTRATE_VERTEX};
    static const SDL_GPUPrimitiveType types[] = {0, SDL_GPU_PRIMITIVETYPE_POINTLIST, SDL_GPU_PRIMITIVETYPE_LINELIST,
        SDL_GPU_PRIMITIVETYPE_LINESTRIP, SDL_GPU_PRIMITIVETYPE_TRIANGLELIST, SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP};
    SDL_GPUColorTargetDescription color = {
        .format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,
        .blend_state = {
            .enable_blend = k->blend, .src_color_blendfactor = factor(k->from, k->target_alpha),
            .dst_color_blendfactor = factor(k->to, k->target_alpha), .color_blend_op = blend_op(k->op),
            .src_alpha_blendfactor = factor(k->alpha_from, k->target_alpha),
            .dst_alpha_blendfactor = factor(k->alpha_to, k->target_alpha), .alpha_blend_op = blend_op(k->alpha_op),
            .enable_color_write_mask = true, .color_write_mask = k->write}};
    SDL_GPUGraphicsPipelineCreateInfo info = {
        .vertex_shader = vertex, .fragment_shader = pixel,
        .vertex_input_state = {buffers, k->streams, k->attribute, k->attributes},
        .primitive_type = types[k->primitive],
        .rasterizer_state = {
            .fill_mode = k->wire ? SDL_GPU_FILLMODE_LINE : SDL_GPU_FILLMODE_FILL,
            .cull_mode = k->cull == 2 ? SDL_GPU_CULLMODE_FRONT : k->cull == 3 ? SDL_GPU_CULLMODE_BACK : SDL_GPU_CULLMODE_NONE,
            .front_face = SDL_GPU_FRONTFACE_CLOCKWISE, .enable_depth_bias = k->bias != 0 || k->slope != 0,
            .depth_bias_constant_factor = k->bias * 16777216.0f, .depth_bias_slope_factor = k->slope, .enable_depth_clip = true},
        .depth_stencil_state = {
            .compare_op = compare(k->depth_func), .enable_depth_test = k->depth_test, .enable_depth_write = k->depth_write,
            .enable_stencil_test = k->stencil, .compare_mask = k->stencil_mask, .write_mask = k->stencil_write,
            /* Direct3D's main set is for clockwise faces, which are the front here. */
            .front_stencil_state = stencil_ops(k->stencil_ops),
            .back_stencil_state = stencil_ops(k->stencil_ops + (k->stencil_two ? 4 : 0))},
        .multisample_state = {.sample_count = sample_count(k->samples), .enable_alpha_to_coverage = k->coverage},
        .target_info = {.color_target_descriptions = &color, .num_color_targets = 1, .depth_stencil_format = depth_format,
                        .has_depth_stencil_target = k->depth_target}};
    SDL_GPUGraphicsPipeline *p = SDL_CreateGPUGraphicsPipeline(gpu, &info);
    if (!p) rc_log("pipeline: %s", SDL_GetError());
    return p;
}
static SDL_GPUGraphicsPipeline *pipeline(const Key *k) {
    static int log = -1;
    if (log < 0) log = getenv("RECOMP_LOG_EFFECTS") != NULL;
    bool is_new;
    Work *w = pipeline_work(k, &is_new);
    if (is_new) note(k);
    Uint64 start = log ? SDL_GetTicksNS() : 0;
    SDL_GPUGraphicsPipeline *p = finish(w);
    if (!p) rc_fatal(NULL, "an effect can't be drawn, see above");
    double wait = log ? (double)(SDL_GetTicksNS() - start) / 1e6 : 0;
    if (is_new && log) rc_log("frame %u waited %.1f ms for a new effect", gpu_frame, wait);
    else if (wait > 1) rc_log("frame %u waited %.1f ms for a known effect", gpu_frame, wait);
    return p;
}

/* Render passes ----------------------------------------------------------------------------------------------- */
static void begin_pass(void) {
    if (drawing) return;
    begin_frame();
    SDL_GPUColorTargetInfo color = {
        .texture = samples_of(pass.color) > 1 ? many(pass.color) : texture(pass.color), .mip_level = pass.color_level, .layer_or_depth_plane = pass.color_face,
        .clear_color = pass.color_value, .load_op = pass.clear & 1 ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD};
    SDL_GPUDepthStencilTargetInfo depth = {
        .clear_depth = pass.depth_value, .clear_stencil = (Uint8)pass.stencil_value,
        .load_op = pass.clear & 2 ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD,
        .stencil_load_op = pass.clear & 4 ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD};
    if (pass.depth) depth.texture = texture(pass.depth);
    if (samples_of(pass.color) > 1) pass.color->unresolved = true;
    CHECK(drawing = SDL_BeginGPURenderPass(draws, &color, 1, pass.depth ? &depth : NULL));
    pass.clear = 0;
    pass.pipeline = NULL;
}
static void end_pass(void) {
    if (pass.clear) begin_pass();
    if (drawing) SDL_EndGPURenderPass(drawing);
    drawing = NULL;
}
/* Bring the average of a target's samples to its texture, for whoever reads that. */
static void resolve(Object *t) {
    begin_frame();
    end_pass();
    if (!t->unresolved) return;
    t->unresolved = false;
    SDL_GPUColorTargetInfo color = {.texture = many(t), .load_op = SDL_GPU_LOADOP_LOAD, .store_op = SDL_GPU_STOREOP_RESOLVE_AND_STORE,
                                    .resolve_texture = texture(t)};
    SDL_GPURenderPass *p = SDL_BeginGPURenderPass(draws, &color, 1, NULL);
    CHECK(p);
    SDL_EndGPURenderPass(p);
}
static void set_target(const State *s) {
    Object *color = s->target->texture, *depth = s->depth ? s->depth->texture : NULL;
    if (depth && (depth->width < color->width || depth->height < color->height || samples_of(depth) != samples_of(color))) depth = NULL;
    if (color == pass.color && depth == pass.depth && s->target->at == pass.color_level && s->target->face == pass.color_face) return;
    end_pass();
    pass.color = color;
    pass.depth = depth;
    pass.color_level = s->target->at;
    pass.color_face = s->target->face;
}
/* SDL needs both sizes to match exactly, unlike Direct3D. */
static bool same_size(void) {
    if (!pass.depth) return true;
    const Level *l = &pass.color->level[0][pass.color_level];
    return pass.depth->width == l->width && pass.depth->height == l->height;
}

static void draw_clear(const State *s, u32 flags, const SDL_FColor *color, float z, u32 stencil, int count, const s32 *rect);

void gpu_clear(const State *s, u32 flags, u32 color, float z, u32 stencil, int count, const s32 *rect) {
    set_target(s);
    if (!pass.depth) flags &= 1;
    if (!flags) return;
    SDL_FColor k = {(float)(color >> 16 & 255) / 255, (float)(color >> 8 & 255) / 255, (float)(color & 255) / 255,
                    pass.color->format == FMT_X8R8G8B8 ? 1 : (float)(color >> 24) / 255};
    const Level *l = &pass.color->level[0][pass.color_level];
    bool all = s->viewport.x == 0 && s->viewport.y == 0 && s->viewport.width >= l->width && s->viewport.height >= l->height && !s->render[174];
    if (count && !(count == 1 && rect[0] <= 0 && rect[1] <= 0 && rect[2] >= (s32)l->width && rect[3] >= (s32)l->height)) all = false;
    if (!all) { draw_clear(s, flags, &k, z, stencil, count, rect); return; }
    /* Drop the open pass: what it drew is kept unless it is cleared here. */
    if (drawing) { SDL_EndGPURenderPass(drawing); drawing = NULL; }
    pass.clear |= flags & 7;
    if (flags & 1) pass.color_value = k;
    if (flags & 2) pass.depth_value = z;
    if (flags & 4) pass.stencil_value = stencil;
}

/* Drawing ------------------------------------------------------------------------------------------------------ */
static SDL_GPUVertexElementFormat element_format(u32 type, u8 *how) {
    static const struct { SDL_GPUVertexElementFormat format; u8 how; } map[] = {
        {SDL_GPU_VERTEXELEMENTFORMAT_FLOAT, INPUT_PLAIN}, {SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, INPUT_PLAIN},
        {SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, INPUT_PLAIN}, {SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, INPUT_PLAIN},
        {SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, INPUT_BGRA}, {SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, INPUT_BYTES},
        {SDL_GPU_VERTEXELEMENTFORMAT_SHORT2_NORM, INPUT_SHORTS}, {SDL_GPU_VERTEXELEMENTFORMAT_SHORT4_NORM, INPUT_SHORTS},
        {SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, INPUT_PLAIN}, {SDL_GPU_VERTEXELEMENTFORMAT_SHORT2_NORM, INPUT_PLAIN},
        {SDL_GPU_VERTEXELEMENTFORMAT_SHORT4_NORM, INPUT_PLAIN}, {SDL_GPU_VERTEXELEMENTFORMAT_USHORT2_NORM, INPUT_PLAIN},
        {SDL_GPU_VERTEXELEMENTFORMAT_USHORT4_NORM, INPUT_PLAIN}, {0, 0}, {0, 0},
        {SDL_GPU_VERTEXELEMENTFORMAT_HALF2, INPUT_PLAIN}, {SDL_GPU_VERTEXELEMENTFORMAT_HALF4, INPUT_PLAIN}};
    if (type >= SDL_arraysize(map) || !map[type].how) rc_fatal(NULL, "vertex element type %u", type);
    *how = map[type].how;
    return map[type].format;
}
static void once(const char *text) {
    static const char *said[16];
    for (int i = 0; i < 16; i++) {
        if (said[i] == text) return;
        if (!said[i]) { said[i] = text; break; }
    }
    rc_log("%s", text);
}

static void set_area(const State *s) {
    const Level *l = &pass.color->level[0][pass.color_level];
    /* Direct3D 9 puts pixel centres on whole numbers, half a pixel away from everyone else. */
    SDL_GPUViewport v = {(float)s->viewport.x + 0.5f, (float)s->viewport.y + 0.5f, (float)s->viewport.width,
                         (float)s->viewport.height, s->viewport.near_z, s->viewport.far_z};
    s32 x0 = (s32)s->viewport.x, y0 = (s32)s->viewport.y, x1 = x0 + (s32)s->viewport.width, y1 = y0 + (s32)s->viewport.height;
    if (s->render[174]) {
        x0 = SDL_max(x0, s->scissor[0]); y0 = SDL_max(y0, s->scissor[1]);
        x1 = SDL_min(x1, s->scissor[2]); y1 = SDL_min(y1, s->scissor[3]);
    }
    x0 = SDL_clamp(x0, 0, (s32)l->width); x1 = SDL_clamp(x1, x0, (s32)l->width);
    y0 = SDL_clamp(y0, 0, (s32)l->height); y1 = SDL_clamp(y1, y0, (s32)l->height);
    SDL_SetGPUViewport(drawing, &v);
    SDL_SetGPUScissor(drawing, &(SDL_Rect){x0, y0, x1 - x0, y1 - y0});
}

static void push_constants(const ShaderInfo *info, const float (*from)[4], const PixelExtras *extra) {
    float data[256 + sizeof(PixelExtras) / 16][4];
    int n = info->constants ? info->constants : 1;
    memcpy(data, from, 16 * (size_t)n);
    for (int i = 0; i < info->define_count; i++)
        if (info->define[i].reg < n) memcpy(data[info->define[i].reg], info->define[i].value, 16);
    if (extra) {
        memcpy(data[n], extra, sizeof *extra);
        SDL_PushGPUFragmentUniformData(draws, 0, data, (Uint32)(16 * (size_t)n + sizeof *extra));
    } else SDL_PushGPUVertexUniformData(draws, 0, data, (Uint32)(16 * n));
}

/* SDL has no programmable point size on every backend. Draw one instanced quad per
 * point, copying the input vertices into instance-rate streams in draw order. */
static bool point_vertices(const State *s, const Draw *d, const Key *k, const u8 *streams,
                           SDL_GPUBufferBinding *vertices) {
    u32 index_size = d->user_indices ? d->user_index_size : s->indices && s->indices->format == FMT_INDEX32 ? 4 : 2;
    const u8 *indices = d->user_indices;
    if (d->indexed && !indices) {
        u64 start = (u64)d->first_index * index_size;
        if (!s->indices || start + (u64)d->vertices * index_size > s->indices->size) return false;
        indices = GPTR(u8, s->indices->memory + (u32)start);
    }
    u64 need = 0;
    for (u32 i = 0; i < k->streams; i++) need += (u64)d->vertices * k->stride[i] + 16;
    if (need > STREAM) { once("a point draw exceeds the streaming buffer"); return false; }
    reserve((u32)need);
    u8 *out[8];
    for (u32 i = 0; i < k->streams; i++) {
        out[i] = stream_space(d->vertices * k->stride[i], &vertices[i].offset);
        vertices[i].buffer = stream;
    }
    for (u32 n = 0; n < d->vertices; n++) {
        u32 index = n;
        if (d->indexed) {
            if (index_size == 4) memcpy(&index, indices + (size_t)n * 4, 4);
            else { u16 small; memcpy(&small, indices + (size_t)n * 2, 2); index = small; }
            if (index < d->min_index || (u64)index >= (u64)d->min_index + d->vertex_range) return false;
        }
        s64 vertex = (s64)d->base_vertex + index;
        if (vertex < 0) return false;
        for (u32 i = 0; i < k->streams; i++) {
            u32 stride = k->stride[i];
            u64 offset = (u64)vertex * stride;
            const u8 *from;
            if (d->user_vertices) from = (const u8 *)d->user_vertices + offset;
            else {
                Object *buffer = s->stream[streams[i]].buffer;
                offset += s->stream[streams[i]].offset;
                if (!buffer || offset + stride > buffer->size) return false;
                from = GPTR(u8, buffer->memory + (u32)offset);
            }
            memcpy(out[i] + (size_t)n * stride, from, stride);
        }
    }
    return true;
}

void gpu_draw(const State *s, const Draw *d) {
    if (!d->primitives) return;
    if (!s->vshader || !s->pshader || !s->decl) { once("a draw without shaders was left out"); return; }
    begin_frame();
    set_target(s);
    if (!same_size()) once("the depth buffer is larger than the target");

    Program *vs = program(s->vshader), *ps = program(s->pshader);
    Key k;
    memset(&k, 0, sizeof k);
    k.vs = vs->id;
    k.ps = ps->id;
    k.primitive = d->type == 1 ? 5 : d->type == 6 ? 4 : (u8)d->type;
    k.vertex.point = d->type == 1;
    k.vertex.sprite = k.vertex.point && s->render[156];

    /* Vertex layout. Only the streams that the shader reads are used. */
    u8 slot_of[8];
    memset(slot_of, 255, sizeof slot_of);
    u8 stream_of[8];
    for (int i = 0; i < vs->info.input_count; i++) {
        for (int j = 0; j < s->decl->element_count; j++) {
            const Element *e = &s->decl->elements[j];
            if (e->usage != vs->info.input[i].usage || e->index != vs->info.input[i].index || e->stream > 7) continue;
            if (d->user_vertices ? e->stream != 0 : !s->stream[e->stream].buffer) break;
            if (slot_of[e->stream] == 255) {
                stream_of[k.streams] = (u8)e->stream;
                k.stride[k.streams] = d->user_vertices ? d->user_stride : s->stream[e->stream].stride;
                slot_of[e->stream] = k.streams++;
            }
            u8 reg = vs->info.input[i].reg;
            SDL_GPUVertexAttribute *a = &k.attribute[k.attributes++];
            a->location = reg;
            a->buffer_slot = slot_of[e->stream];
            a->format = element_format(e->type, &k.vertex.input[reg]);
            a->offset = e->offset;
            break;
        }
    }

    /* Textures. */
    SDL_GPUTextureSamplerBinding units[16];
    u32 count = (u32)ps->info.samplers;
    bool one = (ps->code[0] & 0xFF00) == 0x0100;
    for (u32 i = 0; i < count; i++) {
        Object *t = s->texture[i];
        bool cube = one ? t && t->kind == K_CUBE : ps->info.cube >> i & 1;
        if (one && cube) k.pixel.cube |= (u8)(1u << i);
        if (one && s->stage[i][24] & 256) {
            u32 n = s->stage[i][24] & 7;
            k.pixel.projected[i] = n == 2 ? 1 : n == 3 ? 2 : 3;
        }
        if (t && t == pass.color) { once("a texture is read while it is drawn to"); t = NULL; }
        if (t && (t->kind == K_CUBE) != cube) t = NULL;
        units[i] = (SDL_GPUTextureSamplerBinding){t ? texture(t) : cube ? blank_cube : blank, sampler(s->sampler[i])};
    }

    const u32 *r = s->render;
    k.target_alpha = pass.color->format != FMT_X8R8G8B8;
    k.depth_target = pass.depth != NULL;
    k.pixel.alpha_test = r[15] && r[25] != 8 ? (u8)r[25] : 0;
    k.pixel.fog = r[28] != 0;
    k.cull = k.vertex.point ? 0 : (u8)r[22];
    k.wire = !k.vertex.point && r[8] == 2;
    k.samples = (u8)samples_of(pass.color);
    k.depth_test = pass.depth && r[7];
    k.depth_write = k.depth_test && r[14];
    k.depth_func = k.depth_test ? (u8)r[23] : 0;
    k.write = (u8)(r[168] & (k.target_alpha ? 15 : 7));
    if (r[27]) {
        k.blend = 1;
        k.from = (u8)r[19];
        k.to = (u8)r[20];
        k.op = (u8)r[171];
        k.alpha_from = (u8)(r[206] ? r[207] : r[19]);
        k.alpha_to = (u8)(r[206] ? r[208] : r[20]);
        k.alpha_op = (u8)(r[206] ? r[209] : r[171]);
    }
    /* Leaves and fences have holes cut out by their alpha, which leaves hard edges. For those, as many samples are
     * drawn as the alpha says. The conditions are the ones in Brain Tumbler's library for Windows. */
    static int soft_holes = -1;
    if (soft_holes < 0) { const char *on = getenv("PSY_GFX_ALPHA_TO_COV"); soft_holes = on && *on == '1'; }
    k.coverage = soft_holes && k.samples > 1 && !k.blend && r[14] && r[24] >= 64 && (k.pixel.alpha_test == 5 || k.pixel.alpha_test == 7);
    if (pass.depth && r[52]) {
        k.stencil = 1;
        k.stencil_two = r[185] != 0;
        k.stencil_mask = (u8)r[58];
        k.stencil_write = (u8)r[59];
        for (int i = 0; i < 4; i++) { k.stencil_ops[i] = (u8)r[53 + i]; k.stencil_ops[4 + i] = (u8)r[186 + i]; }
    }
    memcpy(&k.bias, &r[195], 4);
    memcpy(&k.slope, &r[175], 4);
    if (!k.depth_test) k.bias = k.slope = 0;

    /* Vertices: only the range that is used. All streams start at the same vertex. */
    u32 index_size = d->user_indices ? d->user_index_size : s->indices && s->indices->format == FMT_INDEX32 ? 4 : 2;
    u32 need = 256 + (d->indexed ? d->vertices * 4 : 0) + (d->type == 6 ? d->primitives * 12 : 0);
    for (u32 i = 0; i < k.streams; i++) need += d->vertex_range * k.stride[i] + 32;
    if (!k.vertex.point) reserve(need);
    SDL_GPUBufferBinding vertices[8];
    s64 first = (s64)d->base_vertex + d->min_index;
    if (first < 0) { once("a draw that starts before its buffer was left out"); return; }
    if (k.vertex.point && !point_vertices(s, d, &k, stream_of, vertices)) {
        once("an invalid point draw was left out"); return;
    }
    for (u32 i = 0; !k.vertex.point && i < k.streams; i++) {
        u32 bytes = d->vertex_range * k.stride[i];
        if (d->user_vertices) {
            u8 *to = stream_space(bytes, &vertices[i].offset);
            memcpy(to, (const u8 *)d->user_vertices + d->min_index * k.stride[i], bytes);
            vertices[i].buffer = stream;
        } else {
            Object *b = s->stream[stream_of[i]].buffer;
            vertices[i] = place(b, s->stream[stream_of[i]].offset + (u32)first * k.stride[i], bytes);
        }
    }

    /* Indices. Fans become lists. */
    SDL_GPUBufferBinding indices = {0};
    u32 used = d->vertices;
    bool indexed = d->indexed && !k.vertex.point;
    if (d->indexed && !d->user_indices && !s->indices) { once("a draw without indices was left out"); return; }
    if (k.vertex.point) { /* The input indices have already been expanded. */ }
    else if (d->type == 6) {
        const u8 *from = d->user_indices ? d->user_indices : d->indexed ? GPTR(u8, s->indices->memory + d->first_index * index_size) : NULL;
        u32 *to = (u32 *)(void *)stream_space(d->primitives * 12, &indices.offset);
#define INDEX(i) (!from ? (i) : index_size == 4 ? ((const u32 *)(const void *)from)[i] : ((const u16 *)(const void *)from)[i])
        for (u32 i = 0; i < d->primitives; i++) { to[3 * i] = INDEX(0); to[3 * i + 1] = INDEX(i + 1); to[3 * i + 2] = INDEX(i + 2); }
        indices.buffer = stream;
        index_size = 4;
        used = d->primitives * 3;
        indexed = true;
    } else if (d->user_indices) {
        u8 *to = stream_space(used * index_size, &indices.offset);
        memcpy(to, d->user_indices, used * index_size);
        indices.buffer = stream;
    } else if (indexed) indices = place(s->indices, d->first_index * index_size, used * index_size);

    begin_pass();
    SDL_GPUGraphicsPipeline *p = pipeline(&k);
    if (p != pass.pipeline) { SDL_BindGPUGraphicsPipeline(drawing, p); pass.pipeline = p; }
    set_area(s);
    if (k.streams) SDL_BindGPUVertexBuffers(drawing, 0, vertices, k.streams);
    if (indexed) SDL_BindGPUIndexBuffer(drawing, &indices, index_size == 4 ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT);
    if (count) SDL_BindGPUFragmentSamplers(drawing, 0, units, count);
    if (k.stencil) SDL_SetGPUStencilReference(drawing, (Uint8)r[57]);
    if (k.blend) {
        u32 f = r[193];
        SDL_SetGPUBlendConstants(drawing, (SDL_FColor){(float)(f >> 16 & 255) / 255, (float)(f >> 8 & 255) / 255, (float)(f & 255) / 255, (float)(f >> 24) / 255});
    }
    if (k.vertex.point) {
        PointExtras point = {.size = {0, 0, 0, (float)s->viewport.height},
                             .view = {2.0f / (float)s->viewport.width, 2.0f / (float)s->viewport.height, r[157] ? 1.0f : 0.0f, 0}};
        memcpy(&point.size[0], &r[154], 4);
        memcpy(&point.size[1], &r[155], 4);
        memcpy(&point.size[2], &r[166], 4);
        for (int i = 0; i < 3; i++) memcpy(&point.scale[i], &r[158 + i], 4);
        if (point.size[2] > 256.0f) point.size[2] = 256.0f;
        SDL_PushGPUVertexUniformData(draws, 1, &point, sizeof point);
    }
    push_constants(&vs->info, s->vconst, NULL);
    PixelExtras extra = {.fog_color = {(float)(r[34] >> 16 & 255) / 255, (float)(r[34] >> 8 & 255) / 255, (float)(r[34] & 255) / 255, 1},
                         .alpha_ref = {(float)(r[24] & 255)}};
    for (int i = 0; i < 4; i++) memcpy(extra.bump[i], &s->stage[i][7], 16);
    static float sharper;
    static bool asked;
    if (!asked) { const char *set = getenv("PSY_GFX_MIP_BIAS"); sharper = set ? strtof(set, NULL) : 0; asked = true; }
    for (int i = 0; i < 16; i++) { memcpy(&extra.mip_bias[i], &s->sampler[i][8], 4); extra.mip_bias[i] += sharper; }
    push_constants(&ps->info, s->pconst, &extra);
    if (k.vertex.point) SDL_DrawGPUPrimitives(drawing, 4, d->vertices, 0, 0);
    else if (indexed) SDL_DrawGPUIndexedPrimitives(drawing, used, 1, 0, -(s32)d->min_index, 0);
    else SDL_DrawGPUPrimitives(drawing, used, 1, 0, 0);
    draw_count++;
}

/* A clear of part of the target is a rectangle drawn with fixed shaders. */
static void draw_clear(const State *s, u32 flags, const SDL_FColor *color, float z, u32 stencil, int count, const s32 *rect) {
    static SDL_GPUShader *vertex, *pixel;
    static SDL_GPUGraphicsPipeline *made[SDL_GPU_SAMPLECOUNT_8 + 1][16];
    if (!vertex) {
#ifdef __APPLE__
        vertex = compile("#include <metal_stdlib>\nusing namespace metal;\nstruct C { float4 z; };\n"
                         "vertex float4 shade(uint n [[vertex_id]], constant C &c [[buffer(0)]]) {\n"
                         "    return float4(n & 1 ? 3.0 : -1.0, n & 2 ? 3.0 : -1.0, c.z.x, 1.0);\n}\n", false, 0);
        pixel = compile("#include <metal_stdlib>\nusing namespace metal;\nstruct C { float4 color; };\n"
                        "fragment float4 shade(constant C &c [[buffer(0)]]) { return c.color; }\n", true, 0);
#else
        vertex = compile("#version 450\nlayout(set = 1, binding = 0) uniform C { vec4 z; };\nvoid main() {\n"
                         "    gl_Position = vec4((gl_VertexIndex & 1) != 0 ? 3.0 : -1.0, (gl_VertexIndex & 2) != 0 ? 3.0 : -1.0, z.x, 1.0);\n}\n", false, 0);
        pixel = compile("#version 450\nlayout(set = 3, binding = 0) uniform C { vec4 color; };\nlayout(location = 0) out vec4 result;\n"
                        "void main() { result = color; }\n", true, 0);
#endif
        if (!vertex || !pixel) rc_fatal(NULL, "a clear can't be drawn, see above");
    }
    begin_pass();
    u32 which = (flags & 7) | (pass.depth ? 8 : 0);
    SDL_GPUSampleCount samples = sample_count(samples_of(pass.color));
    SDL_GPUGraphicsPipeline **made_one = &made[samples][which];
    if (!*made_one) {
        SDL_GPUStencilOpState replace = {SDL_GPU_STENCILOP_REPLACE, SDL_GPU_STENCILOP_REPLACE, SDL_GPU_STENCILOP_REPLACE, SDL_GPU_COMPAREOP_ALWAYS};
        SDL_GPUColorTargetDescription target = {.format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,
                                                .blend_state = {.enable_color_write_mask = true, .color_write_mask = flags & 1 ? 15 : 0}};
        SDL_GPUGraphicsPipelineCreateInfo info = {
            .vertex_shader = vertex, .fragment_shader = pixel, .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
            .multisample_state = {.sample_count = samples},
            .depth_stencil_state = {.compare_op = SDL_GPU_COMPAREOP_ALWAYS, .enable_depth_test = (flags & 2) != 0,
                                    .enable_depth_write = (flags & 2) != 0, .enable_stencil_test = (flags & 4) != 0,
                                    .compare_mask = 255, .write_mask = 255, .front_stencil_state = replace, .back_stencil_state = replace},
            .target_info = {.color_target_descriptions = &target, .num_color_targets = 1, .depth_stencil_format = depth_format,
                            .has_depth_stencil_target = pass.depth != NULL}};
        CHECK(*made_one = SDL_CreateGPUGraphicsPipeline(gpu, &info));
    }
    SDL_BindGPUGraphicsPipeline(drawing, *made_one);
    pass.pipeline = NULL;
    float depth[4] = {z};
    SDL_PushGPUVertexUniformData(draws, 0, depth, sizeof depth);
    SDL_PushGPUFragmentUniformData(draws, 0, color, sizeof *color);
    SDL_SetGPUStencilReference(drawing, (Uint8)stencil);
    const Level *l = &pass.color->level[0][pass.color_level];
    SDL_SetGPUViewport(drawing, &(SDL_GPUViewport){0, 0, (float)l->width, (float)l->height, 0, 1});
    for (int i = 0; i < (count ? count : 1); i++) {
        s32 a[4] = {(s32)s->viewport.x, (s32)s->viewport.y, (s32)(s->viewport.x + s->viewport.width), (s32)(s->viewport.y + s->viewport.height)};
        const s32 *limits[2] = {count ? rect + 4 * i : NULL, s->render[174] ? s->scissor : NULL};
        for (int j = 0; j < 2; j++)
            if (limits[j]) {
                a[0] = SDL_max(a[0], limits[j][0]); a[1] = SDL_max(a[1], limits[j][1]);
                a[2] = SDL_min(a[2], limits[j][2]); a[3] = SDL_min(a[3], limits[j][3]);
            }
        a[2] = SDL_min(a[2], (s32)l->width);
        a[3] = SDL_min(a[3], (s32)l->height);
        if (a[2] <= a[0] || a[3] <= a[1]) continue;
        SDL_SetGPUScissor(drawing, &(SDL_Rect){a[0], a[1], a[2] - a[0], a[3] - a[1]});
        SDL_DrawGPUPrimitives(drawing, 3, 1, 0, 0);
    }
}

/* Whole images ---------------------------------------------------------------------------------------------------- */
void gpu_copy(Object *from, const s32 *a, Object *to, const s32 *b, bool smooth) {
    if (is_depth(from->texture->format) || is_depth(to->texture->format)) { once("a depth buffer copy was left out"); return; }
    if (!(to->texture->usage & USAGE_TARGET)) { once("a copy to a plain texture was left out"); return; }
    if (samples_of(to->texture) > 1) { once("a copy to a picture with several samples was left out"); return; }
    resolve(from->texture);
    const Level *f = &from->texture->level[0][from->at], *t = &to->texture->level[0][to->at];
    s32 fa[4] = {0, 0, (s32)f->width, (s32)f->height}, ta[4] = {0, 0, (s32)t->width, (s32)t->height};
    if (a) memcpy(fa, a, 16);
    if (b) memcpy(ta, b, 16);
    SDL_GPUBlitInfo info = {
        .source = {texture(from->texture), from->at, from->face, (u32)fa[0], (u32)fa[1], (u32)(fa[2] - fa[0]), (u32)(fa[3] - fa[1])},
        .destination = {texture(to->texture), to->at, to->face, (u32)ta[0], (u32)ta[1], (u32)(ta[2] - ta[0]), (u32)(ta[3] - ta[1])},
        .load_op = SDL_GPU_LOADOP_LOAD, .filter = smooth ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST};
    SDL_BlitGPUTexture(draws, &info);
}

/* Send everything so far. With `wait`, return when it is done. */
static void submit(bool wait) {
    begin_frame();
    end_pass();
    finish_stream();
    SDL_EndGPUCopyPass(copying);
    CHECK(SDL_SubmitGPUCommandBuffer(copies));
    if (wait) {
        SDL_GPUFence *f = SDL_SubmitGPUCommandBufferAndAcquireFence(draws);
        CHECK(f);
        SDL_WaitForGPUFences(gpu, true, &f, 1);
        SDL_ReleaseGPUFence(gpu, f);
    } else CHECK(SDL_SubmitGPUCommandBuffer(draws));
    copies = draws = NULL;
    copying = NULL;
}
bool gpu_read(Object *o, void *out, u32 pitch) {
    Object *t = o->texture;
    const Level *l = &t->level[0][o->at];
    begin_frame();
    resolve(t);
    SDL_GPUTransferBufferCreateInfo info = {.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, .size = l->width * l->height * 4};
    SDL_GPUTransferBuffer *b = SDL_CreateGPUTransferBuffer(gpu, &info);
    CHECK(b);
    SDL_GPUTextureRegion region = {.texture = texture(t), .mip_level = o->at, .layer = o->face, .w = l->width, .h = l->height, .d = 1};
    SDL_GPUTextureTransferInfo to = {.transfer_buffer = b};
    SDL_GPUCopyPass *c = SDL_BeginGPUCopyPass(draws);
    SDL_DownloadFromGPUTexture(c, &region, &to);
    SDL_EndGPUCopyPass(c);
    submit(true);
    const u8 *from = SDL_MapGPUTransferBuffer(gpu, b, false);
    CHECK(from);
    for (u32 y = 0; y < l->height; y++) memcpy((u8 *)out + y * pitch, from + y * l->width * 4, l->width * 4);
    SDL_UnmapGPUTransferBuffer(gpu, b);
    SDL_ReleaseGPUTransferBuffer(gpu, b);
    return true;
}

/* The brightness from the game's settings, as a new value for each of 256 levels of red, green and blue. The game
 * keeps its own picture as it was, so this makes another one to show. */
static float gamma_levels[256][4];
static bool gamma_on;
void gpu_gamma(const u16 *ramp) {
    gamma_on = ramp != NULL;
    for (int i = 0; ramp && i < 256; i++)
        for (int k = 0; k < 3; k++) gamma_levels[i][k] = (float)ramp[k * 256 + i] / 65535;
}
static Object shown;
static Object *with_gamma(Object *picture) {
    static SDL_GPUGraphicsPipeline *made;
    static SDL_GPUSampler *points;
    if (!gamma_on) return picture;
    if (shown.gpu && (shown.width != picture->width || shown.height != picture->height)) gpu_release(&shown);
    shown.kind = K_TEXTURE;
    shown.width = picture->width;
    shown.height = picture->height;
    shown.levels = 1;
    shown.format = FMT_X8R8G8B8;
    shown.usage = USAGE_TARGET;
    shown.level[0][0] = picture->level[0][0];
    if (!made) {
#ifdef __APPLE__
        SDL_GPUShader *vertex = compile(
            "#include <metal_stdlib>\nusing namespace metal;\nstruct Out { float4 at [[position]]; float2 from; };\n"
            "vertex Out shade(uint n [[vertex_id]]) {\n    float2 p = float2(n & 1 ? 2.0 : 0.0, n & 2 ? 2.0 : 0.0);\n"
            "    return {float4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0), p};\n}\n", false, 0);
        SDL_GPUShader *pixel = compile(
            "#include <metal_stdlib>\nusing namespace metal;\nstruct In { float4 at [[position]]; float2 from; };\n"
            "struct C { float4 level[256]; };\n"
            "static float bright(constant C &c, float v, int k) {\n    float x = clamp(v, 0.0, 1.0) * 255.0;\n    int i = min(int(x), 254);\n"
            "    return mix(c.level[i][k], c.level[i + 1][k], x - float(i));\n}\n"
            "fragment float4 shade(In in [[stage_in]], constant C &c [[buffer(0)]], texture2d<float> picture [[texture(0)]], sampler s [[sampler(0)]]) {\n"
            "    float3 v = picture.sample(s, in.from).xyz;\n    return float4(bright(c, v.x, 0), bright(c, v.y, 1), bright(c, v.z, 2), 1.0);\n}\n", true, 1);
#else
        SDL_GPUShader *vertex = compile(
            "#version 450\nlayout(location = 0) out vec2 from;\nvoid main() {\n"
            "    from = vec2((gl_VertexIndex & 1) != 0 ? 2.0 : 0.0, (gl_VertexIndex & 2) != 0 ? 2.0 : 0.0);\n"
            "    gl_Position = vec4(from.x * 2.0 - 1.0, 1.0 - from.y * 2.0, 0.0, 1.0);\n}\n", false, 0);
        SDL_GPUShader *pixel = compile(
            "#version 450\nlayout(location = 0) in vec2 from;\nlayout(location = 0) out vec4 result;\n"
            "layout(set = 2, binding = 0) uniform sampler2D picture;\nlayout(set = 3, binding = 0) uniform C { vec4 level[256]; };\n"
            "float bright(float v, int k) {\n    float x = clamp(v, 0.0, 1.0) * 255.0;\n    int i = min(int(x), 254);\n"
            "    return mix(level[i][k], level[i + 1][k], x - float(i));\n}\n"
            "void main() {\n    vec3 v = texture(picture, from).xyz;\n    result = vec4(bright(v.x, 0), bright(v.y, 1), bright(v.z, 2), 1.0);\n}\n", true, 1);
#endif
        if (!vertex || !pixel) rc_fatal(NULL, "the brightness setting can't be drawn, see above");
        SDL_GPUColorTargetDescription target = {.format = texture_format(shown.format)};
        SDL_GPUGraphicsPipelineCreateInfo info = {
            .vertex_shader = vertex, .fragment_shader = pixel, .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
            .target_info = {.color_target_descriptions = &target, .num_color_targets = 1}};
        CHECK(made = SDL_CreateGPUGraphicsPipeline(gpu, &info));
        SDL_ReleaseGPUShader(gpu, vertex);
        SDL_ReleaseGPUShader(gpu, pixel);
        CHECK(points = SDL_CreateGPUSampler(gpu, &(SDL_GPUSamplerCreateInfo){0}));
    }
    SDL_GPUColorTargetInfo color = {.texture = texture(&shown), .load_op = SDL_GPU_LOADOP_DONT_CARE, .cycle = true};
    SDL_GPURenderPass *p = SDL_BeginGPURenderPass(draws, &color, 1, NULL);
    CHECK(p);
    SDL_BindGPUGraphicsPipeline(p, made);
    SDL_BindGPUFragmentSamplers(p, 0, &(SDL_GPUTextureSamplerBinding){texture(picture), points}, 1);
    SDL_PushGPUFragmentUniformData(draws, 0, gamma_levels, sizeof gamma_levels);
    SDL_DrawGPUPrimitives(p, 3, 1, 0, 0);
    SDL_EndGPURenderPass(p);
    return &shown;
}

/* For checking a build: RECOMP_SHOT=frame,file.bmp saves one frame. */
static void take_shot(Object *t) {
    const char *shot = getenv("RECOMP_SHOT");
    char *file;
    if (!shot || strtoul(shot, &file, 10) != gpu_frame || *file != ',') return;
    SDL_Surface *s = SDL_CreateSurface((int)t->width, (int)t->height, SDL_PIXELFORMAT_XRGB8888);
    CHECK(s);
    gpu_read(&(Object){.kind = K_SURFACE, .texture = t}, s->pixels, (u32)s->pitch);
    if (!SDL_SaveBMP(s, file + 1)) rc_log("%s: %s", file + 1, SDL_GetError());
    SDL_DestroySurface(s);
}

/* What a plugin draws over the picture. Callers hold rc_lock, so only one of them is here at a time. But the plugin
 * can call the game while it draws, and the loading thread may then show a picture of its own. That one gets the
 * triangles from overlay_first on, and leaves those before it to the picture they were drawn for. */
static RecompCorner *overlay;
static u32 overlay_first, overlay_count, overlay_room;

void gpu_overlay_start(void) { overlay_first = overlay_count; }
void gpu_overlay(const RecompCorner *corners, u32 count) {
    if (overlay_count + count > overlay_room) {
        overlay_room = (overlay_count + count) * 2;
        overlay = realloc(overlay, overlay_room * sizeof *overlay);
        if (!overlay) abort();
    }
    memcpy(overlay + overlay_count, corners, count * sizeof *corners);
    overlay_count += count;
}
static SDL_GPUGraphicsPipeline *overlay_pipeline(void) {
#ifdef __APPLE__
    SDL_GPUShader *vertex = compile(
        "#include <metal_stdlib>\nusing namespace metal;\nstruct C { float4 size; };\n"
        "struct In { float2 at [[attribute(0)]]; float4 color [[attribute(1)]]; };\n"
        "struct Out { float4 at [[position]]; float4 color; };\n"
        "vertex Out shade(In in [[stage_in]], constant C &c [[buffer(0)]]) {\n"
        "    return {float4(in.at.x / c.size.x * 2 - 1, 1 - in.at.y / c.size.y * 2, 0, 1), in.color};\n}\n", false, 0);
    SDL_GPUShader *pixel = compile(
        "#include <metal_stdlib>\nusing namespace metal;\nstruct In { float4 at [[position]]; float4 color; };\n"
        "fragment float4 shade(In in [[stage_in]]) { return in.color; }\n", true, 0);
#else
    SDL_GPUShader *vertex = compile(
        "#version 450\nlayout(set = 1, binding = 0) uniform C { vec4 size; };\nlayout(location = 0) in vec2 at;\n"
        "layout(location = 1) in vec4 color;\nlayout(location = 0) out vec4 shown;\nvoid main() {\n"
        "    gl_Position = vec4(at.x / size.x * 2 - 1, 1 - at.y / size.y * 2, 0, 1);\n    shown = color;\n}\n", false, 0);
    SDL_GPUShader *pixel = compile(
        "#version 450\nlayout(location = 0) in vec4 shown;\nlayout(location = 0) out vec4 result;\n"
        "void main() { result = shown; }\n", true, 0);
#endif
    if (!vertex || !pixel) rc_fatal(NULL, "the plugin's overlay can't be drawn, see above");
    SDL_GPUVertexBufferDescription buffer = {.pitch = sizeof(RecompCorner)};
    SDL_GPUVertexAttribute attributes[] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 0},
                                           {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(RecompCorner, red)}};
    SDL_GPUColorTargetDescription target = {
        .format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,
        .blend_state = {.enable_blend = true, .src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
                        .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, .color_blend_op = SDL_GPU_BLENDOP_ADD,
                        .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO, .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE,
                        .alpha_blend_op = SDL_GPU_BLENDOP_ADD, .enable_color_write_mask = true, .color_write_mask = 7}};
    SDL_GPUGraphicsPipelineCreateInfo info = {
        .vertex_shader = vertex, .fragment_shader = pixel, .vertex_input_state = {&buffer, 1, attributes, 2},
        .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
        .target_info = {.color_target_descriptions = &target, .num_color_targets = 1}};
    SDL_GPUGraphicsPipeline *p;
    CHECK(p = SDL_CreateGPUGraphicsPipeline(gpu, &info));
    return p;
}
static void draw_overlay(Object *back_buffer) {
    enum { MOST = 3 << 16 };    /* corners at a time, well below the size of the shared buffer */
    static SDL_GPUGraphicsPipeline *pipeline;
    if (overlay_count > overlay_first && !pipeline) pipeline = overlay_pipeline();
    for (u32 from = overlay_first; from < overlay_count; from += MOST) {
        u32 count = SDL_min(overlay_count - from, MOST), size = count * (u32)sizeof *overlay;
        reserve(size + 16);
        SDL_GPUBufferBinding vertices = {.buffer = stream};
        memcpy(stream_space(size, &vertices.offset), overlay + from, size);
        SDL_GPUColorTargetInfo color = {.texture = texture(back_buffer->texture), .load_op = SDL_GPU_LOADOP_LOAD};
        SDL_GPURenderPass *p = SDL_BeginGPURenderPass(draws, &color, 1, NULL);
        CHECK(p);
        SDL_BindGPUGraphicsPipeline(p, pipeline);
        SDL_BindGPUVertexBuffers(p, 0, &vertices, 1);
        float area[4] = {(float)back_buffer->texture->width, (float)back_buffer->texture->height};
        SDL_PushGPUVertexUniformData(draws, 0, area, sizeof area);
        SDL_DrawGPUPrimitives(p, count, 1, 0, 0);
        SDL_EndGPURenderPass(p);
    }
    overlay_count = overlay_first;
    overlay_first = 0;
}

typedef struct { SDL_GPUCommandBuffer *commands; SDL_GPUTexture *texture; u32 width, height; } Swapchain;
static void acquire(void *data) {
    Swapchain *s = data;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(s->commands, sdl_window, &s->texture, &s->width, &s->height)) once("no image to draw on");
}
void gpu_present(Object *back_buffer) {
    static bool showing;
    begin_frame();
    resolve(back_buffer->texture);
    draw_overlay(back_buffer);
    Object *picture = with_gamma(back_buffer->texture);
    take_shot(picture);
    texture(picture);
    submit(false);
    /* What follows waits for the screen, which is when the game's other threads get to work. One of them
     * draws the loading screen, so the picture goes to the screen with commands of its own, one at a time. */
    while (showing) { rc_unlock(); SDL_Delay(1); rc_lock(); }
    showing = true;
    Swapchain s = {0};
    CHECK(s.commands = SDL_AcquireGPUCommandBuffer(gpu));
    rc_unlock();
    SDL_RunOnMainThread(acquire, &s, true);
    rc_lock();
    if (s.texture && picture->gpu) {
        /* Keep the shape of the picture. */
        u32 w = picture->width, h = picture->height;
        u32 to_w = s.width, to_h = (u32)((u64)s.width * h / w);
        if (to_h > s.height) { to_h = s.height; to_w = (u32)((u64)s.height * w / h); }
        SDL_GPUBlitInfo info = {
            .source = {.texture = picture->gpu, .w = w, .h = h},
            .destination = {.texture = s.texture, .x = (s.width - to_w) / 2, .y = (s.height - to_h) / 2, .w = to_w, .h = to_h},
            .load_op = SDL_GPU_LOADOP_CLEAR, .filter = SDL_GPU_FILTER_LINEAR};
        SDL_BlitGPUTexture(s.commands, &info);
    }
    CHECK(SDL_SubmitGPUCommandBuffer(s.commands));
    showing = false;
    if (getenv("RECOMP_LOG_FRAMES") && gpu_frame % 60 == 0) rc_log("frame %u, %u draws", gpu_frame, draw_count);
    draw_count = 0;
    const char *limit = getenv("RECOMP_FRAMES");
    if (limit && gpu_frame >= strtoul(limit, NULL, 10)) { SDL_WaitForGPUIdle(gpu); fflush(NULL); _Exit(0); }
}

void gpu_release(Object *o) {
    switch (o->kind) {
    case K_TEXTURE: case K_CUBE:
        if (pass.color == o || pass.depth == o) { end_pass(); pass.color = pass.depth = NULL; }
        SDL_ReleaseGPUTexture(gpu, o->gpu);
        if (o->many) SDL_ReleaseGPUTexture(gpu, o->many);
        o->many = NULL;
        break;
    case K_VERTICES: case K_INDICES:
        if (((Buffer *)o->gpu)->own) SDL_ReleaseGPUBuffer(gpu, ((Buffer *)o->gpu)->own);
        free(o->gpu);
        break;
    default: break;     /* shaders stay in the cache */
    }
    o->gpu = NULL;
}

static void claim(void *ok) {
    bool claimed = SDL_ClaimWindowForGPUDevice(gpu, sdl_window);
    if (claimed) {
        const char *vsync = getenv("PSY_RECOMP_VSYNC");
        if (vsync && vsync[0] == '0' && SDL_WindowSupportsGPUPresentMode(gpu, sdl_window, SDL_GPU_PRESENTMODE_IMMEDIATE))
            SDL_SetGPUSwapchainParameters(gpu, sdl_window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_IMMEDIATE);
    }
    *(bool *)ok = claimed;
}
static SDL_GPUTexture *make_blank(SDL_GPUTextureType type, u32 layers) {
    SDL_GPUTextureCreateInfo info = {.type = type, .format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, .width = 1, .height = 1, .layer_count_or_depth = layers, .num_levels = 1};
    SDL_GPUTexture *t = SDL_CreateGPUTexture(gpu, &info);
    CHECK(t);
    /* Direct3D reads an unset texture as opaque black. */
    for (u32 i = 0; i < layers; i++) {
        SDL_GPUColorTargetInfo target = {.texture = t, .layer_or_depth_plane = i, .clear_color = {0, 0, 0, 1}, .load_op = SDL_GPU_LOADOP_CLEAR};
        SDL_EndGPURenderPass(SDL_BeginGPURenderPass(draws, &target, 1, NULL));
    }
    return t;
}
bool gpu_open(const Object *back_buffer) {
    SDL_PropertiesID props = SDL_CreateProperties();
#ifdef __APPLE__
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_MSL_BOOLEAN, true);
    /* Older Intel Macs. SDL allows them to programs that don't draw to sRGB textures, and this never does. */
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_METAL_ALLOW_MACFAMILY1_BOOLEAN, true);
#else
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_SPIRV_BOOLEAN, true);
#endif
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN, getenv("RECOMP_GPU_DEBUG") != NULL);
    gpu = SDL_CreateGPUDeviceWithProperties(props);
    SDL_DestroyProperties(props);
    bool ok = false;
    if (gpu) SDL_RunOnMainThread(claim, &ok, true);
    if (!ok) { rc_log("no graphics: %s", SDL_GetError()); return false; }
    static const SDL_GPUTextureFormat depths[] = {SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT, SDL_GPU_TEXTUREFORMAT_D32_FLOAT_S8_UINT};
    for (int i = 0; i < 2 && !depth_format; i++)
        if (SDL_GPUTextureSupportsFormat(gpu, depths[i], SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET)) depth_format = depths[i];
    if (!SDL_GPUTextureSupportsFormat(gpu, SDL_GPU_TEXTUREFORMAT_BC1_RGBA_UNORM, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_SAMPLER)) {
        rc_log("no graphics: this card can't read the game's textures (DXT)");
        return false;
    }
    SDL_GPUBufferCreateInfo info = {.usage = SDL_GPU_BUFFERUSAGE_VERTEX | SDL_GPU_BUFFERUSAGE_INDEX, .size = STREAM};
    SDL_GPUTransferBufferCreateInfo upload = {.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = STREAM};
    CHECK(stream = SDL_CreateGPUBuffer(gpu, &info));
    CHECK(stream_upload = SDL_CreateGPUTransferBuffer(gpu, &upload));
    upload.size = 16;
    CHECK(stream_start = SDL_CreateGPUTransferBuffer(gpu, &upload));
    for (u32 n = 2; n <= 8; n *= 2)
        if (SDL_GPUTextureSupportsSampleCount(gpu, texture_format(FMT_A8R8G8B8), sample_count(n)) &&
            SDL_GPUTextureSupportsSampleCount(gpu, depth_format, sample_count(n))) sample_counts |= n;
    usual_samples = samples_of(back_buffer->texture);
    if (back_buffer->texture->samples) rc_log("anti-aliasing with %u samples", usual_samples);
    open_notes();
    start_workers();
    begin_frame();
    blank = make_blank(SDL_GPU_TEXTURETYPE_2D, 1);
    blank_cube = make_blank(SDL_GPU_TEXTURETYPE_CUBE, 6);
    rc_log("drawing with %s", SDL_GetGPUDeviceDriver(gpu));
    return true;
}
void gpu_resize(int width, int height) { (void)width, (void)height; }
