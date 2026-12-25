// EPhysics transform setters; names follow script callers and stay provisional.
#include "engine.h"
#include "classes.h"
#include "geometry.h"
#include "scene.h"
#include "tri_cache.h"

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
    m_prevNavInfo.m_mask = (1 << group) | 1;
    m_navInfo.m_mask = m_prevNavInfo.m_mask;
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

void SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...);

struct ETouchNode {
    EEntity *m_entity;              // 0x00
    Vector3 m_normal;               // 0x04
    ETouchNode *m_next;             // 0x10
};

void EPhysics::Update() // 0x00466ae0
{
    unsigned int removed = 0;
    for (unsigned int i = 0; i < m_numTouching; i++) {
        if (m_touching[i].m_entity->IsDeleted()) {
            m_touching[i].m_entity = 0;
            removed++;
        }
    }
    if (removed) {
        for (unsigned int k = 0, j = 0; k < m_numTouching; k++) {
            if (m_touching[k].m_entity) {
                m_touching[j] = m_touching[k];
                j++;
            }
        }
        m_numTouching -= removed;
    }
    if (m_ignoreEntity && m_ignoreEntity->IsDeleted())
        m_ignoreEntity = 0;
    if (m_a0 && m_a0->IsDeleted())
        m_a0 = 0;
}

void EPhysics::End_ProcessTouch() // 0x00469110
{
    EScriptObject *pScript = GetEntity()->GetScriptObject();
    unsigned int numRemoved = 0;
    for (unsigned int i = 0; i < m_numTouching; i++) {
        ETouchNode *node = m_pendingTouches;
        for (node = m_pendingTouches; node; node = node->m_next) {
            if (m_touching[i].m_entity == node->m_entity)
                break;
        }
        if (node) {
            m_touching[i] = *(Touch *)node;
            node->m_entity = 0;
        } else {
            if (pScript)
                SendScriptMessage(pScript, "NewMoveCollideExit", m_touching[i].m_entity->GetScriptObject(), 0, 0);
            m_touching[i].m_entity = 0;
            numRemoved++;
        }
    }
    if (numRemoved) {
        for (unsigned int k = 0, j = 0; k < m_numTouching; k++) {
            if (m_touching[k].m_entity) {
                m_touching[j] = m_touching[k];
                j++;
            }
        }
        m_numTouching -= numRemoved;
        if (!m_numTouching)
            SetMode(0x100000, false);
    }
    for (ETouchNode *cur = m_pendingTouches; cur; cur = cur->m_next) {
        if (!cur->m_entity)
            continue;
        if (m_numTouching >= 2)
            break;
        if (!m_numTouching)
            SetMode(0x100000, true);
        m_touching[m_numTouching] = *(Touch *)cur;
        m_numTouching++;
        Vector3 *normal = &cur->m_normal;
        if (pScript)
            SendScriptMessage(pScript, "NewMoveCollide", cur->m_entity->GetScriptObject(), 0, "fff", normal->x, normal->y, normal->z);
    }
    m_pendingTouches = 0;
}

extern int g_physicsUpdatesBlocked;         // 0x00786ac0, EPhysics::sm_bDeferCollisionUpdate

struct EBoxSphereLocal {
    Vector3 m_center;
    float m_radius;

    EBoxSphereLocal(const EAABB &box)
        : m_center(box.GetCenter())
    {
        Vector3 unit(1.0f, 1.0f, 1.0f);
        Vector3 ext = box.GetExtent();
        m_radius = ext.Dot(unit) / 3.0;
    }
};

void EPhysics::UpdateCollision() // 0x0046b410
{
    EEntity *pEnt = m_entity;
    ETriggerA8 *pMesh = pEnt->HasMesh() ? ((EMeshEntity *)m_entity)->GetMesh() : 0;
    g_physicsUpdatesBlocked++;
    if (!pMesh) {
        g_physicsUpdatesBlocked--;
        return;
    } else if (pEnt->m_splineCollision) {
        if (pEnt->m_sceneIndex != 0xffff) {
            pEnt->GetDomain()->m_scene->Remove(pEnt);
            m_collideType = 5;
            pEnt->GetDomain()->m_scene->Add(pEnt);
        } else {
            m_collideType = 5;
        }
    } else if (pMesh->HasJoints()) {
        EBoxSphereLocal sphere(pMesh->m_box);
        SetCollideSpheres((const ECollideSphere *)&sphere, 1);
        SetMode(1, true);
    } else if (pMesh->HasCollideGeometry()) {
        m_collideType = 4;
        SetMode(1, true);
    } else {
        m_collideType = 0;
        SetMode(1, false);
        SetMode(2, false);
    }
    g_physicsUpdatesBlocked--;
    UpdateMode1();
}

void EPhysics::ProcessFrame(float secs) // 0x00467f70
{
    if (m_triCache)
        m_triCache->Unused40f550();
    if (m_collideType == 2 || m_collideType == 3) {
        bool rotated = false;
        if (m_up.y < (double)0.999f)
            rotated = true;
        if (!rotated) {
            for (int i = 0; i < m_numSpheres; i++) {
                if (m_spheres[i].m_center.x != 0.0 || m_spheres[i].m_center.z != 0.0) {
                    rotated = true;
                    break;
                }
            }
        }
        m_collideType = rotated ? 3 : 2;
    }
    m_10c = Max(0.0f, m_10c - secs);
    if (m_ignoreTime >= 0.0) {
        m_ignoreTime = Max(0.0f, m_ignoreTime - secs);
        if (m_ignoreTime == 0.0)
            m_ignoreEntity = 0;
    }
}

extern float *g_gravity;                    // 0x0077ecfc
extern float *g_friction;                   // 0x0077ed00

unsigned int EPhysics::Move(EMatrix &matrix, float secs) // 0x00468100
{
    if (IsPhysFlagSet(0x40))
        return Move_Animation(matrix, secs, true, false);
    unsigned int flags = 0;
    if (GetRelVelocity() != Vector3(0.0f, 0.0f, 0.0f)) {
        matrix.GetTranslation() += GetRelVelocity() * secs;
        flags |= 1;
    }
    m_flags.Clear(1);
    if (IsPhysFlagSet(0x20000)) {
        flags |= Move_External(matrix, secs);
    } else if (GetStateFlag(0)) {
        flags |= Move_GenericGround(matrix, secs);
    } else {
        flags |= Move_GenericAir(matrix, secs);
    }
    return flags;
}

unsigned int EPhysics::Move_GenericAir(EMatrix &matrix, float secs) // 0x004682e0
{
    unsigned int flags = 4;
    if (m_splineDelta != Vector3(0.0f, 0.0f, 0.0f)) {
        matrix.GetTranslation() += m_splineDelta;
        m_splineDelta.Set(0.0f, 0.0f, 0.0f);
        flags |= 1;
    }
    if (IsPhysFlagSet(8)) {
        m_velocity += (m_gravityDir * (*g_gravity)) * secs;
    }
    return flags;
}

unsigned int EPhysics::Move_External(EMatrix &matrix, float secs) // 0x00468610
{
    matrix.SetTranslation(m_moveTarget);
    return 5;
}

unsigned int EPhysics::Move_GenericGround(EMatrix &matrix, float secs) // 0x00468660
{
    unsigned int flags = Move_Animation(matrix, secs, true, false);
    if (IsPhysFlagSet(8) && !GetStateFlag(0x15)) {
        m_velocity += (float)(*g_gravity * 4.0 * secs) * m_gravityDir;
    } else {
        Vector3 dir = m_velocity;
        float len = dir.Normalize();
        m_velocity -= dir * Min((*g_friction) * secs, len);
    }
    return flags;
}

EMeshEntity *EPhysics::GetOwnerME() const // 0x00466d10
{
    if (m_entity->HasMesh())
        return (EMeshEntity *)m_entity;
    else
        return 0;
}

void EPhysics::Shutdown() // 0x00467320
{
    m_a0 = 0;
    DetachFromParent();
    DetachChildren();
}

void EPhysics::AddEffectiveAnimationVelocity() // 0x00467350
{
    float upDot = m_animVelocity.Dot(m_up);
    if (upDot > 300.0)
        m_animVelocity += m_up * (float)(300.0 - upDot);
    m_velocity += m_animVelocity;
}

void EPhysics::SendMessage_BiDir(EEntity *other, const char *msg, const Vector3 *normal) // 0x004673d0
{
    SendMessage_BiDir(other, msg, msg, normal);
}

bool EPhysics::IsAttachedToJoint() const // 0x00467910
{
    return m_localMatrix && m_localMatrix->m_bone;
}

inline Vector3 BlendAnimVel(const Vector3 &a, const Vector3 &b, float t)
{
    return a * (1.0f - t) + b * t;
}

void EPhysics::SaveRelAnimVel(const Vector3 &vel) // 0x00468400
{
    m_animVelocity = BlendAnimVel(vel, m_animVelocity, 0.3f);
}

unsigned int EPhysics::Move_Animation(EMatrix &matrix, float secs, bool saveVel, bool keepRelVel) // 0x00468470
{
    unsigned int flags;
    if (m_splineDelta != Vector3(0.0f, 0.0f, 0.0f)) {
        matrix.GetTranslation() += m_splineDelta;
        flags = 5;
    } else {
        flags = 0;
    }
    if (saveVel) {
        SaveRelAnimVel(m_splineDelta * (1.0f / secs));
    } else {
        m_animVelocity = Vector3(0.0f, 0.0f, 0.0f);
    }
    m_splineDelta.Set(0.0f, 0.0f, 0.0f);
    if (!keepRelVel) {
        m_velocity = Vector3(0.0f, 0.0f, 0.0f);
    }
    if (m_a4_3) {
        AddEffectiveAnimationVelocity();
        m_animVelocity = Vector3(0.0f, 0.0f, 0.0f);
        m_a4_3 = 0;
    }
    return flags;
}

void EPhysics::Collide(const EMatrix &from, EMatrix &to, bool flag) // 0x00468790
{
    if (IsPhysFlagSet(0x80000))
        return;
    SetMode(0x80000, true);
    m_a4_2 = 0;
    if (Collide_Internal(from, to, flag)) {
        m_a4_2 = 1;
        m_flags.Set(0x17);
    }
    if (m_10c > 0.0)
        Collide_UnsetAttachFlags();
    if (IsPhysFlagSet(0x40000))
        SetPosition(m_moveTarget, true);
    SetMode(0x80000, false);
}

void EPhysics::Collide_UnsetFlags() // 0x0046a320
{
    m_flags.Clear(0);
    m_flags.Clear(0x15);
    m_flags.Clear(0x17);
    m_flags.Clear(0x24);
    m_flags.Clear(0xb);
    m_flags.Clear(3);
    m_flags.Clear(0x13);
    m_flags.Clear(0x28);
    m_flags.Clear(0x29);
    m_flags.Clear(0x2a);
    m_flags.Clear(0x2b);
    m_flags.Clear(0x2f);
    m_flags.Clear(0x30);
    m_flags.Clear(0x3b);
    Collide_UnsetAttachFlags();
}

void EPhysics::Collide_UnsetAttachFlags() // 0x0046a730
{
    m_flags.Clear(0xa);
    m_flags.Clear(0x1b);
    m_flags.Clear(0x11);
    m_flags.Clear(0x1d);
    m_flags.Clear(2);
    m_flags.Clear(0x2c);
    m_flags.Clear(0x31);
    m_a0 = 0;
}

void EPhysics::SendMessage_BiDir(EEntity *other, const char *msg1, const char *msg2, const Vector3 *normal) // 0x00467400
{
    EScriptObject *self = m_entity->GetScriptObject();
    EScriptObject *target = other ? other->GetScriptObject() : 0;
    if (!normal) {
        if (self)
            SendScriptMessage(self, msg1, target, 0, 0);
        if (target)
            SendScriptMessage(target, msg2, self, 0, 0);
    } else {
        const Vector3 *n = normal;
        if (self)
            SendScriptMessage(self, msg1, target, 0, "fff", n->x, n->y, n->z);
        if (target)
            SendScriptMessage(target, msg2, self, 0, "fff", -n->x, -n->y, -n->z);
    }
}

bool EPhysics::CanPush(EPhysics *other) // 0x0046d430
{
    if (other->GetParent())
        return false;
    if (!m_pushPriority || !other->m_pushPriority)
        return false;
    if (m_pushPriority <= (other->m_pushPriority & ~1))
        return false;
    if (!other->IsPhysFlagSet(2))
        return false;
    return true;
}

void EPhysics::onPushed(EPhysics *pusher, const Vector3 &dir, float dist) // 0x0046d4d0
{
    float dt = g_game->m_frameSecs;
    float maxDist = m_pushSpeed * dt;
    dist = Min(dist, maxDist);
    EMatrix from = m_matrix;
    EMatrix to = from;
    to.GetTranslation() += dir * dist;
    EEntity *self = m_entity;
    EScriptObject *script = self->GetScriptObject();
    if (script) {
        EEntity *pusherEnt = pusher->m_entity;
        SendScriptMessage(script, "Pushed", 0, 1, "E", pusherEnt);
    }
    Collide(from, to, true);
}

const Vector3 &EPhysics::GetUltimateGravityDir() // 0x0046d610
{
    EPhysics *p = this;
    while (p->GetParent())
        p = p->GetParent();
    return p->m_gravityDir;
}

void EPhysics::ResetNavInfo(bool resetMask) // 0x0046de70
{
    m_navInfo.m_zone = 0xff;
    m_navInfo.m_cell = 0;
    m_prevNavInfo = m_navInfo;
    if (resetMask) {
        m_prevNavInfo.m_mask = 0;
        m_navInfo.m_mask = 0;
    }
}

bool EPhysics::SRT_MoveAttachments(const EMatrix &m, unsigned int flags, bool flag) // 0x0046ea80
{
    bool ok = true;
    flags |= 1;
    for (EPhysics *child = m_firstChild; child; child = child->m_nextSibling) {
        if ((flags & 3) != 3 && child->IsAttachedToJoint())
            flags |= 3;
        child->ApplyTransform(child->GetLocalMatrix(), flags, 0);
    }
    return ok;
}

void EPhysics::onMeshChange() // 0x0046f650
{
    UpdateCollision();
    for (EPhysics *child = m_firstChild; child; child = child->m_nextSibling)
        child->m_localMatrix->UpdateBone();
    SetMatrix(m_matrix, 0xb);
}

void EPhysicsAttachment::UpdateBone() // 0x0046fa20
{
    if (m_boneIndex == 0xffff)
        return;
    EMeshEntity *owner = m_parent->GetOwnerME();
    ETriggerA8 *mesh = owner->GetMesh();
    if (mesh)
        m_bone = mesh->GetBoneByNumber(m_boneIndex);
    else
        m_bone = 0;
}

EPhysics::~EPhysics() // 0x00466750
{
    SetMode(8, false);
    if (m_triCache)
        delete m_triCache;
}

inline Vector3 TransformVec(const EMatrix &m, const Vector3 &v)
{
    return m.TransformVector(v);
}

void EPhysics::MoveByDelta(const Vector3 &delta, int unknown) // 0x004671b0
{
    if (((ESkelAnimInstance *)unknown)->m_48_7 && !((ESkelAnimInstance *)unknown)->m_looping && ((ESkelAnimInstance *)unknown)->IsDone()) {
        m_a4_3 = 1;
        ((ESkelAnimInstance *)unknown)->m_48_7 = 0;
    }
    if (m_localMatrix) {
        m_splineDelta += TransformVec(m_localMatrix->GetInverse(), delta);
    } else {
        m_splineDelta += delta;
    }
}

bool EPhysics::SafeSetNumCollideSpheres(int count) // 0x0046b5e0
{
    int prevCount = m_numSpheres;
    m_numSpheres = count;
    if (count <= prevCount)
        return true;
    float depth;
    if (PointCheck(m_matrix, 0, &depth)) {
        if (depth < -10.0)
            goto fail;
        Vector3 place;
        place.Zero();
        Vector3 pos = m_matrix.GetTranslation();
        if (!FindFreePlace(&place, pos, 3, true, 0))
            goto fail;
        ApplyMove(place, true);
    }
    return true;
fail:
    m_numSpheres = prevCount;
    return false;
}

void EPhysics::SetAbsRotation(const Vector3 &fwd, const Vector3 &up, const Vector3 &right, bool teleport) // 0x0046f2d0
{
    EMatrix m = MakeRotation(up, fwd, right);
    if (m_localMatrix) {
        EMatrix local = Combine(m_localMatrix->GetInverse(), m);
        m = local;
    }
    Vector3 pos = GetLocalMatrix().GetTranslation();
    m.SetTranslation(pos);
    ApplyTransform(m, (teleport ? 8 : 4) | 2, 0);
}
