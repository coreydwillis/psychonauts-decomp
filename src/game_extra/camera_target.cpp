// Where the camera looks, and the tilted axes that some places use. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "normal_maps.h"

inline EVec3 Blend(const EVec3 &from, const EVec3 &to, float t)
{
    return from * (1.0f - t) + to * t;
}

EVec3 ECamera::ToSpherical(const EVec3 &offset) // 0x004d1580
{
    if (m_tilted)
        return m_toTilted.TransformVector(offset).ToSpherical();
    else
        return offset.ToSpherical();
}

EVec3 ECamera::FromSpherical(const EVec3 &angles) // 0x004d15e0
{
    if (m_tilted)
        return m_fromTilted.TransformVector(((const ESphericalVector &)angles).ToVector());
    else
        return ((const ESphericalVector &)angles).ToVector();
}

EVec3 ECamera::VectorToAngles(const EVec3 &v) // 0x004d13a0
{
    if (m_tilted)
        return m_toTilted.TransformVector(v).ToEuler();
    else
        return v.ToEuler();
}

EVec3 ECamera::AnglesToVector(const EVec3 &angles) // 0x004d1400
{
    if (m_tilted)
        return m_fromTilted.TransformVector(angles.EulerToVector());
    else
        return angles.EulerToVector();
}

EVec3 ECamera::AdjustTargetOffset(const EVec3 &offset) // 0x004d1460
{
    if (m_tilted) {
        EVec3 direction = offset;
        float len = direction.Normalize();
        return VectorToAngles(direction).EulerToVector() * len;
    } else {
        return offset;
    }
}

EVec3 ECamera::RestoreTargetOffset(const EVec3 &offset) // 0x004d14f0
{
    if (m_tilted) {
        EVec3 direction = offset;
        float len = direction.Normalize();
        return AnglesToVector(direction.ToEuler()) * len;
    } else {
        return offset;
    }
}

// Smoothed: the height comes from the last target instead.
EVec3 ECamera::GetEntityTarget(EMeshEntity *entity, bool smoothed) // 0x004d21f0
{
    if (!entity)
        return g_zeroVector;
    EVec3 pos = entity->GetPhysics()->GetPosition();
    if (m_useTargetBone) {
        EBone *bone = entity->GetMesh() ? entity->GetMesh()->FindJoint(m_targetBone) : 0;
        if (bone)
            pos = entity->GetMesh()->GetBonePosition(bone);
    }
    if (smoothed) {
        EVec3 local = AdjustTargetOffset(pos);
        EVec3 last = AdjustTargetOffset(m_smoothedTarget);
        local.y = last.y;
        pos = RestoreTargetOffset(local);
    }
    return pos;
}

// The secondary target pulls the point towards itself.
EVec3 ECamera::GetTargetPoint(bool smoothed) // 0x004cf990
{
    EVec3 point;
    point.Zero();
    if (m_useTargetPoint) {
        point = m_targetPoint;
    } else {
        point = GetEntityTarget((EMeshEntity *)m_primaryTarget, smoothed);
        if (m_secondaryTarget && (m_secondaryMode & 2))
            point = Blend(point, GetEntityTarget((EMeshEntity *)m_secondaryTarget, false), m_distanceAdjustParam);
    }
    point += RestoreTargetOffset(GetTargetHeightOffset());
    return point;
}

EVec3 ECamera::GetTargetHeightOffset() // 0x004cfba0
{
    EVec3 offset = g_zeroVector;
    if (!m_useTargetPoint)
        offset += EVec3(0.0f, GetTargetHeight(), 0.0f);
    if (GetType() == 2)
        offset += m_targetOffset;
    return offset;
}
