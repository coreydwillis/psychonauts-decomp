// Matrix construction and transforms. Matrices are row-major and vectors are rows,
// as in Direct3D. Names are provisional.
#include <math.h>
#include "engine.h"
#include "geometry.h"
#include "matrix3.h"
#include "angles.h"

extern double g_matrixDegToRad;             // 0x00793448
extern float g_matrixDegToRadF;             // 0x00793444

static const float g_matrixEpsilon = 1e-5f;

extern "C" {
EMat4 *__stdcall D3DXMatrixLookAtRH(EMat4 *out, const EVec3 *eye, const EVec3 *at, const EVec3 *up);
EMat4 *__stdcall D3DXMatrixPerspectiveFovRH(EMat4 *out, float fovy, float aspect, float zn, float zf);
EMat4 *__stdcall D3DXMatrixOrthoRH(EMat4 *out, float w, float h, float zn, float zf);
EMat4 *__stdcall D3DXMatrixReflect(EMat4 *out, const EVector4 *plane);
EMat4 *__stdcall D3DXMatrixRotationQuaternion(EMat4 *out, const EQuat *q);
EMat4 *__stdcall D3DXMatrixInverse(EMat4 *out, float *determinant, const EMat4 *m);
EVector4 *__stdcall D3DXVec4Transform(EVector4 *out, const EVector4 *v, const EMat4 *m);
}

inline EMat4 Multiply(const EMat4 &a, const EMat4 &b) { return a * b; }

inline double SinDeg(float deg) { return sin(deg * g_matrixDegToRad); }
inline double CosDeg(float deg) { return cos(deg * g_matrixDegToRad); }

EMat4 TranslationMatrix(float x, float y, float z) // 0x00691d70
{
    return EMat4(1.0f, 0.0f, 0.0f, 0.0f,
                   0.0f, 1.0f, 0.0f, 0.0f,
                   0.0f, 0.0f, 1.0f, 0.0f,
                   x, y, z, 1.0f);
}

EMat4 TranslationMatrix(const EVec3 &pos) // 0x00691e00
{
    return EMat4(1.0f, 0.0f, 0.0f, 0.0f,
                   0.0f, 1.0f, 0.0f, 0.0f,
                   0.0f, 0.0f, 1.0f, 0.0f,
                   pos.x, pos.y, pos.z, 1.0f);
}

EMat4 ScaleMatrix(float x, float y, float z) // 0x00691eb0
{
    return EMat4(x, 0.0f, 0.0f, 0.0f,
                   0.0f, y, 0.0f, 0.0f,
                   0.0f, 0.0f, z, 0.0f,
                   0.0f, 0.0f, 0.0f, 1.0f);
}

EMat4 ScaleMatrix(const EVec3 &scale) // 0x00691f40
{
    return EMat4(scale.x, 0.0f, 0.0f, 0.0f,
                   0.0f, scale.y, 0.0f, 0.0f,
                   0.0f, 0.0f, scale.z, 0.0f,
                   0.0f, 0.0f, 0.0f, 1.0f);
}

extern EMat3 g_identityMatrix3;          // 0x00793420
EMat3 OuterProduct3(const EVec3 &a, const EVec3 &b); // 0x0069c750

EMat4 ScaleAlongAxisMatrix(const EVec3 &axis, float along, float perp) // 0x00691ff0
{
    EMat3 m = g_identityMatrix3 * perp;
    m += OuterProduct3(axis, axis) * (along - perp);
    return EMat4(m);
}

void AbsFloatInPlace(float *x) // 0x00401520
{
    *(unsigned int *)x &= 0x7fffffff;
}

int AbsIntBit(int x) // 0x00401540
{
    return (x & 0x80000000) ? -x : x;
}

float AbsFloatVal(float x) // 0x00401570
{
    *(unsigned int *)&x &= 0x7fffffff;
    return x;
}

#ifdef _MSC_VER
int RoundFloatToInt(float x) // 0x004015a0
{
    int r;
    __asm {
        fld x
        fistp r
    }
    return r;
}

float SqrtFloatAsm(float x) // 0x004015e0
{
    __asm {
        fld x
        fsqrt
        fstp x
    }
    return x;
}
#endif

float SquareFloat(float x) // 0x004015c0
{
    float r = x * x;
    return r;
}

bool FloatNearEqual(float a, float b, float eps) // 0x004015f0
{
    float d = a - b;
    float d2 = d * d;
    float e2 = eps * eps;
    return d2 <= e2;
}

float LerpFloatVal(float a, float b, float t) // 0x004016c0
{
    float r = (1.0f - t) * a + t * b;
    return r;
}

unsigned int AlignUp8(unsigned int x) // 0x004016e0
{
    return (x & 7) ? ((x >> 3) * 8 + 8) : x;
}

unsigned int AlignUp16(unsigned int x) // 0x00401710
{
    return (x & 0xf) ? (((x >> 4) << 4) + 16) : x;
}

unsigned int AlignUp32(unsigned int x) // 0x00401740
{
    return (x & 0x1f) ? (((x >> 5) << 5) + 32) : x;
}

int ReadPackedSigned24(const unsigned char *buf, int index) // 0x00401770
{
    const unsigned char *p = buf + (index >> 1) * 6;
    if (index & 1)
        return (*(const int *)(p + 2) << 0) >> 8;
    else
        return (*(const int *)p << 8) >> 8;
}

void WritePackedSigned24(unsigned char *buf, int index, int value) // 0x004017c0
{
    unsigned char *p = buf + (index >> 1) * 6;
    if (index & 1) {
        *(unsigned int *)(p + 2) = (*(unsigned int *)(p + 2) & 0xff) | ((value & 0xffffff) << 8);
    } else {
        *(unsigned int *)p = (*(unsigned int *)p & 0xff000000) | (value & 0xffffff);
    }
}

// Angles are in degrees.
EMat4 RotationXMatrix(float angle) // 0x00692060
{
    if (angle == 0.0)
        return g_identityMatrix;
    float s = SinDeg(angle);
    float c = CosDeg(angle);
    return EMat4(1.0f, 0.0f, 0.0f, 0.0f,
                   0.0f, c, s, 0.0f,
                   0.0f, -s, c, 0.0f,
                   0.0f, 0.0f, 0.0f, 1.0f);
}

EMat4 RotationYMatrix(float angle) // 0x00692140
{
    if (angle == 0.0)
        return g_identityMatrix;
    float s = SinDeg(angle);
    float c = CosDeg(angle);
    return EMat4(c, 0.0f, -s, 0.0f,
                   0.0f, 1.0f, 0.0f, 0.0f,
                   s, 0.0f, c, 0.0f,
                   0.0f, 0.0f, 0.0f, 1.0f);
}

EMat4 RotationZMatrix(float angle) // 0x00692220
{
    if (angle == 0.0)
        return g_identityMatrix;
    float s = SinDeg(angle);
    float c = CosDeg(angle);
    return EMat4(c, s, 0.0f, 0.0f,
                   -s, c, 0.0f, 0.0f,
                   0.0f, 0.0f, 1.0f, 0.0f,
                   0.0f, 0.0f, 0.0f, 1.0f);
}

// Rotates about x, then y, then z.
EMat4 EulerToMatrix(const EVec3 &angles) // 0x00692300
{
    float cx = CosDeg(angles.x);
    float sx = SinDeg(angles.x);
    float cy = CosDeg(angles.y);
    float sy = SinDeg(angles.y);
    float cz = CosDeg(angles.z);
    float sz = SinDeg(angles.z);
    return EMat4(cy * cz, cy * sz, -sy, 0.0f,
                   sx * sy * cz - cx * sz, sx * sy * sz + cx * cz, sx * cy, 0.0f,
                   cx * sy * cz + sx * sz, cx * sy * sz - sx * cz, cx * cy, 0.0f,
                   0.0f, 0.0f, 0.0f, 1.0f);
}

EMat4 LookAtMatrix(const EVec3 &eye, const EVec3 &at, const EVec3 &up) // 0x00692480
{
    EMat4 m = g_identityMatrix;
    D3DXMatrixLookAtRH(&m, &eye, &at, &up);
    return m;
}

EMat4 PerspectiveMatrix(float fov, float aspect, float zn, float zf) // 0x006924d0
{
    float half = fov / 2.0 * g_matrixDegToRadF;
    EMat4 m = g_identityMatrix;
    D3DXMatrixPerspectiveFovRH(&m, half, aspect, zn, zf);
    return m;
}

EMat4 OrthoMatrix(float width, float height, float zn, float zf) // 0x00692660
{
    EMat4 m = g_identityMatrix;
    D3DXMatrixOrthoRH(&m, width, height, zn, zf);
    return m;
}

EMat4 ReflectionMatrix(const EVector4 &plane) // 0x006926c0
{
    EMat4 m = g_identityMatrix;
    D3DXMatrixReflect(&m, &plane);
    return m;
}

EMat4::EMat4(const EQuat &q) // 0x00692700
{
    D3DXMatrixRotationQuaternion(this, &q);
}

EMat4::EMat4(const EQuat &q, const EVec3 &pos) // 0x00692720
{
    D3DXMatrixRotationQuaternion(this, &q);
    GetTranslation() = pos;
}

// The identity matrix if there is no inverse.
EMat4 EMat4::RigidInverse() const // 0x006927c0
{
    EVec3 position = *(const EVec3 *)m[3];
    EMat4 out = Transposed();
    out.m[0][3] = 0.0f;
    out.m[1][3] = 0.0f;
    out.m[2][3] = 0.0f;
    EVec3 turned = out.TransformVector(position);
    EVec3 moved = -turned;
    out.m[3][0] = moved.x;
    out.m[3][1] = moved.y;
    out.m[3][2] = moved.z;
    return out;
}

EMat4 EMat4::Inverse() const // 0x00692760
{
    float det;
    EMat4 m = g_identityMatrix;
    if (!D3DXMatrixInverse(&m, &det, this))
        m = g_identityMatrix;
    return m;
}

EAxisAngle EMat4::ToAxisAngle() const // 0x00692c10
{
    EQuat q(0.0f, 0.0f, 0.0f, 1.0f);
    q.SetMatrix(*this);
    return q.ToAxisAngle();
}

void EMat4::SetAxisAngle(const EAxisAngle &aa) // 0x00692bb0
{
    EQuat q(0.0f, 0.0f, 0.0f, 1.0f);
    q.SetAxisAngle(aa);
    *this = q.ToMatrix();
}

// this * b * inverse(this)
EMat4 EMat4::Conjugate(const EMat4 &b) const // 0x00692f20
{
    EMat4 m = *this * b;
    return Multiply(m, Inverse());
}

// inverse(this) * b * this
EMat4 EMat4::ConjugateInverse(const EMat4 &b) const // 0x00692f80
{
    return Multiply(Inverse(), b) * *this;
}

// Makes the rows orthogonal and of unit length, keeping the direction of the second.
void EMat4::Orthonormalize() // 0x00693100
{
    EVec3 *pRight = (EVec3 *)m[0];
    EVec3 *pUp = (EVec3 *)m[1];
    EVec3 *pDir = (EVec3 *)m[2];
    if (Abs(pUp->x) < g_matrixEpsilon)
        pUp->x = 0.0f;
    if (Abs(pUp->y) < g_matrixEpsilon)
        pUp->y = 0.0f;
    if (Abs(pUp->z) < g_matrixEpsilon)
        pUp->z = 0.0f;
    pUp->Normalize();
    *pRight -= (Dot(*pRight, *pUp)) * *pUp;
    pRight->Normalize();
    *pDir = Cross(*pRight, *pUp);
}

void EMat4::RotateBy(const EVec3 &angles) // 0x00693220
{
    *this = *this * EulerToMatrix(angles);
}

EVector4 EMat4::Transform(const EVector4 &v) const // 0x00693280
{
    EVector4 out;
    D3DXVec4Transform(&out, &v, this);
    return out;
}

// The scale of the matrix is taken out again.
EPlane EMat4::TransformPlane(const EPlane &plane) const // 0x00692e80
{
    EPlane result;
    result.normal = TransformVector(plane.normal);
    float length = result.normal.GetLength();
    result.normal /= length;
    result.d = plane.d * length - Dot(result.normal, *(const EVec3 *)m[3]);
    return result;
}

void EMat4::SetAxes(const EVec3 &right, const EVec3 &up, const EVec3 &back) // 0x0046dd20
{
    *this = g_identityMatrix;
    m[0][0] = right.x;
    m[1][0] = up.x;
    m[2][0] = back.x;
    m[0][1] = right.y;
    m[1][1] = up.y;
    m[2][1] = back.y;
    m[0][2] = right.z;
    m[1][2] = up.z;
    m[2][2] = back.z;
}

// The turns that lead back to the unturned axes, in degrees.
EVec3 EMat4::ToEuler() const // 0x00692890
{
    EMat4 rest = *this;
    EZeroVector3 axis;
    EVec3 angles;
    axis.Set(rest.m[0][0], rest.m[0][1], rest.m[0][2]);
    if (Abs(axis.x) < 1e-5f && Abs(axis.y) < 1e-5f)
        angles.z = 0.0f;
    else
        angles.z = ATan2Deg(axis.y, axis.x);
    if (angles.z < -90.0)
        angles.z += 180.0;
    else if (angles.z > 90.0)
        angles.z -= 180.0;
    rest = RotationZMatrix(-angles.z) * rest;
    axis.Set(rest.m[0][0], rest.m[0][1], rest.m[0][2]);
    angles.y = ATan2Deg(-axis.z, axis.x);
    rest = RotationYMatrix(-angles.y) * rest;
    EVec3 side(rest.m[1][0], rest.m[1][1], rest.m[1][2]);
    angles.x = ATan2Deg(side.z, side.y);
    return angles;
}
