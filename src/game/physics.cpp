// EPhysics transform setters; names follow script callers and stay provisional.
#include "engine.h"
#include "classes.h"
#include "geometry.h"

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
    m_baseMask.m_navGroups = (1 << group) | 1;
    m_mask.m_navGroups = m_baseMask.m_navGroups;
    m_navGroup = group;
}

inline EMatrix Combine(const EMatrix &a, const EMatrix &b)
{
    return a * b;
}

// 0x0046f120. With a parent frame, the world matrix is first brought into it.
void EPhysics::SetMatrix(const EMatrix &m, int flags)
{
    if (m_localMatrix) {
        EMatrix local = Combine(m_localMatrix->GetInverse(), m);
        ApplyTransform(local, flags, 0);
        return;
    } else {
        ApplyTransform(m, flags, 0);
    }
}

bool EPhysics::MoveTo(const Vector3 &pos, unsigned short mode, bool flags) // 0x0046ca80
{
    Vector3 place;
    place.z = 0.0f;     // the original clears z first
    place.y = 0.0f;
    place.x = 0.0f;
    if (!FindFreePlace(&place, pos, mode, flags, 0))
        return false;
    ApplyMove(place, true);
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
        Vector3 local = TransformPoint(m_localMatrix->GetInverse(), pos);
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
        EMatrix local = Combine(m_localMatrix->GetInverse(), m);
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
        EMatrix boneWorld = Combine(world, m_bone->GetMatrix());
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
    return TransformPoint(GetWorldMatrix(), bone->GetMatrix().GetTranslation());
}

EMeshEntity *EPhysics::GetMeshEntity() // 0x00466d10
{
    if (m_entity->HasMesh())
        return (EMeshEntity *)m_entity;
    else
        return 0;
}

// Limits the speed that the animation adds along the up axis to 300 units a second.
void EPhysics::LimitFallSpeed() // 0x00467350
{
    float speed = m_animVelocity.Dot(m_up);
    if (speed > 300.0)
        m_animVelocity += m_up * (float)(300.0 - speed);
    m_velocity += m_animVelocity;
}

// Some meshes face the other way.
EMatrix EPhysics::MakeRotation(const Vector3 &right, const Vector3 &forward, const Vector3 &up) // 0x00467090
{
    EMeshEntity *entity = GetMeshEntity();
    EMatrix result = g_identityMatrix;
    if (entity && entity->m_meshBackwards)
        result.SetAxes(-forward, up, right);
    else
        result.SetAxes(forward, up, -right);
    return result;
}

void EPhysics::Face(const Vector3 &forward, const Vector3 &right, const Vector3 &up, bool teleport) // 0x0046f2d0
{
    EMatrix rot = MakeRotation(right, forward, up);
    if (m_localMatrix)
        rot = Combine(m_localMatrix->GetInverse(), rot);
    Vector3 position = GetLocalMatrix().GetTranslation();
    rot.SetTranslation(position);
    ApplyTransform(rot, (teleport ? 8 : 4) | 2, 0);
}

// Not matched yet: the original copies one more local variable, which is never set, before it gets the mesh.
EPhysicsAttachment::EPhysicsAttachment(EPhysics *parent, const EMatrix &matrix, const char *bone) // 0x0046f6b0
    : EMatrix(g_identityMatrix), m_parent(parent), m_bone(0), m_boneNumber(0xffff)
{
    if (bone) {
        EMeshEntity *entity = parent->GetMeshEntity();
        ETriggerA8 *mesh = entity ? entity->GetMesh() : 0;
        if (mesh)
            m_bone = mesh->FindBone(bone);
        if (!m_bone)
            DebugPrintf(m_parent->GetEntity(), mesh ? mesh->GetModel()->GetName() : "None");
        else
            m_boneNumber = m_bone->GetId();
    }
    *(EMatrix *)this = Combine(GetInverse(), matrix);
}

// The mesh was loaded again.
void EPhysicsAttachment::FindBone() // 0x0046fa20
{
    if (m_boneNumber == 0xffff)
        return;
    EMeshEntity *entity = m_parent->GetMeshEntity();
    ETriggerA8 *mesh = entity->m_mesh;
    if (mesh)
        m_bone = mesh->GetBoneByNumber(m_boneNumber);
    else
        m_bone = 0;
}

// Not matched yet: the original has a case for 0 in its jump table and uses less of the stack.
EAABB EPhysics::GetBox(const EMatrix *matrix) // 0x00467520
{
    if (!IsPhysFlagSet(1))
        return EAABB(Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 0.0f));
    if (!matrix)
        matrix = &m_matrix;
    switch (m_collideType) {
    case 1:
    case 2: {
        EAABB box((const ESphere &)m_spheres[0]);
        for (int i = 1; i < m_numSpheres; i++)
            ((EBox &)box).Include((const ESphere &)m_spheres[i]);
        box.min += *(const Vector3 *)matrix->m[3];
        box.max += *(const Vector3 *)matrix->m[3];
        return box;
    }
    case 3: {
        Vector3 center = matrix->TransformPoint(m_spheres[0].m_center);
        EAABB box(ESphere(center, m_spheres[0].m_radius));
        for (int i = 1; i < m_numSpheres; i++) {
            Vector3 other = matrix->TransformPoint(m_spheres[i].m_center);
            ((EBox &)box).Include(ESphere(other, m_spheres[i].m_radius));
        }
        return box;
    }
    case 4:
        return GetMeshEntity()->GetMesh()->GetCollisionBox();
    case 5:
        return GetEntity()->m_splineCollision->GetBox();
    case 0:
        break;
    }
    return EAABB(Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 0.0f));
}

void EPhysics::ResetMask(bool noNavGroups) // 0x0046de70
{
    m_mask.m_all = 0xff;
    m_mask.m_8 = 0;
    m_baseMask = m_mask;
    if (noNavGroups) {
        m_baseMask.m_navGroups = 0;
        m_mask.m_navGroups = 0;
    }
}
