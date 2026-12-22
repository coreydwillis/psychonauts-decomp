// Where the camera looks, and the tilted axes that some places use. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "normal_maps.h"

inline Vector3 Blend(const Vector3 &from, const Vector3 &to, float t)
{
    return from * (1.0f - t) + to * t;
}

Vector3 ECamera::ToSpherical(const Vector3 &offset) // 0x004d1580
{
    if (m_tilted)
        return m_toTilted.TransformVector(offset).ToSpherical();
    else
        return offset.ToSpherical();
}

Vector3 ECamera::FromSpherical(const Vector3 &angles) // 0x004d15e0
{
    if (m_tilted)
        return m_fromTilted.TransformVector(((const ESphericalVector &)angles).ToVector());
    else
        return ((const ESphericalVector &)angles).ToVector();
}

Vector3 ECamera::VectorToAngles(const Vector3 &v) // 0x004d13a0
{
    if (m_tilted)
        return m_toTilted.TransformVector(v).ToEuler();
    else
        return v.ToEuler();
}

Vector3 ECamera::AnglesToVector(const Vector3 &angles) // 0x004d1400
{
    if (m_tilted)
        return m_fromTilted.TransformVector(angles.EulerToVector());
    else
        return angles.EulerToVector();
}

Vector3 ECamera::AdjustTargetOffset(const Vector3 &offset) // 0x004d1460
{
    if (m_tilted) {
        Vector3 direction = offset;
        float len = direction.Normalize();
        return VectorToAngles(direction).EulerToVector() * len;
    } else {
        return offset;
    }
}

Vector3 ECamera::RestoreTargetOffset(const Vector3 &offset) // 0x004d14f0
{
    if (m_tilted) {
        Vector3 direction = offset;
        float len = direction.Normalize();
        return AnglesToVector(direction.ToEuler()) * len;
    } else {
        return offset;
    }
}

// Smoothed: the height comes from the last target instead.
Vector3 ECamera::GetEntityTarget(EMeshEntity *entity, bool smoothed) // 0x004d21f0
{
    if (!entity)
        return g_zeroVector;
    Vector3 pos = entity->GetPhysics()->GetPosition();
    if (m_useTargetBone) {
        EBone *bone = entity->GetMesh() ? entity->GetMesh()->FindBone(m_targetBone) : 0;
        if (bone)
            pos = entity->GetMesh()->GetBonePosition(bone);
    }
    if (smoothed) {
        Vector3 local = AdjustTargetOffset(pos);
        Vector3 last = AdjustTargetOffset(m_smoothedTarget);
        local.y = last.y;
        pos = RestoreTargetOffset(local);
    }
    return pos;
}

// The secondary target pulls the point towards itself.
Vector3 ECamera::GetTargetPoint(bool smoothed) // 0x004cf990
{
    Vector3 point;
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

Vector3 ECamera::GetTargetHeightOffset() // 0x004cfba0
{
    Vector3 offset = g_zeroVector;
    if (!m_useTargetPoint)
        offset += Vector3(0.0f, GetTargetHeight(), 0.0f);
    if (GetType() == 2)
        offset += m_targetOffset;
    return offset;
}

EQuat ECamera::GetRotationTo(const Vector3 &direction) // 0x004d1710
{
    Vector3 angles = VectorToAngles(direction);
    Vector3 euler;
    euler.x = angles.x;
    euler.y = angles.y;
    euler.z = angles.z;
    EMatrix rotation = EulerToMatrix(euler);
    EMatrix world = m_tilted ? m_fromTilted * rotation : rotation;
    return EQuat(world);
}

void ECamera::LookAt(const Vector3 &target) // 0x004d1800
{
    m_orientation = GetRotationTo(target - m_position).WithUp(GetUp());
    m_lookOrientation = m_orientation;
}
