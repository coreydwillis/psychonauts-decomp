// The fixed matrices, directions and rotations of the engine, in the order in which the game sets
// them when it starts. The values are the original ones, the names are provisional.
#include "engine.h"
#include "matrix3.h"
#include "angle_constants.h"

// 0x007933c0
ANGLE_CONSTANTS(g_geometry)

// 0x00793444
ANGLE_CONSTANTS(g_matrix)
EMat4 g_identityMatrix(1.0f, 0.0f, 0.0f, 0.0f,        // 0x007933e0
                         0.0f, 1.0f, 0.0f, 0.0f,
                         0.0f, 0.0f, 1.0f, 0.0f,
                         0.0f, 0.0f, 0.0f, 1.0f);
EMat3 g_identityMatrix3(1.0f, 0.0f, 0.0f,            // 0x00793420
                           0.0f, 1.0f, 0.0f,
                           0.0f, 0.0f, 1.0f);
EMat4 g_zeroMatrix(0.0f, 0.0f, 0.0f, 0.0f,            // 0x00793450
                     0.0f, 0.0f, 0.0f, 0.0f,
                     0.0f, 0.0f, 0.0f, 0.0f,
                     0.0f, 0.0f, 0.0f, 0.0f);

// 0x00793508
ANGLE_CONSTANTS(g_random)

#ifdef _M_IX86
#include <math.h>

static double g_deg2rad_b46;
static const float g_eps_b46 = 1e-5f;

static inline EMat4 MulMat_b46(const EMat4 &a, const EMat4 &b) { return a * b; }

// 0x004cda40 (298 B) - provisional name
struct ECamera_4cda40 {
    int pad0, pad4;
    EVec3 pos;
    EMat4 GetWorldAlignedBillboardMatrix(const EVec3 &target, const EVec3 &up)
    {
        EVec3 p = pos;
        EVec3 dir = p - target;
        dir = dir - dir.Dot(up) * up;
        dir.Normalize();
        EVec3 u = up;
        EVec3 right = dir.CrossNormalized(u);
        EMat4 mat = g_identityMatrix;
        mat.SetAxes(right, u, dir);
        return mat;
    }
};
EMat4 __fastcall force_4cda40(ECamera_4cda40 *o, int, const EVec3 &t, const EVec3 &u)
{
    return o->GetWorldAlignedBillboardMatrix(t, u);
}

// 0x00692540 (283 B) - InversePerspectiveMatrix (provisional name)
EMat4 InvPerspMatrix_692540(float fov, float aspect, float znear, float zfar)
{
    float halfFov = (float)(fov / 2.0);
    float qFov = (float)(halfFov * 0.5);
    float tanHalf = (float)tan(qFov * g_deg2rad_b46);
    float h = 1.0f / tanHalf;
    float asp;
    if (aspect > g_eps_b46)
        asp = aspect;
    else
        asp = g_eps_b46;
    float w = h / asp;
    double dz;
    if (znear - zfar < -g_eps_b46)
        dz = znear - zfar;
    else
        dz = -g_eps_b46;
    float q = (float)(zfar / dz);
    float qn = q * znear;
    EMat4 m = g_zeroMatrix;
    m.m[0][0] = 1.0f / w;
    m.m[1][1] = 1.0f / h;
    m.m[2][3] = 1.0f / qn;
    m.m[3][2] = -1.0f;
    m.m[3][3] = 1.0f / znear;
    return m;
}

// 0x005db090 (276 B) - provisional name
struct EUIRenderer_b46 {
    void DrawBox(const EMat4 &m, float sx, float sy, const Color &c,
                 float a, float b, float d, float e, float f, float g);
};
struct EGameApp_b46 {
    char pad[0x8c84];
    EUIRenderer_b46 *ui;
};
extern EGameApp_b46 *g_app_b46;

struct EDialogManager {
    void DrawTextBackgroundLineEmitter(float x, float y, float w, float h, float alpha)
    {
        float sx = (float)(w / 1.27);
        float sy = (float)(h / 1.35);
        Color col(128.0f, 178.0f, 20.0f, (float)(alpha * 128.0));
        col /= 255.0f;
        EMat4 mat = g_identityMatrix;
        mat.SetTranslation(EVec3(x, y, 0.0f));
        g_app_b46->ui->DrawBox(mat, sx, sy, col, 0.25f, 0.9f, 0.95f, 5.0f, 5.0f, 0.0f);
    }
};
void __fastcall force_5db090(EDialogManager *p, int, float x, float y, float w, float h, float a)
{
    p->DrawTextBackgroundLineEmitter(x, y, w, h, a);
}

// 0x0046e0a0 (270 B) - EPhysics::SetAbsTrans (provisional name)
struct ESubMat_b46 {
    EMat4 m;
    EMat4 GetWorld() const;
};
struct EOwnerSub_b46 {
    void SetPos(const EVec3 *p);
    void SetMat(const EMat4 *m);
};
struct EOwnerME_b46 {
    char pad[0xa8];
    EOwnerSub_b46 *sub;
    EOwnerSub_b46 *GetSub() { return sub; }
};
struct EPhysics_46e0a0 {
    char pad0[0x10];
    EMat4 m_mat;
    char pad50[0x68];
    ESubMat_b46 *m_sub;
    EOwnerME_b46 *GetOwnerME();
    void UpdateMode1();
    void SRT_UpdatePosition(const EMat4 &m, int flags)
    {
        if (m_sub) {
            m_sub->m = m;
            m_mat = m_sub->GetWorld();
        } else {
            m_mat = m;
        }
        EOwnerME_b46 *me = GetOwnerME();
        EOwnerSub_b46 *sub = me ? me->GetSub() : 0;
        if (sub) {
            if (flags & 1)
                sub->SetPos(&m_mat.GetTranslation());
            if (flags & 2)
                sub->SetMat(&m_mat);
        }
        UpdateMode1();
    }
};
void __fastcall force_46e0a0(EPhysics_46e0a0 *p, int, const EMat4 &m, int f)
{
    p->SRT_UpdatePosition(m, f);
}

// 0x00438e30 (254 B) - EMesh::GetBoneWorldMatrix (provisional name)
struct EBone_b46 {
    EMat4 GetLocalMat() const;
    EMat4 GetMatrix() const;
};
struct EMesh_438e30 {
    EBone_b46 *GetBoneByNumber(unsigned short num);
    const EMat4 &GetWorldMatrix() const;
    void GetJointWorldTrans(unsigned short boneNum, EMat4 &out, bool flag)
    {
        EBone_b46 *bone = GetBoneByNumber(boneNum);
        if (!bone) {
            out = g_identityMatrix;
            return;
        }
        if (flag) {
            EMat4 tmp = MulMat_b46(GetWorldMatrix(), bone->GetLocalMat());
            memcpy(&out, &tmp, sizeof(EMat4));
        } else {
            EMat4 tmp = MulMat_b46(GetWorldMatrix(), bone->GetMatrix());
            memcpy(&out, &tmp, sizeof(EMat4));
        }
    }
};
void __fastcall force_438e30(EMesh_438e30 *t, int, unsigned short n, EMat4 &o, bool f)
{
    t->GetJointWorldTrans(n, o, f);
}

// 0x00443500 (244 B) - ETrigger::GetWorldCenter (provisional name)
struct EMeshEntity_443500 {
    char pad0[0x6c];
    EMat4 *m_local;
    char pad70[0x38];
    EMesh_438e30 *m_a8;
    EVec3 GetHeadPos()
    {
        EMat4 world = g_identityMatrix;
        EVec3 v;
        v.Zero();
        if (m_local) {
            world = m_a8->GetWorldMatrix();
            v = world.TransformVector(m_local->GetTranslation());
            v += world.GetTranslation();
            return v;
        }
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        return v;
    }
};
EVec3 __fastcall force_443500(EMeshEntity_443500 *t) { return t->GetHeadPos(); }

// 0x0049a380 (242 B) - ESkeleton::UpdateBone (provisional name)
struct ESkelSub_b46 {
    void Apply(const EVec3 *scale, int zero, const EMat4 *mat);
};
struct ESkeleton_49a380 {
    int pad0, pad4;
    ESkelSub_b46 *m_sub;
    int padc, pad10;
    EVec3 m_scale;
    EBone_b46 *m_bone;
    void Transform()
    {
        if (m_sub) {
            if (m_bone) {
                EMat4 m = m_bone->GetLocalMat();
                m_sub->Apply(0, 0, &m);
            } else {
                EVec3 *scalePtr = 0;
                if (m_scale != EVec3(1.0f, 1.0f, 1.0f))
                    scalePtr = &m_scale;
                m_sub->Apply(scalePtr, 0, &g_identityMatrix);
            }
        }
    }
};
void __fastcall force_49a380(ESkeleton_49a380 *s) { s->Transform(); }

// 0x00443410 (240 B) - ETrigger::GetLocalToWorld (provisional name)
struct EQuatHolder_b46 {
    EQuat GetQuat() const;
};
struct EMeshEntity_443410 {
    char pad0[0x6c];
    EMat4 *m_local;
    EQuatHolder_b46 m_q;
    char pad74[0x34];
    EMesh_438e30 *m_a8;
    EMat4 GetLookDirMatrix()
    {
        if (!m_a8)
            return g_identityMatrix;
        if (!m_local)
            return m_a8->GetWorldMatrix();
        EMat4 base = MulMat_b46(m_a8->GetWorldMatrix(), *m_local);
        return MulMat_b46(base, m_q.GetQuat().ToMatrix());
    }
};
EMat4 __fastcall force_443410(EMeshEntity_443410 *t) { return t->GetLookDirMatrix(); }

// 0x004d1710 (229 B), 0x004d12d0 (200 B), 0x004d1200 (197 B) - ECamera orientation helpers
EMat4 EulerToMatrix_b46(const EVec3 &v);
struct EEuler3_b46 {
    float x, y, z;
    EEuler3_b46(const EVec3 &v) { x = v.x; y = v.y; z = v.z; }
};

struct ECam_b46 {
    char pad0[0x310];
    unsigned char m_useFrame : 1;
    char pad311[0xf];
    EMat4 m_mat320;
    EMat4 m_mat360;
    EVec3 VectorToAngles(const EVec3 &v);

    EQuat VectorToQuat(const EVec3 &v)
    {
        EVec3 ang = VectorToAngles(v);
        EVec3 e;
        e.x = ang.x;
        e.y = ang.y;
        e.z = ang.z;
        EMat4 m = EulerToMatrix_b46(e);
        EMat4 finalM = m_useFrame ? (m_mat360 * m) : m;
        return EQuat(finalM);
    }
    EQuat AnglesToQuat(const EVec3 &ang)
    {
        EVec3 e;
        e.x = ang.x;
        e.y = ang.y;
        e.z = ang.z;
        EMat4 m = EulerToMatrix_b46(e);
        EMat4 finalM = m_useFrame ? (m_mat360 * m) : m;
        return EQuat(finalM);
    }
    EEuler3_b46 QuatToAngles(const EQuat &q)
    {
        EMat4 m = q.ToMatrix();
        EMat4 finalM = m_useFrame ? (m_mat320 * m) : m;
        return EEuler3_b46(finalM.ToEuler());
    }
};
EQuat __fastcall force_4d1710(ECam_b46 *c, int, const EVec3 &v) { return c->VectorToQuat(v); }
EQuat __fastcall force_4d12d0(ECam_b46 *c, int, const EVec3 &v) { return c->AnglesToQuat(v); }
EEuler3_b46 __fastcall force_4d1200(ECam_b46 *c, int, const EQuat &q) { return c->QuatToAngles(q); }

// 0x006ee4e0 (129 B) - static color table initializer
static float g_c1_b46[12];
void InitColors_6ee4e0()
{
    g_c1_b46[0] = 0.0f; g_c1_b46[1] = 0.8f; g_c1_b46[2] = 0.0f; g_c1_b46[3] = 1.0f;
    g_c1_b46[4] = 0.33f; g_c1_b46[5] = 0.8f; g_c1_b46[6] = 0.33f; g_c1_b46[7] = 1.0f;
    g_c1_b46[8] = 0.66f; g_c1_b46[9] = 0.8f; g_c1_b46[10] = 0.66f; g_c1_b46[11] = 1.0f;
}
#endif

