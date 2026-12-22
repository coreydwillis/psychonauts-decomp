// EPhysics transform setters; names follow script callers and stay provisional.
#include "engine.h"
#include "classes.h"

void EPhysics::SetPosition(const Vector3 &pos, bool teleport) // 0x0046f520
{
    EMatrix m = GetLocalMatrix();
    m.m[3][0] = pos.x;
    m.m[3][1] = pos.y;
    m.m[3][2] = pos.z;
    ApplyTransform(m, (teleport ? 8 : 4) | 1, 0);
}

void EPhysics::SetLocalRotation(const EMatrix &rot, bool teleport) // 0x0046f5c0
{
    EMatrix m = GetLocalMatrix();
    m.SetRotationPart(rot);
    ApplyTransform(m, (teleport ? 8 : 4) | 2, 0);
}

// 0x00583850. Group 0 is always included in the mask.
void EPhysics::SetNavGroup(unsigned int group)
{
    m_navMaskBase = (1 << group) | 1;
    m_navMask = m_navMaskBase;
    m_navGroup = group;
}

// 0x0046f120. With a parent frame, the world matrix is first brought into it.
void EPhysics::SetMatrix(const EMatrix &m, int flags)
{
    if (m_localMatrix) {
        EMatrix *parentInverse = &m_localMatrix->GetInverse();
        EMatrix local = *parentInverse * m;
        ApplyTransform(local, flags, 0);
        return;
    } else {
        ApplyTransform(m, flags, 0);
    }
}

bool EPhysics::MoveTo(const Vector3 &pos, unsigned short mode, bool flags) // 0x0046ca80
{
    Vector3 delta;
    delta.z = 0.0f;     // the original clears z first
    delta.y = 0.0f;
    delta.x = 0.0f;
    if (!ComputeMove(&delta, pos, mode, flags, 0))
        return false;
    ApplyMove(delta, true);
    return true;
}

// flag 4: the entity is placed at once instead of moving there
void EPhysics::MoveToPosition(const Vector3 &pos, bool teleport) // 0x004672a0
{
    if (IsPhysFlagSet(4)) {
        if (teleport)
            ApplyMove(pos, true);
    } else {
        m_moveTarget = pos;
        SetMode(0x20000, true);
        if (teleport)
            SetMode(0x40000, true);
    }
}

// Moves to a place in the world, and keeps the rotation.
void EPhysics::ApplyMove(const Vector3 &pos, bool teleport) // 0x0046f1b0
{
    EMatrix m = GetLocalMatrix();
    if (m_localMatrix) {
        EMatrix *parentInverse = &m_localMatrix->GetInverse();
        Vector3 local = parentInverse->TransformPoint(pos);
        m.SetTranslation(local);
    } else {
        m.SetTranslation(pos);
    }
    ApplyTransform(m, (teleport ? 8 : 4) | 1, 0);
}

// Turns as in the world, and keeps the place.
void EPhysics::ApplyRotation(const EMatrix &rot, bool teleport) // 0x0046f400
{
    EMatrix m = rot;
    if (m_localMatrix) {
        EMatrix *parentInverse = &m_localMatrix->GetInverse();
        EMatrix local = *parentInverse * m;
        m = local;
    }
    Vector3 pos = GetLocalMatrix().GetTranslation();
    m.SetTranslation(pos);
    ApplyTransform(m, (teleport ? 8 : 4) | 2, 0);
}

// From the world to the parent, or to one of its bones.
EMatrix EPhysicsAttachment::GetInverse() // 0x0046f860
{
    if (!m_bone) {
        return m_parent->GetMatrix().RigidInverse();
    } else {
        EMeshEntity *entity = (EMeshEntity *)m_parent->GetEntity();
        EMatrix world(EMatrix::IDENTITY);
        entity->GetMatrix(&world);
        EMatrix *bone = &m_bone->GetMatrix();
        EMatrix boneWorld = world * *bone;
        return boneWorld.Inverse();
    }
}

EMatrix EBone::GetMatrix() const // 0x00492b70
{
    EMatrix m = m_matrix;
    m.GetTranslation() *= m_skeleton->m_scale;
    return m;
}

Vector3 ETriggerA8::GetBonePosition(EBone *bone) // 0x00438d80
{
    if (!bone)
        return g_zeroVector;
    EMatrix *boneMatrix = &bone->GetMatrix();
    EMatrix *world = &(EMatrix &)GetWorldMatrix();
    return world->TransformPoint(boneMatrix->GetTranslation());
}
