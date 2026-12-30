/* Direct3D 9 shader bytecode to Metal or GLSL source. */
#ifndef PSY_RECOMP_SHADER_H
#define PSY_RECOMP_SHADER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum { SHADER_GLSL, SHADER_METAL } ShaderLanguage;

/* How a vertex shader input has to be changed after the graphics card has read it. */
enum { INPUT_MISSING, INPUT_PLAIN, INPUT_BGRA, INPUT_BYTES, INPUT_SHORTS };

/* State outside the shader that changes the code. Unused fields must be zero. */
typedef struct {
    uint8_t input[16];          /* vertex: INPUT_* for each input register */
    uint8_t cube;               /* pixel 1.x: units with a cube texture */
    uint8_t projected[4];       /* pixel 1.x: component to divide the coordinates by, 0 for none */
    uint8_t alpha_test;         /* D3DCMPFUNC, 0 when off */
    uint8_t fog;                /* 1: the vertex shader's fog factor */
    uint8_t point;              /* vertex: expand each point into a quad */
    uint8_t sprite;             /* vertex: generate texture coordinates across the quad */
} ShaderVariant;

typedef struct {
    bool pixel;
    bool point_size;            /* vertex shader writes oPts */
    int constants;              /* float4 constants the shader reads, counted from c0 */
    int samplers;               /* highest sampler + 1 */
    uint32_t cube;              /* 2.0: samplers declared as cubes */
    int input_count;
    struct { uint8_t usage, index, reg; } input[16];
    int define_count;
    struct { int reg; float value[4]; } define[32]; /* constants set by the shader itself */
} ShaderInfo;

/* Uniform data after the constants of a pixel shader. */
typedef struct { float fog_color[4], alpha_ref[4], bump[4][4], mip_bias[16]; } PixelExtras;
typedef struct { float size[4], scale[4], view[4]; } PointExtras;

/* Reads the declarations. False if the shader uses something that is not supported. */
bool shader_info(const uint32_t *code, ShaderInfo *info);
/* Source text to free(), or NULL. The entry point is `shade` in Metal and `main` in GLSL. */
char *shader_source(const uint32_t *code, const ShaderVariant *variant, ShaderLanguage language);
/* Why the last call failed. */
extern _Thread_local char shader_error[128];

#endif
