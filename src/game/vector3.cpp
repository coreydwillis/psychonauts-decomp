// Out-of-line Vector3 and EMatrix helpers. The original calls these as functions, so
// unlike the members defined in engine.h they are not inline.
#include "engine.h"

Vector3 &Vector3::operator+=(const Vector3 &v)
{
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
}

Vector3 &Vector3::operator-=(const Vector3 &v)
{
    x -= v.x;
    y -= v.y;
    z -= v.z;
    return *this;
}

Vector3 &Vector3::operator*=(float s)
{
    x *= s;
    y *= s;
    z *= s;
    return *this;
}

float Vector3::Dot(const Vector3 &v) const
{
    return x * v.x + y * v.y + z * v.z;
}

float Vector3::LengthSq() const
{
    return x * x + y * y + z * z;
}

Vector3 Vector3::Cross(const Vector3 &v) const
{
    return Vector3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
}

Vector3 operator*(float s, const Vector3 &v)
{
    return Vector3(s * v.x, s * v.y, s * v.z);
}

float DistanceSq(const Vector3 &a, const Vector3 &b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
}

Vector3 EMatrix::TransformVector(const Vector3 &v) const
{
    return Vector3(v.x * m[0][0] + v.y * m[1][0] + v.z * m[2][0],
                   v.x * m[0][1] + v.y * m[1][1] + v.z * m[2][1],
                   v.x * m[0][2] + v.y * m[1][2] + v.z * m[2][2]);
}

// 0x00445ad0. The first three rows of the matrix.
void EMatrix::GetBillboardAxes(Vector3 *right, Vector3 *up, Vector3 *dir)
{
    Vector3 a;
    a.x = m[0][0];
    a.y = m[0][1];
    a.z = m[0][2];
    right->Set(a);
    Vector3 b;
    b.x = m[1][0];
    b.y = m[1][1];
    b.z = m[1][2];
    up->Set(b);
    Vector3 c;
    c.x = m[2][0];
    c.y = m[2][1];
    c.z = m[2][2];
    dir->Set(c);
}
