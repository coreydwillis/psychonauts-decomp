// Out-of-line EVec3 and EMat4 helpers. The original calls these as functions, so
// unlike the members defined in engine.h they are not inline.
#include "engine.h"

EVec3 &EVec3::operator+=(const EVec3 &v)
{
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
}

EVec3 &EVec3::operator-=(const EVec3 &v)
{
    x -= v.x;
    y -= v.y;
    z -= v.z;
    return *this;
}

EVec3 &EVec3::operator*=(float s)
{
    x *= s;
    y *= s;
    z *= s;
    return *this;
}

float EVec3::Dot(const EVec3 &v) const
{
    return x * v.x + y * v.y + z * v.z;
}

float EVec3::LengthSq() const
{
    return x * x + y * y + z * z;
}

float DistanceSq(const EVec3 &a, const EVec3 &b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
}

// 0x00445ad0. The first three rows of the matrix.
void EMat4::GetBillboardAxes(EVec3 *right, EVec3 *up, EVec3 *dir)
{
    EVec3 a;
    a.x = m[0][0];
    a.y = m[0][1];
    a.z = m[0][2];
    right->Set(a);
    EVec3 b;
    b.x = m[1][0];
    b.y = m[1][1];
    b.z = m[1][2];
    up->Set(b);
    EVec3 c;
    c.x = m[2][0];
    c.y = m[2][1];
    c.z = m[2][2];
    dir->Set(c);
}

// A second copy of LengthSq.
float EVec3::SquaredLength() const // 0x00413530
{
    return x * x + y * y + z * z;
}
