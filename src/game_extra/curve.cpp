// Smooth curves through points. Names are provisional.
#include "engine.h"
#include "geometry.h"

// A Catmull-Rom spline: the speed at a point follows from the points next to it.
void EPositionCurveSegment::InitCatmullRom(const EVec3 *points) // 0x006a08b0
{
    (EVec3 &)m_points[0] = points[1];
    (EVec3 &)m_points[1] = points[2];
    float half = 0.5f;
    (EVec3 &)m_tangents[1] = half * ((points[3] - points[2]) + (points[2] - points[1]));
    (EVec3 &)m_tangents[0] = half * ((points[2] - points[1]) + (points[1] - points[0]));
}

// A Kochanek-Bartels spline; with three zeros it is the one above.
void EPositionCurveSegment::InitKochanekBartels(const EVec3 *points, float tension, float continuity, float bias) // 0x006a09d0
{
    (EVec3 &)m_points[0] = points[1];
    (EVec3 &)m_points[1] = points[2];
    float half = (1.0f - tension) * 0.5f;
    (EVec3 &)m_tangents[1] = half * ((1.0f + continuity) * (1.0f - bias) * (points[3] - points[2])
        + (1.0f - continuity) * (1.0f + bias) * (points[2] - points[1]));
    (EVec3 &)m_tangents[0] = half * ((1.0f - continuity) * (1.0f - bias) * (points[2] - points[1])
        + (1.0f + continuity) * (1.0f + bias) * (points[1] - points[0]));
}

// A cubic Hermite curve; t goes from 0 to 1.
EVec3 EPositionCurveSegment::Evaluate(float t) const // 0x006a0bc0
{
    float t2 = t * t;
    float t3 = t2 * t;
    return (2.0f * t3 - 3.0f * t2 + 1.0f) * m_points[0] + (t3 - 2.0f * t2 + t) * m_tangents[0]
        + (t3 - t2) * m_tangents[1] + (-2.0f * t3 + 3.0f * t2) * m_points[1];
}

EVec3 EPositionCurveSegment::GetVelocity(float t) const // 0x006a0cf0
{
    float t2 = t * t;
    return (6.0f * t2 - 6.0f * t) * m_points[0] + (3.0f * t2 - 4.0f * t + 1.0f) * m_tangents[0]
        + (3.0f * t2 - 2.0f * t) * m_tangents[1] + (-6.0f * t2 + 6.0f * t) * m_points[1];
}
