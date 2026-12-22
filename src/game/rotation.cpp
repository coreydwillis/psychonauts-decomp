// Angles between vectors, rotations given by an axis, and small matrix helpers.
// Angles are in degrees. Function names are provisional.
#include <math.h>
#include "engine.h"

extern double g_rotationDegToRad;           // 0x00795308
extern float g_rotationRadToDeg;            // 0x00783280
extern const float g_fullTurnDegrees;       // 0x00703cbc
extern const float g_halfTurnDegrees;       // 0x00703cc8

static const float g_epsilon = 1e-5f;

// Wraps to (-180, 180]; far-out values are reduced with fmod first.
inline float NormalizeAngle(float degrees) // 0x0042e090
{
    if (degrees > g_fullTurnDegrees + g_halfTurnDegrees || degrees <= -(g_fullTurnDegrees + g_halfTurnDegrees))
        degrees = fmodf(degrees, g_fullTurnDegrees);
    if (degrees > g_halfTurnDegrees)
        degrees -= g_fullTurnDegrees;
    if (degrees <= -g_halfTurnDegrees)
        degrees += g_fullTurnDegrees;
    return degrees;
}

inline float ACosDeg(float x) // 0x0042e1e0
{
    x = Clamp(x, -1.0f, 1.0f);
    float rad = acosf(x);
    float deg = rad * g_rotationRadToDeg;
    return NormalizeAngle(deg);
}

inline float ATan2Deg(float y, float x) // 0x0042e260
{
    float rad = atan2f(y, x);
    float deg = rad * g_rotationRadToDeg;
    return NormalizeAngle(deg);
}

inline float ASinDeg(float x) // 0x004649b0
{
    x = Clamp(x, -1.0f, 1.0f);
    float rad = asinf(x);
    float deg = rad * g_rotationRadToDeg;
    return NormalizeAngle(deg);
}

inline Vector2 Vector2::Max(const Vector2 &v) const // 0x0069b780
{
    return Vector2(::Max(x, v.x), ::Max(y, v.y));
}

inline Vector2 Vector2::Min(const Vector2 &v) const // 0x0069b800
{
    return Vector2(::Min(x, v.x), ::Min(y, v.y));
}

struct EVector2Box {
    EVector2Box &SetPoints(const Vector2 *points, int count);

    Vector2 min;
    Vector2 max;
};

EVector2Box &EVector2Box::SetPoints(const Vector2 *points, int count) // 0x0069b6d0
{
    if (count) {
        min = points[0];
        max = points[0];
        for (int i = 1; i < count; i++) {
            min = min.Min(points[i]);
            max = max.Max(points[i]);
        }
    }
    return *this;
}

// Real roots of a * x^2 + b * x + c. Returns how many there are, counting a double root twice.
int SolveQuadratic(float a, float b, float c, float *root0, float *root1) // 0x0069b960
{
    float d = b * b - 4.0 * a * c;
    if (d < 0.0)
        return 0;
    d = Sqrt(d);
    float q = (b + (b < 0.0 ? -d : d)) * -0.5;
    *root0 = q / a;
    if (q == 0.0)
        *root1 = *root0;
    else
        *root1 = c / q;
    return 2;
}

float Vector3::GetYaw() const // 0x0069ba10
{
    return ATan2Deg(-x, -z);
}

float Vector3::GetPitch() const // 0x0069ba40
{
    return ATan2Deg(y, Sqrt(z * z + x * x));
}

// The forward direction for these angles.
Vector3 Vector3::EulerToVector() const // 0x0069bb70
{
    Vector3 angles;
    angles.x = x;
    angles.y = y;
    angles.z = z;
    Vector3 dir;
    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = -1.0f;
    return EulerToMatrix(angles).TransformVector(dir);
}

Vector3 Vector3::Rotate(const Vector3 &angles) const // 0x0069bbe0
{
    Vector3 euler;
    euler.x = angles.x;
    euler.y = angles.y;
    euler.z = angles.z;
    return EulerToMatrix(euler).TransformVector(*this);
}

// A vector that is too short comes back unchanged, with a length of 0.
inline Vector3 Vector3::Normalized(float *length) const // 0x00433b50
{
    float fSqrLen = x * x + y * y + z * z;
    if (g_epsilon * g_epsilon > fSqrLen) {
        if (length)
            *length = 0.0f;
        return *this;
    } else {
        float fMag = Sqrt(fSqrLen);
        float fInvLen = 1.0f / fMag;
        if (length)
            *length = fMag;
        return Vector3(x * fInvLen, y * fInvLen, z * fInvLen);
    }
}

Vector3 Vector3::CrossNormalized(const Vector3 &v) const // 0x0069bc40
{
    Vector3 result = Cross(v);
    float len = result.Normalize();
    if (len < g_epsilon) {
        Vector3 other = v.x < 0.5 ? Vector3(1.0f, 0.0f, 0.0f) : Vector3(0.0f, 1.0f, 0.0f);
        result = ::Cross(*this, other);
        result.Normalize();
    }
    return result;
}

EAxisAngle &EAxisAngle::operator=(const EQuat &q) // 0x0069bd70
{
    *this = q.ToAxisAngle();
    return *this;
}

EMatrix Vector3::ToMatrix() const // 0x0069bde0
{
    return EulerToMatrix(*this);
}

// The angle from one vector to the other as seen along the axis.
float AngleAboutAxis(const Vector3 &from, const Vector3 &to, const Vector3 &axis) // 0x0069be00
{
    Vector3 vPerpFrom = from - (Dot(from, axis)) * axis;
    Vector3 vTo = to - (Dot(to, axis)) * axis;
    float fLen = Sqrt(vPerpFrom.SquaredLength() * vTo.SquaredLength());
    if (fLen < g_epsilon)
        return 0.0f;
    float theta = ASinDeg(Dot(Cross(vPerpFrom, vTo), axis) / fLen);
    if (vPerpFrom.Dot(vTo) < 0.0)
        theta = NormalizeAngle(180.0 - theta);
    return theta;
}

EAxisAngle RotationAboutAxis(const Vector3 &from, const Vector3 &to, const Vector3 &axis) // 0x0069bf40
{
    float angle = AngleAboutAxis(from, to, axis);
    return EAxisAngle(axis, angle);
}

// Both must have a length of 1.
float AngleBetween(const Vector3 &a, const Vector3 &b) // 0x0069bf90
{
    return ACosDeg(Dot(a, b));
}

EAxisAngle RotationBetween(const Vector3 &from, const Vector3 &to) // 0x0069bfc0
{
    Vector3 vAxis = from.Cross(to);
    float sinAngle = vAxis.Normalize();
    if (sinAngle > 0.00017) {
        float angle = ASinDeg(sinAngle);
        if (from.Dot(to) < 0.0)
            return EAxisAngle(vAxis, 180.0 - angle);
        else
            return EAxisAngle(vAxis, angle);
    } else {
        // the same or opposite directions: any axis at a right angle will do
        Vector3 vAlt = Abs(from.x) > 0.5 ? Vector3(0.0f, 1.0f, 0.0f) : Vector3(1.0f, 0.0f, 0.0f);
        Vector3 perp = Cross(vAlt, from).Normalized(0);
        if (from.Dot(to) < 0.0)
            return EAxisAngle(perp, 180.0f);
        else
            return EAxisAngle(perp, 0.0f);
    }
}

inline float SinDeg(float degrees) { return sin(degrees * g_rotationDegToRad); }

// Turns from one direction to the other at an even rate. t runs from 0 to 1.
Vector3 InterpolateDirection(const Vector3 &from, const Vector3 &to, float t, bool normalize) // 0x0069c190
{
    Vector3 vCross = normalize ? Cross(from.Normalized(), to.Normalized()) : Cross(from, to);
    float sinAngle = Min(1.0f, vCross.Length());
    if (sinAngle < g_epsilon)
        return from;
    float fTheta = ASinDeg(sinAngle);
    if (from.Dot(to) < 0.0)
        fTheta = 180.0 - fTheta;
    float fInvSin = 1.0f / sinAngle;
    float fA = fInvSin * SinDeg(fTheta * (1.0f - t));
    float s1 = fInvSin * SinDeg(fTheta * t);
    return fA * from + s1 * to;
}

// Turns from one direction towards the other by at most maxAngle.
Vector3 TurnDirection(const Vector3 &from, const Vector3 &to, float maxAngle, bool normalize) // 0x0069c390
{
    Vector3 vCross = normalize ? Cross(from.Normalized(), to.Normalized()) : Cross(from, to);
    float sinAngle = Min(1.0f, vCross.Length());
    if (sinAngle < g_epsilon)
        return from;
    float fTheta = ASinDeg(sinAngle);
    if (from.Dot(to) < 0.0)
        fTheta = 180.0 - fTheta;
    if (maxAngle >= fTheta)
        return to;
    float fInvSin = 1.0f / sinAngle;
    float fA = fInvSin * SinDeg(fTheta - maxAngle);
    float s1 = fInvSin * SinDeg(maxAngle);
    return fA * from + s1 * to;
}

struct ERandom {
    int GetInt(); // 0x006a3c70, 0 to 32767
    float GetFloat() { return (GetInt() * g_inverseRandomMax); }

    static const float g_inverseRandomMax; // 0x0071d678
};

extern ERandom g_random; // 0x00793528

// A direction whose x is between the two cosines. The two random numbers run
// from 0 to 1; a negative one is replaced by a new random number.
// OB-004: x and z are never negative.
Vector3 GetRandomVector(float maxCos, float minCos, float random0, float random1) // 0x0069c5b0
{
    if (random0 < 0.0)
        random0 = g_random.GetFloat();
    if (random1 < 0.0)
        random1 = g_random.GetFloat();
    float fTheta = ACosDeg((minCos - maxCos) * random0 + maxCos);
    float fPhi = random1 * 360.0;
    float fSinTheta = sin(fTheta * g_rotationDegToRad);
    float fCosTheta = Sqrt(1.0f - fSinTheta * fSinTheta);
    float fSinPhi = sin(fPhi * g_rotationDegToRad);
    float fCosPhi = Sqrt(1.0f - fSinPhi * fSinPhi);
    return Vector3(fCosTheta, fSinTheta * fSinPhi, fSinTheta * fCosPhi);
}

// Adds scale * v * transpose(v) to a symmetric n by n matrix.
inline void AddScaledOuterProduct(int n, float scale, const float *v, float *m) // 0x00699b00
{
    for (int i = 0; i < n; i++) {
        m[i * n + i] += v[i] * v[i] * scale;
        for (int j = i + 1; j < n; j++) {
            m[i * n + j] += v[i] * v[j] * scale;
            m[j * n + i] = m[i * n + j];
        }
    }
}

struct EMatrix2 {
    EMatrix2(float m00, float m01, float m10, float m11)
    {
        m[0] = m00; m[1] = m01;
        m[2] = m10; m[3] = m11;
    }
    void SubtractOuterProduct(const Vector2 &v);
    void AddOuterProduct(const Vector2 &v);

    float m[4];
};

struct EMatrix3 {
    EMatrix3(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22)
    {
        m[0] = m00; m[1] = m01; m[2] = m02;
        m[3] = m10; m[4] = m11; m[5] = m12;
        m[6] = m20; m[7] = m21; m[8] = m22;
    }
    void SubtractOuterProduct(const Vector3 &v);
    void AddOuterProduct(const Vector3 &v);

    float m[9];
};

struct EVector4 {
    float x, y, z, w;
};

struct EMatrix4 {
    EMatrix4(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13,
             float m20, float m21, float m22, float m23, float m30, float m31, float m32, float m33)
    {
        m[0] = m00; m[1] = m01; m[2] = m02; m[3] = m03;
        m[4] = m10; m[5] = m11; m[6] = m12; m[7] = m13;
        m[8] = m20; m[9] = m21; m[10] = m22; m[11] = m23;
        m[12] = m30; m[13] = m31; m[14] = m32; m[15] = m33;
    }
    void SubtractOuterProduct(const EVector4 &v);
    void AddOuterProduct(const EVector4 &v);

    float m[16];
};

void EMatrix2::SubtractOuterProduct(const Vector2 &v) // 0x00699ad0
{
    AddScaledOuterProduct(2, -1.0f, &v.x, m);
}

void EMatrix3::SubtractOuterProduct(const Vector3 &v) // 0x00699be0
{
    AddScaledOuterProduct(3, -1.0f, &v.x, m);
}

void EMatrix4::SubtractOuterProduct(const EVector4 &v) // 0x00699c10
{
    AddScaledOuterProduct(4, -1.0f, &v.x, m);
}

void EMatrix2::AddOuterProduct(const Vector2 &v) // 0x00699c40
{
    AddScaledOuterProduct(2, 1.0f, &v.x, m);
}

void EMatrix3::AddOuterProduct(const Vector3 &v) // 0x00699c70
{
    AddScaledOuterProduct(3, 1.0f, &v.x, m);
}

void EMatrix4::AddOuterProduct(const EVector4 &v) // 0x00699ca0
{
    AddScaledOuterProduct(4, 1.0f, &v.x, m);
}

float OuterProduct1(float a, float b) // 0x0069c6c0
{
    return a * b;
}

EMatrix2 OuterProduct2(const Vector2 &a, const Vector2 &b) // 0x0069c6e0
{
    return EMatrix2(a.x * b.x, a.y * b.x,
                    a.x * b.y, a.y * b.y);
}

EMatrix3 OuterProduct3(const Vector3 &a, const Vector3 &b) // 0x0069c750
{
    return EMatrix3(a.x * b.x, a.y * b.x, a.z * b.x,
                    a.x * b.y, a.y * b.y, a.z * b.y,
                    a.x * b.z, a.y * b.z, a.z * b.z);
}

EMatrix4 OuterProduct4(const EVector4 &a, const EVector4 &b) // 0x0069c830
{
    return EMatrix4(a.x * b.x, a.y * b.x, a.z * b.x, a.w * b.x,
                    a.x * b.y, a.y * b.y, a.z * b.y, a.w * b.y,
                    a.x * b.z, a.y * b.z, a.z * b.z, a.w * b.z,
                    a.x * b.w, a.y * b.w, a.z * b.w, a.w * b.w);
}
