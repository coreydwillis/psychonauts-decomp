// Shapes used by the geometry functions. Names are provisional.
#pragma once
#include "engine.h"

struct ESphere {
    ESphere() { center.z = 0; center.y = 0; center.x = 0; }
    ESphere(const EVec3 &c, float r) { center = c; radius = r; }

    EVec3 center;
    float radius;
};

struct ESegment {
    EVec3 start;
    EVec3 end;
    EVec3 dir;        // 0x18, unit length
    float length;       // 0x24
};

struct EPlane {
    EPlane() { normal.Zero(); }
    float Distance(const EVec3 &v) const { return (v.Dot(normal) + d); }

    EVec3 normal;
    float d;
};

static const float g_epsilon = 1e-5f;
static const float g_huge = 1e9f;

inline void MakeAbs(float &x) { *(unsigned int *)&x &= 0x7fffffff; }

inline float Sign(float x) { return x == 0.0 ? 0.0f : x > 0.0 ? 1.0f : -1.0f; }

inline float SignedHuge(float x) { return Sign(x) * g_huge; }

// Dividing by zero gives a large number of the same sign.
inline float SafeDivide(float a, float b) // 0x00401640
{
    return b != 0.0 ? (double)a / b : SignedHuge(a);
}

// Unlike EAABB this one is cleared when it is made.
struct EBox {
    operator const EAABB &() const { return *(const EAABB *)this; }
    EVec3 GetSize() const { return max - min; }
    EBox()
    {
        min.Zero();
        max.Zero();
        min.Set(0.0f, 0.0f, 0.0f);
        max.Set(0.0f, 0.0f, 0.0f);
    }
    // The box around a sphere.
    explicit EBox(const struct ESphere &sphere);
    EBox(const EVec3 &a, const EVec3 &b)
    {
        min.Zero();
        max.Zero();
        min = a;
        max = b;
    }
    EVec3 ClosestPoint(const EVec3 &point) const;
    EBox Expanded(float by) const;
    // The box around some points.
    __forceinline EBox(const EVec3 *points, int count)
    {
        min.Zero();
        max.Zero();
        SetPoints(points, count);
    }
    void SetPoints(const EVec3 *points, int count);   // 0x00699cd0
    void Include(const EVec3 &point);                 // 0x00413b50
    void Include(const ESphere &sphere);                // 0x00413d00

    EVec3 min;
    EVec3 max;
};

// The box around a sphere, like the constructor above. The game has both. The class name is made
// up.
struct ESphereBox : public EAABB {
    explicit ESphereBox(const ESphere &sphere)  // 0x00413a90
    {
        min.Zero();
        max.Zero();
        EVec3 extent = EVec3(sphere.radius, sphere.radius, sphere.radius);
        min = sphere.center - extent;
        max = sphere.center + extent;
    }
    operator const EBox &() const { return *(const EBox *)this; }
};

inline EBox::EBox(const ESphere &sphere) // 0x00402040
{
    min.Zero();
    max.Zero();
    EVec3 extent = EVec3(sphere.radius, sphere.radius, sphere.radius);
    min = sphere.center - extent;
    max = sphere.center + extent;
}

inline EBox EBox::Expanded(float by) const // 0x00413e20
{
    EVec3 v(by, by, by);
    return EBox(min - v, max + v);
}

inline void EBox::Include(const EVec3 &point) // 0x00413b50
{
    if (point.x < min.x)
        min.x = point.x;
    else if (point.x > max.x)
        max.x = point.x;
    if (point.y < min.y)
        min.y = point.y;
    else if (point.y > max.y)
        max.y = point.y;
    if (point.z < min.z)
        min.z = point.z;
    else if (point.z > max.z)
        max.z = point.z;
}

// Moves only the low side if the sphere sticks out on both, as in the original (OB-028).
inline void EBox::Include(const ESphere &sphere) // 0x00413d00
{
    if (sphere.center.x - sphere.radius < min.x)
        min.x = sphere.center.x - sphere.radius;
    else if (sphere.center.x + sphere.radius > max.x)
        max.x = sphere.center.x + sphere.radius;
    if (sphere.center.y - sphere.radius < min.y)
        min.y = sphere.center.y - sphere.radius;
    else if (sphere.center.y + sphere.radius > max.y)
        max.y = sphere.center.y + sphere.radius;
    if (sphere.center.z - sphere.radius < min.z)
        min.z = sphere.center.z - sphere.radius;
    else if (sphere.center.z + sphere.radius > max.z)
        max.z = sphere.center.z + sphere.radius;
}

inline EVec3 TransformPoint(const EMat4 &matrix, const EVec3 &point) { return matrix.TransformPoint(point); }

struct ETri3 {
    ETri3() {}
    ETri3(const EVec3 &a, const EVec3 &b, const EVec3 &c)
    {
        (EVec3 &)v[0] = a;
        (EVec3 &)v[1] = b;
        (EVec3 &)v[2] = c;
    }
    EVec3 GetPoint(const EVec2 &uv) const;
    EVec2 GetBarycentric(const EVec3 &point) const;
    EVec3 GetCircumcenter() const;
    EVec3 GetBoundingCenter() const;
    void CalculateProjection(const EVec3 &axis, float &fMin, float &fMax) const;
    int CountSharedVertices(const ETri3 &o, float eps) const;

    EZeroVector3 v[3];
};

struct ESegment2 {
    EVec2 GetEnd() const { return start + dir * length; }    // 0x006970c0

    EVec2 start;
    EVec2 dir;        // 0x08, unit length
    float length;       // 0x10
};

struct ETriangle2 {
    EVec2 GetPoint(const EVec2 &uv) const;
    EVec2 GetBarycentric(const EVec2 &point) const;

    EVec2 v[3];
};

// A cube given by its lowest corner, or by its center and half its size.
struct ECube {
    EVec3 pos;
    float size;
};

struct EFrustum {
    void Set(float fov, float width, float height, float zn, float zf, const EVec3 &eye, const EVec3 &direction, const EVec3 &up);    // 0x006a0380, provisional name
    void SetCorners(const EMat4 &matrix);     // 0x006a04f0, provisional name

    bool m_valid;
    EPlane m_planes[6];     // 0x04
    EVec3 m_corners[8];   // 0x64
    EBox m_box;            // 0xc4
};

// Which part of a triangle was touched. The low bits number the vertex or edge.
enum {
    TRIANGLE_VERTEX = 0x1000,
    TRIANGLE_EDGE = 0x2000,
    TRIANGLE_FACE = 0x3000
};

float SqrDistanceToTriangle(const EVec3 &point, const ETri3 &tri, float *s, float *t);

// A curve between two points, with the speed at both ends. Names are provisional.
struct EPositionCurveSegment {
    EPositionCurveSegment() {}                             // 0x00430130
    void InitCatmullRom(const EVec3 *points);  // 0x006a08b0, of four points; the curve joins the middle two
    void InitKochanekBartels(const EVec3 *points, float tension, float continuity, float bias);     // 0x006a09d0
    EVec3 Evaluate(float t) const;        // 0x006a0bc0
    EVec3 GetVelocity(float t) const;     // 0x006a0cf0

    EZeroVector3 m_points[2];               // 0x00
    EZeroVector3 m_tangents[2];             // 0x18
};
