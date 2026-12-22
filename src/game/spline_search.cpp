// The nearest place on a spline, and lengths along it. A place is the number of a segment and
// how far along that segment it is, from 0 to 1. Function and class names are provisional.
#include <float.h>
#include "engine.h"
#include "classes.h"
#include "entity_types.h"
#include "geometry.h"

template <> inline void TArray<Vector3>::Clear();

float SqrDistanceToEndpoints(const Vector3 &point, const EBox &segment, float *t);  // 0x00693860
float SqrDistanceBetweenEndpoints(const EBox &a, const EBox &b, float *s, float *t);    // 0x00694200

inline void Swap(float &a, float &b)
{
    float temp = a;
    a = b;
    b = temp;
}

inline float Distance(const Vector3 &a, const Vector3 &b) { return Sqrt(DistanceSq(a, b)); }

// Sets the place of each point: its number, the length up to it, or a value from the list.
void ESplineCollision::setLengths(int type, TArray<float> *lengths) // 0x00430330
{
    switch (type) {
    default:
        type = 2;
    case 2: {
        m_e0.SetCount(m_bc.m_count, true);
        for (unsigned int i = 0; i < m_e0.GetCount(); i++)
            m_e0[i] = i;
        break;
    }
    case 3: {
        m_e0.SetCount(m_bc.m_count, true);
        m_e0[0] = 0.0f;
        for (unsigned int j = 1; j < m_e0.GetCount(); j++)
            m_e0[j] = m_e0[j - 1] + (m_bc[j] - m_bc[j - 1]).Length();
        break;
    }
    case 1:
        SwapArrays(lengths, &m_e0);
        break;
    }
    m_ec = type;
    m_d4.Clear();
}

// The length between two places. It is negative when the first one is behind the second. This is
// always the length in the world, also when setLengths gave the points other positions.
float ESplineCollision::GetLength(float from, float to) // 0x00433180
{
    bool reversed = false;
    if (from > to) {
        reversed = true;
        Swap(from, to);
    }
    from = Max(0.0f, from);
    to = Min((float)(m_bc.GetCount() - 1), to);
    unsigned int start = (unsigned int)from;
    unsigned int last = (unsigned int)to;
    if (to != last)
        last++;
    float distance = 0.0f;
    for (unsigned int k = start; k < last; k++) {
        float d = Distance(m_bc[k], m_bc[k + 1]);
        distance += d;
        if (k == start)
            distance -= (from - start) * d;
        if (k == last - 1)
            distance -= (last - to) * d;
    }
    return reversed ? -distance : distance;
}

// Finds where a segment is nearest to the spline. Only counts when that is inside the radius.
bool FindNearestToSegment(const EBox &segment, ESplineCollision *spline, float *s, int *index, float *t, bool ignoreSkips) // 0x004333b0
{
    float s0, offsetHere;
    float maxDistSq = Square(spline->m_radius);
    int closestIndex = -1;
    float nearestS = -1.0f;
    float bestT = -1.0f;
    float minDist = maxDistSq;
    bool skips = !ignoreSkips && spline->m_b0.GetCount() ? true : false;
    for (unsigned int i = 0; i < spline->m_bc.GetCount() - 1; i++) {
        if (skips && spline->IsSkipped(i))
            continue;
        float d = SqrDistanceBetweenEndpoints(segment, spline->GetSegment(i), &s0, &offsetHere);
        if (d < minDist) {
            minDist = d;
            bestT = offsetHere;
            nearestS = s0;
            closestIndex = i;
        }
    }
    if (bestT >= 0.0) {
        *t = bestT;
        *s = nearestS;
        *index = closestIndex;
        return true;
    } else
        return false;
}

// Finds where a sphere is nearest to the spline. Only counts when they overlap: a sphere that just
// touches the spline does not, as in the original.
bool FindNearestToSphere(const ESphere &sphere, ESplineCollision *spline, int *index, float *t, bool ignoreSkips) // 0x004334f0
{
    float curT;
    float maxSq = Square(sphere.radius + spline->m_radius);
    int number = -1;
    float outT = -1.0f;
    float bestDist = maxSq;
    bool skips = !ignoreSkips && spline->m_b0.GetCount() ? true : false;
    for (unsigned int i = 0; i < spline->m_bc.GetCount() - 1; i++) {
        if (skips && spline->IsSkipped(i))
            continue;
        float d = SqrDistanceToEndpoints(sphere.center, spline->GetSegment(i), &curT);
        if (d < bestDist) {
            bestDist = d;
            outT = curT;
            number = i;
        }
    }
    if (outT >= 0.0) {
        *t = outT;
        *index = number;
        return true;
    } else
        return false;
}

bool TouchesSpline(const ESphere &sphere, ESplineCollision *spline, bool ignoreSkips) // 0x00433380
{
    int index;
    float t;
    return FindNearestToSphere(sphere, spline, &index, &t, ignoreSkips);
}

// Finds the nearest place to a point and returns the distance.
float FindNearestToPoint(const Vector3 &point, ESplineCollision *spline, int *index, float *t, bool ignoreSkips) // 0x00433620
{
    float curT;
    int number = -1;
    float outT = -1.0f;
    float bestDist = FLT_MAX;
    bool skips = !ignoreSkips && spline->m_b0.GetCount() ? true : false;
    for (unsigned int i = 0; i < spline->m_bc.GetCount() - 1; i++) {
        if (skips && spline->IsSkipped(i))
            continue;
        float d = SqrDistanceToEndpoints(point, spline->GetSegment(i), &curT);
        if (d < bestDist) {
            bestDist = d;
            outT = curT;
            number = i;
        }
    }
    *t = outT;
    *index = number;
    return Sqrt(bestDist);
}

// Finds the part of the line that t is in, and how far along it. The hint is where the last search ended.
int ESplineCollision::FindSegment(float t, float *part, int *hint) // 0x00431ab0
{
    if (t < 0.0) {
        *part = 0.0f;
        return 0;
    }
    if (m_ec == 2) {
        if (t >= m_bc.GetCount() - 1) {
            *part = 1.0f;
            return m_bc.GetCount() - 2;
        } else {
            *part = t - (unsigned int)t;
            return (unsigned int)t;
        }
    }
    if (!hint) {
        for (unsigned int i = 1; i < m_e0.GetCount(); i++) {
            if (t < m_e0[i]) {
                float from = m_e0[i - 1];
                float to = m_e0[i];
                *part = (t - from) / (to - from);
                return i - 1;
            }
        }
        *part = 1.0f;
        return m_bc.GetCount() - 2;
    } else {
        float start = m_e0[*hint];
        if (t < start) {
            for (int i = *hint; i > 0; i--) {
                if (t >= m_e0[i - 1]) {
                    float from = m_e0[i - 1];
                    float to = m_e0[i];
                    *part = (t - from) / (to - from);
                    *hint = i - 1;
                    return *hint;
                }
            }
            *part = 0.0f;
            return 0;
        } else {
            for (unsigned int i = *hint; i < m_e0.GetCount(); i++) {
                if (t < m_e0[i]) {
                    float from = m_e0[i - 1];
                    float to = m_e0[i];
                    *part = (t - from) / (to - from);
                    return i - 1;
                }
            }
            *part = 1.0f;
            *hint = m_bc.GetCount() - 2;
            return *hint;
        }
    }
}

Vector3 ESplineCollision::GetPoint(float t, int *hint) // 0x00431dc0
{
    float t2;
    int segment = FindSegment(t, &t2, hint);
    Vector3 result = Lerp(t2, m_bc[segment], m_bc[segment + 1]);
    return GetOwner()->GetPhysics()->GetMatrix().TransformPoint(result);
}

EAABB ESplineCollision::GetBox() // 0x00431a00
{
    EAABB box = m_box;
    EMatrix toWorld = m_owner->GetPhysics()->GetMatrix() * m_60;
    box.TransformBy(toWorld);
    return box;
}
