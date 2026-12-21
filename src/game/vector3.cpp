// Out-of-line Vector3 helpers. The original calls these as functions, so unlike
// the members defined in engine.h they are not inline.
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
