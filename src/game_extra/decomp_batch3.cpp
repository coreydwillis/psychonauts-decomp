// Matched extra game functions — batch 3.
// Compiled by tools/build.sh into build/game_extra/decomp_batch3.obj.

#include <string.h>

// =========================================================================
// 1. EParticleManager::DrawRotatedQuadSprites (0x004affe0, 1719 B)
// =========================================================================

struct EPMVec3 {
    float x, y, z;
};

struct EPMParticle {
    EPMVec3 pos;          // +0x00
    unsigned int color;   // +0x0c
    float size;           // +0x10
    float pad14;          // +0x14
    float rot;            // +0x18
    float pad1c;          // +0x1c (sizeof = 0x20)
};

struct EPMVec3Zero {
    float x, y, z;
    EPMVec3Zero() {
        z = 0.0f;
        y = 0.0f;
        x = 0.0f;
    }
};

struct EPMUV {
    float u, v;
};

struct EPMAnimParticle {
    EPMVec3 pos;          // +0x00
    unsigned int color;   // +0x0c
    float size;           // +0x10
    float pad14;          // +0x14
    float rot;            // +0x18
    float pad1c;          // +0x1c
    EPMUV uv[4];          // +0x20..+0x3f (sizeof = 0x40)
};

struct EPMNormalParticle {
    EPMVec3 pos;          // +0x00
    unsigned int color;   // +0x0c
    float size;           // +0x10 (sizeof = 0x14)
};

struct EParticleEmitterEntity {
    char pad0[0x6c];
    EPMNormalParticle *m_normalParticles; // +0x6c
    EPMParticle *m_particles;             // +0x70
    EPMAnimParticle *m_animParticles;     // +0x74
    char pad78[0xa4 - 0x78];
    int m_maxParticles;                   // +0xa4
    int m_numParticles;                   // +0xa8
    int m_padac;                          // +0xac
    int m_startIdx;                       // +0xb0
};

struct EPMRenderer {
    char pad0[0x2bc];
    int m_streamBytes; // +0x2bc
    unsigned int *AllocConstantBuffer(int a, int words); // 0x0067b860
    void EndConstantBuffer(unsigned int *ptr);           // 0x0067b8d0
};

struct EPMGameApp {
    char pad0[0x194];
    EPMRenderer *m_renderer; // +0x194
};

extern EPMGameApp *g_pmApp;       // 0x0078bc20
extern EPMRenderer *g_pmRenderer; // 0x007914a8
extern float g_pmSinTable[];      // 0x007872c0
extern float g_pmCosTable[];      // 0x00786d18

static inline int PMFastFloatToInt(float f) {
    int r;
    __asm {
        fld f
        fistp r
    }
    return r;
}

template <class T>
static inline void PMPush(const T &v, unsigned int *&p) {
    memcpy(p, &v, sizeof(T));
    p = (unsigned int *)((char *)p + sizeof(T));
    g_pmRenderer->m_streamBytes += sizeof(T);
}

struct EParticleManager {
    void DrawPointSprites(EParticleEmitterEntity *emitter); // 0x004af0c0
    void DrawNormalQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                               int totalVerts, int startIdx, unsigned int *&outPtr); // 0x004af4f0
    void DrawAnimatedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                 int totalVerts, int startIdx, unsigned int *&outPtr); // 0x004afa60
    void DrawRotatedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                int totalVerts, int startIdx, unsigned int *&outPtr); // 0x004affe0
    void DrawAnimatedRotatedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                        int totalVerts, int startIdx, unsigned int *&outPtr); // 0x004b1240
};

void EParticleManager::DrawPointSprites(EParticleEmitterEntity *emitter)
{
    int v15 = emitter->m_numParticles;
    int v6;
    if (v15 <= 0x198) {
        v6 = 1;
    } else {
        v6 = (v15 * 5) / 0x7f8 + 1;
    }
    int v3 = v15 * 7 + v6 + 4;
    unsigned int *v14 = g_pmApp->m_renderer->AllocConstantBuffer(0, v3);
    int v1 = emitter->m_startIdx;

    while (v6--) {
        int v18 = v6 ? 0x198 : v15;
        v15 -= v18;

        for (int v16 = 0; v16 < v18; ++v16, ++v1) {
            if (v1 == emitter->m_maxParticles) {
                v1 = 0;
            }
            EPMNormalParticle *v10 = &emitter->m_normalParticles[v1];
            PMPush(v10->pos, v14);
            PMPush(v10->color, v14);
            PMPush(v10->size, v14);
        }
    }

    g_pmApp->m_renderer->EndConstantBuffer(v14);
}

void EParticleManager::DrawNormalQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                             int totalVerts, int startIdx, unsigned int *&outPtr)
{
    int v6 = startIdx;
    while (numBatches--) {
        int v3 = numBatches ? 0x120 : totalVerts;
        int v14 = v3 >> 2;
        totalVerts -= v3;

        for (int v1 = 0; v1 < v14; ++v1, ++v6) {
            if (v6 == emitter->m_maxParticles) {
                v6 = 0;
            }
            float v16;
            EPMNormalParticle *v18 = &emitter->m_normalParticles[v6];
            v16 = (float)(v18->size * 0.5);
            int v15 = (int)(-v16);
            int v10 = (int)(v16);

            PMPush(v18->pos, outPtr);
            PMPush(v18->color, outPtr);
            PMPush(0.0f, outPtr);
            PMPush(1.0f, outPtr);
            PMPush((unsigned int)((v15 << 16) | (v15 & 0xffff)), outPtr);

            PMPush(v18->pos, outPtr);
            PMPush(v18->color, outPtr);
            PMPush(1.0f, outPtr);
            PMPush(1.0f, outPtr);
            PMPush((unsigned int)((v15 << 16) | (v10 & 0xffff)), outPtr);

            PMPush(v18->pos, outPtr);
            PMPush(v18->color, outPtr);
            PMPush(1.0f, outPtr);
            PMPush(0.0f, outPtr);
            PMPush((unsigned int)((v10 << 16) | (v10 & 0xffff)), outPtr);

            PMPush(v18->pos, outPtr);
            PMPush(v18->color, outPtr);
            PMPush(0.0f, outPtr);
            PMPush(0.0f, outPtr);
            PMPush((unsigned int)((v10 << 16) | (v15 & 0xffff)), outPtr);
        }
    }
}

void EParticleManager::DrawAnimatedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                               int totalVerts, int startIdx, unsigned int *&outPtr)
{
    int v6 = startIdx;
    while (numBatches--) {
        int v3 = numBatches ? 0x120 : totalVerts;
        int v14 = v3 >> 2;
        totalVerts -= v3;

        for (int v1 = 0; v1 < v14; ++v1, ++v6) {
            if (v6 == emitter->m_maxParticles) {
                v6 = 0;
            }
            float v16;
            EPMAnimParticle *v18 = &emitter->m_animParticles[v6];
            v16 = (float)(v18->size * 0.5);
            int v15 = (int)(-v16);
            int v10 = (int)(v16);

            PMPush(v18->pos, outPtr);
            PMPush(v18->color, outPtr);
            PMPush(v18->uv[0].u, outPtr);
            PMPush(1.0f - v18->uv[0].v, outPtr);
            PMPush((unsigned int)((v15 << 16) | (v15 & 0xffff)), outPtr);

            PMPush(v18->pos, outPtr);
            PMPush(v18->color, outPtr);
            PMPush(v18->uv[1].u, outPtr);
            PMPush(1.0f - v18->uv[1].v, outPtr);
            PMPush((unsigned int)((v15 << 16) | (v10 & 0xffff)), outPtr);

            PMPush(v18->pos, outPtr);
            PMPush(v18->color, outPtr);
            PMPush(v18->uv[2].u, outPtr);
            PMPush(1.0f - v18->uv[2].v, outPtr);
            PMPush((unsigned int)((v10 << 16) | v10), outPtr);

            PMPush(v18->pos, outPtr);
            PMPush(v18->color, outPtr);
            PMPush(v18->uv[3].u, outPtr);
            PMPush(1.0f - v18->uv[3].v, outPtr);
            PMPush((unsigned int)((v10 << 16) | (v15 & 0xffff)), outPtr);
        }
    }
}

void EParticleManager::DrawRotatedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                              int totalVerts, int startIdx, unsigned int *&outPtr)
{
    int v6 = startIdx;
    while (numBatches--) {
        int v3 = numBatches ? 0x120 : totalVerts;
        int v14 = v3 >> 2;
        totalVerts -= v3;

        for (int v1 = 0; v1 < v14; ++v1, ++v6) {
            if (v6 == emitter->m_maxParticles) {
                v6 = 0;
            }
            float v13;
            EPMParticle *v17 = &emitter->m_particles[v6];
            v13 = (float)(v17->size * 0.5);
            int v15 = PMFastFloatToInt(v17->rot);
            float v16 = g_pmSinTable[v15];
            float v2;
            float v4 = g_pmCosTable[v15];
            float v9 = -v13;
            v2 = v13;

            float v18;
            float v10;

            PMPush(v17->pos, outPtr);
            PMPush(v17->color, outPtr);
            PMPush(0.0f, outPtr);
            PMPush(1.0f, outPtr);
            v18 = (v4 + v16) * v9;
            v10 = (v4 - v16) * v9;
            PMPush((unsigned int)((PMFastFloatToInt(v10) << 16) | (PMFastFloatToInt(v18) & 0xffff)), outPtr);

            PMPush(v17->pos, outPtr);
            PMPush(v17->color, outPtr);
            PMPush(1.0f, outPtr);
            PMPush(1.0f, outPtr);
            v18 = v2 * v4 + v9 * v16;
            v10 = -v2 * v16 + v9 * v4;
            PMPush((unsigned int)((PMFastFloatToInt(v10) << 16) | (PMFastFloatToInt(v18) & 0xffff)), outPtr);

            PMPush(v17->pos, outPtr);
            PMPush(v17->color, outPtr);
            PMPush(1.0f, outPtr);
            PMPush(0.0f, outPtr);
            v18 = (v4 + v16) * v2;
            v10 = (v4 - v16) * v2;
            PMPush((unsigned int)((PMFastFloatToInt(v10) << 16) | (PMFastFloatToInt(v18) & 0xffff)), outPtr);

            PMPush(v17->pos, outPtr);
            PMPush(v17->color, outPtr);
            PMPush(0.0f, outPtr);
            PMPush(0.0f, outPtr);
            v18 = v9 * v4 + v2 * v16;
            v10 = -v9 * v16 + v2 * v4;
            PMPush((unsigned int)((PMFastFloatToInt(v10) << 16) | (PMFastFloatToInt(v18) & 0xffff)), outPtr);
        }
    }
}

void EParticleManager::DrawAnimatedRotatedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                                      int totalVerts, int startIdx, unsigned int *&outPtr)
{
    int v3;
    float v10;
    float v15, v16, v18, v13, v9, v17;
    float v19 = 0.0f;
    float v5 = 1.0f;
    int v11 = startIdx;
    EPMVec3Zero v1;
    EPMVec3Zero v14;
    EPMVec3Zero v4;
    float v2;
    static const float kFive = 5.0f;
    float v6 = kFive * kFive;
    v10 = v6;
    (void)v19;
    (void)v5;
    (void)v10;

    while (numBatches--) {
        int v12 = numBatches ? 0x120 : totalVerts;
        int v8 = v12 >> 2;
        totalVerts -= v12;

        for (int v7 = 0; v7 < v8; ++v7, ++v11) {
            if (v11 == emitter->m_maxParticles) {
                v11 = 0;
            }
            EPMAnimParticle *v0 = &emitter->m_animParticles[v11];
            v13 = (float)(v0->size * 0.5);
            v3 = PMFastFloatToInt(v0->rot);
            v15 = g_pmSinTable[v3];
            v16 = g_pmCosTable[v3];
            v9 = -v13;
            v17 = v13;

            PMPush(v0->pos, outPtr);
            PMPush(v0->color, outPtr);
            PMPush(v0->uv[0].u, outPtr);
            PMPush(1.0f - v0->uv[0].v, outPtr);
            v18 = (v16 + v15) * v9;
            v2 = (v16 - v15) * v9;
            PMPush((unsigned int)((PMFastFloatToInt(v2) << 16) | (PMFastFloatToInt(v18) & 0xffff)), outPtr);

            PMPush(v0->pos, outPtr);
            PMPush(v0->color, outPtr);
            PMPush(v0->uv[1].u, outPtr);
            PMPush(1.0f - v0->uv[1].v, outPtr);
            v18 = v17 * v16 + v9 * v15;
            v2 = -v17 * v15 + v9 * v16;
            PMPush((unsigned int)((PMFastFloatToInt(v2) << 16) | (PMFastFloatToInt(v18) & 0xffff)), outPtr);

            PMPush(v0->pos, outPtr);
            PMPush(v0->color, outPtr);
            PMPush(v0->uv[2].u, outPtr);
            PMPush(1.0f - v0->uv[2].v, outPtr);
            v18 = (v16 + v15) * v17;
            v2 = (v16 - v15) * v17;
            PMPush((unsigned int)((PMFastFloatToInt(v2) << 16) | (PMFastFloatToInt(v18) & 0xffff)), outPtr);

            PMPush(v0->pos, outPtr);
            PMPush(v0->color, outPtr);
            PMPush(v0->uv[3].u, outPtr);
            PMPush(1.0f - v0->uv[3].v, outPtr);
            v18 = v9 * v16 + v17 * v15;
            v2 = -v9 * v15 + v17 * v16;
            PMPush((unsigned int)((PMFastFloatToInt(v2) << 16) | (PMFastFloatToInt(v18) & 0xffff)), outPtr);
        }
    }
}
