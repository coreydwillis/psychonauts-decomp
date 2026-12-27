// Distances and intersections between lines, segments, spheres and boxes. Much of it
// follows the published Wild Magic library, so its variable names are used here.
// Function and type names are provisional.
#include "engine.h"
#include "geometry.h"

inline Vector3 EBox::ClosestPoint(const Vector3 &point) const // 0x0042e5c0
{
    float fX = point.x > max.x ? max.x : point.x < min.x ? min.x : point.x;
    float fY = point.y > max.y ? max.y : point.y < min.y ? min.y : point.y;
    float fZ = point.z > max.z ? max.z : point.z < min.z ? min.z : point.z;
    return Vector3(fX, fY, fZ);
}

// Separating axis test of a segment against a box around the origin. The segment is
// given by its middle and half its length as a vector.
inline bool CenteredSegmentTouchesBox(const Vector3 &extent, const Vector3 &half, const Vector3 &mid) // 0x00401b30
{
    Vector3 vAbs = half;
    MakeAbs(vAbs.x);
    MakeAbs(vAbs.y);
    MakeAbs(vAbs.z);
    if (Abs(mid.x) > vAbs.x + extent.x)
        return false;
    if (Abs(mid.y) > vAbs.y + extent.y)
        return false;
    if (Abs(mid.z) > vAbs.z + extent.z)
        return false;
    if (Abs(mid.y * half.z - mid.z * half.y) > extent.y * vAbs.z + extent.z * vAbs.y)
        return false;
    if (Abs(mid.x * half.z - mid.z * half.x) > extent.x * vAbs.z + extent.z * vAbs.x)
        return false;
    if (Abs(mid.x * half.y - mid.y * half.x) > extent.x * vAbs.y + extent.y * vAbs.x)
        return false;
    return true;
}

inline bool SegmentTouchesBox(const EBox &segment, const EBox &box) // 0x00401d00
{
    Vector3 vDir = (segment.max - segment.min) * 0.5f;
    Vector3 vSize = (box.max - box.min) * 0.5f;
    Vector3 vMid = ((segment.max + segment.min) - (box.max + box.min)) * 0.5f;
    return CenteredSegmentTouchesBox(vSize, vDir, vMid);
}

// The closest point is start + t * (end - start). Every t pointer can be null.
float SqrDistanceToLine(const Vector3 &point, const ESegment &line, float *t) // 0x00693680
{
    Vector3 kSep = point - line.start;
    Vector3 vDir = line.end - line.start;
    float fSqrLen = vDir.SquaredLength();
    float fT = SafeDivide(kSep.Dot(vDir), fSqrLen);
    kSep -= fT * vDir;
    if (t)
        *t = fT;
    return kSep.LengthSq();
}

float DistanceToLine(const Vector3 &point, const ESegment &line, float *t) // 0x00693710
{
    return Sqrt(SqrDistanceToLine(point, line, t));
}

float SqrDistanceToSegment(const Vector3 &point, const ESegment &segment, float *t) // 0x00693750
{
    Vector3 vDiff = point - segment.start;
    Vector3 vDir = segment.end - segment.start;
    float fU = vDiff.Dot(vDir);
    if (fU <= 0.0) {
        fU = 0.0f;
    } else {
        float fSqrLen = segment.length * segment.length;
        if (fU >= fSqrLen) {
            fU = 1.0f;
            vDiff -= vDir;
        } else {
            fU /= fSqrLen;
            vDiff -= fU * vDir;
        }
    }
    if (t)
        *t = fU;
    return vDiff.LengthSq();
}

float DistanceToSegment(const Vector3 &point, const ESegment &segment, float *t) // 0x00693820
{
    return Sqrt(SqrDistanceToSegment(point, segment, t));
}

// The same for a segment whose length is not stored.
float SqrDistanceToEndpoints(const Vector3 &point, const EBox &segment, float *t) // 0x00693860
{
    Vector3 vDiff = point - segment.min;
    Vector3 vDir = segment.max - segment.min;
    float fU = vDiff.Dot(vDir);
    if (fU <= 0.0) {
        fU = 0.0f;
    } else {
        float fSqrLen = vDir.LengthSq();
        if (fU >= fSqrLen) {
            fU = 1.0f;
            vDiff -= vDir;
        } else {
            fU /= fSqrLen;
            vDiff -= fU * vDir;
        }
    }
    if (t)
        *t = fU;
    return vDiff.LengthSq();
}

float DistanceToEndpoints(const Vector3 &point, const EBox &segment, float *t) // 0x00693920
{
    return Sqrt(SqrDistanceToEndpoints(point, segment, t));
}

float SqrDistanceBetweenLines(const ESegment &line0, const ESegment &line1, float *s, float *t) // 0x00694020
{
    Vector3 vD = line0.start - line1.start;
    Vector3 kDir0 = line0.end - line0.start;
    Vector3 kM1 = line1.end - line1.start;
    float fA00 = kDir0.LengthSq();
    float fA01 = -kDir0.Dot(kM1);
    float fA11 = kM1.LengthSq();
    float fB0 = vD.Dot(kDir0);
    float fC = vD.LengthSq();
    float fDet = Abs(fA00 * fA11 - fA01 * fA01);
    float fB1, fS, fT, fSqrDist;
    if (fDet >= g_epsilon) {
        fB1 = -vD.Dot(kM1);
        float fInvDet = 1.0f / fDet;
        fS = (fA01 * fB1 - fA11 * fB0) * fInvDet;
        fT = (fA01 * fB0 - fA00 * fB1) * fInvDet;
        fSqrDist = (fA00 * fS + fA01 * fT + 2.0 * fB0) * fS + (fA01 * fS + fA11 * fT + 2.0 * fB1) * fT + fC;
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
    MakeAbs(fSqrDist);
    return fSqrDist;
}

float DistanceBetweenLines(const ESegment &line0, const ESegment &line1, float *s, float *t) // 0x006941c0
{
    return Sqrt(SqrDistanceBetweenLines(line0, line1, s, t));
}

float DistanceToSphere(const Vector3 &point, const ESphere &sphere) // 0x00694480
{
    float fSqrDist = DistanceSq(point, sphere.center);
    if (fSqrDist < Square(sphere.radius))
        return 0.0f;
    else
        return Sqrt(fSqrDist) - sphere.radius;
}

float SqrDistanceToBox(const Vector3 &point, const EBox &box) // 0x006944f0
{
    return (box.ClosestPoint(point) - point).LengthSq();
}

float DistanceToBox(const Vector3 &point, const EBox &box) // 0x00694520
{
    return Sqrt(SqrDistanceToBox(point, box));
}

float SqrDistanceBetweenBoxes(const EBox &a, const EBox &b) // 0x00694550
{
    float fX = a.min.x > b.max.x ? a.min.x - b.max.x : b.min.x > a.max.x ? b.min.x - a.max.x : 0.0;
    float fY = a.min.y > b.max.y ? a.min.y - b.max.y : b.min.y > a.max.y ? b.min.y - a.max.y : 0.0;
    float fZ = a.min.z > b.max.z ? a.min.z - b.max.z : b.min.z > a.max.z ? b.min.z - a.max.z : 0.0;
    return fX * fX + fY * fY + fZ * fZ;
}

float DistanceBetweenBoxes(const EBox &a, const EBox &b) // 0x00694690
{
    return Sqrt(SqrDistanceBetweenBoxes(a, b));
}

bool ClipLineToBox(const Vector3 &origin, const Vector3 &dir, float length, const EBox &box, float &tNear, float &tFar); // 0x00694ea0, below
int IntersectTriangle(const Vector3 &origin, const Vector3 &dir, float length, const ETriangle &tri, float &dist, Vector2 *uv); // 0x00694980
int IntersectTriangleFront(const Vector3 &origin, const Vector3 &dir, float length, const ETriangle &tri, float &dist, Vector2 *uv); // 0x00694b30

struct ERay {
    Vector3 origin;                 // 0x00
    Vector3 end;                    // 0x0c
    Vector3 dir;                    // 0x18
    float length;                   // 0x24
};

float Distance(const Vector3 &a, const Vector3 &b) // 0x004018b0
{
    float d = DistanceSq(a, b);
    float r = Sqrt(d);
    return r;
}

float PlaneDistance(const Vector3 &p, const EPlane &plane) // 0x004018e0
{
    float d = p.Dot(plane.normal) + plane.d;
    return d;
}

bool PointInSphere(const Vector3 &p, const ESphere &sphere) // 0x00401940
{
    return DistanceSq(p, sphere.center) < sphere.radius * sphere.radius;
}

bool PointInAABB(const Vector3 &p, const EBox &box) // 0x00401990
{
    return p.x >= box.min.x && p.x <= box.max.x &&
           p.y >= box.min.y && p.y <= box.max.y &&
           p.z >= box.min.z && p.z <= box.max.z;
}

bool RayHitsTriangle(const ERay &ray, const ETriangle &tri, float &dist, Vector2 *uv) // 0x00401a30
{
    return IntersectTriangle(ray.origin, ray.dir, ray.length, tri, dist, uv) != 0;
}

bool RayHitsTriangleFront(const ERay &ray, const ETriangle &tri, float &dist, Vector2 *uv) // 0x00401a70
{
    return IntersectTriangleFront(ray.origin, ray.dir, ray.length, tri, dist, uv) != 0;
}

bool RayHitsTriangleBool(const ERay &ray, const ETriangle &tri) // 0x00401ab0
{
    float dist;
    return IntersectTriangle(ray.origin, ray.dir, ray.length, tri, dist, 0) != 0;
}

bool RayHitsTriangleFrontBool(const ERay &ray, const ETriangle &tri) // 0x00401af0
{
    float dist;
    return IntersectTriangleFront(ray.origin, ray.dir, ray.length, tri, dist, 0) != 0;
}

bool SegmentHitsBox(const ESegment &seg, const EBox &box, float &tNear) // 0x00401f90
{
    Vector3 dir = seg.end - seg.start;
    float tFar;
    return ClipLineToBox(seg.start, dir, 1.0f, box, tNear, tFar);
}

bool RayHitsBox(const ERay &ray, const EBox &box, float &tNear) // 0x00401fd0
{
    float tFar;
    return ClipLineToBox(ray.origin, ray.dir, ray.length, box, tNear, tFar);
}

static inline int AbsIntLocal(int x)
{
    return (x & 0x80000000) ? -x : x;
}

int MaxAbsInt(int a, int b) // 0x00402740
{
    return AbsIntLocal(a) > AbsIntLocal(b) ? a : b;
}

unsigned char MaxAbsByte(unsigned char a, unsigned char b) // 0x004027a0
{
    return AbsIntLocal(a) > AbsIntLocal(b) ? a : b;
}

inline bool ClipSegmentToBox(const EBox &segment, const EBox &box, float &tNear)
{
    float tFar;
    Vector3 vDir = segment.max - segment.min;
    return ClipLineToBox(segment.min, vDir, 1.0f, box, tNear, tFar);
}

// The box grown by the radius, so its corners are square rather than round.
bool SweptSphereTouchesBox(const EBox &segment, float radius, const EBox &box) // 0x006946c0
{
    EBox grown;
    grown.min.x = box.min.x - radius;
    grown.min.y = box.min.y - radius;
    grown.min.z = box.min.z - radius;
    grown.max.x = box.max.x + radius;
    grown.max.y = box.max.y + radius;
    grown.max.z = box.max.z + radius;
    return SegmentTouchesBox(segment, grown);
}

bool SweptSphereHitsBox(const EBox &segment, float radius, const EBox &box, float &tNear) // 0x00694730
{
    EBox grown = box.Expanded(radius);
    return ClipSegmentToBox(segment, grown, tNear);
}

// False when the segment runs the same way as the plane's normal, or lies on one side of it.
bool SegmentCrossesPlane(const ESegment &segment, const EPlane &plane) // 0x00694820
{
    if (segment.dir.Dot(plane.normal) > g_epsilon)
        return false;
    float fD0 = plane.Distance(segment.start);
    float fD1 = plane.Distance(segment.end);
    if (fD0 > g_epsilon && fD1 > g_epsilon || fD0 < -g_epsilon && fD1 < -g_epsilon)
        return false;
    return true;
}

void IntersectPlane(const EBox &segment, const EPlane &plane, float &t, bool &behind) // 0x006948e0
{
    float fDistance = plane.Distance(segment.min);
    float fRate = fDistance == 0.0 ? 1.0f : plane.normal.Dot(segment.GetSize());
    t = fDistance / -fRate;
    behind = fDistance < 0.0;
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
    Vector3 vRel = sphere.center - ray.start;
    float fDistSq = vRel.Dot(vRel);
    float fRadiusSq = sphere.radius * sphere.radius;
    if (fDistSq <= fRadiusSq) {
        t = 0.0f;
        return true;
    }
    float fProj = vRel.Dot(ray.dir);
    if (fProj < 0.0)
        return false;
    float fDiff = fDistSq - fProj * fProj;
    if (fDiff > fRadiusSq)
        return false;
    float fOffset = Sqrt(fRadiusSq - fDiff);
    t = fProj - fOffset;
    return t < ray.length;
}

// The same, but a sphere behind the ray is never hit, even from inside.
bool IntersectSphereAhead(const ESegment &ray, const ESphere &sphere, float &t) // 0x00694db0
{
    Vector3 vRel = sphere.center - ray.start;
    float fProj = vRel.Dot(ray.dir);
    if (fProj < 0.0)
        return false;
    float fDistSq = vRel.Dot(vRel);
    float fRadSq = sphere.radius * sphere.radius;
    if (fDistSq <= fRadSq) {
        t = 0.0f;
        return true;
    }
    float fDiff = fDistSq - fProj * fProj;
    if (fDiff > fRadSq)
        return false;
    float fOffset = Sqrt(fRadSq - fDiff);
    t = fProj - fOffset;
    return t < ray.length;
}

// Slab test. tNear and tFar are where the line enters and leaves the box.
bool ClipLineToBox(const Vector3 &origin, const Vector3 &dir, float length, const EBox &box, float &tNear, float &tFar) // 0x00694ea0
{
    float fEnter = -3.402823466e+38f;
    float fTExit = 3.402823466e+38f;
    for (int i = 0; i < 3; i++) {
        float fInv = 1.0f / ((const float *)&dir)[i];
        float t0 = (((const float *)&box.max)[i] - ((const float *)&origin)[i] + 1.175494351e-38) * fInv;
        float t1 = (((const float *)&box.min)[i] - ((const float *)&origin)[i] + 1.175494351e-38) * fInv;
        if (t0 > t1) {
            float tmp = t0;
            t0 = t1;
            t1 = tmp;
        }
        if (t0 > fEnter)
            fEnter = t0;
        if (t1 < fTExit)
            fTExit = t1;
        if (fEnter > fTExit)
            return false;
        if (fEnter > length)
            return false;
        if (fTExit < 0.0)
            return false;
    }
    tNear = Max(0.0f, fEnter);
    tFar = Min(length, fTExit);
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

bool BoxTouchesFrustum(const EBox &box, const EFrustum &frustum);

bool SphereTouchesFrustum(const ESphere &sphere, const EFrustum &frustum) // 0x00402010
{
    return BoxTouchesFrustum(EBox(sphere), frustum);
}

void EBox::SetPoints(const Vector3 *points, int count) // 0x00699cd0
{
    min = points[0];
    max = points[0];
    for (int i = 1; i < count; i++) {
        min = min.Min(points[i]);
        max = max.Max(points[i]);
    }
}
