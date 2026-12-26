// Matched extra game functions — batch 4 (EParticleManager oriented quad sprites).
// Compiled by tools/build.sh into build/game_extra/decomp_batch4.obj.

#include <string.h>

struct EPMOEuler {
    float x, y, z;
};

struct EPMOVec3 {
    float x, y, z;
    EPMOVec3() {
        z = 0.0f;
        y = 0.0f;
        x = 0.0f;
    }
    EPMOVec3(float ax, float ay, float az) {
        x = ax;
        y = ay;
        z = az;
    }
    EPMOVec3(const EPMOEuler &e) {
        x = e.x;
        y = e.y;
        z = e.z;
    }
    float Normalize();                                    // 0x00413310
    float Dot(const EPMOVec3 &rhs) const;                 // 0x00401900
    EPMOVec3 Cross(const EPMOVec3 &rhs) const;            // 0x00418a10
    EPMOVec3 CrossNormalized(const EPMOVec3 &rhs) const;  // 0x0069bc40
    EPMOVec3 operator+(const EPMOVec3 &rhs) const;        // 0x00401dc0
    EPMOVec3 operator-(const EPMOVec3 &rhs) const;        // 0x00401e20
    void Set(float ax, float ay, float az) {
        x = ax;
        y = ay;
        z = az;
    }
};

extern EPMOVec3 operator*(float s, const EPMOVec3 &v);    // 0x004135c0
extern float ACosDeg(float x);                            // 0x0042e1e0

struct EPMOAxisAngle {
    float x, y, z, angle;
    EPMOAxisAngle(const EPMOVec3 &a, float ang) {
        x = a.x;
        y = a.y;
        z = a.z;
        angle = ang;
    }
    EPMOEuler ToEuler() const;                            // 0x0069bdb0
};

struct __declspec(align(16)) EPMOMat4 {
    float m[4][4];
    EPMOMat4() {}
    EPMOMat4 &operator=(const EPMOMat4 &rhs) {
        memcpy(this, &rhs, sizeof(*this));
        return *this;
    }
    EPMOMat4 operator*(const EPMOMat4 &rhs) const;        // 0x00433e50
    EPMOVec3 TransformVector(const EPMOVec3 &v) const;    // 0x004137f0
};

extern EPMOMat4 RotationXMatrix(float deg);               // 0x00692060
extern EPMOMat4 RotationYMatrix(float deg);               // 0x00692140
extern EPMOMat4 RotationZMatrix(float deg);               // 0x00692220
extern EPMOMat4 EulerToMatrix(const EPMOVec3 &euler);     // 0x00692300

struct EPMOPhysics {
    char pad0[0x10];
    EPMOMat4 m_worldMat; // +0x10
    const EPMOMat4 &GetWorldMatrix() const { return m_worldMat; }
    const EPMOVec3 &GetUltimateGravityDir(); // 0x0046d610
};

struct EPMOCamera {
    char pad0[0x50];
    EPMOMat4 m_mat; // +0x50
    EPMOVec3 GetViewVector() const {
        return EPMOVec3(-m_mat.m[0][2], -m_mat.m[1][2], -m_mat.m[2][2]);
    }
};

struct EPMOGameApp {
    EPMOCamera *GetRenderCamera(); // 0x0050e570
};

extern EPMOGameApp *g_pmoApp; // 0x0078bc20

struct EPMONormalParticle {
    EPMOVec3 pos;         // +0x00
    unsigned int color;   // +0x0c
    float size;           // +0x10 (sizeof = 0x14)
};

struct EPMORotParticle {
    EPMOVec3 pos;         // +0x00
    unsigned int color;   // +0x0c
    float size;           // +0x10
    float rotX;           // +0x14
    float rot;            // +0x18
    float rotZ;           // +0x1c (sizeof = 0x20)
};

struct EPMOUV {
    float u, v;
};

struct EPMOAnimParticle {
    EPMOVec3 pos;         // +0x00
    unsigned int color;   // +0x0c
    float size;           // +0x10
    float rotX;           // +0x14
    float rot;            // +0x18
    float rotZ;           // +0x1c
    EPMOUV uv[4];         // +0x20..+0x3f (sizeof = 0x40)
};

struct EPMOExtraParticle {
    EPMOVec3 vel;         // +0x00
    char pad0c[0x1c - 0xc]; // sizeof = 0x1c
};

struct EPMORotExtraParticle {
    EPMOVec3 vel;         // +0x00
    char pad0c[0x28 - 0xc]; // sizeof = 0x28
};

struct EPMOAnimExtraParticle {
    EPMOVec3 vel;         // +0x00
    char pad0c[0x30 - 0xc]; // sizeof = 0x30
};

struct EParticleEmitterEntity {
    char pad0[0x10];
    EPMOPhysics *m_physics;                     // +0x10
    char pad14[0x6c - 0x14];
    EPMONormalParticle *m_normalParticles;      // +0x6c
    EPMORotParticle *m_particles;               // +0x70
    EPMOAnimParticle *m_animParticles;          // +0x74
    EPMOExtraParticle *m_extraParticles;        // +0x78
    EPMORotExtraParticle *m_rotExtraParticles;  // +0x7c
    EPMOAnimExtraParticle *m_animExtraParticles;// +0x80
    EPMOVec3 *m_orientVecs;                     // +0x84
    char pad88[0xa4 - 0x88];
    int m_maxParticles;                         // +0xa4
    char pada8[0x120 - 0xa8];
    unsigned int m_flags;                       // +0x120
    char pad124[0x150 - 0x124];
    int m_orientMode;                           // +0x150
    char pad154[0x160 - 0x154];
    float m_heightScale;                        // +0x160
    float m_widthScale;                         // +0x164

    EPMOPhysics *GetPhysics() { return m_physics; }
};

struct EPMORenderer {
    char pad0[0x2bc];
    int m_streamBytes; // +0x2bc
};

extern EPMORenderer *g_pmoRenderer; // 0x007914a8
extern float g_pmoSinTable[];       // 0x007872c0
extern float g_pmoCosTable[];       // 0x00786d18

static inline int PMOFastFloatToInt(float f) {
    int r;
    __asm {
        fld f
        fistp r
    }
    return r;
}

template <class T>
static inline void PMOPush(const T &v, unsigned int *&p) {
    memcpy(p, &v, sizeof(T));
    p = (unsigned int *)((char *)p + sizeof(T));
    g_pmoRenderer->m_streamBytes += sizeof(T);
}

struct EParticleManager {
    void DrawOrientedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                 int totalVerts, int startIdx, unsigned int *&outPtr); // 0x004b06a0
    void DrawAnimatedOrientedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                         int totalVerts, int startIdx, unsigned int *&outPtr); // 0x004b1990
    void DrawRotatedOrientedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                        int totalVerts, int startIdx, unsigned int *&outPtr); // 0x004b2590
    void DrawAnimatedRotatedOrientedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                                int totalVerts, int startIdx, unsigned int *&outPtr); // 0x004b31d0
};

// =========================================================================
// 1. EParticleManager::DrawOrientedQuadSprites (0x004b06a0, 2967 B)
// =========================================================================

void EParticleManager::DrawOrientedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                               int totalVerts, int startIdx, unsigned int *&outPtr)
{
    int idx = startIdx;
    EPMOVec3 up;
    EPMOVec3 right;
    EPMOVec3 vertPos;
    EPMOVec3 normal;
    bool bOrientNormal = (emitter->m_flags & 0x800000) != 0;
    bool bFlag100 = (emitter->m_flags & 0x100) != 0;
    (void)bFlag100;
    EPMOMat4 worldMat = emitter->GetPhysics()->GetWorldMatrix();
    (void)worldMat;
    EPMOVec3 camView = g_pmoApp->GetRenderCamera()->GetViewVector();
    EPMOVec3 gravDir = emitter->GetPhysics()->GetUltimateGravityDir();

    while (numBatches--) {
        int batchVerts = numBatches ? 0x120 : totalVerts;
        int batchQuads = batchVerts >> 2;
        totalVerts -= batchVerts;

        for (int i = 0; i < batchQuads; ++i, ++idx) {
            if (idx == emitter->m_maxParticles) {
                idx = 0;
            }
            EPMONormalParticle *p = &emitter->m_normalParticles[idx];
            EPMOExtraParticle *extra = &emitter->m_extraParticles[idx];
            (void)extra;
            float halfW = (float)(p->size * 0.5);
            float halfH;
            if (emitter->m_heightScale > 0.0) {
                halfH = halfW * emitter->m_widthScale;
                halfW *= emitter->m_heightScale;
            } else {
                halfH = halfW;
            }

            if (emitter->m_orientMode) {
                up = emitter->m_orientVecs[idx];
                right = up.CrossNormalized(gravDir);
            } else if (bOrientNormal) {
                normal = emitter->m_orientVecs[idx];
                normal.Normalize();
                up = normal.CrossNormalized(gravDir);
                right = up.Cross(normal);
            } else {
                up = emitter->m_orientVecs[idx];
                up.Normalize();
                right = up.CrossNormalized(camView);
            }

            vertPos = p->pos - halfW * right - halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(0.0f, outPtr);
            PMOPush(1.0f, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos + halfW * right - halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(1.0f, outPtr);
            PMOPush(1.0f, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos + halfW * right + halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(1.0f, outPtr);
            PMOPush(0.0f, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos - halfW * right + halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(0.0f, outPtr);
            PMOPush(0.0f, outPtr);
            PMOPush((unsigned int)0, outPtr);
        }
    }
}

// =========================================================================
// 2. EParticleManager::DrawAnimatedOrientedQuadSprites (0x004b1990, 3069 B)
// =========================================================================

void EParticleManager::DrawAnimatedOrientedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                                       int totalVerts, int startIdx, unsigned int *&outPtr)
{
    EPMOUV uv;
    uv.u = 0.0f;
    uv.v = 1.0f;
    (void)uv;
    int idx = startIdx;
    EPMOVec3 vertPos;
    EPMOVec3 up;
    EPMOVec3 right;
    bool bOrientNormal = (emitter->m_flags & 0x800000) != 0;
    bool bFlag100 = (emitter->m_flags & 0x100) != 0;
    (void)bFlag100;
    EPMOMat4 worldMat = emitter->GetPhysics()->GetWorldMatrix();
    (void)worldMat;
    EPMOVec3 camView = g_pmoApp->GetRenderCamera()->GetViewVector();
    EPMOVec3 gravDir = emitter->GetPhysics()->GetUltimateGravityDir();

    while (numBatches--) {
        int batchVerts = numBatches ? 0x120 : totalVerts;
        int batchQuads = batchVerts >> 2;
        totalVerts -= batchVerts;

        for (int i = 0; i < batchQuads; ++i, ++idx) {
            if (idx == emitter->m_maxParticles) {
                idx = 0;
            }
            EPMOAnimParticle *p = &emitter->m_animParticles[idx];
            EPMOAnimExtraParticle *extra = &emitter->m_animExtraParticles[idx];
            (void)extra;
            float halfW = (float)(p->size * 0.5);
            float halfH;
            if (emitter->m_heightScale > 0.0) {
                halfH = halfW * emitter->m_widthScale;
                halfW *= emitter->m_heightScale;
            } else {
                halfH = halfW;
            }

            if (emitter->m_orientMode) {
                up = emitter->m_orientVecs[idx];
                right = up.CrossNormalized(gravDir);
            } else if (bOrientNormal) {
                EPMOVec3 normal;
                if (bFlag100) {
                    normal = emitter->m_orientVecs[idx];
                } else {
                    normal = emitter->m_orientVecs[idx];
                }
                normal.Normalize();
                up = normal.CrossNormalized(gravDir);
                right = up.Cross(normal);
            } else {
                up = emitter->m_orientVecs[idx];
                up.Normalize();
                right = up.CrossNormalized(camView);
            }

            vertPos = p->pos - halfW * right - halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(p->uv[0].u, outPtr);
            PMOPush(1.0f - p->uv[0].v, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos + halfW * right - halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(p->uv[1].u, outPtr);
            PMOPush(1.0f - p->uv[1].v, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos + halfW * right + halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(p->uv[2].u, outPtr);
            PMOPush(1.0f - p->uv[2].v, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos - halfW * right + halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(p->uv[3].u, outPtr);
            PMOPush(1.0f - p->uv[3].v, outPtr);
            PMOPush((unsigned int)0, outPtr);
        }
    }
}

// =========================================================================
// 3. EParticleManager::DrawRotatedOrientedQuadSprites (0x004b2590, 3123 B)
// =========================================================================

void EParticleManager::DrawRotatedOrientedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                                      int totalVerts, int startIdx, unsigned int *&outPtr)
{
    int idx = startIdx;
    EPMOVec3 vertPos;
    EPMOVec3 up;
    EPMOVec3 right;

    while (numBatches--) {
        int batchVerts = numBatches ? 0x120 : totalVerts;
        int batchQuads = batchVerts >> 2;
        totalVerts -= batchVerts;

        for (int i = 0; i < batchQuads; ++i, ++idx) {
            if (idx == emitter->m_maxParticles) {
                idx = 0;
            }
            EPMORotParticle *p = &emitter->m_particles[idx];
            EPMORotExtraParticle *extra = &emitter->m_rotExtraParticles[idx];
            float halfW = (float)(p->size * 0.5);
            float halfH;
            if (emitter->m_heightScale > 0.0) {
                halfH = halfW * emitter->m_widthScale;
                halfW *= emitter->m_heightScale;
            } else {
                halfH = halfW;
            }

            int angIdx = PMOFastFloatToInt(p->rot);
            float s = g_pmoSinTable[angIdx];
            float c = g_pmoCosTable[angIdx];
            (void)s;
            (void)c;

            if (emitter->m_orientMode) {
                up = emitter->m_orientVecs[idx];
                right = up.CrossNormalized(EPMOVec3(0.0f, 1.0f, 0.0f));
            } else {
                up.Set(1.0f, 0.0f, 0.0f);
                right.Set(0.0f, 0.0f, 1.0f);
            }

            EPMOVec3 vel = extra->vel;
            vel.Normalize();
            EPMOVec3 yAxis(0.0f, 1.0f, 0.0f);
            float dot = vel.Dot(yAxis);
            EPMOVec3 axis = vel.Cross(yAxis);
            axis.Normalize();
            float ang = ACosDeg(dot);
            EPMOAxisAngle aa(axis, ang);
            EPMOEuler euler = aa.ToEuler();
            EPMOMat4 rotX = RotationXMatrix(p->rotX);
            EPMOMat4 alignMat = EulerToMatrix(euler);
            EPMOMat4 m1 = alignMat * rotX;
            EPMOMat4 rotZ = RotationZMatrix(p->rotZ);
            EPMOMat4 rotY = RotationYMatrix(p->rot);
            EPMOMat4 m2 = m1 * rotZ;
            EPMOMat4 m3 = m2 * rotY;
            up = m3.TransformVector(up);
            right = m3.TransformVector(right);

            vertPos = p->pos - halfW * right - halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(0.0f, outPtr);
            PMOPush(1.0f, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos + halfW * right - halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(1.0f, outPtr);
            PMOPush(1.0f, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos + halfW * right + halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(1.0f, outPtr);
            PMOPush(0.0f, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos - halfW * right + halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(0.0f, outPtr);
            PMOPush(0.0f, outPtr);
            PMOPush((unsigned int)0, outPtr);
        }
    }
}

// =========================================================================
// 4. EParticleManager::DrawAnimatedRotatedOrientedQuadSprites (0x004b31d0, 3180 B)
// =========================================================================

void EParticleManager::DrawAnimatedRotatedOrientedQuadSprites(EParticleEmitterEntity *emitter, int numBatches,
                                                              int totalVerts, int startIdx, unsigned int *&outPtr)
{
    EPMOUV uv;
    uv.u = 0.0f;
    uv.v = 1.0f;
    (void)uv;
    int idx = startIdx;
    EPMOVec3 vertPos;
    EPMOVec3 up;
    EPMOVec3 right;

    while (numBatches--) {
        int batchVerts = numBatches ? 0x120 : totalVerts;
        int batchQuads = batchVerts >> 2;
        totalVerts -= batchVerts;

        for (int i = 0; i < batchQuads; ++i, ++idx) {
            if (idx == emitter->m_maxParticles) {
                idx = 0;
            }
            EPMOAnimParticle *p = &emitter->m_animParticles[idx];
            EPMOAnimExtraParticle *extra = &emitter->m_animExtraParticles[idx];
            float halfW = (float)(p->size * 0.5);
            float halfH;
            if (emitter->m_heightScale > 0.0) {
                halfH = halfW * emitter->m_widthScale;
                halfW *= emitter->m_heightScale;
            } else {
                halfH = halfW;
            }

            int angIdx = PMOFastFloatToInt(p->rot);
            float s = g_pmoSinTable[angIdx];
            float c = g_pmoCosTable[angIdx];
            (void)s;
            (void)c;

            if (emitter->m_orientMode) {
                up = emitter->m_orientVecs[idx];
                right = up.CrossNormalized(EPMOVec3(0.0f, 1.0f, 0.0f));
            } else {
                up.Set(1.0f, 0.0f, 0.0f);
                right.Set(0.0f, 0.0f, 1.0f);
            }

            EPMOVec3 vel = extra->vel;
            vel.Normalize();
            EPMOVec3 yAxis(0.0f, 1.0f, 0.0f);
            float dot = vel.Dot(yAxis);
            EPMOVec3 axis = vel.Cross(yAxis);
            axis.Normalize();
            float ang = ACosDeg(dot);
            EPMOAxisAngle aa(axis, ang);
            EPMOEuler euler = aa.ToEuler();
            EPMOVec3 eulerVec = euler;
            EPMOMat4 rotMat = EulerToMatrix(eulerVec) * RotationXMatrix(p->rotX);
            rotMat = rotMat * RotationZMatrix(p->rotZ) * RotationYMatrix(p->rot);
            up = rotMat.TransformVector(up);
            right = rotMat.TransformVector(right);

            vertPos = p->pos - halfW * right - halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(p->uv[0].u, outPtr);
            PMOPush(1.0f - p->uv[0].v, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos + halfW * right - halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(p->uv[1].u, outPtr);
            PMOPush(1.0f - p->uv[1].v, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos + halfW * right + halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(p->uv[2].u, outPtr);
            PMOPush(1.0f - p->uv[2].v, outPtr);
            PMOPush((unsigned int)0, outPtr);

            vertPos = p->pos - halfW * right + halfH * up;
            PMOPush(vertPos, outPtr);
            PMOPush(p->color, outPtr);
            PMOPush(p->uv[3].u, outPtr);
            PMOPush(1.0f - p->uv[3].v, outPtr);
            PMOPush((unsigned int)0, outPtr);
        }
    }
}
