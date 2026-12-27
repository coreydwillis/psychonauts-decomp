#include <string.h>

struct EVec3 {
    float x, y, z;
    EVec3() { x = y = z = 0.0f; }
    EVec3(float _x, float _y, float _z) { x = _x; y = _y; z = _z; }
    EVec3 operator+(const EVec3 &o) const;
    EVec3 operator-(const EVec3 &o) const;
    EVec3 &operator+=(const EVec3 &o);
    EVec3 Cross(const EVec3 &o) const;
    float Dot(const EVec3 &o) const;
    float Normalize();
    EVec3 NegInline() const { return EVec3(-x, -y, -z); }
    EVec3 NegCall() const;
};

struct EPlane {
    EVec3 normal;
    float d;
    EPlane() {}
    EPlane(const EVec3 &n, const EVec3 &pt) {
        normal = n;
        d = -normal.Dot(pt);
    }
};

namespace {

EVec3 operator*(float s, const EVec3 &v);

struct EVec4 {
    float x, y, z, w;
    EVec4() {}
    EVec4(const EVec3 &v, float _w);
};

struct __declspec(align(16)) EMatrix {
    float m[4][4];
    static EMatrix IDENTITY;
    EMatrix() { memcpy(this, &IDENTITY, sizeof(EMatrix)); }
    EMatrix &operator=(const EMatrix &o) {
        memcpy(this, &o, sizeof(EMatrix));
        return *this;
    }
    void SetAxes(const EVec3 &r, const EVec3 &u, const EVec3 &f);
    EMatrix Mul(const EMatrix &o) const;
    EMatrix Inverse() const;
    EMatrix Transposed() const;
    EVec4 Transform(const EVec4 &v) const;
};

inline EMatrix operator*(const EMatrix &a, const EMatrix &b)
{
    return a.Mul(b);
}

struct EQuat {
    float x, y, z, w;
    void SetMatrix(const EMatrix &m);
    float LengthSq() const;
    EQuat Conjugate() const;
    EQuat operator/(float s) const;
    EMatrix ToMatrix() const;
    EQuat &operator=(const EQuat &o);
};

struct EFrustum {
    void Set(const EMatrix &m);
};

EMatrix ReflectionMatrix(const EPlane &p);
EMatrix TranslationMatrix(const EVec3 &v);
EMatrix TranslationMatrix(float x, float y, float z);
EMatrix PerspectiveMatrix(float fov, float aspect, float zn, float zf);
EMatrix InvPerspMatrix(float fov, float aspect, float zn, float zf);
EMatrix OrthoMatrix(float w, float h, float zn, float zf);

} // anonymous namespace

struct ECamera {
    char pad0[0x08];
    EVec3 m_pos;
    char pad1[0x20 - 0x14];
    EQuat m_quat;
    float m_fov;
    char pad2[0x40 - 0x34];
    unsigned int m_w;
    unsigned int m_h;
    float m_near;
    float m_far;
    char pad3[0x54 - 0x50];
    float m_54;
    float m_58;
    char pad4[0x64 - 0x5c];
    float m_64;
    float m_68;
    char pad5[0x74 - 0x6c];
    float m_74;
    float m_78;
    char pad6[0x90 - 0x7c];
    EMatrix m_mat90;
    char pad7[0x234 - 0xd0];
    EFrustum m_frustum;
    char pad8[0x310 - 0x235];
    unsigned char m_flag310_0 : 1;
    char pad9[0x531 - 0x311];
    unsigned char m_flag531_0 : 1;
    unsigned char m_flag531_1 : 1;

    EVec3 GetPos() const { return m_pos; }
    EVec3 GetForward() const { return EVec3(-m_58, -m_68, -m_78); }
    EVec3 GetUp() const { return EVec3(m_54, m_64, m_74); }
    unsigned int GetWidth() const { return m_w; }
    unsigned int GetHeight() const { return m_h; }
    float GetNear() const { return m_near; }
    float GetFar() const { return m_far; }

    void SetFrustumComponents(bool b) { m_flag531_1 = b; }

    void SetFixedViewMatrix(bool enable, const EMatrix *m, bool flag);
    void SetFixedProjectionMatrix(bool enable, const EMatrix *m, bool flag);
    void SetReflectionMatrices(ECamera *srcCam, const EPlane &plane, const EVec3 &offset);
};

void ECamera::SetReflectionMatrices(ECamera *srcCam, const EPlane &plane, const EVec3 &offset)
{
    EMatrix reflMat;
    EPlane p(plane.normal, (-plane.d * plane.normal) + offset);
    reflMat = ReflectionMatrix(p);

    EVec3 camPos = srcCam->GetPos() + offset;
    EVec3 fwd = srcCam->GetForward();
    EVec3 up = srcCam->GetUp();
    EVec3 right = fwd.Cross(up);
    right.Normalize();

    EMatrix rotMat;
    rotMat.SetAxes(right, up, fwd.NegInline());
    EQuat q;
    q.SetMatrix(rotMat);

    EVec3 negPos = camPos.NegInline();
    EQuat invQ = q.Conjugate() / q.LengthSq();

    EMatrix viewMat = invQ.ToMatrix() * TranslationMatrix(negPos);
    EMatrix worldMat = TranslationMatrix(camPos) * q.ToMatrix();
    EMatrix reflView = viewMat.Mul(reflMat);
    EMatrix reflWorld = reflMat.Inverse() * worldMat;

    SetFixedViewMatrix(true, &reflView, false);

    EVec3 toPlane = (-p.d * p.normal) - camPos;
    float dot = toPlane.Dot(p.normal.NegInline());
    camPos += (float)(dot * -2.0) * p.normal;

    dot = fwd.Dot(p.normal);
    fwd += (float)(dot * -2.0) * p.normal;

    dot = up.Dot(p.normal);
    up += (float)(dot * -2.0) * p.normal;

    right = fwd.Cross(up);
    right = right;
    right.Normalize();

    rotMat.SetAxes(right, up, fwd.NegInline());
    q.SetMatrix(rotMat);

    m_pos = camPos;
    m_quat = q;
    m_mat90 = m_quat.ToMatrix();
    m_mat90 = TranslationMatrix(m_pos.x, m_pos.y, m_pos.z).Mul(m_mat90);

    SetFrustumComponents(true);
    m_flag310_0 = 1;

    EMatrix proj1;
    EMatrix proj2;
    EMatrix invProj;

    if (m_fov != 0.0) {
        float aspect = (float)m_w / (float)m_h;
        proj1 = PerspectiveMatrix(m_fov, aspect, srcCam->GetNear(), srcCam->GetFar());
        unsigned int sw = srcCam->GetWidth();
        unsigned int sh = srcCam->GetHeight();
        float srcAspect = (float)sw / (float)sh;
        proj2 = PerspectiveMatrix(m_fov, srcAspect, srcCam->GetNear(), srcCam->GetFar());
        invProj = InvPerspMatrix(m_fov, srcAspect, srcCam->GetNear(), srcCam->GetFar());
    } else {
        proj1 = OrthoMatrix((float)srcCam->GetWidth(), (float)srcCam->GetHeight(),
                            srcCam->GetNear(), srcCam->GetFar());
        proj2 = proj1;
        invProj = proj2.Inverse();
    }

    EMatrix viewProj = proj2.Mul(reflView);
    (void)viewProj;
    EMatrix invViewProj = reflWorld * invProj;
    EMatrix invTrans = invViewProj.Transposed();
    EMatrix m250 = invTrans;
    EMatrix clipMat;

    EPlane p2 = p;
    EVec4 pVec(p2.normal, p2.d);
    EVec4 clipPlane = m250.Transform(pVec);
    clipMat = EMatrix::IDENTITY;
    if (clipPlane.w == 0.0) {
        return;
    }
    if (clipPlane.w > 0.0) {
        EVec4 negPVec(p2.normal.NegCall(), -p2.d);
        clipPlane = m250.Transform(negPVec);
    }

    clipMat.m[0][2] = clipPlane.x;
    clipMat.m[1][2] = clipPlane.y;
    clipMat.m[2][2] = clipPlane.z;
    clipMat.m[3][2] = clipPlane.w;

    EMatrix finalProj = clipMat.Mul(proj2);
    SetFixedProjectionMatrix(true, &finalProj, true);

    EMatrix m130;
    m130 = m_quat.ToMatrix();
    m130 = TranslationMatrix(m_pos.x, m_pos.y, m_pos.z).Mul(m130);
    m_frustum.Set(m130.Mul(invProj));
}
