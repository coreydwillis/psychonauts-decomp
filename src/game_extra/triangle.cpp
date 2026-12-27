// Triangle, frustum and 2D geometry. See geometry.cpp. Names are provisional. Some locals
// have mixed styles because the original stack order depends on their names.
#include "engine.h"
#include "geometry.h"

struct ETriangleEdges {
    ETriangleEdges(const ETriangle &t) : origin(t.v[0]), edge0(t.v[1] - t.v[0]), edge1(t.v[2] - t.v[0]) {}

    Vector3 origin;
    Vector3 edge0;
    Vector3 edge1;
};

float SqrDistanceToTriangle(const Vector3 &point, const ETriangle &tri, float *s, float *t) // 0x00693960
{
    ETriangleEdges rkTri(tri);
    Vector3 kToPoint = rkTri.origin - point;
    float fA00 = rkTri.edge0.LengthSq();
    float fA01 = rkTri.edge0.Dot(rkTri.edge1);
    float fA11 = rkTri.edge1.LengthSq();
    float fB0 = kToPoint.Dot(rkTri.edge0);
    float fB1 = kToPoint.Dot(rkTri.edge1);
    float fC = kToPoint.LengthSq();
    float fDet = Abs(fA00 * fA11 - fA01 * fA01);
    float fS = fA01 * fB1 - fA11 * fB0;
    float fT = fA01 * fB0 - fA00 * fB1;
    float fSqrDist;

    if (fS + fT <= fDet) {
        if (fS < 0.0) {
            if (fT < 0.0) {     // region 4
                if (fB0 < 0.0) {
                    fT = 0.0f;
                    if (-fB0 >= fA00) {
                        fS = 1.0f;
                        fSqrDist = 2.0f * fB0 + fA00 + fC;
                    } else {
                        fS = -fB0 / fA00;
                        fSqrDist = fB0 * fS + fC;
                    }
                } else {
                    fS = 0.0f;
                    if (fB1 >= 0.0) {
                        fT = 0.0f;
                        fSqrDist = fC;
                    } else if (-fB1 >= fA11) {
                        fT = 1.0f;
                        fSqrDist = 2.0f * fB1 + fA11 + fC;
                    } else {
                        fT = -fB1 / fA11;
                        fSqrDist = fB1 * fT + fC;
                    }
                }
            } else {            // region 3
                fS = 0.0f;
                if (fB1 >= 0.0) {
                    fT = 0.0f;
                    fSqrDist = fC;
                } else if (-fB1 >= fA11) {
                    fT = 1.0f;
                    fSqrDist = 2.0f * fB1 + fA11 + fC;
                } else {
                    fT = -fB1 / fA11;
                    fSqrDist = fB1 * fT + fC;
                }
            }
        } else if (fT < 0.0) {  // region 5
            fT = 0.0f;
            if (fB0 >= 0.0) {
                fS = 0.0f;
                fSqrDist = fC;
            } else if (-fB0 >= fA00) {
                fS = 1.0f;
                fSqrDist = 2.0f * fB0 + fA00 + fC;
            } else {
                fS = -fB0 / fA00;
                fSqrDist = fB0 * fS + fC;
            }
        } else {                // region 0, inside
            float fInvDet = 1.0f / fDet;
            fS *= fInvDet;
            fT *= fInvDet;
            fSqrDist = (fA00 * fS + fA01 * fT + 2.0f * fB0) * fS + (fA01 * fS + fA11 * fT + 2.0f * fB1) * fT + fC;
        }
    } else {
        float fTmp0, fTmp1, fNumer, fDenom;
        if (fS < 0.0) {         // region 2
            fTmp0 = fA01 + fB0;
            fTmp1 = fA11 + fB1;
            if (fTmp1 > fTmp0) {
                fNumer = fTmp1 - fTmp0;
                fDenom = fA00 - 2.0f * fA01 + fA11;
                if (fNumer >= fDenom) {
                    fS = 1.0f;
                    fT = 0.0f;
                    fSqrDist = 2.0f * fB0 + fA00 + fC;
                } else {
                    fS = fNumer / fDenom;
                    fT = 1.0f - fS;
                    fSqrDist = (fA00 * fS + fA01 * fT + 2.0f * fB0) * fS + (fA01 * fS + fA11 * fT + 2.0f * fB1) * fT + fC;
                }
            } else {
                fS = 0.0f;
                if (fTmp1 <= 0.0) {
                    fT = 1.0f;
                    fSqrDist = 2.0f * fB1 + fA11 + fC;
                } else if (fB1 >= 0.0) {
                    fT = 0.0f;
                    fSqrDist = fC;
                } else {
                    fT = -fB1 / fA11;
                    fSqrDist = fB1 * fT + fC;
                }
            }
        } else if (fT < 0.0) {  // region 6
            fTmp0 = fA01 + fB1;
            fTmp1 = fA00 + fB0;
            if (fTmp1 > fTmp0) {
                fNumer = fTmp1 - fTmp0;
                fDenom = fA00 - 2.0f * fA01 + fA11;
                if (fNumer >= fDenom) {
                    fT = 1.0f;
                    fS = 0.0f;
                    fSqrDist = 2.0f * fB1 + fA11 + fC;
                } else {
                    fT = fNumer / fDenom;
                    fS = 1.0f - fT;
                    fSqrDist = (fA00 * fS + fA01 * fT + 2.0f * fB0) * fS + (fA01 * fS + fA11 * fT + 2.0f * fB1) * fT + fC;
                }
            } else {
                fT = 0.0f;
                if (fTmp1 <= 0.0) {
                    fS = 1.0f;
                    fSqrDist = 2.0f * fB0 + fA00 + fC;
                } else if (fB0 >= 0.0) {
                    fS = 0.0f;
                    fSqrDist = fC;
                } else {
                    fS = -fB0 / fA00;
                    fSqrDist = fB0 * fS + fC;
                }
            }
        } else {                // region 1
            fNumer = fA11 + fB1 - fA01 - fB0;
            if (fNumer <= 0.0) {
                fS = 0.0f;
                fT = 1.0f;
                fSqrDist = 2.0f * fB1 + fA11 + fC;
            } else {
                fDenom = fA00 - 2.0f * fA01 + fA11;
                if (fNumer >= fDenom) {
                    fS = 1.0f;
                    fT = 0.0f;
                    fSqrDist = 2.0f * fB0 + fA00 + fC;
                } else {
                    fS = fNumer / fDenom;
                    fT = 1.0f - fS;
                    fSqrDist = (fA00 * fS + fA01 * fT + 2.0f * fB0) * fS + (fA01 * fS + fA11 * fT + 2.0f * fB1) * fT + fC;
                }
            }
        }
    }
    if (s)
        *s = fS;
    if (t)
        *t = fT;
    return Abs(fSqrDist);
}

// Both sides of the triangle are hit. Returns 0 for a miss, otherwise TRIANGLE_FACE with
// the lowest bit set when the back was hit. uv can be null.
int IntersectTriangle(const Vector3 &origin, const Vector3 &dir, float length, const ETriangle &tri, float &dist, Vector2 *uv) // 0x00694980
{
    Vector3 vEdge1 = tri.v[1] - tri.v[0];
    Vector3 kE2 = tri.v[2] - tri.v[0];
    Vector3 vP = dir.Cross(vEdge1);
    float fDet = kE2.Dot(vP);
    if (Abs(fDet) < g_epsilon)
        return 0;
    Vector3 vS = origin - tri.v[0];
    float fInvDet = 1.0f / fDet;
    float fV = vS.Dot(vP) * fInvDet;
    if (fV < 0.0 || fV > 1.0)
        return 0;
    Vector3 vQ = vS.Cross(kE2);
    float fB0 = dir.Dot(vQ) * fInvDet;
    if (fB0 < 0.0 || fB0 + fV > 1.0)
        return 0;
    float fT = vEdge1.Dot(vQ) * fInvDet;
    if (fT >= 0.0 && fT <= length) {
        if (uv) {
            uv->x = fB0;
            uv->y = fV;
        }
        dist = fT;
        return (fDet < 0.0) | TRIANGLE_FACE;
    }
    return 0;
}

// Only the front of the triangle is hit.
int IntersectTriangleFront(const Vector3 &origin, const Vector3 &dir, float length, const ETriangle &tri, float &dist, Vector2 *uv) // 0x00694b30
{
    Vector3 vEdge1 = tri.v[1] - tri.v[0];
    Vector3 kE2 = tri.v[2] - tri.v[0];
    Vector3 vP = dir.Cross(vEdge1);
    float fDet = kE2.Dot(vP);
    if (fDet < g_epsilon)
        return 0;
    Vector3 vS = origin - tri.v[0];
    float fV = vS.Dot(vP);
    if (fV < 0.0 || fV > fDet)
        return 0;
    Vector3 vQ = vS.Cross(kE2);
    float fB0 = dir.Dot(vQ);
    if (fB0 < 0.0 || fB0 + fV > fDet)
        return 0;
    float fT = vEdge1.Dot(vQ);
    if (fT >= 0.0) {
        fT /= fDet;
        if (fT <= length) {
            if (uv) {
                float fInvDet = 1.0f / fDet;
                uv->x = fInvDet * fB0;
                uv->y = fInvDet * fV;
            }
            dist = fT;
            return TRIANGLE_FACE;
        }
    }
    return 0;
}

// Returns which part of the triangle is closest to the center, or 0 if it is out of reach.
// The edge from v[1] to v[2] is never reported: see OB-003 in docs/original-bugs.md.
int SphereTouchesTriangle(const ETriangle &tri, const ESphere &sphere, float *sqrDist, float *s, float *t) // 0x00695400
{
    float u, fT;
    float fDistSq = SqrDistanceToTriangle(sphere.center, tri, &u, &fT);
    if (sphere.radius * sphere.radius < fDistSq)
        return 0;
    int iResult;
    if (u == 0.0) {
        if (fT == 0.0)
            iResult = TRIANGLE_VERTEX;
        else if (fT < 1.0)
            iResult = TRIANGLE_EDGE | 2;
        else
            iResult = TRIANGLE_VERTEX | 2;
    } else if (u < 1.0) {
        if (fT == 0.0)
            iResult = TRIANGLE_EDGE;
        else if (u + fT - g_epsilon < 1.0)
            iResult = TRIANGLE_FACE;
        else
            iResult = TRIANGLE_EDGE | 1;
    } else {
        iResult = TRIANGLE_VERTEX | 1;
    }
    if (sqrDist)
        *sqrDist = fDistSq;
    if (s)
        *s = u;
    if (t)
        *t = fT;
    return iResult;
}

void ETriangle::Project(const Vector3 &axis, float &fMin, float &fMax) const // 0x00695b20
{
    float fD0 = axis.Dot(v[0]);
    float fB = axis.Dot(v[1]);
    float fD2 = axis.Dot(v[2]);
    fMin = fD0;
    fMax = fMin;
    if (fB < fMin)
        fMin = fB;
    else if (fB > fMax)
        fMax = fB;
    if (fD2 < fMin)
        fMin = fD2;
    else if (fD2 > fMax)
        fMax = fD2;
}

// Separating axis test. The loops that try the cross products of the edges project the
// first triangle twice: see OB-002 in docs/original-bugs.md.
bool TrianglesTouch(const ETriangle &tri0, const ETriangle &tri1) // 0x00695be0
{
    float fSMin0, fTMax0, rfMinV1, fTri1Max;
    int i, iE0;
    Vector3 vProj;
    vProj.Zero();
    Vector3 kD0[3] = { tri0.v[1] - tri0.v[0], tri0.v[2] - tri0.v[1], tri0.v[0] - tri0.v[2] };
    Vector3 aNorm0 = kD0[0].Cross(kD0[1]);
    float fConst0 = aNorm0.Dot(tri0.v[0]);
    tri1.Project(aNorm0, rfMinV1, fTri1Max);
    if (fConst0 < rfMinV1 || fConst0 > fTri1Max)
        return false;
    Vector3 kD1[3] = { tri1.v[1] - tri1.v[0], tri1.v[2] - tri1.v[1], tri1.v[0] - tri1.v[2] };
    Vector3 kVNorm1 = kD1[0].Cross(kD1[1]);
    Vector3 vCrossN = aNorm0.Cross(kVNorm1);
    if (vCrossN.Dot(vCrossN) >= g_epsilon * (aNorm0.Dot(aNorm0) * kVNorm1.Dot(kVNorm1))) {
        float fConst1 = kVNorm1.Dot(tri1.v[0]);
        tri0.Project(kVNorm1, fSMin0, fTMax0);
        if (fConst1 < fSMin0 || fConst1 > fTMax0)
            return false;
        for (i = 0; i < 3; i++) {
            for (iE0 = 0; iE0 < 3; iE0++) {
                vProj = kD0[iE0].Cross(kD1[i]);
                tri0.Project(vProj, fSMin0, fTMax0);
                tri0.Project(vProj, rfMinV1, fTri1Max);
                if (fTMax0 < rfMinV1 || fTri1Max < fSMin0)
                    return false;
            }
        }
    } else {
        // parallel
        for (iE0 = 0; iE0 < 3; iE0++) {
            vProj = aNorm0.Cross(kD0[iE0]);
            tri0.Project(vProj, fSMin0, fTMax0);
            tri0.Project(vProj, rfMinV1, fTri1Max);
            if (fTMax0 < rfMinV1 || fTri1Max < fSMin0)
                return false;
        }
        for (i = 0; i < 3; i++) {
            vProj = kVNorm1.Cross(kD1[i]);
            tri0.Project(vProj, fSMin0, fTMax0);
            tri1.Project(vProj, rfMinV1, fTri1Max);
            if (fTMax0 < rfMinV1 || fTri1Max < fSMin0)
                return false;
        }
    }
    return true;
}

// The cube's position is its lowest corner here.
bool BoxTouchesCell(const EBox &box, const ECube &cell) // 0x00696190
{
    return box.max.x >= cell.pos.x && cell.pos.x + cell.size >= box.min.x
        && box.max.y >= cell.pos.y && cell.pos.y + cell.size >= box.min.y
        && box.max.z >= cell.pos.z && cell.pos.z + cell.size >= box.min.z;
}

// Tests the box around the sphere, so it can be true just outside a corner.
bool BoxTouchesSphereBounds(const EBox &box, const ESphere &sphere) // 0x00696240
{
    return box.max.x >= sphere.center.x - sphere.radius
        && box.max.y >= sphere.center.y - sphere.radius
        && box.max.z >= sphere.center.z - sphere.radius
        && box.min.x <= sphere.center.x + sphere.radius
        && box.min.y <= sphere.center.y + sphere.radius
        && box.min.z <= sphere.center.z + sphere.radius;
}

bool BoxesTouch(const EBox &a, const EBox &b) // 0x00696300
{
    return a.max.x >= b.min.x && a.min.x <= b.max.x
        && a.max.y >= b.min.y && a.min.y <= b.max.y
        && a.max.z >= b.min.z && a.min.z <= b.max.z;
}

bool IntersectBoxes(const EBox &a, const EBox &b, EBox &out) // 0x006963a0
{
    if (!BoxesTouch(a, b))
        return false;
    out.min.x = Max(a.min.x, b.min.x);
    out.min.y = Max(a.min.y, b.min.y);
    out.min.z = Max(a.min.z, b.min.z);
    out.max.x = Min(a.max.x, b.max.x);
    out.max.y = Min(a.max.y, b.max.y);
    out.max.z = Min(a.max.z, b.max.z);
    return true;
}

struct ECylinder {
    Vector3 base;
    float radius;       // 0x0c
    float height;       // 0x10
};

bool BoxTouchesCylinder(const EBox &box, const ECylinder &cylinder) // 0x00696520
{
    if (cylinder.base.y > box.max.y || cylinder.base.y + cylinder.height < box.min.y)
        return false;
    float fCX = (box.min.x + box.max.x) * 0.5;
    float cz = (box.min.z + box.max.z) * 0.5;
    float fHalfX = (box.max.x - box.min.x) * 0.5;
    float fHalfz = (box.max.z - box.min.z) * 0.5;
    float dx = Abs(cylinder.base.x - fCX);
    float dZ = Abs(cylinder.base.z - cz);
    if (dx > fHalfX + cylinder.radius || dZ > fHalfz + cylinder.radius)
        return false;
    dx -= fHalfX;
    dZ -= fHalfz;
    if (dx < 0.0 || dZ < 0.0)
        return true;
    if (dx * dx + dZ * dZ > cylinder.radius * cylinder.radius)
        return false;
    return true;
}

// The planes point outwards, so a box is outside when its innermost corner is.
bool BoxTouchesFrustum(const EBox &box, const EFrustum &frustum) // 0x00696690
{
    if (!frustum.m_valid)
        return false;
    if (!BoxesTouch(box, frustum.m_box))
        return false;
    for (int i = 0; i < 6; i++) {
        const EPlane &plane = frustum.m_planes[i];
        Vector3 vCorner(plane.normal.x >= 0.0 ? box.min.x : box.max.x,
                        plane.normal.y >= 0.0 ? box.min.y : box.max.y,
                        plane.normal.z >= 0.0 ? box.min.z : box.max.z);
        if (plane.normal.Dot(vCorner) + plane.d > 0.0)
            return false;
    }
    return true;
}

Vector3 ETriangle::GetPoint(const Vector2 &uv) const // 0x00697130
{
    return Vector3(v[0].x + (v[1].x - v[0].x) * uv.x + (v[2].x - v[0].x) * uv.y,
                   v[0].y + (v[1].y - v[0].y) * uv.x + (v[2].y - v[0].y) * uv.y,
                   v[0].z + (v[1].z - v[0].z) * uv.x + (v[2].z - v[0].z) * uv.y);
}

int ETriangle::CountSharedVertices(const ETriangle &o, float eps) const // 0x006971f0
{
    return (IsNear(v[0], o.v[0], eps) || IsNear(v[0], o.v[1], eps) || IsNear(v[0], o.v[2], eps))
         + (IsNear(v[1], o.v[0], eps) || IsNear(v[1], o.v[1], eps) || IsNear(v[1], o.v[2], eps))
         + (IsNear(v[2], o.v[0], eps) || IsNear(v[2], o.v[1], eps) || IsNear(v[2], o.v[2], eps));
}

// Relative to the first vertex.
Vector3 ETriangle::GetCircumcenter() const // 0x00697370
{
    Vector3 kE1 = v[1] - v[0];
    Vector3 vEdge2 = v[2] - v[0];
    float fLenA = kE1.SquaredLength();
    float fB2 = vEdge2.SquaredLength();
    Vector3 kN = kE1.Cross(vEdge2);
    float fScale = SafeDivide(0.5f, kN.SquaredLength());
    return Vector3(((fLenA * vEdge2.y - fB2 * kE1.y) * kN.z - (fLenA * vEdge2.z - fB2 * kE1.z) * kN.y) * fScale,
                   ((fLenA * vEdge2.z - fB2 * kE1.z) * kN.x - (fLenA * vEdge2.x - fB2 * kE1.x) * kN.z) * fScale,
                   ((fLenA * vEdge2.x - fB2 * kE1.x) * kN.y - (fLenA * vEdge2.y - fB2 * kE1.y) * kN.x) * fScale);
}

// The middle of the smallest sphere around the triangle, relative to the first
// vertex. An obtuse triangle uses the middle of its longest edge.
Vector3 ETriangle::GetBoundingCenter() const // 0x006974a0
{
    Vector3 kEdge3 = v[2] - v[1];
    float fA = kEdge3.SquaredLength();
    Vector3 kE1 = v[1] - v[0];
    Vector3 vEdge2 = v[2] - v[0];
    float fLenA = kE1.SquaredLength();
    float fB2 = vEdge2.SquaredLength();
    if (fLenA + fB2 < fA) {
        Vector3 mid = v[1] + 0.5f * kEdge3;
        return mid - v[0];
    } else if (fB2 + fA < fLenA)
        return 0.5f * kE1;
    else if (fA + fLenA < fB2)
        return 0.5f * vEdge2;
    Vector3 kN = kE1.Cross(vEdge2);
    float fScale = 0.5 / kN.SquaredLength();
    return Vector3(((fLenA * vEdge2.y - fB2 * kE1.y) * kN.z - (fLenA * vEdge2.z - fB2 * kE1.z) * kN.y) * fScale,
                   ((fLenA * vEdge2.z - fB2 * kE1.z) * kN.x - (fLenA * vEdge2.x - fB2 * kE1.x) * kN.z) * fScale,
                   ((fLenA * vEdge2.x - fB2 * kE1.x) * kN.y - (fLenA * vEdge2.y - fB2 * kE1.y) * kN.x) * fScale);
}

Vector2 ETriangle::GetBarycentric(const Vector3 &point) const // 0x006976d0
{
    Vector3 vAB = v[1] - v[0];
    Vector3 vP = point - v[0];
    Vector3 vSpan2 = v[2] - v[0];
    Vector3 kN = vAB.Cross(vSpan2);
    Vector3 vExP = vAB.Cross(vP);
    Vector3 vPxE2 = vP.Cross(vSpan2);
    float fInv = 1.0f / kN.Dot(kN);
    float fU1 = vPxE2.Dot(kN) * fInv;
    float fBeta = vExP.Dot(kN) * fInv;
    return Vector2(fU1, fBeta);
}

Vector2 ETriangle2::GetPoint(const Vector2 &uv) const // 0x00697d20
{
    return Vector2(v[0].x + (v[1].x - v[0].x) * uv.x + (v[2].x - v[0].x) * uv.y,
                   v[0].y + (v[1].y - v[0].y) * uv.x + (v[2].y - v[0].y) * uv.y);
}

Vector2 ETriangle2::GetBarycentric(const Vector2 &point) const // 0x00697c10
{
    Vector2 e1 = v[1] - v[0];
    Vector2 vEdge2 = v[2] - v[0];
    Vector2 p = point - v[0];
    float det = e1.Cross(vEdge2);
    float fInv = SafeDivide(1.0f, det);
    Vector2 vUV(p.Cross(vEdge2) * fInv, e1.Cross(p) * fInv);
    return vUV.ClampBarycentric();
}

struct ELine2 {
    Vector2 start;
    Vector2 end;
};

float DistanceToLine2(const Vector2 &point, const ELine2 &line, float *t) // 0x00693430
{
    Vector2 vDir = line.end - line.start;
    float fLen = vDir.Normalize();
    Vector2 vDiff = point - line.start;
    float u = SafeDivide(vDir.Dot(vDiff), fLen);
    if (t)
        *t = u;
    return Abs(vDiff.Cross(vDir));
}

float DistanceToSegment2(const Vector2 &point, const ESegment2 &segment, float *t) // 0x00693500
{
    Vector2 vDiff = point - segment.start;
    float fT = SafeDivide(segment.dir.Dot(vDiff), segment.length);
    if (fT < g_epsilon) {
        if (t)
            *t = 0.0f;
        return (segment.start - point).Length();
    } else if (fT > 1.0f - g_epsilon) {
        if (t)
            *t = 1.0f;
        return (segment.GetEnd() - point).Length();
    } else {
        if (t)
            *t = fT;
        return Abs(vDiff.Cross(segment.dir));
    }
}
