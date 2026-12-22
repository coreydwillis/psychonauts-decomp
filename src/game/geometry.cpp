// Distances and intersections between lines, segments, spheres and boxes. Much of it
// follows the published Wild Magic library, so its variable names are used here.
// Function and type names are provisional.
#include "engine.h"

struct ESphere {
    Vector3 center;
    float radius;
};

struct ESegment {
    Vector3 start;
    Vector3 end;
    Vector3 dir;        // 0x18, unit length
    float length;       // 0x24
};

struct EPlane {
    float Distance(const Vector3 &v) const { return normal.Dot(v) + d; }

    Vector3 normal;
    float d;
};

float SafeDivide(float a, float b);     // 0x00401640

// The closest point is start + t * (end - start). Every t pointer can be null.
float SqrDistanceToLine(const Vector3 &point, const ESegment &line, float *t) // 0x00693680
{
    Vector3 vDiff = point - line.start;
    Vector3 vDir = line.end - line.start;
    float fSqrLen = vDir.SquaredLength();
    float fT = SafeDivide(vDiff.Dot(vDir), fSqrLen);
    vDiff -= fT * vDir;
    if (t)
        *t = fT;
    return vDiff.LengthSq();
}

float DistanceToLine(const Vector3 &point, const ESegment &line, float *t) // 0x00693710
{
    return Sqrt(SqrDistanceToLine(point, line, t));
}

float SqrDistanceToSegment(const Vector3 &point, const ESegment &segment, float *t) // 0x00693750
{
    Vector3 vDiff = point - segment.start;
    Vector3 vDir = segment.end - segment.start;
    float fT = vDiff.Dot(vDir);
    if (fT <= 0.0) {
        fT = 0.0f;
    } else {
        float fSqrLen = segment.length * segment.length;
        if (fT >= fSqrLen) {
            fT = 1.0f;
            vDiff -= vDir;
        } else {
            fT /= fSqrLen;
            vDiff -= fT * vDir;
        }
    }
    if (t)
        *t = fT;
    return vDiff.LengthSq();
}

float DistanceToSegment(const Vector3 &point, const ESegment &segment, float *t) // 0x00693820
{
    return Sqrt(SqrDistanceToSegment(point, segment, t));
}

// The same for a segment whose length is not stored.
float SqrDistanceToEndpoints(const Vector3 &point, const EAABB &segment, float *t) // 0x00693860
{
    Vector3 vDiff = point - segment.min;
    Vector3 vDir = segment.max - segment.min;
    float fT = vDiff.Dot(vDir);
    if (fT <= 0.0) {
        fT = 0.0f;
    } else {
        float fSqrLen = vDir.LengthSq();
        if (fT >= fSqrLen) {
            fT = 1.0f;
            vDiff -= vDir;
        } else {
            fT /= fSqrLen;
            vDiff -= fT * vDir;
        }
    }
    if (t)
        *t = fT;
    return vDiff.LengthSq();
}

float DistanceToEndpoints(const Vector3 &point, const EAABB &segment, float *t) // 0x00693920
{
    return Sqrt(SqrDistanceToEndpoints(point, segment, t));
}

float SqrDistanceBetweenLines(const ESegment &line0, const ESegment &line1, float *s, float *t) // 0x00694020
{
    Vector3 kDiff = line0.start - line1.start;
    Vector3 kDir0 = line0.end - line0.start;
    Vector3 kDir1 = line1.end - line1.start;
    float fA00 = kDir0.LengthSq();
    float fA01 = -kDir0.Dot(kDir1);
    float fA11 = kDir1.LengthSq();
    float fB0 = kDiff.Dot(kDir0);
    float fC = kDiff.LengthSq();
    float fDet = Abs(fA00 * fA11 - fA01 * fA01);
    float fB1, fS, fT, fSqrDist;
    if (fDet >= 1e-5f) {
        fB1 = -kDiff.Dot(kDir1);
        float fInvDet = 1.0f / fDet;
        fS = (fA01 * fB1 - fA11 * fB0) * fInvDet;
        fT = (fA01 * fB0 - fA00 * fB1) * fInvDet;
        fSqrDist = fS * (fA00 * fS + fA01 * fT + 2.0 * fB0) + fT * (fA01 * fS + fA11 * fT + 2.0 * fB1) + fC;
    } else {
        // parallel: any pair of closest points
        fS = SafeDivide(-fB0, fA00);
        fT = 0.0f;
        fSqrDist = fB0 * fS + fC;
    }
    if (s)
        *s = fS;
    if (t)
        *t = fT;
    return Abs(fSqrDist);
}

float DistanceBetweenLines(const ESegment &line0, const ESegment &line1, float *s, float *t) // 0x006941c0
{
    return Sqrt(SqrDistanceBetweenLines(line0, line1, s, t));
}

float DistanceToSphere(const Vector3 &point, const ESphere &sphere) // 0x00694480
{
    float fSqrDist = DistanceSq(point, sphere.center);
    if (Square(sphere.radius) > fSqrDist)
        return 0.0f;
    else
        return Sqrt(fSqrDist) - sphere.radius;
}

float SqrDistanceToBox(const Vector3 &point, const EAABB &box) // 0x006944f0
{
    return (box.ClosestPoint(point) - point).LengthSq();
}

float DistanceToBox(const Vector3 &point, const EAABB &box) // 0x00694520
{
    return Sqrt(SqrDistanceToBox(point, box));
}

float SqrDistanceBetweenBoxes(const EAABB &a, const EAABB &b) // 0x00694550
{
    float dx = a.min.x > b.max.x ? a.min.x - b.max.x : b.min.x > a.max.x ? b.min.x - a.max.x : 0.0;
    float dy = a.min.y > b.max.y ? a.min.y - b.max.y : b.min.y > a.max.y ? b.min.y - a.max.y : 0.0;
    float dz = a.min.z > b.max.z ? a.min.z - b.max.z : b.min.z > a.max.z ? b.min.z - a.max.z : 0.0;
    return dx * dx + dy * dy + dz * dz;
}

float DistanceBetweenBoxes(const EAABB &a, const EAABB &b) // 0x00694690
{
    return Sqrt(SqrDistanceBetweenBoxes(a, b));
}

bool SegmentTouchesBox(const EAABB &segment, const EAABB &box);     // 0x00401d00
bool ClipLineToBox(const Vector3 &origin, const Vector3 &dir, float length, const EAABB &box, float &tNear, float &tFar); // 0x00694ea0, below

// The box grown by the radius, so its corners are square rather than round.
bool SweptSphereTouchesBox(const EAABB &segment, float radius, const EAABB &box) // 0x006946c0
{
    EAABB grown;
    grown.min.x = box.min.x - radius;
    grown.min.y = box.min.y - radius;
    grown.min.z = box.min.z - radius;
    grown.max.x = box.max.x + radius;
    grown.max.y = box.max.y + radius;
    grown.max.z = box.max.z + radius;
    return SegmentTouchesBox(segment, grown);
}

bool SweptSphereHitsBox(const EAABB &segment, float radius, const EAABB &box, float &tNear) // 0x00694730
{
    EAABB grown = box.Expanded(radius);
    float tFar;
    return ClipLineToBox(segment.min, segment.max - segment.min, 1.0f, grown, tNear, tFar);
}

// False when the segment runs along the plane's normal, or lies on one side of it.
bool SegmentCrossesPlane(const ESegment &segment, const EPlane &plane) // 0x00694820
{
    if (segment.dir.Dot(plane.normal) < 1e-5f)
        return false;
    float d0 = segment.start.Dot(plane.normal) + plane.d;
    float d1 = segment.end.Dot(plane.normal) + plane.d;
    if (d0 > 1e-5f && d1 > 1e-5f || d0 < -1e-5f && d1 < -1e-5f)
        return false;
    return true;
}

void IntersectPlane(const EAABB &segment, const EPlane &plane, float &t, bool &behind) // 0x006948e0
{
    float d = segment.min.Dot(plane.normal) + plane.d;
    float speed = d == 0.0 ? 1.0f : plane.normal.Dot(segment.max - segment.min);
    t = d / -speed;
    behind = d < 0.0;
}

bool IntersectSphere(const ESegment &ray, const ESphere &sphere, float &t);

bool IntersectSphere(const ESegment &ray, const ESphere &sphere) // 0x00694ca0
{
    float t;
    return IntersectSphere(ray, sphere, t);
}

// t is the distance along the ray, or 0 if it starts inside the sphere.
bool IntersectSphere(const ESegment &ray, const ESphere &sphere, float &t) // 0x00694cc0
{
    Vector3 vDiff = sphere.center - ray.start;
    float fDistSq = vDiff.Dot(vDiff);
    float fRadiusSq = sphere.radius * sphere.radius;
    if (fDistSq <= fRadiusSq) {
        t = 0.0f;
        return true;
    }
    float fDot = vDiff.Dot(ray.dir);
    if (fDot < 0.0)
        return false;
    float fPerpSq = fDistSq - fDot * fDot;
    if (fPerpSq > fRadiusSq)
        return false;
    float fRoot = Sqrt(fRadiusSq - fPerpSq);
    t = fDot - fRoot;
    return t < ray.length;
}

// The same, but a sphere behind the ray is never hit, even from inside.
bool IntersectSphereAhead(const ESegment &ray, const ESphere &sphere, float &t) // 0x00694db0
{
    Vector3 vDiff = sphere.center - ray.start;
    float fDot = vDiff.Dot(ray.dir);
    if (fDot < 0.0)
        return false;
    float fDistSq = vDiff.Dot(vDiff);
    float fRadiusSq = sphere.radius * sphere.radius;
    if (fDistSq <= fRadiusSq) {
        t = 0.0f;
        return true;
    }
    float fPerpSq = fDistSq - fDot * fDot;
    if (fPerpSq > fRadiusSq)
        return false;
    float fRoot = Sqrt(fRadiusSq - fPerpSq);
    t = fDot - fRoot;
    return t < ray.length;
}

// Slab test. tNear and tFar are where the line enters and leaves the box.
bool ClipLineToBox(const Vector3 &origin, const Vector3 &dir, float length, const EAABB &box, float &tNear, float &tFar) // 0x00694ea0
{
    float fNear = -3.402823466e+38f;
    float fFar = 3.402823466e+38f;
    for (int i = 0; i < 3; i++) {
        float fInv = 1.0f / ((const float *)&dir)[i];
        float t0 = (((const float *)&box.max)[i] - ((const float *)&origin)[i] + 1.175494351e-38) * fInv;
        float t1 = (((const float *)&box.min)[i] - ((const float *)&origin)[i] + 1.175494351e-38) * fInv;
        if (t0 > t1) {
            float tmp = t0;
            t0 = t1;
            t1 = tmp;
        }
        if (t0 > fNear)
            fNear = t0;
        if (t1 < fFar)
            fFar = t1;
        if (fNear > fFar)
            return false;
        if (fNear > length)
            return false;
        if (fFar < 0.0)
            return false;
    }
    tNear = Max(0.0f, fNear);
    tFar = Min(length, fFar);
    return true;
}

struct ECylinder {
    Vector3 base;
    float radius;       // 0x0c
    float height;       // 0x10
};

// The distance used is between the base points in three dimensions, not two.
bool CylindersTouch(const ECylinder &a, const ECylinder &b) // 0x006967b0
{
    float fRadius = a.radius + b.radius;
    if (DistanceSq(a.base, b.base) > fRadius * fRadius)
        return false;
    if (a.base.y > b.base.y + b.height || b.base.y > a.base.y + a.height)
        return false;
    return true;
}
