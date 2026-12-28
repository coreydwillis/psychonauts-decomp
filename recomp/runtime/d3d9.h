/* Direct3D 9 objects as the runtime sees them, shared with the drawing backend. */
#ifndef PSY_RECOMP_D3D9_H
#define PSY_RECOMP_D3D9_H

#include "plugin.h"
#include "shims.h"

enum {
    FMT_R8G8B8 = 20, FMT_A8R8G8B8 = 21, FMT_X8R8G8B8 = 22, FMT_R5G6B5 = 23, FMT_X1R5G5B5 = 24, FMT_A1R5G5B5 = 25,
    FMT_A4R4G4B4 = 26, FMT_A8 = 28, FMT_L8 = 50, FMT_A8L8 = 51, FMT_V8U8 = 60, FMT_X8L8V8U8 = 62,
    FMT_Q8W8V8U8 = 63, FMT_D24S8 = 75, FMT_D24X8 = 77, FMT_D16 = 80, FMT_INDEX16 = 101, FMT_INDEX32 = 102,
    FMT_DXT1 = 0x31545844, FMT_DXT3 = 0x33545844, FMT_DXT5 = 0x35545844
};
enum { USAGE_TARGET = 1, USAGE_DEPTH = 2, USAGE_DYNAMIC = 0x200, USAGE_MIPS = 0x400 };

enum Kind { K_D3D, K_DEVICE, K_TEXTURE, K_CUBE, K_SURFACE, K_VERTICES, K_INDICES, K_DECL, K_VSHADER, K_PSHADER,
            K_QUERY, K_XBUFFER, K_XTABLE, K_KINDS };

typedef struct { u32 memory, pitch, size, width, height; bool dirty; } Level;
typedef struct { u16 stream, offset; u8 type, method, usage, index; } Element;

typedef struct Object {
    enum Kind kind;
    u32 va;             /* address of the object the game holds */
    s32 refs;           /* held by the game */
    s32 bound;          /* held by the device's state */
    void *gpu;          /* belongs to the backend */

    /* textures; a surface of its own is a texture with one level */
    u32 width, height, levels, format, usage, pool;
    Level level[6][14];
    bool dirty;
    u32 samples;        /* per pixel, as asked for. 0 without anti-aliasing */
    void *many;         /* the backend's picture with all samples. `gpu` then has their average, */
    bool unresolved;    /* unless it was drawn to since */

    /* surfaces */
    struct Object *texture;
    u32 face, at;
    bool owns_texture;

    /* vertex and index buffers */
    u32 memory, size;
    u32 version;            /* goes up when the game locks it for writing */
    u32 changed_frame;      /* and the frame that last happened in */

    /* declarations and shaders */
    Element elements[32];
    int element_count;
    u32 *code;
    u32 code_size;
} Object;

typedef struct { u32 x, y, width, height; float near_z, far_z; } Viewport;

typedef struct {
    u32 render[256];
    u32 stage[8][33];
    u32 sampler[16][14];
    Object *texture[16];
    Object *target, *depth;
    Viewport viewport;
    s32 scissor[4];
    Object *decl, *vshader, *pshader;
    struct { Object *buffer; u32 offset, stride; } stream[8];
    Object *indices;
    float vconst[256][4], pconst[32][4];
    u32 vconst_version, pconst_version;
} State;

/* user_vertices/user_indices are set for the DrawPrimitiveUP calls. */
typedef struct {
    u32 type, primitives, vertices, first_index, min_index, vertex_range;
    s32 base_vertex;
    bool indexed;
    const void *user_vertices, *user_indices;
    u32 user_stride, user_index_size;
} Draw;

/* Backend ------------------------------------------------------------------------ */
bool gpu_open(const Object *back_buffer);
void gpu_resize(int width, int height);
void gpu_draw(const State *s, const Draw *d);
void gpu_clear(const State *s, u32 flags, u32 color, float z, u32 stencil, int rects, const s32 *rect);
void gpu_copy(Object *from, const s32 *from_rect, Object *to, const s32 *to_rect, bool smooth); /* surfaces */
bool gpu_read(Object *surface, void *out, u32 pitch);
void gpu_add_shader(Object *shader);     /* prepare for drawing with it */
void gpu_overlay_start(void);            /* what gpu_overlay() adds from here on is for the next gpu_present() */
void gpu_overlay(const RecompCorner *corners, u32 count);     /* triangles over the picture */
void gpu_gamma(const u16 *ramp);          /* 256 values each for red, green and blue; NULL for none */
void gpu_present(Object *back_buffer);
void gpu_release(Object *o);
extern u32 gpu_frame;

u32 format_pitch(u32 format, u32 width);
u32 format_rows(u32 format, u32 height);
int vertices_for(u32 type, u32 primitives);

#endif
