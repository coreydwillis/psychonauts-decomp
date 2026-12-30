/* Direct3D 9 shader bytecode to Metal or GLSL source.
 *
 * It covers what the game's shaders use: vertex shaders 2.0, pixel shaders 1.1 and 2.0, no flow
 * control. Both languages share the same body text, so what is checked with one mostly holds
 * for the other. The uniform and texture numbers are the ones SDL_GPU asks for.
 *
 * Every vertex shader writes the same set of outputs, so any vertex shader fits any pixel shader. */
#include "shader.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint32_t u32;
_Thread_local char shader_error[128];

enum { R_TEMP, R_INPUT, R_CONST, R_TEXTURE, R_RASTOUT, R_COLOR_OUT, R_TEXCOORD_OUT, R_CONST_INT, R_TARGET, R_DEPTH,
       R_SAMPLER };
enum { OP_NOP = 0, OP_MOV, OP_ADD, OP_SUB, OP_MAD, OP_MUL, OP_RCP, OP_RSQ, OP_DP3, OP_DP4, OP_MIN, OP_MAX, OP_SLT,
       OP_SGE, OP_EXP, OP_LOG, OP_LIT, OP_DST, OP_LRP, OP_FRC, OP_M4X4, OP_M4X3, OP_M3X4, OP_M3X3, OP_M3X2,
       OP_DCL = 31, OP_POW, OP_CRS, OP_ABS = 35, OP_NRM, OP_MOVA = 46, OP_TEXCOORD = 64, OP_TEXKILL, OP_TEX, OP_TEXBEM,
       OP_TEXBEML, OP_TEXM3X2PAD = 71, OP_TEXM3X2TEX, OP_TEXM3X3PAD, OP_TEXM3X3TEX, OP_TEXM3X3SPEC = 76,
       OP_TEXM3X3VSPEC, OP_CND = 80, OP_DEF, OP_CMP = 88, OP_DP2ADD = 90, OP_COMMENT = 0xFFFE, OP_END = 0xFFFF };

typedef struct { u32 op, token; const u32 *arg; int args; } Instruction;

static bool fail(const char *format, ...) {
    va_list a;
    va_start(a, format);
    vsnprintf(shader_error, sizeof shader_error, format, a);
    va_end(a);
    return false;
}

/* Step to the next instruction. False at the end. */
static bool next(const u32 **at, bool one, Instruction *i) {
    for (;;) {
        u32 token = *(*at)++;
        if ((token & 0xFFFF) == OP_COMMENT) { *at += token >> 16 & 0x7FFF; continue; }
        if (token == OP_END) return false;
        i->op = token & 0xFFFF;
        i->token = token;
        i->arg = *at;
        if (!one) i->args = token >> 24 & 15;
        else if (i->op == OP_DEF) i->args = 5;
        else for (i->args = 0; (*at)[i->args] & 0x80000000; i->args++) {}
        *at += i->args;
        return true;
    }
}
static u32 kind(u32 t) { return (t >> 28 & 7) | (t >> 8 & 0x18); }
static u32 number(u32 t) { return t & 0x7FF; }
static bool matrix(u32 op) { return op >= OP_M4X4 && op <= OP_M3X2; }
static int rows(u32 op) { return op == OP_M4X4 || op == OP_M3X4 ? 4 : op == OP_M3X2 ? 2 : 3; }

static bool known_version(u32 v) { return v == 0xFFFE0200 || v == 0xFFFF0200 || (v >= 0xFFFF0101 && v <= 0xFFFF0103); }

bool shader_info(const u32 *code, ShaderInfo *info) {
    memset(info, 0, sizeof *info);
    u32 version = *code++;
    if (!known_version(version)) return fail("version %08x", version);
    bool one = (version & 0xFF00) == 0x0100;
    info->pixel = version >> 16 == 0xFFFF;
    for (Instruction i; next(&code, one, &i);) {
        if (i.op == OP_DEF) {
            if (info->define_count == 32) return fail("too many defined constants");
            info->define[info->define_count].reg = (int)number(i.arg[0]);
            memcpy(info->define[info->define_count++].value, i.arg + 1, 16);
            continue;
        }
        if (i.op == OP_DCL) {
            u32 r = kind(i.arg[1]), n = number(i.arg[1]);
            if (r == R_SAMPLER) {
                u32 type = i.arg[0] >> 27 & 15;
                if (type != 2 && type != 3) return fail("sampler type %u", type);
                if (type == 3) info->cube |= 1u << n;
                if (info->samplers <= (int)n) info->samplers = (int)n + 1;
            } else if (!info->pixel) {
                if (info->input_count == 16 || n > 15) return fail("too many inputs");
                info->input[info->input_count].usage = i.arg[0] & 31;
                info->input[info->input_count].index = i.arg[0] >> 16 & 15;
                info->input[info->input_count++].reg = (uint8_t)n;
            }
            continue;
        }
        if (!info->pixel && i.args && kind(i.arg[0]) == R_RASTOUT && number(i.arg[0]) == 2)
            info->point_size = true;
        if (one && i.op >= OP_TEX && i.op != OP_TEXM3X2PAD && i.op != OP_TEXM3X3PAD && i.op < OP_CND &&
            info->samplers <= (int)number(i.arg[0]))
            info->samplers = (int)number(i.arg[0]) + 1;
        for (int k = 1; k < i.args; k++) {
            u32 t = i.arg[k];
            if (kind(t) != R_CONST) continue;
            int end = t & 0x2000 ? 256 : (int)number(t) + 1;
            if (matrix(i.op) && k == 2 && end < 256) end += rows(i.op) - 1;
            if (t & 0x2000) k++;
            if (end > info->constants) info->constants = end;
        }
    }
    return true;
}

/* Text --------------------------------------------------------------------------------------- */
typedef struct {
    char *text;
    size_t length, room;
    bool one, pixel, metal, failed;
    const ShaderVariant *variant;
    const u32 *code;
    u32 cube;
} Out;

static void put(Out *o, const char *format, ...) {
    va_list a;
    for (;;) {
        va_start(a, format);
        int n = vsnprintf(o->text ? o->text + o->length : NULL, o->room - o->length, format, a);
        va_end(a);
        if (o->length + (size_t)n < o->room) { o->length += (size_t)n; return; }
        o->room = o->room * 2 + (size_t)n + 4096;
        o->text = realloc(o->text, o->room);
        if (!o->text) abort();
    }
}
static void broken(Out *o, const char *what, u32 n) {
    if (!o->failed) fail("%s %u", what, n);
    o->failed = true;
}

static const char *const parts = "xyzw";

typedef char Text[160];

static void register_name(Out *o, u32 t, bool target, char *to, size_t size) {
    static const char *const names[] = {"r", "v", "C", "t", "", "oD", "oT", "", "oC"};
    u32 k = kind(t), n = number(t);
    if (k == R_TEXTURE && !o->pixel) snprintf(to, size, "a%u", n);
    else if (k == R_CONST) snprintf(to, size, "C[%u]", n);
    else if (k == R_RASTOUT && n < 3) snprintf(to, size, "%s", ((const char *[]){"oPos", "oFog", "oPts"})[n]);
    else if (k <= R_TARGET && *names[k]) snprintf(to, size, "%s%u", names[k], n);
    else { broken(o, target ? "output register type" : "register type", k); *to = 0; }
}

/* A source as a vec4 expression. `row` counts through the rows of a matrix. */
static void source(Out *o, const u32 *arg, int row, Text to) {
    u32 t = *arg;
    char name[48], swizzled[64];
    if (kind(t) == R_CONST && t & 0x2000) {
        u32 address = arg[1];
        snprintf(name, sizeof name, "C[clamp(a%u.%c + %u, 0, 255)]", number(address), parts[address >> 16 & 3], number(t) + (u32)row);
    } else register_name(o, t + (u32)row, false, name, sizeof name);
    u32 s = t >> 16 & 255;
    if (s == 0xE4) snprintf(swizzled, sizeof swizzled, "%s", name);
    else snprintf(swizzled, sizeof swizzled, "%s.%c%c%c%c", name, parts[s & 3], parts[s >> 2 & 3], parts[s >> 4 & 3], parts[s >> 6]);
    static const char *const modifier[] = {
        "%s", "(-%s)", "(%s - 0.5)", "(0.5 - %s)", "(2.0 * %s - 1.0)", "(1.0 - 2.0 * %s)", "(1.0 - %s)", "(2.0 * %s)",
        "(-2.0 * %s)", NULL, NULL, "abs(%s)", "(-abs(%s))"};
    u32 m = t >> 24 & 15;
    if (m > 12 || !modifier[m]) { broken(o, "source modifier", m); m = 0; }
    snprintf(to, sizeof(Text), modifier[m], swizzled);
}

/* The vec4 value an instruction makes. */
static void value(Out *o, const Instruction *i, char *to, size_t size) {
    Text s[3] = {{0}};
    int n = 0;
    for (int k = 1; k < i->args && n < 3; k++) {
        if (kind(i->arg[k]) != R_SAMPLER && !matrix(i->op)) source(o, i->arg + k, 0, s[n++]);
        if (i->arg[k] & 0x2000) k++;
    }
    const char *a = s[0], *b = s[1], *c = s[2], *f = NULL;
    switch (i->op) {
    case OP_MOV: f = "%s"; break;
    case OP_ADD: f = "%s + %s"; break;
    case OP_SUB: f = "%s - %s"; break;
    case OP_MAD: f = "%s * %s + %s"; break;
    case OP_MUL: f = "%s * %s"; break;
    case OP_RCP: f = "vec4(reciprocal(%s.x))"; break;
    case OP_RSQ: f = "vec4(reciprocal_root(%s.x))"; break;
    case OP_DP3: f = "vec4(dot(%s.xyz, %s.xyz))"; break;
    case OP_DP4: f = "vec4(dot(%s, %s))"; break;
    case OP_MIN: f = "min(%s, %s)"; break;
    case OP_MAX: f = "max(%s, %s)"; break;
    case OP_SLT: f = "vec4(1.0) - step(%2$s, %1$s)"; break;
    case OP_SGE: f = "step(%2$s, %1$s)"; break;
    case OP_EXP: f = "vec4(exp2(%s.x))"; break;
    case OP_LOG: f = "vec4(log2(max(abs(%s.x), 1e-37)))"; break;
    case OP_LIT: f = "lit(%s)"; break;
    case OP_DST: f = "vec4(1.0, %1$s.y * %2$s.y, %1$s.z, %2$s.w)"; break;
    case OP_LRP: f = "mix(%3$s, %2$s, %1$s)"; break;
    case OP_FRC: f = "fract(%s)"; break;
    case OP_POW: f = "vec4(pow(abs(%s.x), %s.x))"; break;
    case OP_CRS: f = "vec4(cross(%s.xyz, %s.xyz), 0.0)"; break;
    case OP_ABS: f = "abs(%s)"; break;
    case OP_NRM: f = "normalized(%s)"; break;
    case OP_CND: f = "(%s.w > 0.5 ? %s : %s)"; break;
    case OP_CMP: f = "mix(%3$s, %2$s, step(vec4(0.0), %1$s))"; break;
    case OP_DP2ADD: f = "vec4(dot(%s.xy, %s.xy) + %s.w)"; break;
    default:
        if (!matrix(i->op)) { broken(o, "instruction", i->op); *to = 0; return; }
        /* The matrix is in consecutive registers. */
        bool four = i->op == OP_M4X4 || i->op == OP_M4X3;
        size_t at = (size_t)snprintf(to, size, "vec4(");
        source(o, i->arg + 1, 0, s[0]);
        for (int r = 0; r < 4 && at < size; r++) {
            if (r) at += (size_t)snprintf(to + at, size - at, ", ");
            if (r >= rows(i->op)) { at += (size_t)snprintf(to + at, size - at, "0.0"); continue; }
            source(o, i->arg + (i->arg[1] & 0x2000 ? 3 : 2), r, s[1]);
            at += (size_t)snprintf(to + at, size - at, four ? "dot(%s, %s)" : "dot(%s.xyz, %s.xyz)", s[0], s[1]);
        }
        if (at < size) snprintf(to + at, size - at, ")");
        return;
    }
    snprintf(to, size, f, a, b, c);
}

/* Metal has no sampler setting that makes textures sharper or softer, so the shader does it. */
static void sample(Out *o, u32 unit, const char *at, char *to, size_t size) {
    const char *used = o->cube >> unit & 1 ? ".xyz" : ".xy";
    if (o->metal) snprintf(to, size, "s%u_texture.sample(s%u, %s%s, bias(mip_bias[%u][%u]))", unit, unit, at, used, unit / 4, unit % 4);
    else snprintf(to, size, "texture(s%u, %s%s, mip_bias[%u][%u])", unit, at, used, unit / 4, unit % 4);
}

/* The texture instructions of pixel shaders 1.x work on numbered stages: tN is both the
 * coordinates and the result, and matrix instructions span several stages. */
static bool texture_value(Out *o, const Instruction *i, char *to, size_t size) {
    u32 n = number(i->arg[0]);
    Text a, at;
    if (!o->one) {
        if (i->op == OP_TEXKILL) { put(o, "    if (min(min(t%u.x, t%u.y), t%u.z) < 0.0) KILL;\n", n, n, n); return false; }
        if (i->op != OP_TEX) { broken(o, "texture instruction", i->op); return false; }
        source(o, i->arg + 1, 0, a);
        u32 how = i->token >> 16 & 255;
        if (how > 1) { broken(o, "texture instruction form", how); return false; }
        snprintf(at, sizeof at, how ? "(%s / %s.w)" : "%s%.0s", a, a);
        sample(o, number(i->arg[2]), at, to, size);
        return true;
    }
    if (n > 3) { broken(o, "texture stage", n); return false; }
    if (i->args > 1) source(o, i->arg + 1, 0, a);
    switch (i->op) {
    case OP_TEXCOORD: snprintf(to, size, "clamp(t%u, 0.0, 1.0)", n); return true;
    case OP_TEX:
        if (o->variant->projected[n]) snprintf(at, sizeof at, "(t%u / t%u.%c)", n, n, parts[o->variant->projected[n] & 3]);
        else snprintf(at, sizeof at, "t%u", n);
        break;
    case OP_TEXBEM:
        put(o, "    m = t%u.xyzz + vec4(bump[%u].xy * %s.x + bump[%u].zw * %s.y, 0.0, 0.0);\n", n, n, a, n, a);
        strcpy(at, "m");
        break;
    case OP_TEXM3X2PAD: case OP_TEXM3X3PAD:
        /* The first pad fills x. A second one can only follow it. */
        put(o, "    m = vec4(m.yz, dot(t%u.xyz, %s.xyz), 0.0);\n    eye = vec4(eye.yz, t%u.w, 0.0);\n", n, a, n);
        return false;
    case OP_TEXM3X2TEX:
        put(o, "    m = vec4(m.z, dot(t%u.xyz, %s.xyz), 0.0, 0.0);\n", n, a);
        strcpy(at, "m");
        break;
    case OP_TEXM3X3TEX: case OP_TEXM3X3VSPEC: case OP_TEXM3X3SPEC:
        put(o, "    m = vec4(m.yz, dot(t%u.xyz, %s.xyz), 0.0);\n", n, a);
        if (i->op == OP_TEXM3X3VSPEC) put(o, "    eye = vec4(eye.yz, t%u.w, 0.0);\n", n);
        if (i->op == OP_TEXM3X3SPEC) { source(o, i->arg + 2, 0, a); put(o, "    eye = %s;\n", a); }
        if (i->op != OP_TEXM3X3TEX) put(o, "    m = 2.0 * dot(m.xyz, eye.xyz) * reciprocal(dot(m.xyz, m.xyz)) * m - eye;\n");
        strcpy(at, "m");
        break;
    default: broken(o, "texture instruction", i->op); return false;
    }
    sample(o, n, at, to, size);
    return true;
}

/* Assign a named vec4 to the destination's write mask. */
static void assign(Out *o, u32 t, const char *from) {
    char name[48], mask[6] = ".";
    register_name(o, t, true, name, sizeof name);
    u32 m = t >> 16 & 15;
    int n = 1;
    for (int i = 0; i < 4; i++) if (m >> i & 1) mask[n++] = parts[i];
    if (m == 15 || kind(t) == R_RASTOUT) mask[0] = 0;
    put(o, "    %s%s = %s%s;\n", name, mask, from, kind(t) == R_RASTOUT && number(t) ? ".x" : mask);
}

static void body(Out *o) {
    static const char *const scale[16] = {[1] = "2.0", [2] = "4.0", [3] = "8.0", [13] = "0.125", [14] = "0.25", [15] = "0.5"};
    const u32 *at = o->code + 1;
    u32 held = 0;
    Instruction i, after = {0};
    for (bool more = next(&at, o->one, &i); more; ) {
        more = next(&at, o->one, &after);
        char text[1024] = "";
        if (i.op == OP_DCL || i.op == OP_DEF || i.op == OP_NOP) { i = after; continue; }
        if (i.token & 0x10000000) { broken(o, "predicate", 0); break; }
        bool made = true;
        if (i.op >= OP_TEXCOORD && i.op <= OP_TEXM3X3VSPEC) made = texture_value(o, &i, text, sizeof text);
        else if (i.op == OP_MOVA) {
            source(o, i.arg + 1, 0, text);
            char mask = parts[i.arg[0] & 0x10000 ? 0 : i.arg[0] & 0x20000 ? 1 : i.arg[0] & 0x40000 ? 2 : 3];
            if ((i.arg[0] >> 16 & 15) == 15) put(o, "    a%u = ivec4(floor(%s + 0.5));\n", number(i.arg[0]), text);
            else put(o, "    a%u.%c = int(floor(%s.%c + 0.5));\n", number(i.arg[0]), mask, text, mask);
            made = false;
        } else value(o, &i, text, sizeof text);
        if (made) {
            u32 shift = i.arg[0] >> 24 & 15;
            bool saturate = i.arg[0] >> 20 & 1;
            /* A pair issued together reads its sources before either writes. */
            bool first = o->one && more && after.token & 0x40000000;
            const char *temporary = first ? "p" : "q";
            put(o, "    %s = ", temporary);
            if (shift && !scale[shift]) broken(o, "result shift", shift);
            if (saturate) put(o, "clamp(");
            if (shift) put(o, "(%s) * %s", text, scale[shift]);
            else put(o, "%s", text);
            put(o, saturate ? ", 0.0, 1.0);\n" : ";\n");
            if (first) held = i.arg[0];
            else {
                if (held) assign(o, held, "p");
                held = 0;
                assign(o, i.arg[0], temporary);
            }
        }
        i = after;
    }
}

static const char helpers[] =
    "float reciprocal(float x) { return x == 0.0 ? 3.0e38 : 1.0 / x; }\n"
    "float reciprocal_root(float x) { return x == 0.0 ? 1.8e19 : inversesqrt(abs(x)); }\n"
    "vec4 normalized(vec4 v) { return v * reciprocal_root(dot(v.xyz, v.xyz)); }\n"
    "vec4 lit(vec4 v) {\n"
    "    float power = clamp(v.w, -127.9961, 127.9961);\n"
    "    return vec4(1.0, max(v.x, 0.0), v.x > 0.0 && v.y > 0.0 ? pow(v.y, power) : 0.0, 1.0);\n"
    "}\n";

static void preamble(Out *o) {
    if (o->metal)
        put(o, "#include <metal_stdlib>\nusing namespace metal;\ntypedef float2 vec2;\ntypedef float3 vec3;\ntypedef float4 vec4;\n"
               "typedef int4 ivec4;\n#define inversesqrt rsqrt\n#define KILL discard_fragment()\nstatic ");
    else put(o, "#version 450\n#define KILL discard\n");
    /* Metal warns about functions without a declaration unless they are static. */
    for (const char *p = helpers; *p; p++) {
        put(o, "%c", *p);
        if (o->metal && *p == '\n' && (p[1] == 'f' || p[1] == 'v')) put(o, "static ");
    }
}

static void vertex_shader(Out *o, const ShaderInfo *info) {
    int constants = info->constants ? info->constants : 1;
    bool any = false;
    if (o->metal) {
        put(o, "struct Constants { float4 C[%d]; };\n%sstruct In {\n", constants,
            o->variant->point ? "struct Points { float4 point_size, point_scale, point_view; };\n" : "");
        for (int i = 0; i < info->input_count; i++)
            if (o->variant->input[info->input[i].reg]) {
                put(o, "    float4 i%u [[attribute(%u)]];\n", info->input[i].reg, info->input[i].reg);
                any = true;
            }
        put(o, "};\nstruct Out {\n    float4 position [[position, invariant]];\n");
        for (int i = 0; i < 10; i++) put(o, "    float4 o%d [[user(locn%d)]];\n", i, i);
        put(o, "    float o10 [[user(locn10)]];\n};\nvertex Out shade(%s%sconstant Constants &constants [[buffer(0)]]%s) {\n"
               "    constant float4 *C = constants.C;\n    Out result;\n", any ? "In in [[stage_in]], " : "",
            o->variant->point ? "uint vertex_id [[vertex_id]], " : "",
            o->variant->point ? ", constant Points &points [[buffer(1)]]" : "");
    } else {
        put(o, "layout(set = 1, binding = 0) uniform Constants { vec4 C[%d]; };\n%s invariant gl_Position;\n", constants,
            o->variant->point ? "layout(set = 1, binding = 1) uniform Points { vec4 point_size, point_scale, point_view; };\n" : "");
        for (int i = 0; i < info->input_count; i++)
            if (o->variant->input[info->input[i].reg])
                put(o, "layout(location = %u) in vec4 i%u;\n", info->input[i].reg, info->input[i].reg);
        for (int i = 0; i < 10; i++) put(o, "layout(location = %d) out vec4 o%d;\n", i, i);
        put(o, "layout(location = 10) out float o10;\nvoid main() {\n");
    }
    for (int i = 0; i < info->input_count; i++) {
        static const char *const change[] = {[INPUT_PLAIN] = "", [INPUT_BGRA] = ".zyxw", [INPUT_BYTES] = " * 255.0", [INPUT_SHORTS] = " * 32767.0"};
        u32 r = info->input[i].reg, how = o->variant->input[r];
        if (how == INPUT_MISSING) put(o, "    vec4 v%u = vec4(0.0, 0.0, 0.0, 1.0);\n", r);
        else put(o, "    vec4 v%u = %si%u%s;\n", r, o->metal ? "in." : "", r, change[how]);
    }
    put(o, "    vec4 q, oPos = vec4(0.0), oD0 = vec4(1.0), oD1 = vec4(0.0);\n    float oFog = 1.0, oPts = 1.0;\n    ivec4 a0 = ivec4(0);\n   ");
    for (int i = 0; i < 12; i++) put(o, "%s r%d = vec4(0.0)", i ? "," : " vec4", i);
    put(o, ";\n   ");
    for (int i = 0; i < 8; i++) put(o, "%s oT%d = vec4(0.0)", i ? "," : " vec4", i);
    put(o, ";\n");
    body(o);
    if (o->variant->point) {
        const char *id = o->metal ? "vertex_id" : "gl_VertexIndex";
        const char *c = o->metal ? "points." : "";
        put(o, "    float u = float(%s & 1), v = float((%s >> 1) & 1);\n", id, id);
        put(o, "    float size = %s;\n", info->point_size ? "oPts" : "0.0");
        if (!info->point_size) put(o, "    size = %spoint_size.x;\n", c);
        /* The clip-space w approximates eye distance for the game's perspective projection. */
        put(o, "    float dist = abs(oPos.w);\n"
               "    float denom = %spoint_scale.x + %spoint_scale.y * dist + %spoint_scale.z * dist * dist;\n"
               "    if (%spoint_view.z > 0.5) size *= %spoint_size.w / sqrt(max(denom, 0.000001));\n"
               "    size = clamp(size, %spoint_size.y, %spoint_size.z);\n"
               "    oPos.xy += vec2(2.0 * u - 1.0, 1.0 - 2.0 * v) * size * 0.5 * %spoint_view.xy * oPos.w;\n",
            c, c, c, c, c, c, c, c);
        if (o->variant->sprite)
            for (int i = 0; i < 8; i++) put(o, "    oT%d = vec4(u, v, 0.0, 1.0);\n", i);
    }
    const char *p = o->metal ? "result." : "";
    put(o, "    %s = oPos;\n    %so0 = clamp(oD0, 0.0, 1.0);\n    %so1 = clamp(oD1, 0.0, 1.0);\n",
        o->metal ? "result.position" : "gl_Position", p, p);
    for (int i = 0; i < 8; i++) put(o, "    %so%d = oT%d;\n", p, i + 2, i);
    put(o, "    %so10 = clamp(oFog, 0.0, 1.0);\n%s}\n", p, o->metal ? "    return result;\n" : "");
}

static void pixel_shader(Out *o, const ShaderInfo *info) {
    int constants = info->constants ? info->constants : 1, units = info->samplers;
    static const char extras[] = "vec4 fog_color; vec4 alpha_ref; vec4 bump[4]; vec4 mip_bias[4];";
    if (o->metal) {
        put(o, "struct Constants { vec4 C[%d]; %s };\nstruct In {\n    float4 position [[position]];\n", constants, extras);
        for (int i = 0; i < 10; i++) put(o, "    float4 o%d [[user(locn%d)]];\n", i, i);
        put(o, "    float o10 [[user(locn10)]];\n};\nfragment float4 shade(In in [[stage_in]], constant Constants &constants [[buffer(0)]]");
        for (int i = 0; i < units; i++)
            put(o, ",\n    %s<float> s%d_texture [[texture(%d)]], sampler s%d [[sampler(%d)]]", o->cube >> i & 1 ? "texturecube" : "texture2d", i, i, i, i);
        put(o, ") {\n    constant float4 *C = constants.C;\n    constant float4 *bump = constants.bump, *mip_bias = constants.mip_bias;\n"
               "    vec4 fog_color = constants.fog_color, alpha_ref = constants.alpha_ref;\n");
    } else {
        put(o, "layout(set = 3, binding = 0) uniform Constants { vec4 C[%d]; %s };\n", constants, extras);
        for (int i = 0; i < units; i++)
            put(o, "layout(set = 2, binding = %d) uniform %s s%d;\n", i, o->cube >> i & 1 ? "samplerCube" : "sampler2D", i);
        for (int i = 0; i < 10; i++) put(o, "layout(location = %d) in vec4 o%d;\n", i, i);
        put(o, "layout(location = 10) in float o10;\nlayout(location = 0) out vec4 color;\nvoid main() {\n");
    }
    const char *in = o->metal ? "in." : "";
    put(o, "    vec4 p, q, m = vec4(0.0), eye = vec4(0.0), v0 = %so0, v1 = %so1, oC0 = vec4(0.0);\n   ", in, in);
    for (int i = 0; i < 12; i++) put(o, "%s r%d = vec4(0.0)", i ? "," : " vec4", i);
    put(o, ";\n   ");
    for (int i = 0; i < 8; i++) put(o, "%s t%d = %so%d", i ? "," : " vec4", i, in, i + 2);
    put(o, ";\n");
    body(o);
    if (o->one) put(o, "    oC0 = r0;\n");
    if (o->variant->alpha_test) {
        /* The comparison is made on the 8-bit value, as the hardware of the time did. */
        static const char *const pass[] = {"", "false", "alpha < alpha_ref.x", "alpha == alpha_ref.x", "alpha <= alpha_ref.x",
                                           "alpha > alpha_ref.x", "alpha != alpha_ref.x", "alpha >= alpha_ref.x", "true"};
        if (o->variant->alpha_test > 8) broken(o, "alpha test", o->variant->alpha_test);
        else put(o, "    float alpha = floor(clamp(oC0.w, 0.0, 1.0) * 255.0 + 0.5);\n    if (!(%s)) KILL;\n", pass[o->variant->alpha_test]);
    }
    if (o->variant->fog) put(o, "    oC0.xyz = mix(fog_color.xyz, oC0.xyz, %so10);\n", in);
    put(o, o->metal ? "    return oC0;\n}\n" : "    color = oC0;\n}\n");
}

char *shader_source(const u32 *code, const ShaderVariant *variant, ShaderLanguage language) {
    ShaderInfo info;
    if (!shader_info(code, &info)) return NULL;
    Out o = {.one = (*code & 0xFF00) == 0x0100, .pixel = info.pixel, .metal = language == SHADER_METAL, .variant = variant,
             .code = code, .cube = info.cube};
    if (o.one) {
        o.cube = variant->cube;
        const u32 *at = code + 1;
        for (Instruction i; next(&at, true, &i);)
            if (i.op >= OP_TEXM3X3TEX && i.op <= OP_TEXM3X3VSPEC) o.cube |= 1u << number(i.arg[0]);
    }
    preamble(&o);
    if (info.pixel) pixel_shader(&o, &info); else vertex_shader(&o, &info);
    if (!o.failed) return o.text;
    free(o.text);
    return NULL;
}
