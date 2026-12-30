/* Draws small scenes through the same Direct3D calls the game makes and checks the pixels.
 * It needs a display and a graphics card or a software one, but no game files. */
#include "d3d9.h"
#include "no_guest.h"
#include "window.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

enum { SIZE = 64 };
static Cpu *c;
static u32 device, scratch, vs, declaration;

static u32 import(const char *name, int argc, const u32 *argv) {
    for (const RcShim *s = d3d_shims; s->name; s++)
        if (!strcmp(s->name, name)) return rc_invoke(c, rc_host_function(name, s->fn), argc, argv);
    rc_fatal(c, "no %s", name);
}
#define IMPORT(name, ...) import(name, sizeof (u32[]){__VA_ARGS__} / 4, (u32[]){__VA_ARGS__})
/* Method `slot` of a COM object, counted from 0 as in Microsoft's headers. */
#define CALL(object, slot, ...) \
    rc_invoke(c, rd32(c, rd32(c, object) + 4 * (slot)), sizeof (u32[]){object, ##__VA_ARGS__} / 4, (u32[]){object, ##__VA_ARGS__})
/* The same for a method that returns an object through its last argument. */
#define MAKE(object, slot, ...) (CALL(object, slot, __VA_ARGS__, scratch), rd32(c, scratch))

static u32 bits(float f) { u32 v; memcpy(&v, &f, 4); return v; }
static u32 guest(const void *data, size_t size) {
    u32 va = gmalloc((u32)size);
    memcpy(GPTR(u8, va), data, size);
    return va;
}
#define GUEST(...) guest((u32[]){__VA_ARGS__}, sizeof (u32[]){__VA_ARGS__})
#define GUEST_FLOATS(...) guest((float[]){__VA_ARGS__}, sizeof (float[]){__VA_ARGS__})
static void state(u32 which, u32 v) { CALL(device, 57, which, v); }

/* Shader bytecode. */
enum { TEMP, INPUT, CONST, ADDRESS, POSITION = 4, COLOR_OUT, TEXCOORD_OUT, TARGET = 8, SAMPLER = 10 };
#define TEXTURE ADDRESS
#define REGISTER(type, n) (0x80000000u | ((type) & 7u) << 28 | ((type) & 0x18u) << 8 | (n))
#define TO(type, n) (REGISTER(type, n) | 0xF0000)
#define TO_MASK(type, n, mask) (REGISTER(type, n) | (mask) << 16)
#define FROM(type, n) (REGISTER(type, n) | 0xE40000)
#define FROM_X(type, n) (REGISTER(type, n))
#define OP(code, length) ((code) | (length) << 24)
#define TWICE (1u << 24)
#define TOGETHER 0x40000000u
#define END 0xFFFFu
enum { MOV = 1, MUL = 5, M4X4 = 20, DCL = 31, MOVA = 46, TEX = 66 };
#define DECLARE(usage, reg) OP(DCL, 2), 0x80000000u | (usage), TO(INPUT, reg)

typedef struct { float x, y, z; u32 color; float u, v; } Vertex;
static Vertex corners[4];
static void quad(float x0, float y0, float x1, float y1, float z, u32 color) {
    const float x[4] = {x0, x1, x1, x0}, y[4] = {y0, y0, y1, y1};
    for (int i = 0; i < 4; i++) corners[i] = (Vertex){x[i], y[i], z, color, i == 1 || i == 2, i > 1};
}
static void draw(void) {    /* a fan from the caller's memory; clockwise as long as x0 < x1 */
    u32 va = guest(corners, sizeof corners);
    CALL(device, 83, 6, 2, va, sizeof(Vertex));
    gfree(va);
}

static u32 picture[SIZE * SIZE];
static void read_target(u32 target) {
    u32 plain = (CALL(device, 36, SIZE, SIZE, 21, 2, scratch, 0), rd32(c, scratch));
    EXPECT(!CALL(device, 32, target, plain), "GetRenderTargetData failed");
    CALL(plain, 13, scratch, 0, 0);
    u32 pitch = rd32(c, scratch), at = rd32(c, scratch + 4);
    for (u32 y = 0; y < SIZE; y++) memcpy(picture + y * SIZE, GPTR(u8, at + y * pitch), SIZE * 4);
    CALL(plain, 14);
    CALL(plain, 2);
}
static void pixel(int line, int x, int y, u32 want) {
    u32 got = picture[y * SIZE + x];
    for (int i = 0; i < 32; i += 8)
        if (abs((int)(got >> i & 255) - (int)(want >> i & 255)) > 2) {
            printf("line %d: pixel %d,%d is %08x, not %08x\n", line, x, y, got, want);
            failures++;
            return;
        }
}
#define PIXEL(x, y, want) pixel(__LINE__, x, y, want)
#define CLEAR(flags, color) CALL(device, 43, 0, 0, flags, color, bits(1), 0)

static void test(void) {
    u32 d3d = IMPORT("Direct3DCreate9", 32);
    u32 parameters = GUEST(SIZE, SIZE, 22, 1, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0);
    if (CALL(d3d, 16, 0, 1, 1, 0x40, parameters, scratch)) { puts("no device"); failures++; return; }
    device = rd32(c, scratch);

    u32 target = (CALL(device, 28, SIZE, SIZE, 21, 0, 0, 0, scratch, 0), rd32(c, scratch));
    u32 depth = (CALL(device, 29, SIZE, SIZE, 75, 0, 0, 1, scratch, 0), rd32(c, scratch));
    CALL(device, 37, 0, target);
    CALL(device, 39, depth);
    CALL(device, 47, GUEST(0, 0, SIZE, SIZE, 0, bits(1)));
    state(22, 3);           /* cull counter-clockwise */

    /* Position through a matrix, colour times a constant found through the address register. */
    vs = MAKE(device, 91, GUEST(
        0xFFFE0200, DECLARE(0, 0), DECLARE(10, 1), DECLARE(5, 2),
        OP(MOVA, 2), TO_MASK(ADDRESS, 0, 1u), FROM_X(CONST, 0),
        OP(M4X4, 3), TO(POSITION, 0), FROM(INPUT, 0), FROM(CONST, 4),
        OP(MUL, 4), TO(COLOR_OUT, 0), FROM(INPUT, 1), FROM(CONST, 8) | 0x2000, FROM_X(ADDRESS, 0),
        OP(MOV, 2), TO(TEXCOORD_OUT, 0), FROM(INPUT, 2), END));
    u32 textured = MAKE(device, 106, GUEST(
        0xFFFF0200, DECLARE(0, 0), OP(DCL, 2), 0x80000000u, TO(TEXTURE, 0), OP(DCL, 2), 0x90000000u, TO(SAMPLER, 0),
        OP(TEX, 3), TO(TEMP, 0), FROM(TEXTURE, 0), FROM(SAMPLER, 0),
        OP(MUL, 3), TO(TEMP, 0), FROM(TEMP, 0), FROM(INPUT, 0),
        OP(MOV, 2), TO(TARGET, 0), FROM(TEMP, 0), END));
    /* 1.1, with a doubled colour and an alpha written by the instruction paired with it. */
    u32 old = MAKE(device, 106, GUEST(
        0xFFFF0101, TEX, TO(TEXTURE, 0),
        MUL, TO_MASK(TEMP, 0, 7u) | TWICE, FROM(TEXTURE, 0), FROM(INPUT, 0),
        MOV | TOGETHER, TO_MASK(TEMP, 0, 8u), FROM(CONST, 0), END));
    declaration = MAKE(device, 86, guest((u16[]){0, 0, 2, 0, 0, 12, 4, 10, 0, 16, 1, 5, 0xFF, 0, 17, 0}, 32));
    CALL(device, 87, declaration);
    CALL(device, 92, vs);
    CALL(device, 94, 0, GUEST_FLOATS(1, 0, 0, 0), 1);
    CALL(device, 94, 4, GUEST_FLOATS(1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0,  0, 0, 0, 1), 4);
    CALL(device, 94, 8, GUEST_FLOATS(0, 0, 0, 0,  1, 1, 1, 1), 2);
    CALL(device, 109, 0, GUEST_FLOATS(0, 0, 0, 0.5f), 1);

    /* A 2x2 texture: white, red over green, blue. The smaller level is their average. */
    u32 texture = (CALL(device, 23, 2, 2, 2, 0, 21, 1, scratch, 0), rd32(c, scratch));
    CALL(texture, 19, 0, scratch, 0, 0);
    u32 pitch = rd32(c, scratch), at = rd32(c, scratch + 4);
    memcpy(GPTR(u8, at), (u32[]){0xFFFFFFFF, 0xFFFF0000}, 8);
    memcpy(GPTR(u8, at + pitch), (u32[]){0xFF00FF00, 0xFF0000FF}, 8);
    CALL(texture, 20, 0);
    EXPECT(!IMPORT("D3DXFilterTexture", texture, 0, 0, ~0u), "D3DXFilterTexture failed");
    CALL(device, 65, 0, texture);

    /* Point lists expand to screen-space quads with generated texture coordinates.
     * The indexed case also exercises a nonzero minimum index in user memory. */
    CALL(device, 107, textured);
    state(154, bits(32)); state(156, 1); state(157, 0);
    Vertex points[] = {{-0.75f, 0.75f, 0.5f, 0xFFFFFFFF, 0, 0}, {0, 0, 0.5f, 0xFFFFFFFF, 0, 0}};
    u32 point_data = guest(points, sizeof points);
    u32 point_index = guest((u16[]){1}, sizeof(u16));
    CLEAR(3, 0xFF000000);
    CALL(device, 84, 1, 1, 1, 1, point_index, 101, point_data, sizeof(Vertex));
    read_target(target);
    PIXEL(23, 23, 0xFFFFFFFF);
    PIXEL(40, 23, 0xFFFF0000);
    PIXEL(23, 40, 0xFF00FF00);
    PIXEL(40, 40, 0xFF0000FF);
    PIXEL(10, 32, 0xFF000000);

    /* With scaling enabled and A=1, half a camera unit is half the viewport height. */
    state(154, bits(0.5f)); state(157, 1);
    state(158, bits(1)); state(159, 0); state(160, 0);
    CLEAR(3, 0xFF000000);
    CALL(device, 83, 1, 1, point_data + sizeof(Vertex), sizeof(Vertex));
    read_target(target);
    if (picture[23 * SIZE + 23] == 0xFF000000) {
        int lit = 0, left = SIZE, top = SIZE, right = 0, bottom = 0;
        for (int y = 0; y < SIZE; y++) for (int x = 0; x < SIZE; x++)
            if (picture[y * SIZE + x] != 0xFF000000) {
                lit++; if (x < left) left = x; if (x > right) right = x;
                if (y < top) top = y; if (y > bottom) bottom = y;
            }
        printf("scaled point: %d pixels, bounds %d,%d to %d,%d\n", lit, left, top, right, bottom);
    }
    PIXEL(23, 23, 0xFFFFFFFF);
    PIXEL(40, 40, 0xFF0000FF);
    PIXEL(10, 32, 0xFF000000);
    state(154, bits(1)); state(156, 0); state(157, 0);
    gfree(point_data); gfree(point_index);

    CLEAR(3, 0xFF203040);
    CALL(device, 107, textured);
    quad(-1, 1, 0, -1, 0.5f, 0xFFFFFFFF);
    draw();
    read_target(target);
    PIXEL(8, 16, 0xFFFFFFFF);
    PIXEL(24, 16, 0xFFFF0000);
    PIXEL(8, 48, 0xFF00FF00);
    PIXEL(24, 48, 0xFF0000FF);
    PIXEL(48, 32, 0xFF203040);

    /* The smaller level, a vertex colour, and the depth test against the first quad. */
    CALL(device, 69, 0, 7, 1);
    CALL(device, 69, 0, 9, 1);
    quad(-1, 1, 1, -1, 0.75f, 0xFFFF8000);
    draw();
    read_target(target);
    PIXEL(8, 16, 0xFFFFFFFF);
    PIXEL(48, 32, 0xFF804000);

    /* The same by moving the choice between the levels, which is far below 0 here, by 6. */
    CALL(device, 69, 0, 9, 0);
    CALL(device, 69, 0, 8, bits(6));
    CLEAR(3, 0xFF000000);
    draw();
    read_target(target);
    PIXEL(48, 32, 0xFF804000);
    CALL(device, 69, 0, 8, 0);
    draw();
    read_target(target);
    PIXEL(8, 16, 0xFFFF8000);
    CALL(device, 69, 0, 9, 1);

    /* Pixel shader 1.1, over everything. */
    CALL(device, 107, old);
    state(7, 0);
    quad(-1, 1, 1, -1, 0.75f, 0xFFFF8000);
    draw();
    read_target(target);
    PIXEL(8, 16, 0x80FF8000);
    PIXEL(48, 32, 0x80FF8000);

    /* Alpha test, blending and the other winding, each on a clean target. */
    CLEAR(3, 0xFF000000);
    state(15, 1); state(24, 0x90); state(25, 5);        /* only alpha above 0x90 */
    draw();
    state(15, 0);
    state(27, 1); state(19, 5); state(20, 6);           /* by source alpha */
    quad(-1, 1, 0, -1, 0.5f, 0xFFFF8000);
    draw();
    state(27, 0);
    quad(1, 1, 0, -1, 0.5f, 0xFFFFFFFF);                /* faces away */
    draw();
    read_target(target);
    PIXEL(8, 16, 0xBF804000);
    PIXEL(48, 32, 0xFF000000);

    /* Clear one rectangle. */
    CALL(device, 43, 1, GUEST(16, 16, 32, 32), 1, 0xFF123456, bits(1), 0);
    read_target(target);
    PIXEL(24, 24, 0xFF123456);
    PIXEL(48, 32, 0xFF000000);

    /* Buffers: 16-bit indices that start in the middle, from vertex 4 on. */
    u32 vertices = (CALL(device, 26, 8 * sizeof(Vertex), 0, 0, 1, scratch, 0), rd32(c, scratch));
    u32 indices = (CALL(device, 27, 24, 0, 101, 1, scratch, 0), rd32(c, scratch));
    quad(0, 1, 1, -1, 0.5f, 0xFF008000);
    CALL(vertices, 11, 0, 0, scratch, 0);
    memcpy(GPTR(u8, rd32(c, scratch) + 4 * sizeof(Vertex)), corners, sizeof corners);
    CALL(vertices, 12);
    CALL(indices, 11, 0, 0, scratch, 0);
    memcpy(GPTR(u8, rd32(c, scratch)), (u16[]){9, 9, 9, 9, 9, 9, 0, 1, 2, 0, 2, 3}, 24);
    CALL(indices, 12);
    CALL(device, 100, 0, vertices, 0, sizeof(Vertex));
    CALL(device, 104, indices);
    CALL(device, 82, 4, 4, 0, 4, 6, 2);
    read_target(target);
    PIXEL(48, 8, 0x80008000);
    PIXEL(48, 56, 0x80008000);
    PIXEL(24, 24, 0xFF123456);

    /* A large buffer that is rewritten between two draws of one frame. Each keeps its own data. */
    enum { LARGE = 5 << 20 };
    u32 large = (CALL(device, 26, LARGE, 0x200, 0, 0, scratch, 0), rd32(c, scratch));
    CALL(device, 100, 0, large, 0, sizeof(Vertex));
    CALL(device, 104, 0);
    CLEAR(3, 0xFF000000);
    for (int i = 0; i < 2; i++) {
        quad((float)i - 1, 1, (float)i, -1, 0.5f, i ? 0xFF000080 : 0xFF800000);
        CALL(large, 11, 0, 0, scratch, 0x2000);
        memcpy(GPTR(u8, rd32(c, scratch)), corners, sizeof corners);
        CALL(large, 12);
        CALL(device, 81, 6, 0, 2);
    }
    read_target(target);
    PIXEL(8, 32, 0x80800000);
    PIXEL(48, 32, 0x80000080);

    /* Copy to the window. */
    u32 back = (CALL(device, 18, 0, 0, 0, scratch), rd32(c, scratch));
    CALL(device, 34, target, 0, back, 0, 2);
    CALL(device, 17, 0, 0, 0, 0);
}

/* Every instruction the translator knows, with the result worked out by hand. */
static void instructions(void) {
    static const float a[4] = {0.5f, 0.25f, 0.75f, 0.5f}, b[4] = {0.25f, 0.5f, 0.5f, 0.25f}, k[4] = {0.125f, 0.25f, 0, 0.25f};
    static const struct { const char *name; u32 op, sources; float want[4]; } list[] = {
        {"mov", 1, 1, {0.5f, 0.25f, 0.75f, 0.5f}}, {"add", 2, 2, {0.75f, 0.75f, 1, 0.75f}},
        {"sub", 3, 2, {0.25f, 0, 0.25f, 0.25f}}, {"mad", 4, 3, {0.25f, 0.375f, 0.375f, 0.375f}},
        {"mul", 5, 2, {0.125f, 0.125f, 0.375f, 0.125f}}, {"rcp", 6, 1, {1, 1, 1, 1}}, {"rsq", 7, 1, {1, 1, 1, 1}},
        {"dp3", 8, 2, {0.625f, 0.625f, 0.625f, 0.625f}}, {"dp4", 9, 2, {0.75f, 0.75f, 0.75f, 0.75f}},
        {"min", 10, 2, {0.25f, 0.25f, 0.5f, 0.25f}}, {"max", 11, 2, {0.5f, 0.5f, 0.75f, 0.5f}},
        {"slt", 12, 2, {0, 1, 0, 0}}, {"sge", 13, 2, {1, 0, 1, 1}}, {"exp", 14, 1, {1, 1, 1, 1}}, {"log", 15, 1, {0, 0, 0, 0}},
        {"lit", 16, 1, {1, 0.5f, 0.5f, 1}}, {"dst", 17, 2, {1, 0.125f, 0.75f, 0.25f}},
        {"lrp", 18, 3, {0.1875f, 0.3125f, 0.375f, 0.25f}}, {"frc", 19, 1, {0.5f, 0.25f, 0.75f, 0.5f}},
        {"pow", 32, 2, {0.8409f, 0.8409f, 0.8409f, 0.8409f}}, {"crs", 33, 2, {0, 0, 0.1875f, 0}},
        {"abs", 35, 1, {0.5f, 0.25f, 0.75f, 0.5f}}, {"nrm", 36, 1, {0.5345f, 0.2673f, 0.8018f, 0.5345f}},
        {"cmp", 88, 3, {0.25f, 0.5f, 0.5f, 0.25f}}, {"dp2add", 90, 3, {0.5f, 0.5f, 0.5f, 0.5f}}};
    u32 values = gmalloc(48);
    memcpy(GPTR(u8, values), a, 16);
    memcpy(GPTR(u8, values + 16), b, 16);
    memcpy(GPTR(u8, values + 32), k, 16);
    u32 target = MAKE(device, 38, 0);
    CALL(device, 109, 1, values, 3);
    quad(-1, 1, 1, -1, 0.5f, 0xFFFFFFFF);
    for (size_t i = 0; i < sizeof list / sizeof *list; i++) {
        u32 code[12] = {0xFFFF0200, OP(list[i].op, 1 + list[i].sources), TO(TEMP, 0)}, n = 3;
        for (u32 j = 0; j < list[i].sources; j++) code[n++] = FROM(CONST, 1 + j);
        code[n++] = OP(MOV, 2); code[n++] = TO(TARGET, 0); code[n++] = FROM(TEMP, 0); code[n] = END;
        u32 ps = MAKE(device, 106, guest(code, sizeof code));
        CALL(device, 107, ps);
        state(28, i & 1);   /* fog; the vertex shader leaves it at none */
        CLEAR(3, 0x12345678);
        draw();
        read_target(target);
        u32 want = 0;
        for (int j = 0; j < 4; j++) want |= (u32)(list[i].want[j] * 255 + 0.5f) << (j == 3 ? 24 : 16 - 8 * j);
        int before = failures;
        PIXEL(32, 32, want);
        if (failures != before) printf("    in %s\n", list[i].name);
    }
    state(28, 0);

    /* Texture instructions of 1.1, on unset textures, which read as opaque black. */
    CALL(device, 65, 0, 0);
    static const u32 stages[][16] = {
        {0xFFFF0101, TEX, TO(TEXTURE, 0), 67, TO(TEXTURE, 1), FROM(TEXTURE, 0), MOV, TO(TEMP, 0), FROM(TEXTURE, 1), END},
        {0xFFFF0101, TEX, TO(TEXTURE, 0), 71, TO(TEXTURE, 1), FROM(TEXTURE, 0), 72, TO(TEXTURE, 2), FROM(TEXTURE, 0),
         MOV, TO(TEMP, 0), FROM(TEXTURE, 2), END},
        {0xFFFF0101, TEX, TO(TEXTURE, 0), 73, TO(TEXTURE, 1), FROM(TEXTURE, 0), 73, TO(TEXTURE, 2), FROM(TEXTURE, 0),
         77, TO(TEXTURE, 3), FROM(TEXTURE, 0), MOV, TO(TEMP, 0), FROM(TEXTURE, 3), END}};
    for (int i = 0; i < 3; i++) {
        u32 ps = MAKE(device, 106, guest(stages[i], sizeof stages[i]));
        CALL(device, 107, ps);
        CLEAR(3, 0x12345678);
        draw();
        read_target(target);
        PIXEL(32, 32, 0xFF000000);
    }
}

/* The size a texture gets that the game asks for with this one. */
static void size(int line, u32 w, u32 h, u32 usage, u32 want_w, u32 want_h) {
    u32 t = (CALL(device, 23, w, h, 1, usage, 21, 0, scratch, 0), rd32(c, scratch));
    CALL(t, 17, 0, scratch);
    if (rd32(c, scratch + 24) != want_w || rd32(c, scratch + 28) != want_h) {
        printf("line %d: a %ux%u texture is %ux%u, not %ux%u\n", line, w, h, rd32(c, scratch + 24), rd32(c, scratch + 28), want_w, want_h);
        failures++;
    }
    CALL(t, 2);
}
#define TEXTURE_SIZE(...) size(__LINE__, __VA_ARGS__)

/* A white triangle on black with a sloping edge. Returns how many pixels are neither. */
static int soft_pixels(u32 target) {
    CLEAR(3, 0xFF000000);
    quad(-1, 1, 1, -1, 0.5f, 0xFFFFFFFF);
    corners[1].x = 0.2f;        /* the fan's first triangle now has a steep right side */
    corners[2] = corners[3];
    draw();
    read_target(target);
    int soft = 0;
    for (int i = 0; i < SIZE * SIZE; i++) soft += (picture[i] & 255) > 8 && (picture[i] & 255) < 247;
    return soft;
}

/* What the launcher's settings change. It gives them to the game as environment variables. */
static void settings(void) {
    static const u32 color_code[] = {0xFFFF0200, DECLARE(0, 0), OP(MOV, 2), TO(TARGET, 0), FROM(INPUT, 0), END};
    u32 plain_color = MAKE(device, 106, guest(color_code, sizeof color_code));
    CALL(device, 107, plain_color);

    TEXTURE_SIZE(128, 128, 1, 128, 128);
    setenv("PSY_GFX_SHADOW_RES", "4", 1);
    setenv("PSY_GFX_BLUR_QUALITY", "2", 1);
    TEXTURE_SIZE(128, 128, 1, 512, 512);
    TEXTURE_SIZE(64, 64, 1, 256, 256);
    TEXTURE_SIZE(128, 128, 0, 128, 128);        /* not one that is drawn to */
    TEXTURE_SIZE(256, 256, 1, 256, 256);
    TEXTURE_SIZE(320, 240, 1, 640, 480);
    TEXTURE_SIZE(80, 60, 1, 160, 120);

    /* Anti-aliasing: edges are mixed, and what is copied or read is the mixed picture. */
    u32 plain = (CALL(device, 28, SIZE, SIZE, 21, 0, 0, 0, scratch, 0), rd32(c, scratch));
    u32 fine = (CALL(device, 28, SIZE, SIZE, 21, 4, 0, 0, scratch, 0), rd32(c, scratch));
    u32 depth = (CALL(device, 29, SIZE, SIZE, 75, 4, 0, 1, scratch, 0), rd32(c, scratch));
    CALL(device, 37, 0, plain);
    CALL(device, 39, 0);
    EXPECT(!soft_pixels(plain), "a plain picture has soft edges");
    CALL(device, 37, 0, fine);
    CALL(device, 39, depth);
    state(7, 1);
    int soft = soft_pixels(fine);
    EXPECT(soft > SIZE / 4, "only %d soft pixels", soft);
    PIXEL(4, 4, 0xFFFFFFFF);
    PIXEL(60, 60, 0xFF000000);
    CALL(device, 34, fine, 0, plain, 0, 2);
    read_target(plain);
    PIXEL(4, 4, 0xFFFFFFFF);

    /* Part of it cleared, and the depth test, both with samples. */
    CALL(device, 43, 1, GUEST(16, 16, 32, 32), 1, 0xFF123456, bits(1), 0);
    quad(-1, 1, 1, -1, 0.75f, 0xFF00FF00);
    draw();
    read_target(fine);
    PIXEL(4, 4, 0xFFFFFFFF);
    PIXEL(60, 60, 0xFF00FF00);

    /* Holes cut out by alpha get as many samples as the alpha says. */
    state(15, 1); state(24, 0x40); state(25, 7);
    CLEAR(3, 0xFF000000);
    quad(-1, 1, 1, -1, 0.5f, 0x80FFFFFF);
    draw();
    read_target(fine);
    int light = 0;
    for (int i = 0; i < SIZE * SIZE; i++) light += (int)(picture[i] & 255);
    light /= SIZE * SIZE;
    EXPECT(light > 90 && light < 165, "half transparent white over black is %d", light);
    state(15, 0);

    /* Samples in the window: none, the game's own number, and the launcher's. */
    u32 parameters[14] = {SIZE, SIZE, 22, 1, 0, 0, 1, 1, 1};
    for (int i = 0; i < 3; i++) {
        parameters[4] = i == 1 ? 4 : 0;
        if (i == 2) setenv("PSY_GFX_MSAA", "4", 1);
        EXPECT(!CALL(device, 16, guest(parameters, sizeof parameters)), "Reset failed");
        state(22, 3); state(7, 0);
        CALL(device, 47, GUEST(0, 0, SIZE, SIZE, 0, bits(1)));
        CALL(device, 87, declaration); CALL(device, 92, vs);
        CALL(device, 107, plain_color);
        u32 back = (CALL(device, 18, 0, 0, 0, scratch), rd32(c, scratch));
        soft = soft_pixels(back);
        EXPECT(i ? soft > SIZE / 4 : !soft, "%d soft pixels in the window, try %d", soft, i);
    }

    /* Brightness: the picture that is shown gets the game's ramp, and the game's own doesn't. */
    u32 ramp = gmalloc(1536);
    for (u32 i = 0; i < 768; i++) wr16(c, ramp + 2 * i, (u16)(i < 256 ? 65535 - i * 257 : (i & 255) * 257));
    CALL(device, 21, 0, 0, ramp);
    char shot[64];
    snprintf(shot, sizeof shot, "%u,gamma_test.bmp", gpu_frame);
    setenv("RECOMP_SHOT", shot, 1);
    CLEAR(1, 0xFF204060);
    CALL(device, 17, 0, 0, 0, 0);
    unsetenv("RECOMP_SHOT");
    unsigned char head[54] = {0}, bgr[4] = {0};
    FILE *f = fopen("gamma_test.bmp", "rb");
    u32 at = f && fread(head, 1, sizeof head, f) == sizeof head ? *(u32 *)(void *)(head + 10) : 0;
    EXPECT(at && !fseek(f, (long)at, SEEK_SET) && fread(bgr, 1, 3, f) == 3, "no picture was saved");
    if (f) fclose(f);
    remove("gamma_test.bmp");
    EXPECT(abs(bgr[2] - 0xDF) < 3 && abs(bgr[1] - 0x40) < 3 && abs(bgr[0] - 0x60) < 3, "with the ramp it's %02x%02x%02x", bgr[2], bgr[1], bgr[0]);
}

static void *run(void *unused) {
    (void)unused;
    rc_lock();
    c = rc_new_cpu(RC_STACK_SIZE);
    scratch = gmalloc(64);
    window_open("Drawing test", SIZE, SIZE);
    test();
    if (device) instructions();
    if (device) settings();
    puts(failures ? "failed" : "ok");
    fflush(NULL);
    _Exit(failures != 0);   /* the main thread is still in the window's event loop */
}

int main(void) {
    setenv("PSY_GFX_ALPHA_TO_COV", "1", 1);     /* only used by the drawing with several samples */
    if (!window_start()) return 1;
    rc_init();
    pthread_t t;
    if (pthread_create(&t, NULL, run, NULL)) return 1;
    window_run();
}
