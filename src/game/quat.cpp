// Rotation conversions reconstructed from the supported Steam PE32.
#include "engine.h"
#include "angles.h"

// the D3DX9 import, reached through its thunk
extern "C" EQuat *__stdcall D3DXQuaternionMultiply(EQuat *out, const EQuat *q1, const EQuat *q2);

EEulerAngles EAxisAngle::ToEuler() const // 0x0069bdb0
{
    EQuat q;
    q.SetAxisAngle(*this);
    return q.ToEuler();
}

// the stack layout keeps a 16-byte local that is not used
EAxisAngle Vector3::ToAxisAngle() const // 0x0069bd30
{
    EAxisAngle axis;
    EQuat q(0.0f, 0.0f, 0.0f, 1.0f);
    q.SetEuler(*this);
    return q.ToAxisAngle();
}

EQuat EQuat::operator*(const EQuat &q) const // 0x0069f320
{
    EQuat r(0.0f, 0.0f, 0.0f, 1.0f);
    D3DXQuaternionMultiply(&r, &q, this);
    return r;
}

Vector3 EQuat::operator*(const Vector3 &v) const // 0x004942e0
{
    const EQuat &q = *this;
    EQuat p(v.x * q.w - v.y * q.z + v.z * q.y,
            v.x * q.z + v.y * q.w - v.z * q.x,
            -v.x * q.y + v.y * q.x + v.z * q.w,
            v.x * q.x + v.y * q.y + v.z * q.z);
    return Vector3(q.w * p.x + q.x * p.w + q.y * p.z - q.z * p.y,
                   q.w * p.y - q.x * p.z + q.y * p.w + q.z * p.x,
                   q.w * p.z + q.x * p.y - q.y * p.x + q.z * p.w);
}

extern "C" EQuat *__stdcall D3DXQuaternionRotationMatrix(EQuat *out, const EMatrix *m);
extern "C" EMatrix *__stdcall D3DXMatrixRotationQuaternion(EMatrix *out, const EQuat *q);

extern const Vector3 g_unitY;           // 0x007952e0
extern const Vector3 g_unitZ;           // 0x007952ec
extern double g_quatDegToRad;           // 0x00795328, provisional name

static const float g_epsilon = 1e-5f;

inline double SinDeg(float angle) { return sin(angle * g_quatDegToRad); }
inline double CosDeg(float angle) { return cos(angle * g_quatDegToRad); }

void EQuat::SetMatrix(const EMatrix &m) // 0x0069f380
{
    D3DXQuaternionRotationMatrix(this, &m);
    Normalize();
}

EMatrix EQuat::ToMatrix() const // 0x0069f3b0
{
    EMatrix m = g_identityMatrix;
    D3DXMatrixRotationQuaternion(&m, this);
    return m;
}

// Angles in degrees.
void EQuat::SetEuler(const Vector3 &angles) // 0x0069f400
{
    Vector3 theHalfAngles = angles * 0.5f;
    float fSx = SinDeg(theHalfAngles.x);
    float cx = CosDeg(theHalfAngles.x);
    float oldSy = SinDeg(theHalfAngles.y);
    float dCy = CosDeg(theHalfAngles.y);
    float fSz = SinDeg(theHalfAngles.z);
    float rCz = CosDeg(theHalfAngles.z);
    x = fSx * dCy * rCz - cx * oldSy * fSz;
    y = cx * oldSy * rCz + fSx * dCy * fSz;
    z = cx * dCy * fSz - fSx * oldSy * rCz;
    w = cx * dCy * rCz + fSx * oldSy * fSz;
}

EEulerAngles EQuat::ToEuler() const // 0x0069f530
{
    return EEulerAngles(ToMatrix().ToEuler());
}

// The direction is the axis, the length is the angle in radians.
void EQuat::SetRotationVector(const Vector3 &v) // 0x0069f590
{
    float angle = v.Length();
    float dHalf = angle * 0.5;
    float myS = sinf(dHalf);
    float fC = cosf(dHalf);
    float scale = Abs(myS) >= g_epsilon ? myS / angle : 0.5;
    x = v.x * scale;
    y = v.y * scale;
    z = v.z * scale;
    w = fC;
}

EAxisAngle EQuat::ToAxisAngle() const // 0x0069f6e0
{
    float len = Sqrt(x * x + y * y + z * z);
    if (len > 0.0) {
        float inv = 1.0f / len;
        return EAxisAngle(x * inv, y * inv, z * inv, 2.0 * ACosDeg(w));
    } else
        return EAxisAngle(1.0f, 0.0f, 0.0f, 0.0f);
}

inline EQuat EQuat::Lerp(const EQuat &to, float t) const // 0x006a0300
{
    EQuat q = *this + (to - *this) * t;
    q.Normalize();
    return q;
}

EQuat EQuat::Slerp(const EQuat &to, float t, bool shortest) const // 0x0069f7d0
{
    float fCosine = Dot(to);
    EQuat target(0.0f, 0.0f, 0.0f, 1.0f);
    if (shortest && fCosine < 0.0) {
        fCosine = -fCosine;
        target = to * -1.0f;
    } else
        target = to;
    if (fCosine < 0.999) {
        float fAngle = ACosDeg(fCosine);
        float myS = SinDeg(fAngle);
        float a = SinDeg(fAngle * (1.0f - t));
        float b = SinDeg(fAngle * t);
        EQuat myQ = (*this * a + target * b) / myS;
        myQ.Normalize();
        return myQ;
    } else
        return Lerp(target, t);
}

EQuat EQuat::Exp() const // 0x0069f9b0
{
    float theAngle = Sqrt(x * x + y * y + z * z);
    float sine = sinf(theAngle);
    float cosAngle = cosf(theAngle);
    if (Abs(sine) >= g_epsilon) {
        float factor = sine / theAngle;
        return EQuat(factor * x, factor * y, factor * z, cosAngle);
    } else
        return EQuat(x, y, z, cosAngle);
}

EQuat EQuat::Log() const // 0x0069fae0
{
    if (Abs(w) < 1.0) {
        float angle = acosf(w);
        if (angle >= g_epsilon) {
            float s = sinf(angle);
            float scale = angle / s;
            return EQuat(scale * x, scale * y, scale * z, 0.0f);
        }
    }
    return EQuat(x, y, z, 0.0f);
}

// Keeps the direction and turns the rest so that "up" points up.
EQuat EQuat::WithUp(const Vector3 &up) const // 0x0069fbf0
{
    Vector3 back = *this * g_unitZ;
    back.Normalize();
    Vector3 right = up.CrossNormalized(back);
    Vector3 newUp = back.Cross(right);
    EMatrix m = g_identityMatrix;
    m.SetAxes(right, newUp, back);
    return EQuat(m);
}

// A point in a triangle of rotations.
EQuat SlerpTriangle(const EQuat &q0, const EQuat &q1, const EQuat &q2, float s, float t) // 0x0069fc90
{
    float curSum = s + t;
    EQuat a = q0.Slerp(q1, curSum, true);
    EQuat b = q0.Slerp(q2, curSum, true);
    return a.Slerp(b, t / curSum, true);
}

// A curve from q0 to q3, with q1 and q2 as control points.
EQuat Squad(const EQuat &q0, const EQuat &q1, const EQuat &q2, const EQuat &q3, float t) // 0x0069fd00
{
    EQuat a = q0.Slerp(q3, t, false);
    EQuat b = q1.Slerp(q2, t, false);
    return a.Slerp(b, 2.0 * t * (1.0f - t), false);
}

// The shortest turn between two directions of length 1.
EQuat RotationBetween(const Vector3 &from, const Vector3 &to) // 0x0069fd70
{
    Vector3 cross = from.Cross(to);
    float curCosine = Clamp(from.Dot(to), -1.0f, 1.0f);
    float s = Sqrt((1.0f + curCosine) * 2.0f);
    if (s == 0.0) {
        Vector3 axis = from.CrossNormalized(g_unitY);
        EAxisAngle turn(axis, 180.0f);
        return EQuat(turn);
    }
    return EQuat(cross.x / s, cross.y / s, cross.z / s, s / 2.0);
}
