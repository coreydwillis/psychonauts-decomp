// The fixed directions and rotations of the engine, in the order in which the game sets them when
// it starts. The values are the original ones, the names are provisional.
#include "engine.h"
#include "angle_constants.h"

// 0x007952f8. This file has no copy of the first factor with less precision.
static const double g_rotationPi = PI;
double g_rotationDegToRad = g_rotationPi / 180.0;       // 0x00795308
double g_vectorRadToDeg = 180.0 / g_rotationPi;         // 0x00795300
float g_vectorRadToDegF = g_vectorRadToDeg;             // 0x007952f8
EVec2 g_origin(0.0f, 0.0f);                           // 0x007952b0
EVec3 g_zeroVector(0.0f, 0.0f, 0.0f);                 // 0x007952b8
Color g_black(0.0f, 0.0f, 0.0f, 0.0f);                  // 0x007952c4, black that is not visible
EVec3 g_unitX(1.0f, 0.0f, 0.0f);                      // 0x007952d4
EVec3 g_unitY(0.0f, 1.0f, 0.0f);                      // 0x007952e0
EVec3 g_unitZ(0.0f, 0.0f, 1.0f);                      // 0x007952ec

static const double g_quatPi = PI;
double g_quatDegToRad = g_quatPi / 180.0;               // 0x00795328
double g_quatRadToDeg = 180.0 / g_quatPi;               // 0x00795338
float g_quatRadToDegF = g_quatRadToDeg;                 // 0x00795330
EQuat g_identityQuat(0.0f, 0.0f, 0.0f, 1.0f);           // 0x00795318

#ifdef _M_IX86
#include <xmmintrin.h>

static inline EMat4 MulMat_b47(const EMat4 &a, const EMat4 &b) { return a * b; }

// 0x00422330 (185 B) & 0x00422280 (163 B) - ECollision::IntersectLine / IntersectSphere (provisional)
struct ELine_b47 {
    EVec3 a, b;
    EVec3 &GetB() { return b; }
};
struct ESphere_b47 {
    EVec3 center;
    float radius;
    ESphere_b47() { center.Zero(); }
};
struct EHit_b47 {
    char pad0[0x10];
    unsigned short m_10;
};
struct ECollParent_b47 {
    char pad0[0x10];
    EMat4 m_mat;
};
struct ECollMesh_b47 {
    EHit_b47 *TestLine(const ELine_b47 &line, EHit_b47 *hit);
    EHit_b47 *TestSphere(const ESphere_b47 &sph, EHit_b47 *hit);
};
struct EEntity_422330 {
    char pad0[0x10];
    ECollParent_b47 *m_parent;
    char pad14[0x54];
    ECollMesh_b47 *m_mesh;
    EHit_b47 *CheckForIntersection(const ELine_b47 &line, EHit_b47 *hit)
    {
        ECollParent_b47 *p = m_parent;
        EMat4 inv = p->m_mat.RigidInverse();
        ELine_b47 local;
        EVec3 b = inv.TransformPoint(line.b);
        EVec3 a = inv.TransformPoint(line.a);
        local.a = a;
        local.GetB() = b;
        hit = m_mesh->TestLine(local, hit);
        if (!hit)
            return 0;
        hit->m_10 = 0;
        return hit;
    }
    EHit_b47 *CheckForIntersection(const ESphere_b47 &sph, EHit_b47 *hit)
    {
        ESphere_b47 local;
        ECollParent_b47 *p = m_parent;
        EMat4 inv = p->m_mat.RigidInverse();
        EVec3 c = inv.TransformPoint(sph.center);
        local.center = c;
        local.radius = sph.radius;
        hit = m_mesh->TestSphere(local, hit);
        if (!hit)
            return 0;
        hit->m_10 = 0;
        return hit;
    }
};
EHit_b47 *__fastcall force_422330(EEntity_422330 *c, int, const ELine_b47 &l, EHit_b47 *h)
{
    return c->CheckForIntersection(l, h);
}
EHit_b47 *__fastcall force_422280(EEntity_422330 *c, int, const ESphere_b47 &s, EHit_b47 *h)
{
    return c->CheckForIntersection(s, h);
}

// 0x005f6f10 (178 B) - ETransform::GetInverseMatrix (provisional)
struct EQuatHolder_b47 {
    EQuat GetQuat() const;
};
struct ETrans_5f6f10 {
    EVec3 m_pos;
    char padc[0xc];
    EQuatHolder_b47 m_q;
    EMat4 GetInverseMatrix()
    {
        EMat4 m = m_q.GetQuat().ToMatrix();
        EVec3 t = m.TransformVector(m_pos);
        m.SetTranslation(EVec3(-t.x, -t.y, -t.z));
        return m;
    }
};
EMat4 __fastcall force_5f6f10(ETrans_5f6f10 *t) { return t->GetInverseMatrix(); }

// 0x004c57a0 (149 B) - ECamTarget::GetOffsetPos (provisional)
struct ETrigA8_b47 {
    const EMat4 &GetWorldMatrix() const;
};
struct EPlayer_b47 {
    char pad0[0xa8];
    ETrigA8_b47 *m_a8;
};
struct EApp_b47 {
    char pad0[0x818c];
    EPlayer_b47 *m_player;
};
extern EApp_b47 *g_app_b47;
struct EBubbleControlHandler_4c57a0 {
    EVec3 GetBubblePosition()
    {
        EPlayer_b47 *p = g_app_b47->m_player;
        ETrigA8_b47 *a8 = p->m_a8;
        EMat4 wm = a8->GetWorldMatrix();
        float h = 237.0f;
        EVec3 off;
        off.x = 0.0f;
        off.y = h;
        off.z = 0.0f;
        EVec3 res = wm.TransformPoint(off);
        return res;
    }
};
EVec3 __fastcall force_4c57a0(EBubbleControlHandler_4c57a0 *c) { return c->GetBubblePosition(); }

// 0x004a3170 (105 B) - EMat4::RotateX (provisional)
EMat4 RotationXMatrix_b47(float angle);
struct EMatRotX_4a3170 {
    EMat4 m;
    void RotateX(float angle);
};
void EMatRotX_4a3170::RotateX(float angle)
{
    if (angle != 0.0)
        m = m * RotationXMatrix_b47(angle);
}

// 0x00486e20 (147 B) - ETriggerWithContents::GetWorldMatrix (provisional)
struct ETrigVol_486e20 {
    char pad0[0x34];
    ETrigA8_b47 *m_a8;
    int pad38, pad3c;
    EMat4 m_invMat;
    EMat4 GetWorldMatrix()
    {
        if (m_a8) {
            EMat4 r = MulMat_b47(m_a8->GetWorldMatrix(), m_invMat.RigidInverse());
            return r;
        } else {
            return m_invMat.RigidInverse();
        }
    }
};
EMat4 __fastcall force_486e20(ETrigVol_486e20 *v) { return v->GetWorldMatrix(); }

// 0x0069d5a0 (379 B) - EOctree::Traverse (provisional)
struct ENGINE_ALIGN(16) EOctreeBox_b47 {
    float x, y, z, half;
};
struct EBox3_b47 {
    EVec3 lo, hi;
};
struct EOctreeTravCtx_b47 {
    void *cb;
    void *user;
    unsigned int order0;
    unsigned int order1;
    void *arg;
};
struct ENGINE_ALIGN(16) EOctreeBoxCtx_b47 {
    EVec3 lo;
    float loPad;
    EVec3 hi;
    float hiPad;
    EOctreeTravCtx_b47 ctx;
    EVec3 &GetHi() { return hi; }
};
bool BoxTouchesSphereBounds_b47(const EBox3_b47 *box, const EOctreeBox_b47 *root);
struct EOctreeBoxVal_b47 {
    float x, y, z, half;
};
struct EOctree_69d5a0 {
    EOctreeBox_b47 m_root;
    bool TravBoxSSE(EOctreeBoxCtx_b47 *ctx, int node, __m128 root);
    bool TravBoxScalar(EOctreeBoxCtx_b47 *ctx, int node, EOctreeBoxVal_b47 root);
    bool TravAllSSE(EOctreeBoxCtx_b47 *ctx, int node, __m128 root);
    bool TravAllScalar(EOctreeBoxCtx_b47 *ctx, int node, const EOctreeBox_b47 *root);
    bool Walk(void *cb, void *user, void *arg, const EBox3_b47 *bounds)
    {
        if (bounds) {
            if (!BoxTouchesSphereBounds_b47(bounds, &m_root))
                return true;
            EOctreeBoxCtx_b47 bctx;
            bctx.ctx.cb = cb;
            bctx.ctx.user = user;
            bctx.ctx.arg = arg;
            bctx.ctx.order0 = 0x06020400;
            bctx.ctx.order1 = 0x07030501;
            bctx.lo = bounds->lo;
            bctx.GetHi() = bounds->hi;
            bctx.loPad = 0.0f;
            bctx.hiPad = 0.0f;
            if (g_useSSE) {
                return TravBoxSSE(&bctx, 0, *(__m128 *)&m_root);
            } else {
                return TravBoxScalar(&bctx, 0, *(EOctreeBoxVal_b47 *)&m_root);
            }
        } else {
            EOctreeBoxCtx_b47 ctx;
            ctx.ctx.cb = cb;
            ctx.ctx.user = user;
            ctx.ctx.arg = arg;
            ctx.ctx.order0 = 0x06020400;
            ctx.ctx.order1 = 0x07030501;
            if (g_useSSE) {
                return TravAllSSE(&ctx, 0, *(__m128 *)&m_root);
            } else {
                return TravAllScalar(&ctx, 0, &m_root);
            }
        }
    }
};
bool __fastcall force_69d5a0(EOctree_69d5a0 *o, int, void *a, void *b, void *c, const EBox3_b47 *d)
{
    return o->Walk(a, b, c, d);
}
#endif

