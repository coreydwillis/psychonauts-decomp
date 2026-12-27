// EPhysics transform setters; names follow script callers and stay provisional.
#include "engine.h"
#include "classes.h"
#include "geometry.h"
#include "scene.h"
#include "tri_cache.h"

void EPhysics::SetRelPosition(const EVec3 &pos, bool teleport) // 0x0046f520
{
    EMat4 m = GetLocalMatrix();
    m.m[3][0] = pos.x;
    m.m[3][1] = pos.y;
    m.m[3][2] = pos.z;
    SetRelTrans(m, (teleport ? 8 : 4) | 1, 0);
}

void EPhysics::SetRelRotation(const EMat4 &rot, bool teleport) // 0x0046f5c0
{
    EMat4 m = GetLocalMatrix();
    m.SetRotationPart(rot);
    SetRelTrans(m, (teleport ? 8 : 4) | 2, 0);
}

// 0x00583850. Group 0 is always included in the mask.
void EPhysics::SetNavGroup(unsigned int group)
{
    m_prevNavInfo.m_mask = (1 << group) | 1;
    m_navInfo.m_mask = m_prevNavInfo.m_mask;
    m_navGroup = group;
}

inline EMat4 Combine(const EMat4 &a, const EMat4 &b)
{
    return a * b;
}

// 0x0046f120. With a parent frame, the world matrix is first brought into it.
void EPhysics::SetAbsTrans(const EMat4 &m, int flags)
{
    if (m_localMatrix) {
        EMat4 local = Combine(m_localMatrix->GetInverse(), m);
        SetRelTrans(local, flags, 0);
        return;
    } else {
        SetRelTrans(m, flags, 0);
    }
}

bool EPhysics::SafeSetAbsPosition(const EVec3 &pos, unsigned short mode, bool flags) // 0x0046ca80
{
    EVec3 place;
    place.z = 0.0f;     // the original clears z first
    place.y = 0.0f;
    place.x = 0.0f;
    if (!FindSafePosition(&place, pos, mode, flags, 0))
        return false;
    ApplyMove(place, true);
    return true;
}

// flag 4: the entity is placed at once instead of moving there
void EPhysics::MoveToPosition(const EVec3 &pos, bool teleport) // 0x004672a0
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
void EPhysics::ApplyMove(const EVec3 &pos, bool teleport) // 0x0046f1b0
{
    EMat4 m = GetLocalMatrix();
    if (m_localMatrix) {
        EVec3 local = TransformPoint(m_localMatrix->GetInverse(), pos);
        m.SetTranslation(local);
    } else {
        m.SetTranslation(pos);
    }
    SetRelTrans(m, (teleport ? 8 : 4) | 1, 0);
}

// Turns as in the world, and keeps the place.
void EPhysics::SetAbsRotation(const EMat4 &rot, bool teleport) // 0x0046f400
{
    EMat4 m = rot;
    if (m_localMatrix) {
        EMat4 local = Combine(m_localMatrix->GetInverse(), m);
        m = local;
    }
    EVec3 pos = GetLocalMatrix().GetTranslation();
    m.SetTranslation(pos);
    SetRelTrans(m, (teleport ? 8 : 4) | 2, 0);
}

// From the world to the parent, or to one of its bones.
EMat4 AttachInfo::GetInverse() // 0x0046f860
{
    if (!m_bone) {
        return m_parent->GetMatrix().RigidInverse();
    } else {
        EMeshEntity *entity = (EMeshEntity *)m_parent->GetEntity();
        EMat4 world(EMat4::IDENTITY);
        entity->GetMeshTrans(&world);
        EMat4 boneWorld = Combine(world, m_bone->GetMatrix());
        return boneWorld.Inverse();
    }
}

EMat4 EBone::GetMatrix() const // 0x00492b70
{
    EMat4 m = m_matrix;
    m.GetTranslation() *= m_skeleton->m_scale;
    return m;
}

EVec3 EMesh::GetBonePosition(EBone *bone) // 0x00438d80
{
    if (!bone)
        return g_zeroVector;
    return TransformPoint(GetInclusiveTrans(), bone->GetMatrix().GetTranslation());
}

void SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...);

struct ETouchNode {
    EEntity *m_entity;              // 0x00
    EVec3 m_normal;               // 0x04
    ETouchNode *m_next;             // 0x10
};

void EPhysics::CleanupReferences() // 0x00466ae0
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
        EVec3 *normal = &cur->m_normal;
        if (pScript)
            SendScriptMessage(pScript, "NewMoveCollide", cur->m_entity->GetScriptObject(), 0, "fff", normal->x, normal->y, normal->z);
    }
    m_pendingTouches = 0;
}

extern int g_physicsUpdatesBlocked;         // 0x00786ac0, EPhysics::sm_bDeferCollisionUpdate

struct EBoxSphereLocal {
    EVec3 m_center;
    float m_radius;

    EBoxSphereLocal(const EAABB &box)
        : m_center(box.GetCenter())
    {
        EVec3 unit(1.0f, 1.0f, 1.0f);
        EVec3 ext = box.GetExtent();
        m_radius = ext.Dot(unit) / 3.0;
    }
};

void EPhysics::SetupDefaultCollision() // 0x0046b410
{
    EEntity *pEnt = m_entity;
    EMesh *pMesh = pEnt->IsMeshEntity() ? ((EMeshEntity *)m_entity)->GetMesh() : 0;
    g_physicsUpdatesBlocked++;
    if (!pMesh) {
        g_physicsUpdatesBlocked--;
        return;
    } else if (pEnt->m_splineCollision) {
        if (pEnt->m_sceneIndex != 0xffff) {
            pEnt->GetDomain()->m_scene->Unregister(pEnt);
            m_collideType = 5;
            pEnt->GetDomain()->m_scene->Register(pEnt);
        } else {
            m_collideType = 5;
        }
    } else if (pMesh->HasJoints()) {
        EBoxSphereLocal sphere(pMesh->m_box);
        SetCollision((const ECollideSphere *)&sphere, 1);
        SetMode(1, true);
    } else if (pMesh->HasCollision()) {
        m_collideType = 4;
        SetMode(1, true);
    } else {
        m_collideType = 0;
        SetMode(1, false);
        SetMode(2, false);
    }
    g_physicsUpdatesBlocked--;
    UpdateCollision();
}

void EPhysics::Begin(float secs) // 0x00467f70
{
    if (m_triCache)
        m_triCache->AutoTune();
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

unsigned int EPhysics::Move(EMat4 &matrix, float secs) // 0x00468100
{
    if (IsPhysFlagSet(0x40))
        return Move_Animation(matrix, secs, true, false);
    unsigned int flags = 0;
    if (GetRelVelocity() != EVec3(0.0f, 0.0f, 0.0f)) {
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

unsigned int EPhysics::Move_GenericAir(EMat4 &matrix, float secs) // 0x004682e0
{
    unsigned int flags = 4;
    if (m_splineDelta != EVec3(0.0f, 0.0f, 0.0f)) {
        matrix.GetTranslation() += m_splineDelta;
        m_splineDelta.Set(0.0f, 0.0f, 0.0f);
        flags |= 1;
    }
    if (IsPhysFlagSet(8)) {
        m_velocity += (m_gravityDir * (*g_gravity)) * secs;
    }
    return flags;
}

unsigned int EPhysics::Move_External(EMat4 &matrix, float secs) // 0x00468610
{
    matrix.SetTranslation(m_moveTarget);
    return 5;
}

unsigned int EPhysics::Move_GenericGround(EMat4 &matrix, float secs) // 0x00468660
{
    unsigned int flags = Move_Animation(matrix, secs, true, false);
    if (IsPhysFlagSet(8) && !GetStateFlag(0x15)) {
        m_velocity += (float)(*g_gravity * 4.0 * secs) * m_gravityDir;
    } else {
        EVec3 dir = m_velocity;
        float len = dir.Normalize();
        m_velocity -= dir * Min((*g_friction) * secs, len);
    }
    return flags;
}

EMeshEntity *EPhysics::GetOwnerME() const // 0x00466d10
{
    if (m_entity->IsMeshEntity())
        return (EMeshEntity *)m_entity;
    else
        return 0;
}

void EPhysics::Shutdown() // 0x00467320
{
    m_a0 = 0;
    DetachFromParent();
    DetachAllChildren();
}

void EPhysics::AddEffectiveAnimationVelocity() // 0x00467350
{
    float upDot = m_animVelocity.Dot(m_up);
    if (upDot > 300.0)
        m_animVelocity += m_up * (float)(300.0 - upDot);
    m_velocity += m_animVelocity;
}

void EPhysics::SendMessage_BiDir(EEntity *other, const char *msg, const EVec3 *normal) // 0x004673d0
{
    SendMessage_BiDir(other, msg, msg, normal);
}

bool EPhysics::IsAttachedToJoint() const // 0x00467910
{
    return m_localMatrix && m_localMatrix->m_bone;
}

inline EVec3 BlendAnimVel(const EVec3 &a, const EVec3 &b, float t)
{
    return a * (1.0f - t) + b * t;
}

void EPhysics::SaveRelAnimVel(const EVec3 &vel) // 0x00468400
{
    m_animVelocity = BlendAnimVel(vel, m_animVelocity, 0.3f);
}

unsigned int EPhysics::Move_Animation(EMat4 &matrix, float secs, bool saveVel, bool keepRelVel) // 0x00468470
{
    unsigned int flags;
    if (m_splineDelta != EVec3(0.0f, 0.0f, 0.0f)) {
        matrix.GetTranslation() += m_splineDelta;
        flags = 5;
    } else {
        flags = 0;
    }
    if (saveVel) {
        SaveRelAnimVel(m_splineDelta * (1.0f / secs));
    } else {
        m_animVelocity = EVec3(0.0f, 0.0f, 0.0f);
    }
    m_splineDelta.Set(0.0f, 0.0f, 0.0f);
    if (!keepRelVel) {
        m_velocity = EVec3(0.0f, 0.0f, 0.0f);
    }
    if (m_a4_3) {
        AddEffectiveAnimationVelocity();
        m_animVelocity = EVec3(0.0f, 0.0f, 0.0f);
        m_a4_3 = 0;
    }
    return flags;
}

void EPhysics::Collide(const EMat4 &from, EMat4 &to, bool flag) // 0x00468790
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
        SetRelPosition(m_moveTarget, true);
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

void EPhysics::SendMessage_BiDir(EEntity *other, const char *msg1, const char *msg2, const EVec3 *normal) // 0x00467400
{
    EScriptObject *self = m_entity->GetScriptObject();
    EScriptObject *target = other ? other->GetScriptObject() : 0;
    if (!normal) {
        if (self)
            SendScriptMessage(self, msg1, target, 0, 0);
        if (target)
            SendScriptMessage(target, msg2, self, 0, 0);
    } else {
        const EVec3 *n = normal;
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

void EPhysics::onPushed(EPhysics *pusher, const EVec3 &dir, float dist) // 0x0046d4d0
{
    float dt = g_game->m_frameSecs;
    float maxDist = m_pushSpeed * dt;
    dist = Min(dist, maxDist);
    EMat4 from = m_matrix;
    EMat4 to = from;
    to.GetTranslation() += dir * dist;
    EEntity *self = m_entity;
    EScriptObject *script = self->GetScriptObject();
    if (script) {
        EEntity *pusherEnt = pusher->m_entity;
        SendScriptMessage(script, "Pushed", 0, 1, "E", pusherEnt);
    }
    Collide(from, to, true);
}

const EVec3 &EPhysics::GetUltimateGravityDir() // 0x0046d610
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

bool EPhysics::SRT_MoveAttachments(const EMat4 &m, unsigned int flags, bool flag) // 0x0046ea80
{
    bool ok = true;
    flags |= 1;
    for (EPhysics *child = m_firstChild; child; child = child->m_nextSibling) {
        if ((flags & 3) != 3 && child->IsAttachedToJoint())
            flags |= 3;
        child->SetRelTrans(child->GetLocalMatrix(), flags, 0);
    }
    return ok;
}

void EPhysics::onMeshChange() // 0x0046f650
{
    SetupDefaultCollision();
    for (EPhysics *child = m_firstChild; child; child = child->m_nextSibling)
        child->m_localMatrix->UpdatePointers();
    SetAbsTrans(m_matrix, 0xb);
}

void AttachInfo::UpdatePointers() // 0x0046fa20
{
    if (m_boneIndex == 0xffff)
        return;
    EMeshEntity *owner = m_parent->GetOwnerME();
    EMesh *mesh = owner->GetMesh();
    if (mesh)
        m_bone = mesh->GetJointFromID(m_boneIndex);
    else
        m_bone = 0;
}

EPhysics::~EPhysics() // 0x00466750
{
    SetMode(8, false);
    if (m_triCache)
        delete m_triCache;
}

inline EVec3 TransformVec(const EMat4 &m, const EVec3 &v)
{
    return m.TransformVector(v);
}

void EPhysics::ApplyAnimTranslation(const EVec3 &delta, int unknown) // 0x004671b0
{
    if (((ESkelAnim_4954c0 *)unknown)->m_48_7 && !((ESkelAnim_4954c0 *)unknown)->m_looping && ((ESkelAnim_4954c0 *)unknown)->IsDone()) {
        m_a4_3 = 1;
        ((ESkelAnim_4954c0 *)unknown)->m_48_7 = 0;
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
        EVec3 place;
        place.Zero();
        EVec3 pos = m_matrix.GetTranslation();
        if (!FindSafePosition(&place, pos, 3, true, 0))
            goto fail;
        ApplyMove(place, true);
    }
    return true;
fail:
    m_numSpheres = prevCount;
    return false;
}

void EPhysics::SetAbsRotation(const EVec3 &fwd, const EVec3 &up, const EVec3 &right, bool teleport) // 0x0046f2d0
{
    EMat4 m = FromFRU(up, fwd, right);
    if (m_localMatrix) {
        EMat4 local = Combine(m_localMatrix->GetInverse(), m);
        m = local;
    }
    EVec3 pos = GetLocalMatrix().GetTranslation();
    m.SetTranslation(pos);
    SetRelTrans(m, (teleport ? 8 : 4) | 2, 0);
}

#ifdef _M_IX86
struct ENavLink_462b50 {
    char pad0[0x10];
    void *m_10;
};

struct ENavMesh_462b50 {
    bool DisconnectNavLink(ENavLink_462b50 *link); // 0x00462b50
    bool ConnectNavLinks(ENavLink_462b50 *a, ENavLink_462b50 *b, bool bidir); // 0x00462b00
};

bool ENavMesh_462b50::DisconnectNavLink(ENavLink_462b50 *link) // 0x00462b50
{
    if (link->m_10) {
        link->m_10 = 0;
        return true;
    }
    return false;
}

bool ENavMesh_462b50::ConnectNavLinks(ENavLink_462b50 *a, ENavLink_462b50 *b, bool bidir) // 0x00462b00
{
    if (a->m_10 || (bidir && b->m_10))
        return false;
    a->m_10 = b;
    if (bidir)
        b->m_10 = a;
    return true;
}

struct EDebugHooks_4eb230 {
    char pad0[4];
    int m_mode;
    void CycleCollisionDisplay(); // 0x004eb230
};

void EDebugHooks_4eb230::CycleCollisionDisplay() // 0x004eb230
{
    m_mode = (m_mode + 1) % 4;
}

struct EPhysicsAttach_421dd0 {
    void Attach(EPhysicsAttach_421dd0 *other, int a, int b); // 0x00466de0
};

struct EEntity_421dd0 {
    char pad0[0x10];
    EPhysicsAttach_421dd0 *m_physics;
    void AttachToParent(EEntity_421dd0 *other, int a, int b); // 0x00421dd0
};

void EEntity_421dd0::AttachToParent(EEntity_421dd0 *other, int a, int b) // 0x00421dd0
{
    m_physics->Attach(other->m_physics, a, b);
}

struct ENavCell_45c8a0 {
    char pad0[0x80];
    void Render(int b); // 0x0045c8d0
};

struct ENavMesh_45c8a0 {
    char pad0[0x54];
    ENavCell_45c8a0 *m_cells;
    void RenderReachable(int idx, int b); // 0x0045c8a0
};

void ENavMesh_45c8a0::RenderReachable(int idx, int b) // 0x0045c8a0
{
    ENavCell_45c8a0 *cell = &m_cells[idx];
    cell->Render(b);
}

struct EEntitySub1d4 {
    void Update(float dt); // 0x0048e3e0
};

struct EMesh_43a0e0 {
    char pad0[0x1d4];
    EEntitySub1d4 *m_1d4;
    void updateBlendAnim(float dt); // 0x0043a0e0
};

void EMesh_43a0e0::updateBlendAnim(float dt) // 0x0043a0e0
{
    if (m_1d4)
        m_1d4->Update(dt);
}

struct ESplineSub98 {
    char pad0[8];
    float m_length;
    void SetSubdiv(int a); // 0x006a2d60
};

struct ESplineController_5e2300 {
    char pad0[0x98];
    ESplineSub98 *m_98;
    void createUniformPath(int a); // 0x005e2300
    void setSplineTraversalPosition(float pct); // 0x005e5020
    void setSplineTraversalPositionInMeters(float meters); // 0x005e5140
};

void ESplineController_5e2300::createUniformPath(int a) // 0x005e2300
{
    if (!m_98)
        return;
    m_98->SetSubdiv(a);
}

void ESplineController_5e2300::setSplineTraversalPositionInMeters(float meters) // 0x005e5140
{
    if (m_98) {
        float len = m_98->m_length;
        if (len != 0.0) {
            float pct = (float)(meters * 100.0 / len);
            setSplineTraversalPosition(pct);
        }
    }
}

struct EBallTrailEntity_5e8920 {
    char pad0[0x110];
    void *m_110;
    void SetOwner(void *p); // 0x005e8920
};

void EBallTrailEntity_5e8920::SetOwner(void *p) // 0x005e8920
{
    m_110 = p;
}

struct EKnapsackTarget_49a480 {
    char pad0[0xa8];
    void *m_a8;
};

struct ESkeleton_49a480 {
    char pad0[0x20];
    EKnapsackTarget_49a480 *m_20;
    bool Constrain(EKnapsackTarget_49a480 *e); // 0x0049a480
};

bool ESkeleton_49a480::Constrain(EKnapsackTarget_49a480 *e) // 0x0049a480
{
    if (m_20)
        return false;
    void *p = e->m_a8;
    if (!p)
        return false;
    m_20 = e;
    return true;
}

struct EContextList_4637a0 {
    void Clear(); // 0x006a5090
};

struct ENavMesh_4637a0 {
    char pad0[0x4c];
    TArray<ENavMesh_4637a0> m_children; // 0x4c
    char pad58[0x10];
    EContextList_4637a0 m_list; // 0x68
    char pad69[0x80 - 0x69];
    void ClearObstacles(); // 0x004637a0
};

void ENavMesh_4637a0::ClearObstacles() // 0x004637a0
{
    m_list.Clear();
    for (unsigned int i = 0; i < m_children.GetCount(); i++) {
        ENavMesh_4637a0 *c = &m_children[i];
        c->ClearObstacles();
    }
}

struct EDebugHooks {
    char pad0[0xc4];
    unsigned int m_c4;
    unsigned int m_c8;
    unsigned int m_cc;
    void CycleHighlightedSurface2(); // 0x004eb410
    void CycleHighlightedSurface(int dir); // 0x004eb380
};

extern unsigned int NextSurfMask_4f2380(unsigned int mask); // 0x004f2380

void EDebugHooks::CycleHighlightedSurface2() // 0x004eb410
{
    if (m_c4 & 0xf0000000)
        m_cc = (m_cc + 1) & 0xf;
    else if (m_c4 & 0x0f000000)
        m_c8 = (m_c8 + 1) & 0xf;
}

void EDebugHooks::CycleHighlightedSurface(int dir) // 0x004eb380
{
    if (dir >= 0) {
        m_c4 = NextSurfMask_4f2380(m_c4);
    } else {
        unsigned int a = m_c4;
        for (int i = 0; i < 32; i++) {
            unsigned int z = NextSurfMask_4f2380(m_c4);
            if (z == a)
                break;
            m_c4 = z;
        }
    }
}

struct ENavList_462bf0 {
    void *FindFromBack(void *item, int idx); // 0x006a5670
    void RemoveNode(void *node); // 0x006a55b0
};

struct ENavCell_462bf0 {
    char pad0[0x68];
    ENavList_462bf0 m_list;
    char pad69[0x80 - 0x69];
};

struct ENavMesh_462bf0 {
    char pad0[0x4c];
    TArray<ENavCell_462bf0> m_cells;
    bool DeregisterObject(void *obs, int idx, int unused); // 0x00462bf0
};

bool ENavMesh_462bf0::DeregisterObject(void *obs, int idx, int unused) // 0x00462bf0
{
    if (idx >= (int)m_cells.GetCount())
        return false;
    ENavCell_462bf0 *a = &m_cells[idx];
    void *z = a->m_list.FindFromBack(obs, 0);
    if (z)
        a->m_list.RemoveNode(z);
    else
        return false;
    return true;
}

struct EMatRot_46ddb0 {
    float m[4][4];
    void CopyRotation(const EMatRot_46ddb0 &src); // 0x0046ddb0
};

void EMatRot_46ddb0::CopyRotation(const EMatRot_46ddb0 &src) // 0x0046ddb0
{
    m[0][0] = src.m[0][0];
    m[0][1] = src.m[0][1];
    m[0][2] = src.m[0][2];
    m[1][0] = src.m[1][0];
    m[1][1] = src.m[1][1];
    m[1][2] = src.m[1][2];
    m[2][0] = src.m[2][0];
    m[2][1] = src.m[2][1];
    m[2][2] = src.m[2][2];
}

struct ESplineSeg_6a2970 {
    char pad0[8];
    float m_8;
    char padc[0x58 - 0xc];
};

struct ESplineSub_6a2970 {
    char pad0[0x18];
    float m_18;
    unsigned int m_1c;
};

struct ESplinePath_6a2970 {
    unsigned int m_0;
    ESplineSeg_6a2970 *m_4;
    int m_8;
    unsigned int m_c;
    ESplineSub_6a2970 *m_10;
    float getWayPointParametricValue(unsigned int wp); // 0x006a2970
};

float ESplinePath_6a2970::getWayPointParametricValue(unsigned int wp) // 0x006a2970
{
    if (m_c <= 0) {
        if (wp > 0 && wp < m_0)
            return m_4[wp - 1].m_8;
        else
            return 0.0f;
    }
    for (unsigned int i = 0; i < m_c; i++) {
        if (m_10[i].m_1c == wp)
            return m_10[i].m_18;
    }
    return 1.0f;
}

struct EParticleStage_4a6450 {
    char pad0[0x14];
};

struct ETexAnimInfo_4a6530 {
    int m_0;
    int m_4;
    int m_8;
    int m_c;
    float m_10;
};

struct EParticleEmitterEntity_4a8050 {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual void Vf30();
    virtual void Vf34();
    virtual void Vf38();
    virtual void Vf3c();
    virtual void Vf40();
    virtual void Vf44();
    virtual void Vf48();
    virtual void Vf4c();
    virtual void Vf50();
    virtual void Vf54();
    virtual void Vf58();
    virtual void Vf5c();
    virtual void Vf60();
    virtual void Vf64();
    virtual void Vf68(int a);
    void SetFlag(unsigned int flag, bool on); // 0x00421eb0

    char pad4[0x88 - 4];
    TArray<EParticleStage_4a6450> m_stages; // 0x88
    unsigned int m_curStage; // 0x94
    char pad98[0xc0 - 0x98];
    ETexAnimInfo_4a6530 *m_texAnim; // 0xc0
    char padc4[0xef - 0xc4];
    unsigned char m_startAlpha; // 0xef
    char padf0[3];
    unsigned char m_endAlpha; // 0xf3
    char padf4[3];
    unsigned char m_deltaAlpha; // 0xf7
    char padf8[0x120 - 0xf8];
    unsigned int m_flags; // 0x120
    unsigned char m_emitting : 1; // 0x124
    unsigned char m_pending : 1;
    char pad125[0x19c - 0x125];
    int m_19c; // 0x19c

    void SetStartAlpha(float a); // 0x004a8050
    void SetEndAlpha(float a); // 0x004a80b0
    void GetTexAnimInfo(int *a, int *b, int *c, float *d); // 0x004a6530
    void SetEmitting(bool on); // 0x0049c0e0
    void SetNumStages(unsigned int n); // 0x004a6450
};

void EParticleEmitterEntity_4a8050::SetNumStages(unsigned int n) // 0x004a6450
{
    unsigned int oldCount = m_stages.GetCount();
    m_stages.SetCount(n, true);
    if (oldCount < m_stages.GetCount()) {
        memset(&m_stages[oldCount], 0, (m_stages.GetCount() - oldCount) * sizeof(EParticleStage_4a6450));
    }
    if (n >= m_curStage)
        m_curStage = n - 1;
}

void EParticleEmitterEntity_4a8050::SetStartAlpha(float a) // 0x004a8050
{
    m_startAlpha = (unsigned char)RoundToInt((float)(a * 255.0));
    if (m_flags & 0x10)
        m_deltaAlpha = m_endAlpha - m_startAlpha;
}

void EParticleEmitterEntity_4a8050::SetEndAlpha(float a) // 0x004a80b0
{
    m_endAlpha = (unsigned char)RoundToInt((float)(a * 255.0));
    m_deltaAlpha = m_endAlpha - m_startAlpha;
    m_flags |= 0x10;
}

void EParticleEmitterEntity_4a8050::GetTexAnimInfo(int *a, int *b, int *c, float *d) // 0x004a6530
{
    if (m_texAnim) {
        *a = m_texAnim->m_0;
        *b = m_texAnim->m_8;
        *c = m_texAnim->m_c;
        *d = m_texAnim->m_10;
    } else {
        *a = 1;
        *b = 0;
        *c = 0;
        *d = 0.0f;
    }
}

void EParticleEmitterEntity_4a8050::SetEmitting(bool on) // 0x0049c0e0
{
    m_emitting = on;
    if (m_pending) {
        m_pending = 0;
        Vf68(m_19c);
    }
    SetFlag(0x80000, false);
}

#include <ctype.h>

extern unsigned int g_surfMasks_77f478[16]; // 0x0077f478

unsigned int NextSurfMask_4f2380(unsigned int mask) // 0x004f2380
{
    for (unsigned int i = 0; i < 16; i++) {
        if (mask & g_surfMasks_77f478[i])
            return g_surfMasks_77f478[(i + 1) % 16];
    }
    return g_surfMasks_77f478[0];
}

struct ENavMesh_4634b0 {
    char pad0[0x4c];
    TArray<ENavMesh_4634b0> m_children;
    char pad58[0x80 - 0x58];
    void DumpInfo(); // 0x004634b0
};

void ENavMesh_4634b0::DumpInfo() // 0x004634b0
{
    if (m_children.GetCount() != 0) {
        for (unsigned int i = 0; i < m_children.GetCount(); i++) {
            ENavMesh_4634b0 *c = &m_children[i];
            c->DumpInfo();
        }
    }
}

struct EFireBlastPhys_5e9770 {
    void SetPosition(const EVec3 &pos, bool teleport); // 0x0046f520
};

struct EFirestartingEntity_5e9770 {
    char pad0[0x10];
    EFireBlastPhys_5e9770 *m_physics; // 0x10
    char pad14[0x6c - 0x14];
    int m_6c; // 0x6c
    float m_70; // 0x70
    bool m_74; // 0x74
    bool StartAFire(const EVec3 &pos, bool flag); // 0x005e9770
};

bool EFirestartingEntity_5e9770::StartAFire(const EVec3 &pos, bool flag) // 0x005e9770
{
    if (m_6c != 0)
        return false;
    m_74 = flag;
    m_70 = -10.0f;
    EFireBlastPhys_5e9770 *p = m_physics;
    p->SetPosition(pos, true);
    m_6c = 1;
    return true;
}

void ReplaceChar_6a6d20(char *s, char from, char to) // 0x006a6d20
{
    if (!s)
        return;
    char *p = s;
    while (*p) {
        if (*p == from)
            *p = to;
        p++;
    }
}

void CopyLower_6a6ed0(char *dst, const char *src) // 0x006a6ed0
{
    int unused = 0;
    while (*src) {
        *dst = (char)tolower(*src);
        dst++;
        src++;
    }
    *dst = 0;
}

struct ELight_42ae90 {
    char pad0[0xc];
    unsigned int m_flags;
    void SetEnabled(bool on); // 0x0042ae90
};

void ELight_42ae90::SetEnabled(bool on) // 0x0042ae90
{
    if (on)
        m_flags |= 0x10000;
    else
        m_flags &= ~0x10000;
}

extern bool g_tkFlag_78c990; // 0x0078c990

struct ETKBoneSub_6007a0 {
    EVec3 GetBonePosition(const char *name); // 0x00438e00
};

struct ETKPlayer_6007a0 {
    char pad0[0xa8];
    ETKBoneSub_6007a0 *m_a8;
    ETKBoneSub_6007a0 *GetSub() { return m_a8; }
};

struct ETKGame_6007a0 {
    char pad0[0x8190];
    ETKPlayer_6007a0 *m_8190;
    ETKPlayer_6007a0 *GetPlayer() { return m_8190; }
};

extern ETKGame_6007a0 *g_tkGame_78bc20; // 0x0078bc20

struct ETKTargetPhys_6007a0 {
    char pad0[0x40];
    EVec3 m_pos;
    EVec3 GetPos() { return m_pos; }
};

struct ETKTarget_6007a0 {
    char pad0[0x10];
    ETKTargetPhys_6007a0 *m_phys;
    EVec3 GetPos() { return m_phys->GetPos(); }
};

struct ETelekinesisEntity_6007a0 {
    char pad0[0x11c];
    ETKTarget_6007a0 *m_target; // 0x11c
    char pad120[0x18];
    float m_138; // 0x138
    char pad13c[0x15d - 0x13c];
    bool m_15d; // 0x15d
    char pad15e[0x2b0 - 0x15e];
    EVec3 m_2b0; // 0x2b0
    void SetState(int st); // 0x005fb620
    void OpenClaw(); // 0x006007a0
};

void ETelekinesisEntity_6007a0::OpenClaw() // 0x006007a0
{
    if (g_tkFlag_78c990) {
        m_2b0 = g_tkGame_78bc20->GetPlayer()->GetSub()->GetBonePosition("bubbleJA_1");
        if (m_target)
            m_15d = true;
        m_138 = 1e-7f;
        SetState(2);
    } else if (m_target) {
        m_2b0 = m_target->GetPos();
    }
}

struct EResPool_482410 {
    void *ElementGet(unsigned int id); // 0x00484fe0
};

struct EGameTextureManager_482410 {
    char pad0[0x20];
    EResPool_482410 *m_20; // 0x20
    void fixTextureFilename(char *outBuf, const char *name); // 0x00484220
    unsigned int Lookup(const char *key, int flags); // 0x006a6510
    void *FindTextureByName(const char *name); // 0x00482410
};

void *EGameTextureManager_482410::FindTextureByName(const char *name) // 0x00482410
{
    char cacheName[260];
    fixTextureFilename(cacheName, name);
    unsigned int id = Lookup(cacheName, 0);
    return id ? m_20->ElementGet(id) : 0;
}

struct ENavLink_462a20 {
    int m_0;
    const char *m_name; // 0x4
    char pad8[0x2c - 8];
};

struct ENavMesh_462a20 {
    char pad0[0x4c];
    unsigned int m_childBits; // 0x4c
    int m_childCap; // 0x50
    ENavMesh_462a20 *m_children; // 0x54
    unsigned int m_linkBits; // 0x58
    int m_linkCap; // 0x5c
    ENavLink_462a20 *m_links; // 0x60
    char pad64[0x80 - 0x64];
    unsigned int GetChildCount() { return (m_childBits >> 5) & 0x7ffffff; }
    unsigned int GetLinkCount() { return (m_linkBits >> 5) & 0x7ffffff; }
    ENavLink_462a20 *FindNavLink(const char *name); // 0x00462a20
};

ENavLink_462a20 *ENavMesh_462a20::FindNavLink(const char *name) // 0x00462a20
{
    if (GetChildCount()) {
        for (unsigned int i = 0; i < GetChildCount(); i++) {
            ENavLink_462a20 *a_found;
            ENavMesh_462a20 *z_child = &m_children[i];
            a_found = 0;
            a_found = z_child->FindNavLink(name);
            if (a_found)
                return a_found;
        }
        return 0;
    } else {
        int unused = 0;
        for (unsigned int i = 0; i < GetLinkCount(); i++) {
            ENavLink_462a20 *link = &m_links[i];
            if (!_stricmp(name, link->m_name))
                return link;
        }
        return 0;
    }
}

struct EChunk_42e890 {
    void operator delete[](void *p) { _aligned_free(p); }
};

static inline void FreeChunkArr_42e890(EChunk_42e890 **p)
{
    _aligned_free(p);
}

struct ELightTrail {
    int m_0;
    EChunk_42e890 **m_chunks; // 0x4
    int m_count; // 0x8
    void FreeAll(); // 0x0042e890
};

void ELightTrail::FreeAll() // 0x0042e890
{
    if (m_chunks) {
        for (int i = 0; i < m_count; i++) {
            delete [] m_chunks[i];
            m_chunks[i] = 0;
        }
    }
    FreeChunkArr_42e890(m_chunks);
    m_chunks = 0;
}

struct EPoolArr_66f470 {
    char pad[0xc];
    EPoolArr_66f470(int cap, bool flag); // 0x00484550
};

struct EMessageBox_66f470 {
    int m_0;
    int m_4; // 0x4
    char pad8[0x120 - 8];
    EPoolArr_66f470 m_120; // 0x120
    char pad12c[0x138 - 0x12c];
    float m_138; // 0x138
    float m_13c; // 0x13c
    EMessageBox_66f470(); // 0x0066f470
};

EMessageBox_66f470::EMessageBox_66f470() : m_120(0, false) // 0x0066f470
{
    m_138 = 0.0f;
    m_13c = 0.0f;
    m_4 = 0;
}

struct ETutorialBox {
    int m_0;
    bool m_4; // 0x4
    char pad5[0x104 - 5];
    int m_104; // 0x104
    char pad108[0x310 - 0x108];
    EPoolArr_66f470 m_310; // 0x310
    char pad31c[0x51c - 0x31c];
    int m_51c; // 0x51c
    ETutorialBox(); // 0x0066e100
};

ETutorialBox::ETutorialBox() : m_310(0, false) // 0x0066e100
{
    m_51c = 0;
    m_4 = false;
    m_104 = 0;
}

struct ESphereDeflector_531cc0 {
    char pad0[0x6c];
    int m_6c; // 0x6c
    char pad70[0x88 - 0x70];
    float m_88; // 0x88
    float m_8c; // 0x8c
    float m_90; // 0x90
    float m_94; // 0x94
    float m_98; // 0x98
    float m_9c; // 0x9c
    float m_a0; // 0xa0
    float m_a4; // 0xa4
    float m_a8; // 0xa8
    void Init(int a, float r1, float r2, float b, float c, float d); // 0x00531cc0
};

void ESphereDeflector_531cc0::Init(int a, float r1, float r2, float b, float c, float d) // 0x00531cc0
{
    m_6c = a;
    m_94 = r1;
    m_98 = r2;
    m_9c = r1 * r1;
    m_a0 = r2 * r2;
    if (m_a0 > 0.0)
        m_a8 = 1.0f / m_a0;
    else
        m_a8 = 1.0f;
    if (m_9c > 0.0)
        m_a4 = 1.0f / m_9c;
    else
        m_a4 = 1.0f;
    m_88 = b;
    m_90 = c;
    m_8c = d;
}

struct EQuat_4cf800 {
    float x, y, z, w;
    void CopyFrom(const EQuat_4cf800 &o) { x = o.x; y = o.y; z = o.z; w = o.w; }
};

extern EQuat_4cf800 g_quatIdentity_795318; // 0x00795318

struct ECamera_4cf800 {
    char pad0[0x4a8];
    unsigned char m_4a8_b0 : 1;
    unsigned char m_4a8_b1 : 1; // 0x4a8 bit 1
    char pad4a9[0x4e8 - 0x4a9];
    EVec3 m_4e8; // 0x4e8
    EQuat_4cf800 m_4f4; // 0x4f4
    char pad504[0x98c - 0x504];
    EVec3 m_98c; // 0x98c
    EVec3 GetTargetPoint(bool flag); // 0x004cf990
    void SetPrimaryTarget(int a, int b); // 0x004cf510
    void SetSecondaryTarget(void *target, int mode, bool flag); // 0x004cf720
    EVec3 AdjustTargetOffset(const EVec3 &delta); // 0x004d1460
    void MoveToIdeal(); // 0x004cd6d0
    void SetFixedTarget(const EVec3 &pt, bool keepOffset); // 0x004cf800
};

void ECamera_4cf800::SetFixedTarget(const EVec3 &pt, bool keepOffset) // 0x004cf800
{
    EVec3 old = GetTargetPoint(true);
    SetPrimaryTarget(0, 0);
    SetSecondaryTarget(0, 1, false);
    m_4a8_b1 = 1;
    m_4e8 = pt;
    m_4f4.CopyFrom(g_quatIdentity_795318);
    if (keepOffset)
        m_98c += AdjustTargetOffset(old - GetTargetPoint(true));
    else
        MoveToIdeal();
}

struct ETKPunchPlayer_600580 {
    char pad0[0xa8];
    ETKBoneSub_6007a0 *m_a8;
    char padac[0x17d - 0xac];
    bool m_17d; // 0x17d
    ETKBoneSub_6007a0 *GetSub() { return m_a8; }
    void SetFlag(int flag, bool val); // 0x00421eb0
};

struct ETKPunchGame_600580 {
    char pad0[0x8190];
    ETKPunchPlayer_600580 *m_8190;
    ETKPunchPlayer_600580 *GetPlayer() { return m_8190; }
    int GetCurrentControlHandlerId(); // 0x005022c0
    ECamera_4cf800 *GetCamera(); // 0x004fa5a0
};

extern ETKPunchGame_600580 *g_tkPunchGame_78bc20; // 0x0078bc20

struct ETelekinesisEntity_600580 {
    char pad0[0x120];
    void *m_120; // 0x120
    char pad124[0x2b0 - 0x124];
    EVec3 m_2b0; // 0x2b0
    void SetState(int st); // 0x005fb620
    void RotateClaw(const EVec3 &v, float s); // 0x005ff090
    void PunchBalloon(); // 0x00600580
};

void ETelekinesisEntity_600580::PunchBalloon() // 0x00600580
{
    SetState(2);
    EVec3 zero(0.0f, 0.0f, 0.0f);
    RotateClaw(zero, 0.0f);
    if (g_tkPunchGame_78bc20->GetCurrentControlHandlerId() == 8)
        g_tkPunchGame_78bc20->GetCamera()->SetSecondaryTarget(m_120, 2, true);
    m_2b0 = g_tkPunchGame_78bc20->GetPlayer()->GetSub()->GetBonePosition("bubbleJA_1");
    g_tkPunchGame_78bc20->GetPlayer()->SetFlag(1, false);
    g_tkPunchGame_78bc20->GetPlayer()->m_17d = true;
}

struct EBitFlags_614180 {
    unsigned int m_words[4];
    void ClearBit(int bit) {
        int z = bit >> 5;
        int a = 1 << (bit & 0x1f);
        m_words[z] &= ~a;
    }
    void SetBit(int bit) {
        int z = bit >> 5;
        int a = 1 << (bit & 0x1f);
        m_words[z] |= a;
    }
};

struct ETrampPhys_614180 {
    char pad0[0x94];
    EBitFlags_614180 m_flags; // 0x94
};

struct ETrampTarget_614180 {
    char pad0[0x10];
    ETrampPhys_614180 *m_phys; // 0x10
    ETrampPhys_614180 *GetPhys() { return m_phys; }
};

struct ETrampolineEntity_614180 {
    char pad0[0x110];
    ETrampTarget_614180 *m_110; // 0x110
    void SetBouncer(ETrampTarget_614180 *ent); // 0x00614180
};

void ETrampolineEntity_614180::SetBouncer(ETrampTarget_614180 *ent) // 0x00614180
{
    if (m_110)
        m_110->GetPhys()->m_flags.ClearBit(0x20);
    m_110 = ent;
    if (m_110)
        m_110->GetPhys()->m_flags.SetBit(0x20);
}

struct EMat_43a360 {
    float m[4][4];
};

struct EVec3_43a360 {
    float x, y, z;
    EVec3_43a360() { z = 0.0f; y = 0.0f; x = 0.0f; }
    EVec3_43a360(float a, float b, float c) : x(a), y(b), z(c) {}
};

struct EAABB_43a360 {
    EVec3_43a360 m_min;
    EVec3_43a360 m_max;
    EAABB_43a360(const EVec3_43a360 &lo, const EVec3_43a360 &hi) {
        m_min = lo;
        m_max = hi;
    }
    EAABB_43a360 Transform(const EMat_43a360 &mat) const; // 0x0069a980
};

struct EMeshCol_43a360 {
    char pad0[0x20];
    EAABB_43a360 m_box; // 0x20
    const EAABB_43a360 &GetBox() const { return m_box; }
};

struct EMeshData_43a360 {
    char pad0[0x80];
    EMeshCol_43a360 *m_80; // 0x80
};

struct EMesh_43a360 {
    char pad0[0x18];
    EMeshData_43a360 *m_18; // 0x18
    bool InclusiveTransIsIdentity(); // 0x004387f0
    const EMat_43a360 &GetInclusiveTrans(); // 0x00438390
    EAABB_43a360 GetTransformedCollisionBoundingBox(); // 0x0043a360
};

EAABB_43a360 EMesh_43a360::GetTransformedCollisionBoundingBox() // 0x0043a360
{
    if (!m_18->m_80)
        return EAABB_43a360(EVec3_43a360(0.0f, 0.0f, 0.0f), EVec3_43a360(0.0f, 0.0f, 0.0f));
    if (InclusiveTransIsIdentity())
        return m_18->m_80->m_box;
    else
        return m_18->m_80->GetBox().Transform(GetInclusiveTrans());
}

struct ESplineEval_5e5020 {
    int Eval(void *state, float t, float dt, EVec3_43a360 *p, EVec3_43a360 *v, EVec3_43a360 *a); // 0x006a2360
};

struct ESplineController_5e5020 {
    char pad0[0xc];
    int m_c; // 0xc
    char m_10[8]; // 0x10
    float m_18; // 0x18
    char pad1c[4];
    float m_20; // 0x20
    char pad24[4];
    float m_28; // 0x28
    char pad2c[0x78 - 0x2c];
    EVec3_43a360 m_78; // 0x78
    char pad84[0x90 - 0x84];
    float m_90; // 0x90
    float m_94; // 0x94
    ESplineEval_5e5020 *m_98; // 0x98
    void setSplineTraversalPosition(float t); // 0x005e5020
};

void ESplineController_5e5020::setSplineTraversalPosition(float t) // 0x005e5020
{
    EVec3_43a360 pos;
    EVec3_43a360 side;
    EVec3_43a360 up;
    EVec3_43a360 tan;
    m_18 = t;
    m_90 = m_18;
    m_94 = m_18;
    if (m_28 != 0.0)
        m_c = m_98->Eval(m_10, m_18, m_28, &pos, &side, &up);
    else
        m_c = m_98->Eval(m_10, m_18, m_20, &pos, &side, &up);
    m_78 = pos;
}

extern const float g_kMaxPitch_708708; // 0x00708708 (45.0f)
extern const float g_kMinPitch_70870c; // 0x0070870c (-45.0f)
extern const float g_kMinDist_708710; // 0x00708710 (150.0f)
extern const float g_kMaxDist_708714; // 0x00708714 (1000.0f)
extern const float g_kOverrideDist_708738; // 0x00708738 (220.0f)

struct ECamera_4e3b60 {
    char pad0[0x968];
    float m_968; // 0x968
    char pad96c[0x974 - 0x96c];
    float m_974; // 0x974
    char pad978[0x9f0 - 0x978];
    float m_9f0; // 0x9f0
    char pad9f4[0xa08 - 0x9f4];
    unsigned char m_a08_b0 : 1; // 0xa08
    float getCompoundIdealRadius(); // 0x004e3b60
};

float ECamera_4e3b60::getCompoundIdealRadius() // 0x004e3b60
{
    float dist = m_968 + m_974;
    if (m_9f0 < 0.0 && dist > g_kMinDist_708710) {
        float t = (0.0f - m_9f0) / (0.0f - g_kMinPitch_70870c);
        dist = g_kMinDist_708710 * t + dist * (1.0 - t);
    }
    if (m_9f0 > 0.0 && dist < g_kMaxDist_708714) {
        float t = (0.0f - m_9f0) / (0.0f - g_kMaxPitch_708708);
        dist = g_kMaxDist_708714 * t + dist * (1.0 - t);
    }
    if (m_a08_b0)
        dist = g_kOverrideDist_708738;
    return dist;
}

extern "C" {
    double exp(double);
}

extern double g_zeroVec_78d338[3]; // 0x0078d338

struct EHistoryManager_67a5c0 {
    double m_lastT; // 0x0
    double m_tau[3]; // 0x8
    double m_out[3]; // 0x20
    double *GetDecayConstants(double t); // 0x0067a5c0
};

double *EHistoryManager_67a5c0::GetDecayConstants(double t) // 0x0067a5c0
{
    if (t == 0.0) {
        return g_zeroVec_78d338;
    } else if (t != m_lastT) {
        m_lastT = t;
        double k = -2.3025850929940455 * t;
        for (unsigned int i = 0; i < 3; ++i) {
            if (m_tau[i] == 0.0)
                m_out[i] = 0.0;
            else
                m_out[i] = exp(k / m_tau[i]);
        }
    }
    return m_out;
}

struct EVec3Zero_5e21a0 {
    float x, y, z;
    void Zero() { x = 0.0f; y = 0.0f; z = 0.0f; }
};

struct ESplineController_5e21a0 {
    int m_0; // 0x0
    unsigned char m_4_b0 : 1;
    unsigned char m_4_pad : 6;
    unsigned char m_4_b7 : 1;
    unsigned char m_5;
    unsigned char m_6_b0 : 1;
    unsigned char m_6_pad : 7;
    unsigned char m_7;
    int m_8; // 0x8
    int m_c; // 0xc
    int m_10; // 0x10
    float m_14; // 0x14
    float m_18; // 0x18
    float m_1c; // 0x1c
    float m_20; // 0x20
    char pad24[8];
    float m_2c; // 0x2c
    float m_30; // 0x30
    char pad34[0x78 - 0x34];
    EVec3Zero_5e21a0 m_78; // 0x78
    EVec3Zero_5e21a0 m_84; // 0x84
    float m_90; // 0x90
    float m_94; // 0x94
    void init(int a, float duration); // 0x005e21a0
};

void ESplineController_5e21a0::init(int a, float duration) // 0x005e21a0
{
    m_8 = a;
    m_18 = 0.0f;
    m_14 = 1.0f / duration;
    m_20 = 1.0f;
    m_1c = 1.0f;
    m_c = 0;
    m_4_b0 = 1;
    m_4_b7 = 0;
    m_6_b0 = 1;
    m_0 = 0;
    m_2c = 0.0f;
    m_30 = 0.0f;
    m_90 = 0.0f;
    m_94 = 0.0f;
    m_78.Zero();
    m_84.Zero();
    m_10 = -1;
}

struct EMesh_438f90;

struct ENodeListener_438f90 {
    virtual void vfunc_00() = 0;
    virtual void vfunc_04() = 0;
    virtual void vfunc_08() = 0;
    virtual void vfunc_0c() = 0;
    virtual void vfunc_10() = 0;
    virtual void OnUpdate(EMesh_438f90 *node, float dt) = 0; // 0x14
};

struct ENodeLink_438f90 {
    ENodeLink_438f90 *m_next; // 0x0
    ENodeLink_438f90 *m_prev; // 0x4
    ENodeListener_438f90 *m_val; // 0x8
};

struct ENodeIter_438f90 {
    ENodeLink_438f90 *m_cur;
    ENodeIter_438f90(ENodeLink_438f90 *p) : m_cur(p) {}
    ENodeLink_438f90 *Advance()
    {
        ENodeLink_438f90 *old = m_cur;
        m_cur = m_cur->m_next;
        return old;
    }
};

struct EMesh_438f90 {
    char pad0[0x48];
    TArray<EMesh_438f90 *> m_children; // 0x48
    char pad54[0x78 - 0x54];
    void *m_78; // 0x78
    char pad7c[0x88 - 0x7c];
    ENodeLink_438f90 *m_88; // 0x88
    char pad8c[0x94 - 0x8c];
    unsigned char m_94_b0 : 1;
    unsigned char m_94_b1 : 1;
    unsigned char m_94_b2 : 2;
    unsigned char m_94_b4 : 1;
    ENodeLink_438f90 *GetHead() { return m_88; }
    void *Get78() { return m_78; }
    void UpdateTriggers(); // 0x0043a1c0
    bool RunAffectors(float dt); // 0x00438f90
};

bool EMesh_438f90::RunAffectors(float dt) // 0x00438f90
{
    bool changed = false;
    for (ENodeIter_438f90 it(GetHead()); it.m_cur; ) {
        ENodeListener_438f90 *listener = it.Advance()->m_val;
        listener->OnUpdate(this, dt);
    }
    if (m_94_b4) {
        m_94_b1 = 0;
        m_94_b4 = 0;
    }
    if (m_94_b1)
        UpdateTriggers();
    if (m_94_b1 && Get78() != 0)
        changed = true;
    for (unsigned int i = 0; i < m_children.GetCount(); ++i) {
        EMesh_438f90 *child = m_children[i];
        changed = child->RunAffectors(dt) || changed;
    }
    return changed;
}

struct EPhysPos_568a90 {
    char pad0[0x40];
    EVec3_43a360 m_pos; // 0x40
};

struct EEntPos_568a90 {
    char pad0[0x10];
    EPhysPos_568a90 *m_phys; // 0x10
    EPhysPos_568a90 *GetPhys() { return m_phys; }
    EVec3_43a360 GetPosition() { return GetPhys()->m_pos; }
};

struct EScriptObj_568a90 {
    EEntPos_568a90 *m_ent; // 0x0
};

struct EScriptMgr_568a90 {
    bool GetNumber(EScriptObj_568a90 *obj, const char *name, float *out); // 0x005d2390
};

struct EGameApp_568a90 {
    char pad0[0x9a34];
    EScriptMgr_568a90 m_scriptMgr; // 0x9a34
    EScriptMgr_568a90 *GetScriptMgr() { return &m_scriptMgr; }
};

extern EGameApp_568a90 *g_gameApp_78bc20; // 0x0078bc20
extern EVec3_43a360 g_zeroVec3_7952b8; // 0x007952b8
extern EScriptObj_568a90 *Lua_LSOToScriptObject(lua_State *L, int idx, int a, int b); // 0x005af950

EVec3_43a360 GetPositionArg_568a90(lua_State *L, int idx) // 0x00568a90
{
    EScriptObj_568a90 *obj = Lua_LSOToScriptObject(L, idx, 0, 0);
    if (!obj)
        return g_zeroVec3_7952b8;
    if (obj->m_ent)
        return obj->m_ent->GetPosition();
    EVec3_43a360 pos;
    if (!g_gameApp_78bc20->GetScriptMgr()->GetNumber(obj, "PosX", &pos.x) ||
        !g_gameApp_78bc20->GetScriptMgr()->GetNumber(obj, "PosY", &pos.y) ||
        !g_gameApp_78bc20->GetScriptMgr()->GetNumber(obj, "PosZ", &pos.z))
        return g_zeroVec3_7952b8;
    return pos;
}

struct ECamera_4cada0 {
    int m_0; // 0x0
    int m_4; // 0x4
    char pad8[0x34 - 8];
    EVec3Zero_5e21a0 m_34; // 0x34
    char pad40[0x458 - 0x40];
    float m_458; // 0x458
    float m_45c; // 0x45c
    char pad460[0x4a8 - 0x460];
    unsigned char m_4a8_b0 : 1;
    unsigned char m_4a8_b1 : 1;
    unsigned char m_4a8_b2 : 2;
    unsigned char m_4a8_b4 : 1;
    char pad4a9[0x534 - 0x4a9];
    int m_534; // 0x534
    char pad538[0x590 - 0x538];
    EVec3Zero_5e21a0 m_590; // 0x590
    char pad59c[0x908 - 0x59c];
    int m_908; // 0x908
    char pad90c[0x974 - 0x90c];
    EVec3Zero_5e21a0 m_974; // 0x974
    char pad980[0x9f8 - 0x980];
    float m_9f8; // 0x9f8
    void Mode0_557970(); // 0x00557970
    void InitFlyCamera(); // 0x004f6b50
    void InitChaseCamera(); // 0x004db460
    void InitRailCamera(); // 0x005487a0
    void InitMapCamera(); // 0x00533450
    void Mode5_55e160(); // 0x0055e160
    void Init(int mode); // 0x004cada0
};

void ECamera_4cada0::Init(int mode) // 0x004cada0
{
    m_4 = m_0;
    m_458 = 0.0f;
    m_45c = 0.0f;
    switch (mode) {
    case 0: Mode0_557970(); break;
    case 1: InitFlyCamera(); break;
    case 2: InitChaseCamera(); break;
    case 3: InitRailCamera(); break;
    case 4: InitMapCamera(); break;
    case 5: Mode5_55e160(); break;
    }
    m_908 = 0;
    m_34.Zero();
    m_590.Zero();
    m_974.Zero();
    m_9f8 = 0.0f;
    m_534 = 0;
    m_4a8_b1 = 0;
    m_4a8_b4 = 0;
}

static inline void AlignedFree_4b6340(void *p)
{
    _aligned_free(p);
}

static inline void *AlignedAlloc16_4b6340(unsigned int sz)
{
    void *p = _aligned_malloc(sz, 16);
    return p;
}

struct ETextDistribution_4b6340 {
    char pad0[0x10];
    unsigned int m_10; // 0x10
    char *m_14; // 0x14
    int m_18; // 0x18
    char pad1c[4];
    EVec3Zero_5e21a0 m_20; // 0x20
    void SetText(const char *str); // 0x004b6340
};

void ETextDistribution_4b6340::SetText(const char *str) // 0x004b6340
{
    if (m_14 && m_10 < strlen(str) + 1) {
        AlignedFree_4b6340(m_14);
        m_10 = 0;
        m_14 = 0;
    }
    if (!m_14) {
        m_10 = strlen(str) + 1;
        m_14 = (char *)AlignedAlloc16_4b6340(m_10);
    }
    strncpy(m_14, str, m_10);
    m_14[m_10 - 1] = 0;
    m_18 = 0;
    m_20.Zero();
}

struct ESubObj_43a230 {
    virtual void v00() = 0;
    virtual void v04() = 0;
    virtual void v08() = 0;
    virtual void v0c() = 0;
    virtual void v10() = 0;
    virtual void v14() = 0;
    virtual void v18() = 0;
    virtual void v1c() = 0;
    virtual void v20() = 0;
    virtual void v24() = 0;
    virtual void v28() = 0;
    virtual void v2c() = 0;
    virtual const char *GetName() = 0; // 0x30
    char pad4[0x90 - 4];
};

struct ESubMeta_43a230 {
    char pad0[0xa0];
    unsigned int m_a0; // 0xa0
};

struct EMesh_43a230 {
    char pad0[0x18];
    ESubMeta_43a230 *m_18; // 0x18
    char pad1c[0x48 - 0x1c];
    TArray<EMesh_43a230 *> m_children; // 0x48
    char pad54[0x98 - 0x54];
    ESubObj_43a230 *m_98; // 0x98
    ESubObj_43a230 *FindTrigger(const char *name); // 0x0043a230
};

ESubObj_43a230 *EMesh_43a230::FindTrigger(const char *name) // 0x0043a230
{
    for (unsigned int i = 0; i < m_18->m_a0; ++i) {
        if (strcmp(name, m_98[i].GetName()) == 0)
            return &m_98[i];
    }
    for (unsigned int i = 0; i < m_children.GetCount(); ++i) {
        ESubObj_43a230 *found = m_children[i]->FindTrigger(name);
        if (found)
            return found;
    }
    return 0;
}

extern const float g_k3000_71442c; // 0x0071442c (3000.0f)

struct EIconSlot_61a750 {
    int m_0;
    int m_4;
    unsigned char m_8;
    char pad9[3];
};

struct EIconPos_61a750 {
    int x, y;
};

struct EIconRect_61a750 {
    int a, b, c, d;
};

struct EIconElem_61a750 {
    int m_0; // 0x0
    int m_4; // 0x4
    EIconRect_61a750 m_8; // 0x8
    EIconPos_61a750 m_18; // 0x18
    EIconSlot_61a750 *m_20; // 0x20
    char pad24[8];
    int m_2c; // 0x2c
    int m_30; // 0x30
};

struct EIconPool_61a750 {
    int ElementNew(); // 0x00626ab0
    EIconElem_61a750 *ElementTryToGet(int id); // 0x00626ce0
};

struct EIconArray_61a750 : TArray<EIconSlot_61a750> {
    bool HasIndex(unsigned int i) { return i < GetCount(); }
};

struct ERankCounter {
    char pad0[0x1a];
    unsigned char m_1a; // 0x1a
    char pad1b[0x68 - 0x1b];
    float m_68; // 0x68
    char pad6c[8];
    float m_74; // 0x74
    char pad78[0x220 - 0x78];
    EIconPool_61a750 *m_220; // 0x220
    EIconArray_61a750 m_224; // 0x224
    void InitProgressAnim(EIconPos_61a750 pos, int c, EIconRect_61a750 rect, int d); // 0x0061a750
};

void ERankCounter::InitProgressAnim(EIconPos_61a750 pos, int c, EIconRect_61a750 rect, int d) // 0x0061a750
{
    int id = m_220->ElementNew();
    EIconElem_61a750 *elem = m_220->ElementTryToGet(id);
    elem->m_2c = d;
    elem->m_4 = c;
    elem->m_18 = pos;
    elem->m_8 = rect;
    m_74 = g_k3000_71442c;
    m_1a = 0;
    m_68 = 1.0f;
    unsigned int i;
    EIconArray_61a750 *slots = &m_224;
    for (i = 0; slots->HasIndex(i); ++i) {
        EIconSlot_61a750 *slot = &(*slots)[i];
        if (!slot->m_8) {
            elem->m_20 = slot;
            elem->m_20->m_8 = 1;
            return;
        }
    }
    if (!elem->m_20)
        elem->m_20 = &m_224[0];
}

extern const float g_k2000_704fb0; // 0x00704fb0 (2000.0f)
extern const float g_k800_708a14; // 0x00708a14 (800.0f)
extern const float g_k350_708304; // 0x00708304 (350.0f)

struct EProfileMgr_61f880 {
    char pad0[0xc];
    int m_curSlot; // 0xc
    char pad10[0x244 - 0x10];
    unsigned char m_slotFlags[0x1724]; // base at 0x244
    bool StartSave(int mode, const char *name, bool flag); // 0x00553c40
};

struct EHudMsg_61f880 {
    int ShowMessage(const char *text, int a, int b, int c); // 0x00670bc0
};

struct ESaveSub_4c5500 {
    void OnSlotCleared(unsigned int idx); // 0x0061f360
};

struct EGameApp_61f880 {
    char pad0[0x88d8];
    EHudMsg_61f880 *m_hud; // 0x88d8
    char pad88dc[0x8930 - 0x88dc];
    ESaveSub_4c5500 m_saveSub; // 0x8930
    char pad8931[0x8c80 - 0x8931];
    EProfileMgr_61f880 *m_profileMgr; // 0x8c80
    const char *GetText(const char *key); // 0x00504bf0
};

extern EGameApp_61f880 *g_gameApp_61f880; // 0x0078bc20

struct EUserInterfaceManager_61f880 {
    char pad0[0xc0];
    int m_c0; // 0xc0
    char padc4[1];
    unsigned char m_c5; // 0xc5
    unsigned char m_c6; // 0xc6
    char padc7[1];
    float m_c8; // 0xc8
    int m_cc; // 0xcc
    float m_d0; // 0xd0
    char m_d4[0x100]; // 0xd4..0x1d3 (0x1d2 is m_d4[0xfe])
    void SavePointOfNoReturnGame(const char *key); // 0x0061f880
    void SaveAutosave(const char *name); // 0x0061f990
};

void EUserInterfaceManager_61f880::SavePointOfNoReturnGame(const char *key) // 0x0061f880
{
    EProfileMgr_61f880 *mgr = g_gameApp_61f880->m_profileMgr;
    if (*((unsigned char *)mgr + mgr->m_curSlot * 0x1724 + 0x244))
        return;
    strncpy(m_d4, g_gameApp_61f880->GetText(key), 0xff);
    m_d4[0xfe] = 0;
    m_c0 = 6;
    if (!g_gameApp_61f880->m_profileMgr->StartSave(m_c0, m_d4, true))
        return;
    m_c6 = 1;
    m_c5 = 1;
    m_cc = g_gameApp_61f880->m_hud->ShowMessage(g_gameApp_61f880->GetText("/GLZD435TO/"), 8, 0, 0);
    m_d0 = g_k2000_704fb0;
    m_c8 = g_k350_708304;
}

void EUserInterfaceManager_61f880::SaveAutosave(const char *name) // 0x0061f990
{
    EProfileMgr_61f880 *mgr = g_gameApp_61f880->m_profileMgr;
    if (*((unsigned char *)mgr + mgr->m_curSlot * 0x1724 + 0x244))
        return;
    strncpy(m_d4, name, 0xff);
    m_d4[0xfe] = 0;
    m_c0 = 0;
    if (!g_gameApp_61f880->m_profileMgr->StartSave(m_c0, m_d4, true))
        return;
    m_c6 = 1;
    m_c5 = 1;
    m_cc = g_gameApp_61f880->m_hud->ShowMessage(g_gameApp_61f880->GetText("/GLZD507TO/"), 8, 0, 0);
    m_d0 = g_k800_708a14;
    m_c8 = g_k350_708304;
}

struct __declspec(align(16)) EMat16_467090 {
    float m[16];
    void SetAxes(const EVec3 &x, const EVec3 &y, const EVec3 &z); // 0x0046dd20
};

extern EMat16_467090 g_identMat_7933e0; // 0x007933e0

struct EMeshEnt_467090 {
    char pad0[0x10c];
    unsigned char m_10c_b0 : 1; // 0x10c
};

struct EPhysics_467090 {
    EMeshEnt_467090 *GetOwnerME(); // 0x00466d10
    EMat16_467090 FromFRU(const EVec3 &a, const EVec3 &b, const EVec3 &c); // 0x00467090
};

EMat16_467090 EPhysics_467090::FromFRU(const EVec3 &a, const EVec3 &b, const EVec3 &c) // 0x00467090
{
    EMeshEnt_467090 *me = GetOwnerME();
    EMat16_467090 mat = g_identMat_7933e0;
    if (me && me->m_10c_b0) {
        EVec3 nb(-b.x, -b.y, -b.z);
        mat.SetAxes(nb, c, a);
    } else {
        EVec3 na(-a.x, -a.y, -a.z);
        mat.SetAxes(b, c, na);
    }
    return mat;
}

struct ESlotEntry_4c5500 {
    unsigned char m_0; // 0x2e0
    char pad1[3];
    int m_4; // 0x2e4
    char m_name[0x74 - 8]; // 0x2e8
};

struct EBubbleControlHandler_4c5500 {
    char pad0[0x2e0];
    ESlotEntry_4c5500 m_slots[3]; // 0x2e0
    void NotifyRemovedFromInventory(const char *name); // 0x004c5500
};

void EBubbleControlHandler_4c5500::NotifyRemovedFromInventory(const char *name) // 0x004c5500
{
    for (unsigned int i = 0; i < 3; ++i) {
        if (m_slots[i].m_4 != -1 && m_slots[i].m_0 == 1 && strcmp(name, m_slots[i].m_name) == 0) {
            m_slots[i].m_4 = -1;
            m_slots[i].m_0 = 0;
            g_gameApp_61f880->m_saveSub.OnSlotCleared(i);
        }
    }
}

struct EJournalSub_638690 {
    int m_0; // 0x0
    char m_str1[0xff]; // 0x4
    char m_str2[0xff]; // 0x103
    char pad202[2];
    float m_204; // 0x204
    EJournalSub_638690()
    {
        m_str2[0] = 0;
        m_str1[0] = 0;
        m_204 = 0.0f;
    }
};

struct EJournalCat_638690 {
    char pad0[0x208];
    TArray<EJournalSub_638690> m_items; // 0x208
};

struct EScrapBookSheet_638690 {
    EJournalCat_638690 *GetScrapbookEnvelopeFromPrefix(int id); // 0x00637ff0
    void RegisterScrapbookItem(const char *a, const char *b, int id); // 0x00638690
};

void EScrapBookSheet_638690::RegisterScrapbookItem(const char *a, const char *b, int id) // 0x00638690
{
    if (!a || !b)
        return;
    EJournalCat_638690 *cat = GetScrapbookEnvelopeFromPrefix(id);
    if (cat) {
        EJournalSub_638690 entry;
        strncpy(entry.m_str1, a, 0xff);
        entry.m_str1[0xfe] = 0;
        strncpy(entry.m_str2, b, 0xff);
        entry.m_str2[0xfe] = 0;
        cat->m_items.Add(entry);
    }
}

struct EPoolRec_42d8f0 {
    void *m_0; // 0x0
    int m_4; // 0x4
    char pad8[8];
    const char *m_10; // 0x10
    char pad14[0x170 - 0x14];
    bool IsValid() const { return m_0 != 0; }
};

struct EPoolTable_42d8f0 {
    char pad0[0x14];
    int m_maxIdx; // 0x14
    EPoolRec_42d8f0 *m_data; // 0x18
};

struct ELightManager_42d8f0 {
    char pad0[0x48];
    EPoolTable_42d8f0 *m_48; // 0x48
    void *FindLightByName(const char *name, int filter); // 0x0042d8f0
};

void *ELightManager_42d8f0::FindLightByName(const char *name, int filter) // 0x0042d8f0
{
    if (!name)
        return 0;
    int idx = 0;
    EPoolRec_42d8f0 *rec = &m_48->m_data[idx];
    for (; idx <= m_48->m_maxIdx; ++idx, ++rec) {
        if (!rec->IsValid())
            continue;
        if (rec->m_10 && strcmp(rec->m_10, name) == 0) {
            if (!filter || filter == rec->m_4)
                return rec->m_0;
        }
    }
    return 0;
}

struct EMeshSub_4399b0 {
    char pad0[0x28];
    int m_28; // 0x28
    char pad2c[0xa8 - 0x2c];
    unsigned int m_a8; // 0xa8
};

struct EMeshPart_4399b0 {
    char pad0[0x10];
    EMeshSub_4399b0 *m_10; // 0x10
    char pad14[0x6c - 0x14];
    int m_6c; // 0x6c
    unsigned int m_70; // 0x70
};

struct EMesh_4399b0 {
    char pad0[0x3c];
    TArray<EMeshPart_4399b0 *> m_parts; // 0x3c
    TArray<EMesh_4399b0 *> m_children; // 0x48
    void SetMeshFragFlagRecursive(unsigned int flag, bool val, int filter); // 0x004399b0
    void SetMaterialFlagRecursive(unsigned int flag, bool val, int filter); // 0x00439aa0
};

void EMesh_4399b0::SetMeshFragFlagRecursive(unsigned int flag, bool val, int filter) // 0x004399b0
{
    for (unsigned int i = 0; i < m_parts.GetCount(); ++i) {
        EMeshPart_4399b0 *part = m_parts[i];
        if (filter && (part->m_6c ? part->m_6c : part->m_10->m_28) != filter)
            continue;
        if (val)
            part->m_70 |= flag;
        else
            part->m_70 &= ~flag;
    }
    for (unsigned int i = 0; i < m_children.GetCount(); ++i)
        m_children[i]->SetMeshFragFlagRecursive(flag, val, 0);
}

void EMesh_4399b0::SetMaterialFlagRecursive(unsigned int flag, bool val, int filter) // 0x00439aa0
{
    for (unsigned int i = 0; i < m_parts.GetCount(); ++i) {
        EMeshPart_4399b0 *part = m_parts[i];
        if (filter && (part->m_6c ? part->m_6c : part->m_10->m_28) != filter)
            continue;
        if (val)
            part->m_10->m_a8 |= flag;
        else
            part->m_10->m_a8 &= ~flag;
    }
    for (unsigned int i = 0; i < m_children.GetCount(); ++i)
        m_children[i]->SetMaterialFlagRecursive(flag, val, 0);
}

extern int g_presets_77f400[]; // 0x0077f400

struct EProfileData_4eb260 {
    char pad0[0x21];
    unsigned char m_21; // 0x21
    char pad22[0x1724 - 0x22];
};

struct EProfileMgr_4eb260 {
    char pad0[0xc];
    int m_curSlot; // 0xc
    char pad10[4];
    EProfileData_4eb260 m_profiles[1]; // 0x14
    EProfileData_4eb260 *GetCurProfile() { return &m_profiles[m_curSlot]; }
};

struct EGameApp_4eb260 {
    char pad0[0xba];
    unsigned char m_ba; // 0xba
    char padbb[0xd6 - 0xbb];
    unsigned char m_d6; // 0xd6
    char padd7[0x8c80 - 0xd7];
    EProfileMgr_4eb260 *m_profileMgr; // 0x8c80
};

extern EGameApp_4eb260 *g_gameApp_4eb260; // 0x0078bc20

struct EDebugHooks_4eb260 {
    int m_0; // 0x0
    void CycleDebugDisplay(); // 0x004eb260
};

void EDebugHooks_4eb260::CycleDebugDisplay() // 0x004eb260
{
    int i = 0;
    for (i = 0; i < 0x16; ++i) {
        if (g_presets_77f400[i] == m_0)
            break;
    }
    i = (i >= 0x15) ? 0 : (i + 1);
    m_0 = g_presets_77f400[i];
    if (m_0 != 0) {
        g_gameApp_4eb260->m_ba = 0;
        g_gameApp_4eb260->m_d6 = 1;
    } else if (m_0 == 0) {
        EProfileData_4eb260 *prof = g_gameApp_4eb260->m_profileMgr->GetCurProfile();
        if (prof)
            g_gameApp_4eb260->m_ba = prof->m_21;
        g_gameApp_4eb260->m_d6 = 0;
    }
}

struct EStageSize_4a8270 {
    int m_0;
    int m_4;
    float m_8;
    float m_c;
    int m_10;
};

struct EParticleEmitterEntity_4a8270 {
    char pad0[0x88];
    TArray<EStageSize_4a8270> m_stages; // 0x88
    unsigned int m_curStage; // 0x94
    char pad98[0xdc - 0x98];
    float m_dc; // 0xdc
    void SetParticleStageSize(float sz); // 0x004a8270
};

void EParticleEmitterEntity_4a8270::SetParticleStageSize(float sz) // 0x004a8270
{
    m_stages[m_curStage].m_8 = sz;
    if (m_curStage > 0) {
        EStageSize_4a8270 *prev = &m_stages[m_curStage - 1];
        m_stages[m_curStage].m_c = sz - prev->m_8;
    }
    if (m_curStage < m_stages.GetCount() - 1) {
        EStageSize_4a8270 *next = &m_stages[m_curStage + 1];
        m_stages[m_curStage + 1].m_c = next->m_8 - sz;
    } else {
        m_dc = sz;
    }
}

struct EScriptVM_5d4230 {
    char pad0[8];
    lua_State *m_L; // 0x8
    int GetBaseClass(const char *cls, const char *tag, int flag); // 0x005cd3a0
    void PreloadLuaClass(const char *cls); // 0x005d4230
};

void EScriptVM_5d4230::PreloadLuaClass(const char *cls) // 0x005d4230
{
    int ref = GetBaseClass(cls, "PreLoadLuaClass", 0);
    if (ref) {
        int top = lua_gettop(m_L);
        (void)top;
        lua_getref(m_L, ref);
        lua_pushstring(m_L, "onPreLoad");
        lua_gettable(m_L, -2);
        if (lua_type(m_L, -1) == 5) {
            lua_pushvalue(m_L, -2);
            lua_call(m_L, 1, 0);
        } else {
            lua_settop(m_L, -2);
        }
        lua_settop(m_L, -2);
    }
}

struct EColor4_478f90 {
    float r, g, b, a;
};

extern EColor4_478f90 g_color_791508_478f90; // 0x00791508

struct ESubData_478f90 {
    char pad0[0x60];
    int m_60; // 0x60
    EVec3_43a360 m_64; // 0x64
    EVec3_43a360 m_70; // 0x70
    ESubData_478f90()
        : m_60(0)
        , m_64(g_zeroVec3_7952b8)
        , m_70(g_zeroVec3_7952b8)
    {
    }
};

struct ERenderSpline {
    char pad0[4];
    int m_4; // 0x4
    int m_8; // 0x8
    char padc[4];
    int m_10; // 0x10
    float m_14; // 0x14
    EColor4_478f90 m_18; // 0x18
    char pad28[4];
    int m_2c; // 0x2c
    ESubData_478f90 m_30; // 0x30
    int m_ac; // 0xac
    ERenderSpline(); // 0x00478f90
};

ERenderSpline::ERenderSpline() // 0x00478f90
    : m_4(0)
    , m_8(0)
    , m_10(0)
    , m_14(1.0f)
    , m_18(g_color_791508_478f90)
    , m_2c(2)
    , m_ac(0)
{
}

struct ELightParams_4879a0 {
    int d[6];
};

struct ELightData_4879a0 {
    int m_0; // 0x0
    ELightParams_4879a0 m_4; // 0x4
    char pad1c[0x30 - 0x1c];
    ELightData_4879a0(); // 0x00486550
    void CopyFrom(ELightData_4879a0 *other); // 0x00486620
    static void *operator new(size_t sz) { return _aligned_malloc(sz, 16); }
};

struct ETriggerOBB_4879a0;

struct ESceneLight_4879a0 {
    void UpdateLight(ETriggerOBB_4879a0 *light); // 0x0040c530
};

struct ETriggerOBB_4879a0 {
    char pad0[0x24];
    ESceneLight_4879a0 *m_scene; // 0x24
    char pad28[0x38 - 0x28];
    ELightData_4879a0 *m_data; // 0x38
    char pad3c[0x80 - 0x3c];
    int m_80_b0 : 1;
    int m_80_b1 : 1;
    ESceneLight_4879a0 *GetScene() { return m_scene; }
    void SetBox(const ELightParams_4879a0 &p); // 0x004879a0
};

void ETriggerOBB_4879a0::SetBox(const ELightParams_4879a0 &p) // 0x004879a0
{
    if (!m_80_b1) {
        ELightData_4879a0 *old = m_data;
        m_data = new ELightData_4879a0();
        m_data->CopyFrom(old);
        m_80_b1 = 1;
    }
    m_data->m_4 = p;
    GetScene()->UpdateLight(this);
}

struct EGoalNode_636e50;

struct EGoalPool_636e50 {
    char pad0[0xc];
    int m_count; // 0xc
    EGoalNode_636e50 *ElementTryToGet(int id); // 0x0064a870
    void ElementDeleteAll(); // 0x0064a7c0
    void Dispose(); // 0x0064a530
    ~EGoalPool_636e50() { Dispose(); }
    static void operator delete(void *p) { _aligned_free(p); }
};

struct EGoalNode_636e50 {
    int m_0; // 0x0
    EGoalPool_636e50 *m_subPool; // 0x4
    int m_8; // 0x8
    int m_subIds[1]; // 0xc
};

struct EGoalSheet_636e50 {
    void clearGoalsRecurse(EGoalPool_636e50 *pool, int *ids); // 0x00636e50
};

void EGoalSheet_636e50::clearGoalsRecurse(EGoalPool_636e50 *pool, int *ids) // 0x00636e50
{
    int count = pool->m_count;
    for (int i = 0; i < count; ++i) {
        EGoalNode_636e50 *node = pool->ElementTryToGet(ids[i]);
        if (node) {
            clearGoalsRecurse(node->m_subPool, node->m_subIds);
            node->m_subPool->ElementDeleteAll();
            delete node->m_subPool;
            node->m_subPool = 0;
        }
    }
}

struct EGravTarget_42da10 {
    char pad0[0xac];
    EVec3 m_ac; // 0xac
};

struct EGravHolder_42da10 {
    EGravTarget_42da10 *m_0; // 0x0
    EGravTarget_42da10 *GetTarget() { return m_0; }
};

struct EGameApp_42da10 {
    char pad0[0x1cc];
    EGravHolder_42da10 *m_1cc; // 0x1cc
};

extern EGameApp_42da10 *g_gameApp_42da10; // 0x0078bc20

struct EPoolRec_42da10 {
    void *m_0; // 0x0
    char pad4[8];
    unsigned int m_c; // 0xc
    char pad10[4];
    EVec3 m_14; // 0x14
    char pad20[0x170 - 0x20];
    bool IsValid() const { return m_0 != 0; }
};

struct EPoolTable_42da10 {
    char pad0[0x14];
    int m_maxIdx; // 0x14
    EPoolRec_42da10 *m_data; // 0x18
};

struct ELightManager_42da10 {
    char pad0[0x48];
    EPoolTable_42da10 *m_48; // 0x48
    void SetPsiLightColor(const EVec3 &g); // 0x0042da10
};

void ELightManager_42da10::SetPsiLightColor(const EVec3 &g) // 0x0042da10
{
    EGravTarget_42da10 *target = g_gameApp_42da10->m_1cc->GetTarget();
    int idx = 0;
    EPoolRec_42da10 *rec = &m_48->m_data[idx];
    for (; idx <= m_48->m_maxIdx; ++idx, ++rec) {
        if (!rec->IsValid())
            continue;
        if (rec->m_c & 0x80)
            rec->m_14 = g;
    }
    target->m_ac = g;
}

extern int g_defaultAction_77e9ec; // 0x0077e9ec

struct EPlayerCtrl_606ff0 {
    void ChangeAction(int action, int a, int b, int c); // 0x00440b30
};

struct ECtrlHandler_606ff0 {
    char pad4[0x170 - 4];
    void *m_170; // 0x170
    virtual void v00() = 0;
    virtual void v04() = 0;
    virtual void v08() = 0;
    virtual void v0c() = 0;
    virtual void v10() = 0;
    virtual void v14() = 0;
    virtual void v18() = 0;
    virtual int GetType() = 0; // 0x1c
    void *Get170() { return m_170; }
    EPlayerCtrl_606ff0 *GetPlayerControl(); // 0x004e5d90
};

struct EGameApp_606ff0 {
    char pad0[0x8238];
    ECtrlHandler_606ff0 *m_ctrl; // 0x8238
    void SetControlHandler(void *h, int flag); // 0x00502170
};

extern EGameApp_606ff0 *g_gameApp_606ff0; // 0x0078bc20

struct ETelekinesisEntity_606ff0 {
    char pad0[0x11c];
    void *m_11c; // 0x11c
    char pad120[0x2a0 - 0x120];
    bool m_2a0; // 0x2a0
    void ReleaseTarget(bool flag); // 0x005fd7b0
    void SetState(int state); // 0x005fb620
    void TargetRemoved(void *ent, bool flag); // 0x00606ff0
};

void ETelekinesisEntity_606ff0::TargetRemoved(void *ent, bool flag) // 0x00606ff0
{
    if (m_11c == ent) {
        ECtrlHandler_606ff0 *ctrl;
        bool holding = m_2a0;
        if (holding) {
            if (flag)
                ReleaseTarget(true);
            ctrl = g_gameApp_606ff0->m_ctrl;
            if (ctrl && ctrl->GetType() == 8) {
                g_gameApp_606ff0->SetControlHandler(ctrl->Get170(), 0);
                ctrl->GetPlayerControl()->ChangeAction(g_defaultAction_77e9ec, 0, 1, 0);
            }
            SetState(7);
        } else {
            SetState(7);
        }
    }
}

struct ESubArr_41b510 {
    char pad0[0xc];
    ESubArr_41b510(int a, int b); // 0x0041b650
};

struct EDecal_41b510 {
    char pad0[0x10];
    EVec3_43a360 m_10; // 0x10
    EVec3_43a360 m_1c; // 0x1c
    EVec3_43a360 m_28; // 0x28
    EVec3_43a360 m_34; // 0x34
    char pad40[8];
    ESubArr_41b510 m_48; // 0x48
    int m_54; // 0x54
    char pad58[0xc];
    float m_64; // 0x64
    float m_68; // 0x68
    EDecal_41b510(); // 0x0041b510
};

EDecal_41b510::EDecal_41b510() // 0x0041b510
    : m_48(0, 0)
    , m_54(0)
    , m_64(0.0f)
    , m_68(0.0f)
{
}

struct EAnimOwner_48f7e0 {
    char pad0[0x14];
    void *m_14; // 0x14
    char pad18[4];
    int m_1c; // 0x1c
    void *Get14() { return m_14; }
};

struct EAnimRec_48f7e0 {
    void *m_0; // 0x0
    EAnimOwner_48f7e0 *m_4; // 0x4
    char pad8[0x4c - 8];
    void *m_4c; // 0x4c
    bool IsValid() const { return m_0 != 0; }
};

struct EAnimTable_48f7e0 {
    char pad0[0x14];
    int m_maxIdx; // 0x14
    EAnimRec_48f7e0 *m_data; // 0x18
};

struct EBlendAnimManager_48f7e0 {
    char pad0[0x5c];
    EAnimTable_48f7e0 *m_5c; // 0x5c
    void AbortAsyncRequest(EAnimOwner_48f7e0 *owner); // 0x0048f7e0
};

void EBlendAnimManager_48f7e0::AbortAsyncRequest(EAnimOwner_48f7e0 *owner) // 0x0048f7e0
{
    EAnimRec_48f7e0 *rec;
    int idx;
    idx = 0;
    rec = m_5c->m_data;
    for (; idx <= m_5c->m_maxIdx; ++idx, ++rec) {
        if (!rec->IsValid())
            continue;
        if (rec->m_4 == owner) {
            owner->m_1c = 0;
            if (rec->m_4c && rec->m_4c != owner->Get14()) {
                void *p = rec->m_4c;
                _aligned_free(p);
            }
            rec->m_4 = 0;
            rec->m_4c = 0;
        }
    }
}

struct EPlayerEnt_600880 {
    char pad0[0x17d];
    unsigned char m_17d; // 0x17d
    void SetFlag(int flag, bool val); // 0x00421eb0
    void SetAlpha(float a, float b); // 0x00444a00
};

struct ECamTarget_600880 {
    void SetSecondaryTarget(void *ent, int a, int b); // 0x004cf720
};

struct EGameApp_600880 {
    char pad0[0x8190];
    EPlayerEnt_600880 *m_player; // 0x8190
    EPlayerEnt_600880 *GetPlayer() { return m_player; }
    int GetCurrentControlHandlerId(); // 0x005022c0
    ECamTarget_600880 *GetCamera(); // 0x004fa5a0
};

extern EGameApp_600880 *g_gameApp_600880; // 0x0078bc20

struct ETelekinesisEntity_600880 {
    char pad0[0x120];
    void *m_120; // 0x120
    char pad124[0x138 - 0x124];
    float m_138; // 0x138
    char pad13c[0x15d - 0x13c];
    unsigned char m_15d; // 0x15d
    char pad15e[0x310 - 0x15e];
    float m_310; // 0x310
    void HideBubble(); // 0x00600880
};

void ETelekinesisEntity_600880::HideBubble() // 0x00600880
{
    m_310 = 0.0f;
    if (!m_15d)
        m_138 = 0.0f;
    g_gameApp_600880->GetPlayer()->SetFlag(1, false);
    g_gameApp_600880->GetPlayer()->SetAlpha(1.0f, 0.0f);
    g_gameApp_600880->GetPlayer()->m_17d = 1;
    if (g_gameApp_600880->GetCurrentControlHandlerId() == 8)
        g_gameApp_600880->GetCamera()->SetSecondaryTarget(m_120, 2, 1);
}

// =========================================================================
// Batch 8 medium core functions
// =========================================================================

struct EVec2_533450 {
    float x, y;
    void Zero() { x = 0.0f; y = 0.0f; }
};

extern const float g_k30000_533450;

struct ECamera_533450 {
    int m_0; // 0x00
    char pad4[0xa60 - 0x04];
    float m_a60; // 0xa60
    float m_a64; // 0xa64
    float m_a68; // 0xa68
    char pad_a6c[0xa78 - 0xa6c];
    EVec2_533450 m_a78; // 0xa78
    EVec2_533450 m_a80; // 0xa80
    EVec2_533450 m_a88; // 0xa88
    EVec2_533450 m_a90; // 0xa90
    void SetMapCameraType(int mode); // 0x00533510
    void InitMapCamera(); // 0x00533450
};

void ECamera_533450::InitMapCamera() // 0x00533450
{
    m_0 = 4;
    SetMapCameraType(2);
    m_a60 = 0.0f;
    m_a64 = 0.0f;
    m_a68 = g_k30000_533450;
    m_a78.Zero();
    m_a80.Zero();
    m_a88.Zero();
    m_a90.Zero();
}

struct EDataArray_637ca0 {
    char pad0[0x30];
    static void *operator new(size_t sz) { return _aligned_malloc(sz, 16); }
    EDataArray_637ca0(const char *name, int a, int b, int c); // 0x0064a460
};

struct EJournalGoal {
    int m_0;                 // 0x00
    EDataArray_637ca0 *m_4;  // 0x04
    int m_8;                 // 0x08
    int m_c[10];             // 0x0c (40 bytes)
    unsigned char m_34;      // 0x34
    char pad35[0xfc - 0x35];
    unsigned char m_fc;      // 0xfc
    unsigned char m_fd;      // 0xfd
    unsigned char m_fe;      // 0xfe
    EJournalGoal(); // 0x00637ca0
};

EJournalGoal::EJournalGoal() // 0x00637ca0
{
    m_34 = 0;
    m_fe = 0;
    m_fd = 0;
    memset(m_c, 0, sizeof(m_c));
    m_4 = new EDataArray_637ca0("Journal Sub Goals", 10, 0, 15);
    m_8 = 0;
    m_fc = 1;
}

struct EColor4_6581e0 {
    float r, g, b, a;
    EColor4_6581e0(float r_, float g_, float b_, float a_) { r = r_; g = g_; b = b_; a = a_; }
};

struct EFadeMgr_6581e0 {
    void Fade(EColor4_6581e0 *c1, const char *s1, EColor4_6581e0 *c2, const char *s2, float f, int a, int b); // 0x00554a60
};

struct ESubMgr_6581e0 {
    void Reset(); // 0x0064d9b0
};

struct EGameApp_6581e0 {
    char pad0[0x88c8];
    ESubMgr_6581e0 *m_88c8; // 0x88c8
    char pad88cc[0x8c68 - 0x88cc];
    EFadeMgr_6581e0 *m_8c68; // 0x8c68
};

extern EGameApp_6581e0 *g_gameApp_6581e0; // 0x0078bc20

struct EMainPage_6581e0 {
    virtual void V0() = 0;
    virtual void V1() = 0;
    virtual void V2() = 0;
    virtual void V3() = 0;
    virtual void V4() = 0;
    virtual void V5() = 0;
    virtual void V6() = 0;
    virtual void V7() = 0;
    virtual void V8() = 0;
    virtual void V9() = 0;
    virtual void V10() = 0;
    virtual void V2C(EMainPage_6581e0 *self, int flag) = 0; // +0x2c
    char pad4[0x768 - 0x04];
    float m_768; // 0x768
    int m_76c;   // 0x76c
    void ResetLogoIntro(); // 0x006581e0
};

void EMainPage_6581e0::ResetLogoIntro() // 0x006581e0
{
    m_768 = 0.0f;
    m_76c = 0;
    V2C(this, 1);
    EColor4_6581e0 c1(0.0f, 0.0f, 0.0f, 1.0f);
    EColor4_6581e0 c2(0.0f, 0.0f, 0.0f, 1.0f);
    g_gameApp_6581e0->m_8c68->Fade(&c2, "", &c1, "", 0.0f, 0, 60);
    g_gameApp_6581e0->m_88c8->Reset();
}

extern "C" __declspec(dllimport) int __stdcall QueryPerformanceCounter(__int64 *lpPerformanceCount);

struct ESubTimer {
    __int64 m_0; // 0x00
    __int64 m_8; // 0x08
    int m_10;    // 0x10
    int m_14;    // 0x14
    void StopTimer(); // 0x006aece0
};

void ESubTimer::StopTimer() // 0x006aece0
{
    m_14 = m_14 - 1;
    if (m_14 == 0) {
        __int64 now;
        QueryPerformanceCounter(&now);
        m_8 = ((double)(now - m_0) < 0.0) ? -(now - m_0) : (now - m_0);
    }
}

struct EVec3_475fb0 {
    float x, y, z;
};

extern EVec3_475fb0 g_vecZero_475fb0; // 0x007952b8

struct ESubObj_475fb0 {
    char pad0[0x60];
    int m_60;           // 0x60
    EVec3_475fb0 m_64;  // 0x64
    EVec3_475fb0 m_70;  // 0x70
    void Init() {
        m_60 = 0;
        m_64 = g_vecZero_475fb0;
        m_70 = g_vecZero_475fb0;
    }
};

struct ERenderObj_475fb0 {
    int m_0;           // 0x00
    int m_4;           // 0x04
    int m_8;           // 0x08
    int m_c;           // 0x0c
    ESubObj_475fb0 m_10; // 0x10
    int m_8c;          // 0x8c
    ERenderObj_475fb0(); // 0x00475fb0
};

ERenderObj_475fb0::ERenderObj_475fb0() // 0x00475fb0
{
    m_4 = 0;
    m_8 = 0;
    m_c = 0;
    m_10.Init();
    m_8c = 0;
}

struct ETypeNode_4207c0 {
    const char *m_0;          // 0x00
    int m_4;                  // 0x04
    int m_8;                  // 0x08
    ETypeNode_4207c0 *m_c;    // 0x0c
};

extern ETypeNode_4207c0 *g_typeHead_4207c0; // 0x007831f4

ETypeNode_4207c0 *FindType_4207c0(const char *name) // 0x004207c0
{
    for (ETypeNode_4207c0 *n = g_typeHead_4207c0; n; n = n->m_c) {
        if (strcmp(name, n->m_0) == 0)
            return n;
    }
    return 0;
}

struct ECurve_6a12d0 {
    float m_0;  // 0x00
    float m_4;  // 0x04
    float m_8;  // 0x08
    float m_c;  // 0x0c
    float m_10; // 0x10
    void SetRamp(float a, float b); // 0x006a12d0
};

void ECurve_6a12d0::SetRamp(float a, float b) // 0x006a12d0
{
    m_0 = a;
    m_4 = b;
    float rem = 1.0f - (m_0 + m_4);
    m_8 = 1.0 / ((m_0 + m_4) * 0.5 + rem);
    m_c = (m_0 * m_8) * 0.5;
    m_10 = (m_4 * m_8) * 0.5;
}

extern int g_luaTag1_5bb850; // 0x0078cbbc
extern int g_luaTag2_5bb850; // 0x0078cbc0

void LuaTagTableRecursive_5bb850(lua_State *L) // 0x005bb850
{
    lua_settag(L, g_luaTag1_5bb850);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        if (lua_type(L, -1) == 4 && lua_tag(L, -1) == g_luaTag2_5bb850)
            LuaTagTableRecursive_5bb850(L);
        lua_settop(L, -2);
    }
}

struct EBaseStream_6ab430 {
    virtual void V0() {}
};

struct ESubStream_6ab430 : public EBaseStream_6ab430 {
    int m_4;            // 0x04
    void *m_8;          // 0x08
    void *m_c;          // 0x0c
    int m_10;           // 0x10
    unsigned char m_14; // 0x14
    static void *operator new(size_t sz) { return _aligned_malloc(sz, 16); }
    ESubStream_6ab430(void *a, void *b, int mode) {
        m_8 = a;
        m_c = b;
        m_10 = 0;
        m_14 = (mode == 1);
    }
};

ESubStream_6ab430 *CreateStream_6ab430(void *a, void *b, int mode) // 0x006ab430
{
    return new ESubStream_6ab430(a, b, mode);
}

struct ELightRec_43a1c0 {
    char pad0[0x90];
};

struct EScene_43a1c0 {
    void UpdateLight(ELightRec_43a1c0 *light); // 0x0040c530
};

struct EDomain_43a1c0 {
    EScene_43a1c0 *m_0; // 0x00
};

struct ELightHeader_43a1c0 {
    char pad0[0xa0];
    unsigned int m_a0; // 0xa0
};

struct EMesh_43a1c0 {
    char pad0[0x18];
    ELightHeader_43a1c0 *m_18; // 0x18
    char pad1c[0x98 - 0x1c];
    ELightRec_43a1c0 *m_98; // 0x98
    EDomain_43a1c0 *GetDomain(); // 0x00437bd0
    void UpdateTriggers(); // 0x0043a1c0
};

void EMesh_43a1c0::UpdateTriggers() // 0x0043a1c0
{
    if (m_18->m_a0 > 0) {
        EScene_43a1c0 *scene = GetDomain()->m_0;
        for (unsigned int i = 0; i < m_18->m_a0; ++i)
            scene->UpdateLight(&m_98[i]);
    }
}

struct EAppDel_5610b0 {
    void DeleteLater(void *obj); // 0x004fa190
};

extern EAppDel_5610b0 *g_gameApp_5610b0; // 0x0078bc20

struct ETKControlHandler_5610b0 {
    char pad0[0x230];
    void *m_230[3]; // 0x230
    void DestroyClaws(); // 0x005610b0
};

void ETKControlHandler_5610b0::DestroyClaws() // 0x005610b0
{
    for (unsigned int i = 0; i < 3; ++i) {
        if (m_230[i]) {
            g_gameApp_5610b0->DeleteLater(m_230[i]);
            m_230[i] = 0;
        }
    }
}

struct ECamera_557970 {
    int m_0; // 0x00
    char pad4[0x544 - 0x04];
    unsigned char m_544_b0 : 1; // 0x544
    void SetPrimaryTarget(int a, int b); // 0x004cf510
    void SetSecondaryTarget(void *ent, int a, int b); // 0x004cf720
    void ResetMode1(); // 0x00557970
};

void ECamera_557970::ResetMode1() // 0x00557970
{
    m_0 = 1;
    SetPrimaryTarget(0, 0);
    SetSecondaryTarget(0, 1, 0);
    m_544_b0 = 0;
}

// =========================================================================
// Batch 9 medium core functions
// =========================================================================

struct EAudioMgr_642390 {
    virtual void V0() = 0;
    virtual void V1() = 0;
    virtual void V2() = 0;
    virtual void V3() = 0;
    virtual void V4() = 0;
    virtual void V5() = 0;
    virtual void V6() = 0;
    virtual void V7() = 0;
    virtual void V8() = 0;
    virtual void V9() = 0;
    virtual void V10() = 0;
    virtual void PlaySound2C(int id, int a, int b) = 0; // +0x2c
};

struct EGameApp_642390 {
    char pad0[0x198];
    EAudioMgr_642390 *m_198; // 0x198
    char pad19c[0x8444 - 0x19c];
    int m_8444; // 0x8444
};

extern EGameApp_642390 *g_gameApp_642390; // 0x0078bc20

struct EScavengerHuntPage_642390 {
    char pad0[0xf0];
    int m_f0; // 0xf0
    char padf4[0x144 - 0xf4];
    unsigned int m_144; // 0x144
    unsigned int GetCount() { return (m_144 >> 5) & 0x7ffffff; }
    void IncrementMenuSelectionRow(); // 0x00642390
};

void EScavengerHuntPage_642390::IncrementMenuSelectionRow() // 0x00642390
{
    if (m_f0 + 8 > (int)GetCount() - 1)
        m_f0 -= 8;
    else
        m_f0 += 8;
    g_gameApp_642390->m_198->PlaySound2C(g_gameApp_642390->m_8444, 0, 0);
}

struct EDebugSub_628c70 {
    ~EDebugSub_628c70(); // 0x0062a9c0
    static void operator delete(void *p) { _aligned_free(p); }
};

struct ETabCtrl {
    int m_0;                   // 0x00
    EDebugSub_628c70 *m_4;     // 0x04
    char pad8[0x10 - 0x08];
    void *m_10;                // 0x10
    void Shutdown(); // 0x00628c70
};

void ETabCtrl::Shutdown() // 0x00628c70
{
    if (m_10) {
        void *p = m_10;
        _aligned_free(p);
        m_10 = 0;
    }
    if (m_4) {
        delete m_4;
        m_4 = 0;
    }
}

struct EMenuPage_6532b0 {
    virtual void V0() = 0;
    virtual void V1() = 0;
    virtual void V2() = 0;
    virtual void V3() = 0;
    virtual void V4() = 0;
    virtual void V5() = 0;
    virtual void V6() = 0;
    virtual void V7() = 0;
    virtual void V8() = 0;
    virtual void V9() = 0;
    virtual void V10() = 0;
    virtual void V11() = 0;
    virtual void V12() = 0;
    virtual void V13() = 0;
    virtual void V38() = 0; // +0x38
    void InitPage(); // 0x006750d0
    void SetMode(int arg); // 0x00675090
};

struct EMenuHost_6532b0 {
    char pad0[0x100];
    EMenuPage_6532b0 *m_100; // 0x100
    char pad104[0x204 - 0x104];
    unsigned char m_204; // 0x204
    void SetCurrent(EMenuPage_6532b0 *page, int notify) {
        m_204 = 1;
        if (notify)
            page->V38();
        m_100 = page;
    }
};

struct EResetSub_6532b0 {
    void Reset(); // 0x0061f310
};

struct EGameApp_6532b0 {
    char pad0[0x8930];
    EResetSub_6532b0 m_8930; // 0x8930
};

extern EGameApp_6532b0 *g_gameApp_6532b0; // 0x0078bc20

struct EUIMenu_6532b0 {
    int m_0; // 0x00
    char pad4[0x1d0 - 0x04];
    EMenuHost_6532b0 *m_1d0; // 0x1d0
    EMenuPage_6532b0 *FindMenu(const char *name); // 0x00654030
    void SaveGame(int arg); // 0x006532b0
};

void EUIMenu_6532b0::SaveGame(int arg) // 0x006532b0
{
    g_gameApp_6532b0->m_8930.Reset();
    m_0 = 1;
    EMenuPage_6532b0 *page = FindMenu("SaveGameMenu");
    if (page) {
        m_1d0->SetCurrent(page, 1);
        page->InitPage();
        page->SetMode(arg);
    }
}

struct EMesh_609560 {
    void SetMaterialFlagRecursive(int flag, int val, int rec); // 0x00439aa0
};

extern const float g_k04_609560; // 0x00713eb4
extern float g_vecZero_609560[3]; // 0x007952b0
extern int g_defaultAction_609560; // 0x0077ea68

struct EThoughtBubbleEntity_609560 {
    char pad0[0xa8];
    EMesh_609560 *m_a8; // 0xa8
    EMesh_609560 *GetMesh() { return m_a8; }
    void SetGlow(float a, float b); // 0x00444ba0
    void SetTexCoordVel(float *v); // 0x004451e0
    void SetFlag(int flag, int val); // 0x00421eb0
    void ChangeAction(int action, int a, int b, int c); // 0x00440b30
    void ResetThoughtBubble(); // 0x00609560
};

void EThoughtBubbleEntity_609560::ResetThoughtBubble() // 0x00609560
{
    GetMesh()->SetMaterialFlagRecursive(0x2000, 1, 0);
    GetMesh()->SetMaterialFlagRecursive(0x10, 0, 0);
    SetGlow(g_k04_609560, 0.0f);
    SetTexCoordVel(g_vecZero_609560);
    SetFlag(1, 0);
    ChangeAction(g_defaultAction_609560, 0, 1, 0);
}

struct EScriptThread_5cbae0 {
    char pad0[0x40];
    void *m_40; // 0x40
};

struct EScriptOwner_5cbae0 {
    char pad0[0x24];
    EScriptThread_5cbae0 *m_24; // 0x24
};

struct EScriptVM_5cbae0 {
    char pad0[0x08];
    EScriptOwner_5cbae0 *m_8; // 0x08
    char padc[0x138 - 0x0c];
    EScriptThread_5cbae0 *m_138[64]; // 0x138
    unsigned int m_238[2]; // 0x238
    bool IsBitSet(unsigned int i) { return (m_238[i >> 5] & (1 << (i & 31))) != 0; }
    void GCThreadCallback(void (*fn)(void *)); // 0x005cbae0
};

void EScriptVM_5cbae0::GCThreadCallback(void (*fn)(void *)) // 0x005cbae0
{
    EScriptThread_5cbae0 *cur = m_8->m_24;
    for (unsigned int i = 0; i < 64; ++i) {
        if (IsBitSet(i)) {
            EScriptThread_5cbae0 *t = m_138[i];
            if (cur != t) {
                void *arg = t->m_40;
                fn(arg);
            }
        }
    }
}

struct EResNode_47c530 {
    ~EResNode_47c530(); // 0x0047b060
    static void operator delete(void *p) { _aligned_free(p); }
};

struct EResListBase_47c530 {
    void *m_head; // 0x00
    ~EResListBase_47c530(); // 0x006a50e0
    EResNode_47c530 *PopFront(); // 0x006a5460
    void *GetHead() { return m_head; }
};

struct EResMgr_47c530 {
    void Flush(int flag); // 0x00481a00
};

struct EGameApp_47c530 {
    char pad0[0x19c];
    EResMgr_47c530 *m_19c; // 0x19c
};

extern EGameApp_47c530 *g_gameApp_47c530; // 0x0078bc20

struct ESceneManager {
    int m_0;                    // 0x00
    EResListBase_47c530 m_4;    // 0x04
    ~ESceneManager(); // 0x0047c530
};

ESceneManager::~ESceneManager() // 0x0047c530
{
    while (m_4.GetHead()) {
        EResNode_47c530 *n = m_4.PopFront();
        delete n;
    }
    g_gameApp_47c530->m_19c->Flush(0);
}

struct ESlotTarget_617890 {
    char pad0[0x64];
    unsigned int m_64; // 0x64
    bool IsDead() { return (m_64 & 3) != 0; }
};

struct EWidgetSlot_617890 {
    unsigned char m_0; // 0x00
    char pad1[0x0c - 0x01];
    ESlotTarget_617890 *m_c; // 0x0c
    char pad10[0x34 - 0x10];
};

struct EUserItems_617890 {
    char pad0[0x104];
    EWidgetSlot_617890 m_slots[5]; // 0x104
    void CleanupReferences(); // 0x00617890
};

void EUserItems_617890::CleanupReferences() // 0x00617890
{
    for (int i = 0; i < 5; ++i) {
        if (m_slots[i].m_0 == 1) {
            if (!m_slots[i].m_c)
                continue;
            if (m_slots[i].m_c->IsDead())
                m_slots[i].m_c = 0;
        }
    }
}

struct ECamFlag_4c5ba0 {
    char pad0[0x530];
    unsigned char m_530_lo : 6;
    unsigned char m_530_b6 : 1;
    void SetFlag6(unsigned char v) { m_530_b6 = v; }
};

struct EPhysMode_4c5ba0 {
    void SetMode(int mode, int flag); // 0x0046b8a0
};

struct EPlayer_4c5ba0 {
    char pad0[0x10];
    EPhysMode_4c5ba0 *m_10; // 0x10
    EPhysMode_4c5ba0 *GetPhysics() { return m_10; }
};

struct EGameApp_4c5ba0 {
    char pad0[0x100];
    float m_100; // 0x100
    float m_104; // 0x104
    char pad108[0x818c - 0x108];
    EPlayer_4c5ba0 *m_818c; // 0x818c
    ECamFlag_4c5ba0 *GetCamera(); // 0x004fa5a0
    EPlayer_4c5ba0 *GetPlayer() { return m_818c; }
};

extern EGameApp_4c5ba0 *g_gameApp_4c5ba0; // 0x0078bc20

struct EBubbleControlHandler_4c5ba0 {
    char pad0[0x594];
    float m_594; // 0x594
    void ResetGameSpeed(); // 0x004c5ba0
};

void EBubbleControlHandler_4c5ba0::ResetGameSpeed() // 0x004c5ba0
{
    g_gameApp_4c5ba0->m_100 = m_594;
    g_gameApp_4c5ba0->m_104 = g_gameApp_4c5ba0->m_100;
    g_gameApp_4c5ba0->GetCamera()->SetFlag6(0);
    g_gameApp_4c5ba0->GetPlayer()->GetPhysics()->SetMode(4, 0);
}

struct EVec3Z_5eaad0 {
    float x, y, z;
    EVec3Z_5eaad0() { z = 0.0f; y = 0.0f; x = 0.0f; }
};

struct EQuadVec_5eaad0 : public EVec3Z_5eaad0 {
    EVec3Z_5eaad0 m_c;      // 0x0c
    int m_18;               // 0x18
    EVec3Z_5eaad0 m_1c;     // 0x1c
    EVec3Z_5eaad0 m_28;     // 0x28
    EQuadVec_5eaad0(); // 0x005eaad0
};

EQuadVec_5eaad0::EQuadVec_5eaad0() // 0x005eaad0
{
}

struct EBitWord_489e20 {
    unsigned int v;
    static void *operator new[](size_t sz) { return _aligned_malloc(sz, 16); }
};

struct EBitArray_489e20 {
    int m_0;               // 0x00
    EBitWord_489e20 *m_4;  // 0x04
    EBitWord_489e20 m_8;   // 0x08
    unsigned int m_c;      // 0x0c
    unsigned int m_10;     // 0x10
    void Alloc(unsigned int count, int unused); // 0x00489e20
};

void EBitArray_489e20::Alloc(unsigned int count, int unused) // 0x00489e20
{
    (void)unused;
    m_10 = count;
    if (count == 0)
        m_c = 0;
    else
        m_c = ((count - 1) >> 5) + 1;
    if (m_c <= 1)
        m_4 = &m_8;
    else
        m_4 = new EBitWord_489e20[m_c];
}

struct EBox6_489a60 {
    int v[6];
};

struct ETree_489a60 {
    void Query(int a, void (*cb)(void), void *ctx, EBox6_489a60 *box); // 0x0069d5a0
};

extern bool BoxTouchesSphereBounds_489a60(EBox6_489a60 *box, void *bounds); // 0x00696240
extern void ColQueryCb_489a60(void); // 0x00489c70

struct EVisibilityTree {
    ETree_489a60 *m_0; // 0x00
    int m_4;           // 0x04
    int m_8;           // 0x08
    unsigned int m_c;  // 0x0c
    EBox6_489a60 m_10; // 0x10
    bool m_28;         // 0x28
    bool BoxVisible(EBox6_489a60 *box, unsigned int mask, void *bounds); // 0x00489a60
};

bool EVisibilityTree::BoxVisible(EBox6_489a60 *box, unsigned int mask, void *bounds) // 0x00489a60
{
    if (BoxTouchesSphereBounds_489a60(box, bounds))
        return true;
    m_c = mask & 0xffbfffff;
    m_10 = *box;
    m_28 = false;
    m_0->Query(0, ColQueryCb_489a60, this, box);
    return m_28;
}

// =========================================================================
// Batch 10 medium core functions
// =========================================================================

struct ELevelPage_65a390 {
    char pad0[0xf0];
    int m_f0; // 0xf0
    char padf4[0x134 - 0xf4];
    int m_134; // 0x134
    void DecrementMenuSelectionRow(); // 0x0065a390
};

void ELevelPage_65a390::DecrementMenuSelectionRow() // 0x0065a390
{
    if (m_f0 > 0) {
        g_gameApp_642390->m_198->PlaySound2C(g_gameApp_642390->m_8444, 0, 0);
        m_f0 -= 1;
    }
    if (m_f0 < m_134)
        m_134 -= 1;
}

struct EAnimTrack_48cc60 {
    char pad0[0x0c];
    float Eval(float t, int flag); // 0x0048d4b0
};

struct EAnimDef_48cc60 {
    unsigned int m_count;       // 0x00
    EAnimTrack_48cc60 *m_tracks; // 0x04
};

struct EBlendAnim_48cc60 {
    EAnimDef_48cc60 *m_0; // 0x00
    float m_vals[71];     // 0x04..0x120
    int *m_120;           // 0x120
    void Reset(); // 0x0048d310
    float *getBlendWeightsInterpolated(float t); // 0x0048cc60
};

float *EBlendAnim_48cc60::getBlendWeightsInterpolated(float t) // 0x0048cc60
{
    Reset();
    if (m_0->m_tracks) {
        for (unsigned int i = 0; i < m_0->m_count; ++i) {
            int slot = m_120[i];
            if (slot != -1)
                m_vals[slot] = m_0->m_tracks[i].Eval(t, 1);
        }
    }
    return m_vals;
}

struct EIdxCache_427d60 {
    int Lookup(int key, int def); // 0x006a6510
    void Insert(int key, int val); // 0x006a63a0
};

struct EIdxEntry_427d60 {
    char pad0[0x10];
    static void *operator new(size_t sz, void *arr, int flag); // 0x00428490
    EIdxEntry_427d60(int key); // 0x004270e0
};

struct EIdxArr_427d60 {
    unsigned int m_countFlags; // 0x00
    int m_4;                   // 0x04
    void *m_8;                 // 0x08
    unsigned int GetCount() { return (m_countFlags >> 5) & 0x7ffffff; }
};

struct EFreezeManager_427d60 {
    char pad0[0x14];
    EIdxArr_427d60 m_14;   // 0x14
    EIdxCache_427d60 m_20; // 0x20
    unsigned short GetClassInfo(int key); // 0x00427d60
};

unsigned short EFreezeManager_427d60::GetClassInfo(int key) // 0x00427d60
{
    int idx = m_20.Lookup(key, -1);
    if (idx == -1) {
        idx = m_14.GetCount();
        new (&m_14, 0) EIdxEntry_427d60(key);
        m_20.Insert(key, idx);
    }
    return (unsigned short)idx;
}

struct EVec3Set_45a000 {
    float x, y, z;
    void SetOne() { x = 1.0f; y = 1.0f; z = 1.0f; }
    void SetHalf(const float &v) { x = v; y = v; z = v; }
};

extern const float g_k8_45a000;
extern const float g_k05_45a000;

struct EModelBlinnInfo {
    int m_0;             // 0x00
    int m_4;             // 0x04
    int m_8;             // 0x08
    EVec3Set_45a000 m_c; // 0x0c
    float m_18;          // 0x18
    EVec3Set_45a000 m_1c; // 0x1c
    EModelBlinnInfo(); // 0x0045a000
};

EModelBlinnInfo::EModelBlinnInfo() // 0x0045a000
{
    m_0 = 0;
    m_4 = 0;
    m_8 = 0;
    m_c.SetOne();
    m_18 = g_k8_45a000;
    m_1c.SetHalf(g_k05_45a000);
}

struct EBaseIdx_427120 {
    char pad0[0x14];
    EBaseIdx_427120(int a); // 0x00428080
};

struct EArrIdx_427120 {
    char pad0[0x0c];
    EArrIdx_427120(int a, int b); // 0x00428230
};

struct ECacheIdxBase_427120 {
    char pad0[0x20];
    ECacheIdxBase_427120(int a); // 0x006a6100
};

struct ECacheIdx_427120 : public ECacheIdxBase_427120 {
    ECacheIdx_427120() : ECacheIdxBase_427120(0) {}
};

extern float g_dist_427120; // 0x00783230

struct EFreezeManager_427120 : public EBaseIdx_427120 {
    EArrIdx_427120 m_14;   // 0x14
    ECacheIdx_427120 m_20; // 0x20
    unsigned char m_40;    // 0x40
    float m_44;            // 0x44
    float m_48;            // 0x48
    int m_4c;              // 0x4c
    int m_50;              // 0x50
    int m_54;              // 0x54
    EFreezeManager_427120(); // 0x00427120
};

EFreezeManager_427120::EFreezeManager_427120() : EBaseIdx_427120(6), m_14(6, 0) // 0x00427120
{
    m_40 = 0;
    m_44 = g_dist_427120 * g_dist_427120;
    m_48 = g_dist_427120 * g_dist_427120;
    m_4c = 0;
    m_50 = 100;
    m_54 = 10;
}

struct EMesh_439920 {
    char pad0[0x48];
    unsigned int m_48;          // 0x48
    int m_4c;                   // 0x4c
    EMesh_439920 **m_50;   // 0x50
    char pad54[0x78 - 0x54];
    void *m_78;                 // 0x78
    char pad7c[0x94 - 0x7c];
    unsigned char m_94_b0 : 1;
    unsigned char m_94_b1 : 1;  // 0x94 bit 1
    unsigned int GetChildCount() { return (m_48 >> 5) & 0x7ffffff; }
    void *GetMesh() { return m_78; }
    bool IsMeshAnimDone(); // 0x00439920
};

bool EMesh_439920::IsMeshAnimDone() // 0x00439920
{
    if (!GetMesh()) {
        for (unsigned int i = 0; i < GetChildCount(); ++i) {
            EMesh_439920 *child = m_50[i];
            if (!child->IsMeshAnimDone())
                return false;
        }
        return true;
    }
    return !m_94_b1;
}

struct EProfScope_42f9c0 {
    unsigned char m_pad;
    EProfScope_42f9c0(const char *name, void *stat); // 0x00680f80
    ~EProfScope_42f9c0(); // 0x00680f90
};

extern int g_profTrails_42f9c0; // 0x00783290

struct ETrailRec_42f9c0 {
    int m_active;
    char pad4[0x54 - 0x04];
    bool IsValid() { return m_active != 0; }
};

struct ETrailTable_42f9c0 {
    char pad0[0x14];
    int m_maxIdx;          // 0x14
    ETrailRec_42f9c0 *m_data; // 0x18
};

struct ELightTrailManager_42f9c0 {
    ETrailTable_42f9c0 *m_0; // 0x00
    void DrawTrail(ETrailRec_42f9c0 *rec); // 0x0042fa50
    void DrawAll(); // 0x0042f9c0
};

void ELightTrailManager_42f9c0::DrawAll() // 0x0042f9c0
{
    EProfScope_42f9c0 prof("Draw Trails", &g_profTrails_42f9c0);
    int idx = 0;
    ETrailRec_42f9c0 *rec = &m_0->m_data[idx];
    for (; idx <= m_0->m_maxIdx; ++idx, ++rec) {
        if (!rec->IsValid())
            continue;
        DrawTrail(rec);
    }
}

struct EWidgetRec_66e070 {
    int m_active;
    char pad4[0x520 - 0x04];
    bool IsValid() { return m_active != 0; }
    void Update(); // 0x0066f3b0
};

struct EWidgetTable_66e070 {
    char pad0[0x10];
    int m_count;             // 0x10
    int m_maxIdx;            // 0x14
    EWidgetRec_66e070 *m_data; // 0x18
};

struct ETutorialBoxManager {
    EWidgetRec_66e070 *m_0;    // 0x00
    int m_4;                   // 0x04
    EWidgetTable_66e070 *m_8;  // 0x08
    void RenderAll(); // 0x0066e070
};

void ETutorialBoxManager::RenderAll() // 0x0066e070
{
    if (!m_8->m_count)
        return;
    EWidgetRec_66e070 *rec = 0;
    int idx = 0;
    rec = m_8->m_data;
    for (; idx <= m_8->m_maxIdx; ++idx, ++rec) {
        if (!rec->IsValid())
            continue;
        if (m_0 == rec)
            rec->Update();
    }
}

struct EVec3_69e670 {
    float x, y, z;
};

int OctantMask_69e670(const EVec3_69e670 *a, const EVec3_69e670 *b) // 0x0069e670
{
    return (a->x < b->x ? 1 : 0) | (a->y < b->y ? 2 : 0) | (a->z < b->z ? 4 : 0);
}

struct EAudioFind_676680 {
    virtual void V0() = 0;
    virtual void V1() = 0;
    virtual void V2() = 0;
    virtual void V3() = 0;
    virtual void V4() = 0;
    virtual void V5() = 0;
    virtual void V6() = 0;
    virtual void V7() = 0;
    virtual int Find20(const char *name) = 0; // +0x20
    virtual void V9() = 0;
    virtual void V10() = 0;
    virtual void Play2C(int id, int a, int b) = 0; // +0x2c
};

struct EGameApp_676680 {
    char pad0[0x198];
    EAudioFind_676680 *m_198; // 0x198
};

extern EGameApp_676680 *g_gameApp_676680; // 0x0078bc20

struct ESaveGamePage_676680 {
    char pad0[0xfb];
    unsigned char m_fb; // 0xfb
    char padfc[0x11c - 0xfc];
    float m_11c; // 0x11c
    void cleanupSaveGameTabs(); // 0x00676700
    ESaveGamePage_676680 *GoBack(); // 0x00676680
};

ESaveGamePage_676680 *ESaveGamePage_676680::GoBack() // 0x00676680
{
    if (m_fb == 1) {
        cleanupSaveGameTabs();
        m_11c = 0.0f;
        m_fb = 0;
    }
    g_gameApp_676680->m_198->Play2C(g_gameApp_676680->m_198->Find20("JournalDown"), 0, 0);
    return this;
}

struct EScavengerHuntPage_6424a0 {
    char pad0[0xf0];
    int m_f0; // 0xf0
    char padf4[0x144 - 0xf4];
    unsigned int m_144; // 0x144
    unsigned int GetCount() { return (m_144 >> 5) & 0x7ffffff; }
    void IncrementTabSelectionColumn(); // 0x006424a0
};

void EScavengerHuntPage_6424a0::IncrementTabSelectionColumn() // 0x006424a0
{
    if (m_f0 < (int)GetCount() - 1)
        m_f0 += 1;
    else
        m_f0 = 0;
    g_gameApp_642390->m_198->PlaySound2C(g_gameApp_642390->m_8444, 0, 0);
}

struct EColor4Set_6413b0 {
    float r, g, b, a;
    void Set(float r_, float g_, float b_, float a_) { r = r_; g = g_; b = b_; a = a_; }
};

struct EMenuPageBase_6413b0 {
    virtual void V0() {}
    EMenuPageBase_6413b0(); // 0x00655fd0
    char pad4[0xe4 - 0x04];
    int m_e4; // 0xe4
    char pade8[0xf0 - 0xe8];
    int m_f0; // 0xf0
    char padf4[0x13c - 0xf4];
    int m_13c; // 0x13c
    int m_140; // 0x140
    EColor4Set_6413b0 m_144; // 0x144
};

struct EQuickPage_6413b0 : public EMenuPageBase_6413b0 {
    EQuickPage_6413b0(); // 0x006413b0
};

EQuickPage_6413b0::EQuickPage_6413b0() // 0x006413b0
{
    m_f0 = 0;
    m_e4 = 0;
    m_13c = 0;
    m_140 = 0;
    m_144.Set(1.0f, 1.0f, 1.0f, 1.0f);
}

struct ETabSlot_55b830 {
    float a;
    float b;
};

extern float g_tabA_55b830; // 0x0078c968
extern float g_tabB_55b830; // 0x0078c96c

struct ESlideshowControlHandler_55b830 {
    char pad0[0x23c];
    int m_23c;               // 0x23c
    int m_240;               // 0x240
    int m_244;               // 0x244
    ETabSlot_55b830 m_248[8]; // 0x248
    char pad288[0x304 - 0x288];
    unsigned char m_304;     // 0x304
    char pad305[0x41c - 0x305];
    float m_41c;             // 0x41c
    void resetSlides(); // 0x0055b830
};

void ESlideshowControlHandler_55b830::resetSlides() // 0x0055b830
{
    if (m_23c == m_240)
        return;
    m_23c = m_240;
    if (m_304)
        m_248[m_23c].a = g_tabA_55b830;
    else
        m_248[m_23c].a = g_tabB_55b830;
    m_41c = 0.0f;
}

struct EBubbleControlHandler_4c5b20 {
    char pad0[0x594];
    float m_594; // 0x594
    void SlowGameSpeed(); // 0x004c5b20
};

void EBubbleControlHandler_4c5b20::SlowGameSpeed() // 0x004c5b20
{
    m_594 = g_gameApp_4c5ba0->m_100;
    g_gameApp_4c5ba0->m_100 = 0.0f;
    g_gameApp_4c5ba0->GetCamera()->SetFlag6(1);
    g_gameApp_4c5ba0->GetPlayer()->GetPhysics()->SetMode(4, 1);
}

// =========================================================================
// Batch 11 medium core functions
// =========================================================================

struct ESubMem_5e20c0 {
    int GetSize(); // 0x006a3b70
};

struct EDataRec_5e20c0 {
    int m_active;          // 0x00
    ESubMem_5e20c0 m_sub;  // 0x04
    char pad8[0x24 - 0x08];
    bool IsValid() { return m_active != 0; }
};

struct EDataTable_5e20c0 {
    char pad0[0x0c];
    int m_cap;             // 0x0c
    int m_count;           // 0x10
    int m_maxIdx;          // 0x14
    EDataRec_5e20c0 *m_data; // 0x18
};

struct EDataMem_5e20c0 {
    EDataTable_5e20c0 *m_0; // 0x00
    int GetMemUsage(); // 0x005e20c0
};

int EDataMem_5e20c0::GetMemUsage() // 0x005e20c0
{
    int total = 0;
    for (int i = 0; i <= m_0->m_maxIdx; ++i) {
        EDataRec_5e20c0 *rec = &m_0->m_data[i];
        if (!rec->IsValid())
            continue;
        total += rec->m_sub.GetSize();
    }
    total += m_0->m_cap * 0x3c;
    return total;
}

extern double GetScriptTime_5ca900(); // 0x005ca8e0
extern char *StrDup_5ca900(const char *s, int tag); // 0x006a6e50

#pragma pack(push, 4)
struct EScriptTimer_5ca900 {
    void *m_0;           // 0x00
    void *m_4;           // 0x04
    char *m_8;           // 0x08
    double m_c;          // 0x0c
    float m_14;          // 0x14
    unsigned short m_18; // 0x18
    EScriptTimer_5ca900(void *a, void *b, float delay, unsigned short id, unsigned short flags, const char *name); // 0x005ca900
};
#pragma pack(pop)

EScriptTimer_5ca900::EScriptTimer_5ca900(void *a, void *b, float delay, unsigned short id, unsigned short flags, const char *name) // 0x005ca900
{
    m_0 = a;
    m_4 = b;
    m_8 = 0;
    m_18 = id;
    m_c = GetScriptTime_5ca900() + delay;
    m_14 = (flags & 1) ? 0.0f : delay;
    if (name)
        m_8 = StrDup_5ca900(name, 4);
}

struct EGameApp_617810 {
    char pad0[0x148];
    float m_148; // 0x148
};

extern EGameApp_617810 *g_gameApp_617810; // 0x0078bc20
extern const float g_k1000_617810;        // 0x00714424
extern const float g_k3000_617810;        // 0x0071442c

struct EUserItems_617810 {
    char pad0[0x1c];
    float m_1c; // 0x1c
    char pad20[0x74 - 0x20];
    float m_74; // 0x74
    char pad78[0x1e8 - 0x78];
    unsigned int m_1e8; // 0x1e8
    void hide(); // 0x00617810
};

void EUserItems_617810::hide() // 0x00617810
{
    if ((m_1e8 & 3) == 3)
        return;
    m_1c -= (float)(g_gameApp_617810->m_148 * 1000.0) / g_k1000_617810;
    m_74 = g_k3000_617810;
    if (m_1c <= 0.0) {
        m_1e8 = 1;
        m_1c = 0.0f;
    }
}

struct EPathAIManager_5e7bc0 {
    int m_0;               // 0x00
    unsigned int m_4;      // 0x04
    int m_8;               // 0x08
    int m_c;               // 0x0c
    void **m_10;           // 0x10
    char pad14[0x24 - 0x14];
    unsigned int m_24;     // 0x24
    unsigned int AddAIObstacle(int unused, void *ptr); // 0x005e7bc0
};

unsigned int EPathAIManager_5e7bc0::AddAIObstacle(int unused, void *ptr) // 0x005e7bc0
{
    (void)unused;
    if (m_4 < 32) {
        for (unsigned int i = 0; i < 32; ++i) {
            if (!m_10[i]) {
                m_10[i] = ptr;
                m_4 += 1;
                unsigned int cnt = m_4;
                m_24 = cnt;
                return i + 0xa000;
            }
        }
    }
    return 0;
}

struct EControlBase_4c9110 {
    void Update(); // 0x004e5e80
};

struct EBubbleControlHandler_4c9110 : public EControlBase_4c9110 {
    char pad0[0x5a0];
    ESlotTarget_617890 *m_5a0; // 0x5a0
    ESlotTarget_617890 *m_5a4; // 0x5a4
    void CleanupReferences(); // 0x004c9110
};

void EBubbleControlHandler_4c9110::CleanupReferences() // 0x004c9110
{
    EControlBase_4c9110::Update();
    if (m_5a0 && m_5a0->IsDead())
        m_5a0 = 0;
    if (m_5a4 && m_5a4->IsDead())
        m_5a4 = 0;
}

struct EBubbleMultiRadialGrid_4bf170 {
    char pad0[0x8d];
    unsigned char m_8d; // 0x8d
    unsigned char m_8e; // 0x8e
    char pad8f;
    int m_90;           // 0x90
    int m_94;           // 0x94
    int m_98;           // 0x98
    const char *GetRightText(); // 0x004bf170
};

const char *EBubbleMultiRadialGrid_4bf170::GetRightText() // 0x004bf170
{
    if (m_90 < m_98 - 1) {
        if (m_8e && m_90 == m_98 - 2)
            return "Emo Tags";
        if (m_8d && m_90 == 0)
            return "Items";
        return "Default";
    } else {
        return "Powers";
    }
}

struct ERefreshable_62d790 {
    virtual void V0() = 0;
    virtual void V1() = 0;
    virtual void V2() = 0;
    virtual void V3() = 0;
    virtual void V4() = 0;
    virtual void V5() = 0;
    virtual void V6() = 0;
    virtual void V7() = 0;
    virtual void V8() = 0;
    virtual void V9() = 0;
    virtual void V10() = 0;
    virtual void V11() = 0;
    virtual void V12() = 0;
    virtual void V13() = 0;
    virtual void V14() = 0;
    virtual void V3C() = 0; // +0x3c
};

struct EInGamePage_62d790 : public ERefreshable_62d790 {
    char pad4[0x15c - 0x04];
    ERefreshable_62d790 *m_15c; // 0x15c
    ERefreshable_62d790 *m_160; // 0x160
    ERefreshable_62d790 *m_164; // 0x164
    ERefreshable_62d790 *m_168; // 0x168
    void ResetAllMenuSelection(); // 0x0062d790
};

void EInGamePage_62d790::ResetAllMenuSelection() // 0x0062d790
{
    V3C();
    m_15c->V3C();
    m_160->V3C();
    m_164->V3C();
    m_168->V3C();
}

struct EFileMgr_513c30 {
    const char *NextName(const char *prefix, const char *ext, int flags); // 0x006a70c0
    const char *ResolvePath(const char *path, int flags, int a, int b);   // 0x006a8ca0
};

extern EFileMgr_513c30 *g_fileMgr_513c30; // 0x00781d90

struct ERendererSS_513c30 {
    void SaveBMP(int slot, const char *path); // 0x0067aa10
};

struct EGameApp_513c30 {
    char pad0[0x194];
    ERendererSS_513c30 *m_194; // 0x194
};

extern EGameApp_513c30 *g_gameApp_513c30; // 0x0078bc20

struct GameApp_513c30 {
    char pad0[0xc1];
    unsigned char m_c1; // 0xc1
    bool CaptureHighResTiles(); // 0x00513cb0
    void ConvertTilesToScreenShot(const char *path); // 0x005143e0
    void CaptureScreenShot(); // 0x00513c30
};

void GameApp_513c30::CaptureScreenShot() // 0x00513c30
{
    const char *name = g_fileMgr_513c30->NextName("LiPo_SS", "bmp", 4);
    if (!m_c1) {
        g_gameApp_513c30->m_194->SaveBMP(-2, g_fileMgr_513c30->ResolvePath(name, 4, 0, 0));
    } else {
        if (!CaptureHighResTiles())
            return;
        ConvertTilesToScreenShot(name);
    }
}

struct ERendererTex_50d220 {
    void *CreateTexture(int a, int b, int c, int d, int e, int f); // 0x006846c0
    unsigned int *LockTexture(void *tex, int a, int b, int c, int d); // 0x00684e50
    void UnlockTexture(void *tex, int a, int b, int c); // 0x006850a0
};

struct GameApp_50d220 {
    char pad0[0x194];
    ERendererTex_50d220 *m_194; // 0x194
    void *createNullBumpmapTexture(); // 0x0050d220
};

void *GameApp_50d220::createNullBumpmapTexture() // 0x0050d220
{
    void *tex = 0;
    tex = m_194->CreateTexture(0, 1, 1, 1, 0, 0);
    if (!tex)
        return 0;
    unsigned int *px = m_194->LockTexture(tex, 0, 0, 0, 0);
    *px = 0xff7f7fff;
    m_194->UnlockTexture(tex, 0, 1, 0);
    return tex;
}

struct EMessageBox_670880 {
    char pad0[0x118];
    int m_118; // 0x118
    int m_11c; // 0x11c
    void IncrementMenuSelectionRow(); // 0x00670880
};

void EMessageBox_670880::IncrementMenuSelectionRow() // 0x00670880
{
    m_118 += 1;
    if (m_118 >= m_11c)
        m_118 = m_11c - 1;
    else
        g_gameApp_642390->m_198->PlaySound2C(g_gameApp_642390->m_8444, 0, 0);
}

struct EScriptVM_5cdf30 {
    char pad0[0x138];
    void *m_138[64];       // 0x138
    unsigned int m_238[2]; // 0x238
    bool IsBitSet(unsigned int i) { return (m_238[i >> 5] & (1 << (i & 31))) != 0; }
    int GetNumFreeThreads(); // 0x005cdf30
};

int EScriptVM_5cdf30::GetNumFreeThreads() // 0x005cdf30
{
    int count = 0;
    for (unsigned int i = 0; i < 64; ++i) {
        unsigned int idx = i;
        if (!IsBitSet(idx) && m_138[idx])
            count += 1;
    }
    return count;
}

struct ERendererPass_522620 {
    void SetVertexShader(int vs); // 0x0067ec20
    void SetPixelShader(int ps);  // 0x0067ed00
    void SetTextureStates(int a, int b); // 0x00685430
};

struct EPassSlot_522620 {
    int m_vs; // 0x00
    char pad4[0x14b8 - 0x04];
};

extern float g_screenColor_522620[4]; // 0x00791508

struct GameApp_522620 {
    char pad0[0x194];
    ERendererPass_522620 *m_194; // 0x194
    char pad198[0x238 - 0x198];
    int m_238;                   // 0x238
    char pad23c[0x49c - 0x23c];
    EPassSlot_522620 m_passes[5]; // 0x49c
    char pad_tail[0x7fb0 - (0x49c + 5 * 0x14b8)];
    int m_7fb0;                  // 0x7fb0
    void SetMaterialVertexConstants(float *c); // 0x0051d050
    void SetProjectionVertexConstants();  // 0x0051d080
    void SetShaderVertexColor(); // 0x00522620
};

void GameApp_522620::SetShaderVertexColor() // 0x00522620
{
    int idx = m_238;
    m_194->SetVertexShader(m_passes[idx].m_vs);
    SetMaterialVertexConstants(g_screenColor_522620);
    SetProjectionVertexConstants();
    m_194->SetPixelShader(m_7fb0);
    m_194->SetTextureStates(0, 0);
}

struct EOutStream_4f18c0 {
    virtual void __cdecl Printf(const char *fmt, ...) = 0; // +0x00
    virtual void V1() = 0;                                  // +0x04
    virtual void Indent(int n) = 0;                         // +0x08
};

struct GameApp_4f18c0 {
    char pad0[0x9030];
    int m_9030; // 0x9030
    void ShowDebugAnimCompression(EOutStream_4f18c0 *out); // 0x004f18c0
};

void GameApp_4f18c0::ShowDebugAnimCompression(EOutStream_4f18c0 *out) // 0x004f18c0
{
    out->Printf("Anim Compression Info");
    out->Indent(1);
    out->Printf("Total Position Keys removed = %i", m_9030);
    int diff = m_9030 * 16;
    out->Printf("Memory size difference = %i", diff);
}

extern unsigned char g_btn0_4c6220; // 0x00787930
extern unsigned char g_btn1_4c6220; // 0x00787931
extern unsigned char g_btn2_4c6220; // 0x00787932

struct EBubbleControlHandler_4c6220 {
    void UpdateButtonStatus(int btn, int val); // 0x004c6220
};

void EBubbleControlHandler_4c6220::UpdateButtonStatus(int btn, int val) // 0x004c6220
{
    if (val < (btn == 7 ? 0x30 : 0x20)) {
        if (btn == 5)
            g_btn1_4c6220 = 0;
        else if (btn == 2)
            g_btn0_4c6220 = 0;
        else if (btn == 7)
            g_btn2_4c6220 = 0;
    } else {
        if (btn == 5)
            g_btn1_4c6220 = 1;
        else if (btn == 2)
            g_btn0_4c6220 = 1;
        else if (btn == 7)
            g_btn2_4c6220 = 1;
    }
}

// =========================================================================
// Batch 12 core functions (63.00% milestone mega-batch)
// =========================================================================

extern void FreeFileName_41ec80(char *p, int tag, int flag); // 0x006a6e30

struct EFileNames_41ec80 {
    char *m_0;
    char *m_4;
    char *m_8;
    void FreeAll(); // 0x0041ec80
};

void EFileNames_41ec80::FreeAll() // 0x0041ec80
{
    if (m_0) {
        FreeFileName_41ec80(m_0, 0x1a, 1);
        m_0 = 0;
    }
    if (m_4) {
        FreeFileName_41ec80(m_4, 0x1a, 1);
        m_4 = 0;
    }
    if (m_8) {
        FreeFileName_41ec80(m_8, 0x1a, 1);
        m_8 = 0;
    }
}

struct ESaveGamePage_675010 {
    char pad0[0xf0];
    int m_f0; // 0xf0
    char padf4[0x100 - 0xf4];
    ESaveGamePage_675010 *m_100; // 0x100
    char pad104[0x125 - 0x104];
    unsigned char m_125; // 0x125
    void DecrementMenuSelectionRow(); // 0x00675010
};

void ESaveGamePage_675010::DecrementMenuSelectionRow() // 0x00675010
{
    if (m_125)
        return;
    if (m_100 == this && m_f0 > 0) {
        g_gameApp_642390->m_198->PlaySound2C(g_gameApp_642390->m_8444, 0, 0);
        m_f0 -= 1;
    }
}

struct EPathAIManager_5e7b40 {
    unsigned int m_0;  // 0x00
    int m_4;           // 0x04
    int m_8;           // 0x08
    void **m_c;        // 0x0c
    char pad10[0x20 - 0x10];
    unsigned int m_20; // 0x20
    unsigned int AddAIBoid(int unused, void *ptr); // 0x005e7b40
};

unsigned int EPathAIManager_5e7b40::AddAIBoid(int unused, void *ptr) // 0x005e7b40
{
    (void)unused;
    if (m_0 < 32) {
        for (unsigned int i = 0; i < 32; ++i) {
            if (!m_c[i]) {
                m_c[i] = ptr;
                m_0 += 1;
                unsigned int cnt = m_0;
                m_20 = cnt;
                return i + 0x8000;
            }
        }
    }
    return 0;
}

struct ETabList_4c47d0 {
    char pad0[0x1c];
    int m_1c; // 0x1c
    int m_20; // 0x20
    char pad24[0x8c - 0x24];
    unsigned char m_8c; // 0x8c
    char pad8d[3];
    int m_90; // 0x90
    int m_94; // 0x94
    int m_98; // 0x98
    int m_9c[16]; // 0x9c
    void Select(int idx); // 0x004c47d0
};

void ETabList_4c47d0::Select(int idx) // 0x004c47d0
{
    m_20 = idx;
    if (m_20 >= m_1c)
        m_20 = m_1c - 1;
    m_90 = 0;
    while (idx > m_9c[m_90])
        m_90 += 1;
    m_8c = 1;
}

struct EGoalBase_63ba80 {
    virtual void V0() {}
};

struct EGoalArr_63ba80 {
    char pad0[0x0c];
    EGoalArr_63ba80(int a, int b); // 0x00484550
};

struct EGameSheet : public EGoalBase_63ba80 {
    int m_4;            // 0x04
    int m_8;            // 0x08
    int m_c;            // 0x0c
    EGoalArr_63ba80 m_10; // 0x10
    char pad1c[4];
    unsigned char m_20; // 0x20
    char pad21[0x11f - 0x21];
    unsigned char m_11f; // 0x11f
    unsigned char m_120; // 0x120
    unsigned char m_121; // 0x121
    char pad122[2];
    int m_124;          // 0x124
    char pad128[0x134 - 0x128];
    int m_134;          // 0x134
    EGameSheet(); // 0x0063ba80
};

EGameSheet::EGameSheet() : m_10(0, 0) // 0x0063ba80
{
    m_4 = 0;
    m_11f = 0;
    m_20 = 0;
    m_124 = 0;
    m_120 = 0;
    m_134 = 0;
    m_121 = 0;
}

extern "C" {
    __declspec(dllimport) void *__stdcall CreateWindowExA(unsigned long exStyle, const char *cls, const char *title, unsigned long style, int x, int y, int w, int h, void *parent, void *menu, void *inst, void *param);
    __declspec(dllimport) void *__stdcall LoadBitmapA(void *inst, const char *name);
    __declspec(dllimport) int __stdcall SendMessageA(void *hwnd, unsigned int msg, unsigned int wparam, long lparam);
}

struct ESplashWnd_615ad0 {
    int m_0;    // 0x00
    int m_4;    // 0x04
    int m_8;    // 0x08
    void *m_c;  // 0x0c
    void *m_10; // 0x10
    void Create(void *hInst, void *parent, unsigned short iconId); // 0x00615ad0
};

void ESplashWnd_615ad0::Create(void *hInst, void *parent, unsigned short iconId) // 0x00615ad0
{
    m_c = parent;
    m_10 = CreateWindowExA(8, "STATIC", "Psychonauts", 0x8000000e, 0, 0, 0, 0, m_c, 0, hInst, 0);
    SendMessageA(m_10, 0x172, 0, (long)LoadBitmapA(hInst, (const char *)(unsigned int)iconId));
    m_4 = 0;
}

struct ETrailList_600c30 {
    void *m_head;
    void *PopFront(); // 0x006a5460
    void *GetHead() { return m_head; }
    void *Pop() { return PopFront(); }
};

struct ETrailHost_600c30 {
    char pad0[0x60];
    ETrailList_600c30 m_60; // 0x60
};

struct ETrailSys_600c30 {
    void Detach(void *p); // 0x0042ca60
    void Destroy(void *p); // 0x0042c8c0
};

struct EGameApp_600c30 {
    char pad0[0x1b8];
    ETrailSys_600c30 *m_1b8; // 0x1b8
};

extern EGameApp_600c30 *g_gameApp_600c30; // 0x0078bc20

struct ETelekinesisEntity_600c30 {
    char pad0[0xa8];
    ETrailHost_600c30 *m_a8; // 0xa8
    char padac[0x15e - 0xac];
    unsigned char m_15e; // 0x15e
    void DeleteLight(); // 0x00600c30
};

void ETelekinesisEntity_600c30::DeleteLight() // 0x00600c30
{
    if (!m_15e)
        return;
    while (m_a8->m_60.GetHead()) {
        void *p = m_a8->m_60.Pop();
        g_gameApp_600c30->m_1b8->Detach(p);
        g_gameApp_600c30->m_1b8->Destroy(p);
    }
}

struct ELoader_52d290 {
    char pad0[0x4c];
    void *m_4c;          // 0x4c
    unsigned char m_50;  // 0x50
    char pad51[0xd4 - 0x51];
    float m_d4;          // 0xd4
    int m_d8;            // 0xd8
    static void *operator new(size_t sz) { return _aligned_malloc(sz, 16); }
    ELoader_52d290(); // 0x0052d060
    void Shutdown(); // 0x0052e300
};

extern ELoader_52d290 *g_loader_52d290; // 0x0078c7f0

bool InitLoader_52d150() // 0x0052d150
{
    if (!g_loader_52d290)
        g_loader_52d290 = new ELoader_52d290();
    if (g_loader_52d290) {
        g_loader_52d290->m_d4 = 0.0f;
        g_loader_52d290->m_d8 = 0;
    }
    return true;
}

struct ELightArr_42c800 {
    ~ELightArr_42c800(); // 0x0042dcd0
    static void operator delete(void *p) { _aligned_free(p); }
};

struct EListNode_42c800 {
    char pad0[0x18];
    ~EListNode_42c800(); // 0x006a50e0
};

struct ELightManager_42c800 {
    EListNode_42c800 m_0;  // 0x00
    EListNode_42c800 m_18; // 0x18
    EListNode_42c800 m_30; // 0x30
    ELightArr_42c800 *m_48; // 0x48
    ~ELightManager_42c800(); // 0x0042c800
};

ELightManager_42c800::~ELightManager_42c800() // 0x0042c800
{
    delete m_48;
    m_48 = 0;
}

extern int g_profGlare_511e40; // 0x0078be70
extern int g_clearCol_511e40;  // 0x0079155c

struct ERendererClr_511e40 {
    void Clear(void *col, int a, int b, int c, float z); // 0x0067f980
};

struct GameApp_511e40 {
    char pad0[0x7a];
    unsigned char m_7a; // 0x7a
    char pad7b[0x194 - 0x7b];
    ERendererClr_511e40 *m_194; // 0x194
    char pad198[0x8128 - 0x198];
    void *m_8128; // 0x8128
    void BlitTextureFiltered(void *tex, int a, int b, int c, int d, int e, int f, int g); // 0x00516700
    void renderGlareToScreen(int a, int b); // 0x00511e40
};

void GameApp_511e40::renderGlareToScreen(int a, int b) // 0x00511e40
{
    EProfScope_42f9c0 prof("Glare To Screen", &g_profGlare_511e40);
    if (m_7a)
        m_194->Clear(&g_clearCol_511e40, 1, 0, 0, 1.0f);
    BlitTextureFiltered(m_8128, -1, 5, 1, a, b, 0, 0);
}

struct EPropState_43d520 {
    char pad0[0x34];
    unsigned char m_34_b0 : 1; // 0x34
    ~EPropState_43d520() {}
    static void operator delete(void *p) { _aligned_free(p); }
    bool DecRef(); // 0x0043d5a0
    EPropState_43d520 *Release(); // 0x0043d520
};

extern EPropState_43d520 g_defaultPropState_43d520; // 0x0078347c

EPropState_43d520 *EPropState_43d520::Release() // 0x0043d520
{
    if (this != &g_defaultPropState_43d520 && m_34_b0 && DecRef()) {
        delete this;
        return &g_defaultPropState_43d520;
    }
    return this;
}

struct EBubbleMultiRadialGrid {
    char pad0[0x8d];
    unsigned char m_8d; // 0x8d
    unsigned char m_8e; // 0x8e
    char pad8f;
    int m_90;           // 0x90
    int m_94;           // 0x94
    int m_98;           // 0x98
    const char *GetLeftText(); // 0x004bf100
};

const char *EBubbleMultiRadialGrid::GetLeftText() // 0x004bf100
{
    if (m_90 > 0) {
        if (m_8d && m_90 == 1)
            return "Poppers";
        if (m_8e && m_90 == m_98 - 1)
            return "Items";
        return "Default";
    } else {
        return 0;
    }
}

struct EListSet_627520 {
    int GetItemCount(int col); // 0x00628c00
    void Select(int col, int row, int idx); // 0x00628210
};

struct EInGameDebugPage_627520 {
    char pad0[0xf0];
    int m_f0; // 0xf0
    char padf4[0x130 - 0xf4];
    EListSet_627520 *m_130; // 0x130
    int m_134; // 0x134
    int m_138; // 0x138
    void DrawMenu(); // 0x00627520
};

void EInGameDebugPage_627520::DrawMenu() // 0x00627520
{
    int count = m_130->GetItemCount(m_134);
    if (m_f0 >= count)
        m_f0 = count;
    m_130->Select(m_134, m_138, m_f0);
}

struct EHealthBar_615fe0 {
    int m_0;           // 0x00
    int m_4;           // 0x04
    float m_8;         // 0x08
    float m_c;         // 0x0c
    EVec2_533450 m_10; // 0x10
    float m_18;        // 0x18
    float m_1c;        // 0x1c
    int m_20;          // 0x20
    int m_24;          // 0x24
    int m_28;          // 0x28
    float m_2c;        // 0x2c
    EHealthBar_615fe0(); // 0x00615fe0
};

EHealthBar_615fe0::EHealthBar_615fe0() // 0x00615fe0
{
    m_4 = 0;
    m_c = 1.0f;
    m_18 = 0.0f;
    m_1c = 1.0f;
    m_28 = 0;
    m_10.Zero();
    m_2c = 0.0f;
    m_24 = 1;
    m_8 = 0.0f;
}

struct EColorAnimBase_5f66e0 {
    virtual void V0() {}
};

struct ERBTorqueSpring_5f66e0 : public EColorAnimBase_5f66e0 {
    int m_4;
    int m_8;
    EColor4Set_6413b0 m_c; // 0x0c
    void SetK(float f); // 0x005f6750
    void SetB(float f); // 0x005f6790
    ERBTorqueSpring_5f66e0(float r, float g, float b, float a, float f1, float f2); // 0x005f66e0
};

ERBTorqueSpring_5f66e0::ERBTorqueSpring_5f66e0(float r, float g, float b, float a, float f1, float f2) // 0x005f66e0
{
    m_c.Set(r, g, b, a);
    SetK(f1);
    SetB(f2);
}

struct EJournalDisplay_622450 {
    char pad0[0x10];
    int m_10;           // 0x10
    EVec2_533450 m_14;  // 0x14
    EVec2_533450 m_1c;  // 0x1c
    float m_24;         // 0x24
    unsigned char m_28; // 0x28
    char pad29[3];
    float m_2c;         // 0x2c
    char pad30[0x130 - 0x30];
    int m_130;          // 0x130
    char pad134[0x140 - 0x134];
    float m_140;        // 0x140
    void UnloadLevel(); // 0x00622450
};

void EJournalDisplay_622450::UnloadLevel() // 0x00622450
{
    m_10 = 0;
    m_14.Zero();
    m_1c.Zero();
    m_24 = 0.0f;
    m_28 = 0;
    m_2c = 0.0f;
    m_130 = 0;
    m_140 = 0.0f;
}

struct EQueuedReloadAnim_40b3b0 {
    char pad0[0x14];
    int m_14;
    int m_18;
    int m_1c;
    int m_20;
    int m_24;
    int m_28;
    int m_2c;
    int m_30;
    int m_34;
    int m_38;
    int m_3c;
    unsigned char m_40;
    void Construct_0040b3b0(); // 0x0040b3b0
};

void EQueuedReloadAnim_40b3b0::Construct_0040b3b0() // 0x0040b3b0
{
    m_14 = 0;
    m_18 = 0;
    m_1c = 0;
    m_20 = 0;
    m_28 = 0;
    m_2c = 0;
    m_30 = 0;
    m_34 = 0;
    m_38 = 0;
    m_3c = 0;
    m_40 = 1;
}

struct EProfileSlot_551570 {
    char pad0[0x230];
    unsigned char m_230; // 0x230 (+0x14 = 0x244)
    char pad231[0x1724 - 0x231];
    void Save(); // 0x005536f0
};

struct EProfileMgr_551570 {
    char pad0[0x0c];
    int m_c; // 0x0c
    int m_10;
    EProfileSlot_551570 m_slots[3]; // 0x14
    EProfileSlot_551570 *GetCurrent() { return &m_slots[m_c]; }
};

struct ESubFlag_551570 {
    char pad0[0x238];
    unsigned char m_238; // 0x238
};

struct EGameApp_551570 {
    char pad0[0x88c4];
    ESubFlag_551570 *m_88c4; // 0x88c4
    char pad88c8[0x8c80 - 0x88c8];
    EProfileMgr_551570 *m_8c80; // 0x8c80
};

extern EGameApp_551570 *g_gameApp_551570; // 0x0078bc20

struct ELoadSaveGame_551570 {
    char pad0[0x0c];
    int m_c; // 0x0c
    void SetCurrentProfile(int val); // 0x00551570
};

void ELoadSaveGame_551570::SetCurrentProfile(int val) // 0x00551570
{
    m_c = val;
    g_gameApp_551570->m_8c80->GetCurrent()->m_230 = g_gameApp_551570->m_88c4->m_238;
    g_gameApp_551570->m_8c80->GetCurrent()->Save();
}

struct EPlayerCtrl_4c48a0 {
    char pad0[0x80];
    void *m_80; // 0x80
    void *Get80() { return m_80; }
};

extern unsigned char g_actionFlags_4c48a0[64]; // 0x0077f248

struct EBubbleControlHandler_4c48a0 {
    char pad0[0x276];
    unsigned char m_276; // 0x276
    char pad277;
    int m_278; // 0x278
    int GetSpindlePosition(int id); // 0x004c5870
    EPlayerCtrl_4c48a0 *GetPlayerControl(); // 0x004e5d90
    bool ActivatePsiPower(int id); // 0x004c48a0
};

bool EBubbleControlHandler_4c48a0::ActivatePsiPower(int id) // 0x004c48a0
{
    m_278 = GetSpindlePosition(id);
    m_276 = 0;
    if (g_actionFlags_4c48a0[id] && !GetPlayerControl()->Get80())
        m_278 = -1;
    return m_278 != -1;
}

struct ESlot34_428320 {
    unsigned short m_flags;
    char pad2[0x34 - 0x02];
};

struct ESlotArr_428320 {
    unsigned int m_countFlags; // 0x00
    int m_4;                   // 0x04
    ESlot34_428320 *m_data;    // 0x08
};

struct ESlotIter_428320 {
    ESlotArr_428320 *m_arr; // 0x00
    unsigned int m_idx;     // 0x04
    ESlotIter_428320 &Next(); // 0x00428320
};

ESlotIter_428320 &ESlotIter_428320::Next() // 0x00428320
{
    while (1) {
        m_idx += 1;
        if (m_idx >= ((m_arr->m_countFlags >> 5) & 0x7ffffff)) {
            m_idx = (m_arr->m_countFlags >> 5) & 0x7ffffff;
            break;
        }
        if ((m_arr->m_data[m_idx].m_flags & 1) == 0)
            break;
    }
    return *this;
}

struct ESlot8_488a30 {
    int m_0;
    unsigned short m_flags;
    unsigned short m_6;
};

struct ESlotArr8_488a30 {
    unsigned int m_countFlags; // 0x00
    int m_4;                   // 0x04
    ESlot8_488a30 *m_data;     // 0x08
};

struct ESlotIter8_488a30 {
    ESlotArr8_488a30 *m_arr; // 0x00
    unsigned int m_idx;      // 0x04
    ESlotIter8_488a30 &Next(); // 0x00488a30
};

ESlotIter8_488a30 &ESlotIter8_488a30::Next() // 0x00488a30
{
    while (1) {
        m_idx += 1;
        if (m_idx >= ((m_arr->m_countFlags >> 5) & 0x7ffffff)) {
            m_idx = (m_arr->m_countFlags >> 5) & 0x7ffffff;
            break;
        }
        if ((m_arr->m_data[m_idx].m_flags & 1) == 0)
            break;
    }
    return *this;
}

struct EMessageBox {
    char pad0[0x0c];
    int m_c;            // 0x0c
    unsigned int m_10;  // 0x10
    char pad14[0x118 - 0x14];
    int m_118;          // 0x118
    void ItemSelected(); // 0x006709e0
};

void EMessageBox::ItemSelected() // 0x006709e0
{
    if (m_10 & 1) {
        if (m_118 == 0)
            m_c = 0;
        else if (m_118 == 1)
            m_c = 1;
    } else if (m_10 & 2) {
        m_c = 2;
    } else if (m_10 & 4) {
        m_c = 2;
    }
}

struct EOptSub_66b930 {
    char pad0[0xb0];
    static void *operator new(size_t sz) { return _aligned_malloc(sz, 16); }
    EOptSub_66b930(void *parent); // 0x0066adc0
};

struct EPCOptionsPage_66b930 {
    char pad0[0x130];
    EOptSub_66b930 *m_130; // 0x130
    void SetTitle(const char *s); // 0x00656ce0
    void SetName(const char *s);  // 0x00656c50
    void SetOwner(void *owner);   // 0x00656400
    void StartUp(void *owner); // 0x0066b930
};

void EPCOptionsPage_66b930::StartUp(void *owner) // 0x0066b930
{
    SetTitle("MainMenu");
    SetName("OptionsMenu");
    SetOwner(owner);
    m_130 = new EOptSub_66b930(this);
}

struct EResUnload_4ffca0 {
    void Unload(int id, bool flag); // 0x00483320
};

struct EMeshMgr_4ffca0 {
    void Unload(int id); // 0x00455320
};

struct EScriptUnload_4ffca0 {
    void Unload(int id, int flag); // 0x005cd2c0
};

extern EMeshMgr_4ffca0 *g_meshMgr_4ffca0; // 0x00783a30
extern void CreateMeshManager_4ffca0();   // 0x00454b10

struct GameApp_4ffca0 {
    char pad0[0xe5];
    unsigned char m_e5; // 0xe5
    char pade6[0x19c - 0xe6];
    EResUnload_4ffca0 *m_19c; // 0x19c
    char pad1a0[0x9583 - 0x1a0];
    unsigned char m_9583; // 0x9583
    char pad9584[0x9a34 - 0x9584];
    EScriptUnload_4ffca0 m_9a34; // 0x9a34
    void LoadIndividualPackFiles(int id, bool flag); // 0x004ffca0
};

void GameApp_4ffca0::LoadIndividualPackFiles(int id, bool flag) // 0x004ffca0
{
    if (!m_e5 && m_9583) {
        m_19c->Unload(id, flag);
        if (!g_meshMgr_4ffca0)
            CreateMeshManager_4ffca0();
        g_meshMgr_4ffca0->Unload(id);
        m_9a34.Unload(id, 0);
    }
}

extern "C" __declspec(dllimport) void qsort(void *base, size_t num, size_t width, int (__cdecl *cmp)(const void *, const void *));
extern int __cdecl SortCmp_6a7320(const void *a, const void *b); // 0x006a7390

struct ESortItem_6a7320 {
    float m_min[6]; // 0x00
    float m_max[6]; // 0x18
    char pad30[0x4c - 0x30];
    float m_key;    // 0x4c
};

void SortByAxis_6a7320(ESortItem_6a7320 **items, unsigned int count, int axis, bool useMax) // 0x006a7320
{
    int off = useMax ? 0x18 : 0;
    for (unsigned int i = 0; i < count; ++i) {
        float key = ((float *)((char *)items[i] + off))[axis];
        items[i]->m_key = key;
    }
    qsort(items, count, 4, SortCmp_6a7320);
}

extern const float g_kEps_494d40; // 0x00705690

struct ESkelAnim_494d40 {
    char pad0[0x48];
    unsigned char m_48_lo : 3;
    unsigned char m_48_b3 : 1;
    unsigned char m_48_b4 : 1;
    char pad49[0x54 - 0x49];
    float m_54; // 0x54
    void StartBlendOut(float dur); // 0x00494d40
};

void ESkelAnim_494d40::StartBlendOut(float dur) // 0x00494d40
{
    m_48_b4 = 0;
    if (!m_48_b3) {
        m_48_b3 = 1;
        m_54 = 1.0f / (g_kEps_494d40 > dur ? g_kEps_494d40 : dur);
    }
}

// =========================================================================
// Batch 13 core engine helper functions
// =========================================================================

// 1. 0x004c39e0 (109 B)
struct ECurve_4c39e0 {
    void SetRamp(float a, float b);
};
struct ERampInit_4c39e0 {
    char pad0[0x40];
    float m_40;
    float m_44;
    float m_48;
    char pad4c[0x50 - 0x4c];
    ECurve_4c39e0 m_50;
    char pad51[0x64 - 0x51];
    ECurve_4c39e0 m_64;
    char pad65[0x78 - 0x65];
    float m_78;
    float m_7c;
    void Reset(); // 0x004c39e0
};

void ERampInit_4c39e0::Reset() // 0x004c39e0
{
    m_64.SetRamp(0.5f, 0.5f);
    m_50.SetRamp(0.25f, 0.0f);
    m_44 = 0.0f;
    m_40 = 0.0f;
    m_7c = 0.0f;
    m_78 = 0.0f;
    m_48 = 0.0f;
}

// 2. 0x00452730 (109 B)
extern int g_keyA_452730[2];
extern int g_keyB_452730[2];
extern int g_keyCount_452730;
struct EMeshFrag_452730 {
    void separateGlobalLighting(); // 0x00452730
};

void EMeshFrag_452730::separateGlobalLighting() // 0x00452730
{
    int prev = g_keyA_452730[0];
    g_keyA_452730[0] = (g_keyB_452730[0] == 1) ? 10 : ((g_keyB_452730[0] != 2) + 11);
    g_keyB_452730[0] = 0;
    g_keyA_452730[1] = prev;
    g_keyB_452730[1] = 0;
    g_keyCount_452730 += 1;
}

// 3. 0x006a70c0 (108 B) - Issue #75 EFileManager::NextName
extern "C" __declspec(dllimport) int __cdecl sprintf(char *buf, const char *fmt, ...);
extern char g_nextNameBuf_6a70c0[256];
struct EFileManager_6a70c0 {
    bool FileExists(const char *path, int flags);
    const char *NextName(const char *prefix, const char *ext, int flags); // 0x006a70c0
};

const char *EFileManager_6a70c0::NextName(const char *prefix, const char *ext, int flags) // 0x006a70c0
{
    int idx = 1;
    while (1) {
        sprintf(g_nextNameBuf_6a70c0, "%s_%i.%s", prefix, idx, ext);
        if (FileExists(g_nextNameBuf_6a70c0, flags)) {
            idx += 1;
            continue;
        }
        return g_nextNameBuf_6a70c0;
    }
    return 0;
}

// 4. 0x005e8770 (108 B)
struct EMeshItem_5e8770 {
    void Sync();
};
struct EMeshEntry_5e8770 {
    char pad0[0x14];
    EMeshItem_5e8770 *m_14;
    int pad18;
};
struct EMeshArray_5e8770 {
    unsigned int m_bits;
    int pad4;
    EMeshEntry_5e8770 *m_data;
    inline bool HasIndex(unsigned int i) { return i < ((m_bits >> 5) & 0x7ffffffu); }
};
struct EBallTrailEntity_5e8770 {
    char pad0[0x114];
    unsigned char m_114;
    char pad115[0x124 - 0x115];
    EMeshArray_5e8770 m_124;
    void RequestRender(); // 0x005e8770
};

void EBallTrailEntity_5e8770::RequestRender() // 0x005e8770
{
    if (m_114) {
        unsigned int i;
        EMeshArray_5e8770 *arr = &m_124;
        for (i = 0; arr->HasIndex(i); ++i) {
            arr->m_data[i].m_14->Sync();
        }
    }
}

// 5. 0x00564890 (108 B)
struct ESlotObj_564890 {
    char pad0[0x110];
    int m_110;
};
struct ETKControlHandler_564890 {
    char pad0[0x230];
    ESlotObj_564890 *m_230[3];
    int pad23c;
    int m_240;
    bool ActivateClaw(); // 0x00564890
};

bool ETKControlHandler_564890::ActivateClaw() // 0x00564890
{
    for (int i = 0; i < 3; ++i) {
        int state = m_230[m_240]->m_110;
        if (state == 0) {
            return true;
        }
        m_240 = (m_240 + 1) % 3;
    }
    return false;
}

// 6. 0x0054dc30 (107 B)
struct EOptDefaults_54dc30 {
    unsigned char m_0;
    unsigned char m_1;
    unsigned char m_2;
    unsigned char m_3;
    unsigned char m_4;
    char pad5[3];
    float m_8;
    float m_c;
    float m_10;
    unsigned char m_14;
    unsigned char m_15;
    char pad16[2];
    float m_18;
    void Reset(); // 0x0054dc30
};

void EOptDefaults_54dc30::Reset() // 0x0054dc30
{
    m_0 = 0;
    m_1 = 1;
    m_2 = 0;
    m_3 = 0;
    m_14 = 1;
    m_15 = 0;
    m_4 = 0;
    m_8 = 10.0f;
    m_c = 10.0f;
    m_10 = 10.0f;
    m_18 = 10.0f;
}

// 7. 0x00506540 (107 B)
struct EActiveObj_506540 {
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual void V0C();
    virtual void V10();
    virtual void V14();
    virtual void V18();
    virtual int GetType();
};
struct GameApp_506540 {
    char pad0[0x8234];
    EActiveObj_506540 *m_8234;
    EActiveObj_506540 *m_8238;
    bool InControlHandler(int id); // 0x00506540
};

bool GameApp_506540::InControlHandler(int id) // 0x00506540
{
    if (m_8238 && m_8238->GetType() == id) {
        return true;
    }
    if (m_8234 && m_8234->GetType() == id) {
        return true;
    }
    return false;
}

// 8. 0x0048f8a0 (107 B)
struct EAnimRec_48f8a0 {
    int m_0;
    void *m_4;
    char pad8[0x50 - 8];
    inline bool IsUsed() { return m_0 != 0; }
};
struct EAnimArr_48f8a0 {
    char pad0[0x14];
    int m_maxIdx;
    EAnimRec_48f8a0 *m_data;
};
struct EBlendAnimManager_48f8a0 {
    char pad0[0x5c];
    EAnimArr_48f8a0 *m_5c;
    bool HasPendingAsyncRequest(void *owner); // 0x0048f8a0
};

bool EBlendAnimManager_48f8a0::HasPendingAsyncRequest(void *owner) // 0x0048f8a0
{
    int i = 0;
    EAnimRec_48f8a0 *rec = m_5c->m_data;
    for (; i <= m_5c->m_maxIdx; ++i, ++rec) {
        if (!rec->IsUsed()) {
            continue;
        }
        if (rec->m_4 == owner) {
            return true;
        }
    }
    return false;
}

// 9. 0x00670900 (106 B) & 10. 0x006479e0 (106 B)
struct ESoundSys_670900 {
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual void V0C();
    virtual void V10();
    virtual void V14();
    virtual void V18();
    virtual void V1C();
    virtual void V20();
    virtual void V24();
    virtual void V28();
    virtual void PlaySound(int snd, int a, int b);
};
struct EAppSnd_670900 {
    char pad0[0x198];
    ESoundSys_670900 *m_sound;
    char pad19c[0x8444 - 0x19c];
    int m_clickSnd;
};
extern EAppSnd_670900 *g_appSnd_670900;

struct EMessageBox_670900 {
    char pad0[0x118];
    int m_118;
    void DecrementMenuSelectionRow(); // 0x00670900
};

void EMessageBox_670900::DecrementMenuSelectionRow() // 0x00670900
{
    m_118 -= 1;
    if (m_118 < 0) {
        m_118 = 0;
    } else {
        g_appSnd_670900->m_sound->PlaySound(g_appSnd_670900->m_clickSnd, 0, 0);
    }
}

struct EKidBrainPage_6479e0 {
    char pad0[0xf0];
    int m_f0;
    void IncrementTabSelectionColumn(); // 0x006479e0
};

void EKidBrainPage_6479e0::IncrementTabSelectionColumn() // 0x006479e0
{
    if (m_f0 < 18) {
        m_f0 += 1;
    } else {
        m_f0 = 0;
    }
    g_appSnd_670900->m_sound->PlaySound(g_appSnd_670900->m_clickSnd, 0, 0);
}

// 11. 0x0054df20 (106 B)
struct EAppDbg_54df20 {
    char pad0[0x9576];
    unsigned char m_9576;
};
extern EAppDbg_54df20 *g_appDbg_54df20;
struct ELoadSaveGame_54df20 {
    char pad0[0xc];
    int m_c;
    char pad10[0x46a4 - 0x10];
    int m_46a4;
    char pad46a8[0x46b0 - 0x46a8];
    unsigned char m_46b0;
    void Call552aa0(int a);
    void Call5517a0(int a, const char *name);
    void SaveFlag(int v);
    void InitDebugProfile(); // 0x0054df20
};

void ELoadSaveGame_54df20::InitDebugProfile() // 0x0054df20
{
    if (!g_appDbg_54df20->m_9576) {
        Call552aa0(0);
        if (!m_46b0) {
            Call5517a0(2, "Debug");
            m_46b0 = 1;
        }
        m_c = m_46a4;
        SaveFlag(m_c);
    }
}

// 12. 0x004295e0 (109 B)
extern "C" __declspec(dllimport) void * __cdecl _aligned_malloc(unsigned int size, unsigned int align);
struct EHaloDataArr_4295e0 {
    char pad0[0x30];
    EHaloDataArr_4295e0(const char *name, int a, int b, int c);
    static void *operator new(unsigned int sz) { return _aligned_malloc(sz, 0x10); }
};
struct EHaloBuf_4295e0 {
    char pad0[0x40];
    static void *operator new(unsigned int sz) { return _aligned_malloc(sz, 0x10); }
};
struct EHaloManager {
    EHaloDataArr_4295e0 *m_0;
    EHaloBuf_4295e0 *m_4;
    int m_8;
    void Init(); // 0x004295e0
};

void EHaloManager::Init() // 0x004295e0
{
    m_0 = new EHaloDataArr_4295e0("Halos", 4, 1, 23);
    m_4 = new EHaloBuf_4295e0;
    m_8 = 0;
}

// 13. 0x004a7c00 (109 B)
struct EVec3Zero_4a7c00 {
    float x, y, z;
    inline EVec3Zero_4a7c00() { z = 0.0f; y = 0.0f; x = 0.0f; }
};
struct EPair8_4a7c00 {
    int a, b;
    inline EPair8_4a7c00() {}
};
struct EVecInit_4a7c00 : public EVec3Zero_4a7c00 {
    char padc[0x14 - 0xc];
    EVec3Zero_4a7c00 m_14;
    EPair8_4a7c00 m_20[4];
    EVecInit_4a7c00(); // 0x004a7c00
};

EVecInit_4a7c00::EVecInit_4a7c00() // 0x004a7c00
{
}

// 14. 0x004c52f0 (109 B)
extern unsigned char g_flagsA_4c52f0[];
extern unsigned char g_flagsB_4c52f0[];
struct ESlotRec_4c52f0 {
    int id;
    char pad4[0x74 - 4];
};
struct EBubbleControlHandler_4c52f0 {
    char pad0[0x2e4];
    ESlotRec_4c52f0 m_slots[1];
    bool CheckExtra();
    bool QuickPickNeedsBubble(int idx); // 0x004c52f0
};

bool EBubbleControlHandler_4c52f0::QuickPickNeedsBubble(int idx) // 0x004c52f0
{
    if (g_flagsA_4c52f0[m_slots[idx].id]) {
        return true;
    } else {
        return g_flagsB_4c52f0[m_slots[idx].id] && CheckExtra();
    }
}

// 15. 0x00642170 (109 B)
struct EScriptObj_642170 {
    void SendMessage(const char *msg, int a, const char *arg, int b);
};
struct EScriptMgr_642170 {
    EScriptObj_642170 *FindByName(const char *name);
};
struct EAppScr_642170 {
    char pad0[0x9a34];
    EScriptMgr_642170 m_scrMgr;
    inline EScriptMgr_642170 *GetScriptMgr() { return &m_scrMgr; }
};
extern EAppScr_642170 *g_appScr_642170;
struct EQuickItem_642170 {
    char pad0[0x103];
    char m_103[1];
};
struct EQuickPage_642170 {
    char pad0[0x13c];
    EQuickItem_642170 *m_13c;
    char pad140[0x158 - 0x140];
    int m_158;
    void ItemSelected(); // 0x00642170
};

void EQuickPage_642170::ItemSelected() // 0x00642170
{
    if (!m_158) {
        return;
    }
    if (m_13c) {
        EScriptObj_642170 *obj = g_appScr_642170->GetScriptMgr()->FindByName("Debug");
        if (obj) {
            obj->SendMessage("QuickMenu", 0, m_13c->m_103, 0);
        }
    }
}

// 16. 0x005075f0 (108 B)
extern "C" __declspec(dllimport) void __cdecl _aligned_free(void *p);
extern int g_audioA_5075f0;
extern int g_audioB_5075f0;
struct EAudioSub_5075f0 {
    ~EAudioSub_5075f0();
    static void operator delete(void *p) { _aligned_free(p); }
};
struct EAudioClean_5075f0 {
    EAudioSub_5075f0 *m_0;
    void Shutdown(); // 0x005075f0
};

void EAudioClean_5075f0::Shutdown() // 0x005075f0
{
    delete m_0;
    m_0 = 0;
    g_audioA_5075f0 = 0;
    g_audioB_5075f0 = 0;
}

// 17. 0x00507950 (108 B)
struct EResNode_507950 {
    int m_0;
    int m_4;
    void *m_8;
};
struct EResList_507950 {
    EResNode_507950 *GetFromBack(int idx);
};
struct EResOwner_507950 {
    char pad0[0x20c];
    EResList_507950 m_list;
};
struct DisplayTextHelper_507950 {
    EResOwner_507950 *m_4;
    int m_8;
    int m_c;
    int m_10;
    int m_14;
    void *m_18;
    virtual void V00();
    DisplayTextHelper_507950(EResOwner_507950 *owner, int count, int a3, int a4, int a5); // 0x00507950
};

DisplayTextHelper_507950::DisplayTextHelper_507950(EResOwner_507950 *owner, int count, int a3, int a4, int a5) // 0x00507950
{
    m_4 = owner;
    m_8 = count;
    m_c = a3;
    m_10 = a4;
    m_14 = a5;
    EResNode_507950 *node = owner->m_list.GetFromBack(count - 1);
    m_18 = node->m_8;
}

// 18. 0x00611b30 (108 B)
struct EVec2_611b30 {
    float x, y;
    inline EVec2_611b30() { x = 0.0f; y = 0.0f; }
};
extern float *g_force_611b30;
struct ESpring_611b30 {
    float m_0;
    float m_4;
    float m_8;
    EVec2_611b30 Deriv(const EVec2_611b30 *in); // 0x00611b30
};

EVec2_611b30 ESpring_611b30::Deriv(const EVec2_611b30 *in) // 0x00611b30
{
    float invM = 1.0f / m_0;
    {
        EVec2_611b30 out;
        out.x = in->y;
        out.y = ((-in->y * m_4 * invM) + (-in->x * m_8 * invM)) + *g_force_611b30;
        return out;
    }
}

// 20. 0x004f3f20 (107 B)
struct EPair_4f3f20 {
    void *m_0;
    int m_4;
};
struct EAppLookup_4f3f20 {
    char pad0[0x88a0];
    unsigned int m_bits;
    int pad88a4;
    EPair_4f3f20 *m_data;
};
extern EAppLookup_4f3f20 *g_appLookup_4f3f20;
struct EFigmentControlHandler_4f3f20 {
    void *getFigmentValue(int key); // 0x004f3f20
};

void *EFigmentControlHandler_4f3f20::getFigmentValue(int key) // 0x004f3f20
{
    int count = (g_appLookup_4f3f20->m_bits >> 5) & 0x7ffffff;
    for (int i = 0; i < count; ++i) {
        EPair_4f3f20 *p = &g_appLookup_4f3f20->m_data[i];
        if (key == p->m_4) {
            return p->m_0;
        }
    }
    return 0;
}

// 21. 0x005eb300 (107 B)
struct EEntBase_5eb300 {
    virtual ~EEntBase_5eb300();
};
struct EMeshSub_5eb300 {
    ~EMeshSub_5eb300();
    static void operator delete(void *p) { _aligned_free(p); }
};
struct EKnapsackEntity_5eb300 : public EEntBase_5eb300 {
    char pad4[0x70 - 4];
    EMeshSub_5eb300 *m_70;
    virtual ~EKnapsackEntity_5eb300(); // 0x005eb300
};

EKnapsackEntity_5eb300::~EKnapsackEntity_5eb300() // 0x005eb300
{
    delete m_70;
    m_70 = 0;
}

// 22. 0x0042ce40 (106 B)
struct EDataRec_42ce40 {
    int m_0;
    char pad4[0x170 - 4];
    inline bool IsUsed() { return m_0 != 0; }
    void Update();
};
struct EDataArr_42ce40 {
    char pad0[0x14];
    int m_maxIdx;
    EDataRec_42ce40 *m_data;
};
struct ELightManager_42ce40 {
    char pad0[0x48];
    EDataArr_42ce40 *m_48;
    void CleanupReferences(); // 0x0042ce40
};

void ELightManager_42ce40::CleanupReferences() // 0x0042ce40
{
    EDataRec_42ce40 *rec;
    {
        int i = 0;
        rec = &m_48->m_data[i];
        for (; i <= m_48->m_maxIdx; ++i, ++rec) {
            if (rec->IsUsed()) {
                rec->Update();
            }
        }
    }
}

// 23. 0x00455890 (106 B)
struct EModel_455890 {
    int m_0;
    int m_4;
    char pad8[0x78 - 8];
    unsigned char m_78;
    unsigned char m_79;
    char pad7a[2];
    int m_7c;
    int m_80;
    char pad84[0x9c - 0x84];
    int m_9c;
    int m_a0;
    int m_a4;
    void Init(); // 0x00455890
};

void EModel_455890::Init() // 0x00455890
{
    m_0 = 0;
    m_78 = 0;
    m_80 = 0;
    m_7c = 0;
    m_79 = 0;
    m_a0 = 0;
    m_9c = 0;
    m_4 = 0;
    m_a4 = 0;
}

// 24. 0x00472220 (106 B)
struct EVec3_472220 {
    float x, y, z;
};
extern EVec3_472220 g_zeroVec_472220;
struct EPhysTarget_472220 {
    char pad0[0x30];
    float m_30;
    float m_34;
    float m_38;
};
struct EPlayerPhysicsInt {
    char pad0[0x40];
    EVec3_472220 m_40;
    char pad4c[0x74 - 0x4c];
    EVec3_472220 m_74;
    void DisableAllDeltaTransAnims();
    int Move_Tightrope(EPhysTarget_472220 *t, int unused); // 0x00472220
};

int EPlayerPhysicsInt::Move_Tightrope(EPhysTarget_472220 *t, int unused) // 0x00472220
{
    EVec3_472220 v = m_40;
    t->m_30 = v.x;
    t->m_34 = v.y;
    t->m_38 = v.z;
    DisableAllDeltaTransAnims();
    m_74 = g_zeroVec_472220;
    return 0;
}

// 25. 0x00501630 (106 B)
extern "C" void * __cdecl memset_501630(void *dst, int val, unsigned int sz);
struct EBufReset_501630 {
    int m_0;
    int m_4;
    int m_8;
    void *m_c;
    void *m_10;
    void *m_14;
    void Clear(); // 0x00501630
};

void EBufReset_501630::Clear() // 0x00501630
{
    memset_501630(m_c, 0, 0x80);
    memset_501630(m_10, 0, 0x80);
    memset_501630(m_14, 0, 0x80);
    m_0 = 0;
    m_4 = 0;
    m_8 = 0;
}

// =========================================================================
// Batch 14 core engine helper functions
// =========================================================================

// 2. 0x00608d00 (106 B)
struct EBox_608d00 {
    float minX, minY, minZ;
    float maxX, maxY, maxZ;
    float GetHalfExtent(int axis); // 0x00608d00
};

float EBox_608d00::GetHalfExtent(int axis) // 0x00608d00
{
    if (axis == 1) {
        return (float)((maxX - minX) * 0.5);
    } else if (axis == 2) {
        return (float)((maxY - minY) * 0.5);
    } else {
        return (float)((maxZ - minZ) * 0.5);
    }
}

// 3. 0x00610050 (106 B)
struct EVec4_610050 {
    float x, y, z, w;
    inline EVec4_610050(float _x, float _y, float _z, float _w) { x = _x; y = _y; z = _z; w = _w; }
};

EVec4_610050 operator+(const EVec4_610050 &a, const EVec4_610050 &b) // 0x00610050
{
    return EVec4_610050(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

// 4. 0x0042e920 (105 B)
struct ELightDataArr_42e920 {
    char pad0[0x30];
    ELightDataArr_42e920(const char *name, int a, int b, int c);
    static void *operator new(unsigned int sz) { return _aligned_malloc(sz, 0x10); }
};
struct ELightBuf_42e920 {
    char pad0[0x100];
    static void *operator new(unsigned int sz) { return _aligned_malloc(sz, 0x10); }
};
struct ELightTrailManager {
    ELightDataArr_42e920 *m_0;
    ELightBuf_42e920 *m_4;
    ELightTrailManager(); // 0x0042e920
};

ELightTrailManager::ELightTrailManager() // 0x0042e920
{
    m_0 = new ELightDataArr_42e920("Light Trails", 0x40, 0, 23);
    m_4 = new ELightBuf_42e920;
}

// 5. 0x004a1460 (105 B)
struct EAnimBase_4a1460 {
    virtual ~EAnimBase_4a1460();
};
struct EAnimBufItem_4a1460 {
    int m_0;
    static void operator delete(void *p) { _aligned_free(p); }
};
struct ESoftLineParticleEntity : public EAnimBase_4a1460 {
    char pad4[0x220 - 4];
    EAnimBufItem_4a1460 *m_220;
    EAnimBufItem_4a1460 *m_224;
    EAnimBufItem_4a1460 *m_228;
    virtual ~ESoftLineParticleEntity(); // 0x004a1460
};

ESoftLineParticleEntity::~ESoftLineParticleEntity() // 0x004a1460
{
    delete m_220;
    delete m_224;
    delete m_228;
}

// 8. 0x00490e80 (104 B)
extern "C" __declspec(dllimport) int __cdecl _stricmp(const char *a, const char *b);
struct EJointEntry_490e80 {
    char name[0x28];
};
struct EBlendShape_490e80 {
    char pad0[0x10];
    unsigned int m_count;
    char pad14[0x1c - 0x14];
    EJointEntry_490e80 *m_data;
    int targetIndex(const char *name); // 0x00490e80
};

int EBlendShape_490e80::targetIndex(const char *name) // 0x00490e80
{
    if (!m_data) {
        return -1;
    }
    for (unsigned int i = 0; i < m_count; ++i) {
        EJointEntry_490e80 *e = &m_data[i];
        if (_stricmp(name, e->name) == 0) {
            return i;
        }
    }
    return -1;
}

// 9. 0x0050f930 (104 B)
struct ESpriteMgr_50f930 {
    void FillVertices();
    void DrawAll(int a, int b);
    void Clear();
};
struct EAppSpr_50f930 {
    char pad0[0x1a4];
    ESpriteMgr_50f930 *m_sprMgr;
};
extern EAppSpr_50f930 *g_appSpr_50f930;
struct GameApp_50f930 {
    char pad0[0x228];
    int m_228;
    void renderPsychedelicToScreen(); // 0x0050f930
};

void GameApp_50f930::renderPsychedelicToScreen() // 0x0050f930
{
    int saved = m_228;
    m_228 = 4;
    g_appSpr_50f930->m_sprMgr->FillVertices();
    g_appSpr_50f930->m_sprMgr->DrawAll(0, 0);
    g_appSpr_50f930->m_sprMgr->Clear();
    m_228 = saved;
}

// 10. 0x00647a50 (104 B)
struct EKidBrainPage_647a50 {
    char pad0[0xf0];
    int m_f0;
    void DecrementTabSelectionColumn(); // 0x00647a50
};

void EKidBrainPage_647a50::DecrementTabSelectionColumn() // 0x00647a50
{
    m_f0 -= 1;
    if (m_f0 < 0) {
        m_f0 = 18;
    }
    g_appSnd_670900->m_sound->PlaySound(g_appSnd_670900->m_clickSnd, 0, 0);
}

// 12. 0x004fb260 (102 B)
struct GameApp_4fb260 {
    char pad0[0x816c];
    int m_816c;
    int m_8170;
    int m_8174;
    int m_8178;
    int m_817c;
    int m_8180;
    int m_8184;
    void ResetRenderStatistics(); // 0x004fb260
};

void GameApp_4fb260::ResetRenderStatistics() // 0x004fb260
{
    m_816c = 0;
    m_8170 = 0;
    m_8174 = 0;
    m_8178 = 0;
    m_817c = 0;
    m_8180 = 0;
    m_8184 = 0;
}

// 13. 0x005228d0 (102 B) - Issue #114
struct ERenderer_5228d0 {
    void SetVertexShader(void *vs);
    void SetPixelShader(void *ps);
    void SetTextureStates(int a, int b);
};
struct EAppRend_5228d0 {
    char pad0[0x194];
    ERenderer_5228d0 *m_rend;
};
extern EAppRend_5228d0 *g_appRend_5228d0;
struct GameApp_5228d0 {
    char pad0[0x194];
    ERenderer_5228d0 *m_rend;
    char pad198[0x33c - 0x198];
    void *m_33c;
    char pad340[0x7fb0 - 0x340];
    void *m_7fb0;
    void SetScreenColor(int col);
    void SetTransformConstants();
    void SetShaderDiffuseColor(int col); // 0x005228d0
};

void GameApp_5228d0::SetShaderDiffuseColor(int col) // 0x005228d0
{
    m_rend->SetVertexShader(m_33c);
    SetScreenColor(col);
    SetTransformConstants();
    m_rend->SetPixelShader(m_7fb0);
    g_appRend_5228d0->m_rend->SetTextureStates(0, 0);
}

// 14. 0x00546800 (102 B)
struct ESaveSys_546800 {
    int PollOp(int handle, int flags);
};
struct EAppSave_546800 {
    char pad0[0x88d8];
    ESaveSys_546800 *m_saveSys;
};
extern EAppSave_546800 *g_appSave_546800;
struct EProfileControlHandler_546800 {
    char pad0[0x641];
    unsigned char m_641;
    char pad642[0x64c - 0x642];
    int m_64c;
    void OnDone();
    void CheckForOverwriteProfileconfirmation(); // 0x00546800
};

void EProfileControlHandler_546800::CheckForOverwriteProfileconfirmation() // 0x00546800
{
    if (m_641) {
        int res = g_appSave_546800->m_saveSys->PollOp(m_64c, 0);
        if (res != 7) {
            m_641 = 0;
            m_64c = 0;
            if (res == 0) {
                OnDone();
            }
        }
    }
}

// 15. 0x0069f160 (102 B)
struct ESortRec_69f160 {
    char pad0[0x14];
    float m_14;
    char pad18[0x20 - 0x18];
};
extern ESortRec_69f160 *g_sortRecs_69f160;

int __cdecl CompareIdx_69f160(const int *a, const int *b) // 0x0069f160
{
    float vb;
    {
        float va = g_sortRecs_69f160[*a].m_14;
        vb = g_sortRecs_69f160[*b].m_14;
        if (va < vb) {
            return -1;
        } else if (va > vb) {
            return 1;
        } else {
            return 0;
        }
    }
}

// 16. 0x00402b00 (101 B)
struct EDevInfo_402b00 {
    int m_0;
    char m_4[0x10];
    char m_14[0x10];
};
struct EDevFactory_402b00 {
    virtual void __stdcall V00();
    virtual void __stdcall V04();
    virtual void __stdcall V08();
    virtual int __stdcall CreateDev(void *guid, void **out, void *unk);
};
extern bool __cdecl CheckDev_402b00(void *p);
extern unsigned char g_devFlag_402b00;
extern EDevFactory_402b00 *g_devFactory_402b00;
extern void *g_devOut_402b00;

int __stdcall EnumDev_402b00(EDevInfo_402b00 *info, void *ctx) // 0x00402b00
{
    if (CheckDev_402b00(info->m_14) && g_devFlag_402b00) {
        return 1;
    }
    int hr = g_devFactory_402b00->CreateDev(info->m_4, &g_devOut_402b00, 0);
    if (hr < 0) {
        return 1;
    }
    return 0;
}

// 17. 0x00495320 (101 B)
struct ESkelAnim_495320 {
    char pad0[0xf];
    unsigned char m_f_b0 : 2;
    unsigned char m_f_b2 : 2;
    char pad10[0x48 - 0x10];
    unsigned char m_48_b0 : 7;
    unsigned char m_48_b7 : 1;
    const char *GetName();
    void SetFlags(int flags); // 0x00495320
};

void ESkelAnim_495320::SetFlags(int flags) // 0x00495320
{
    int mode = flags & 3;
    if (mode > 3) {
        GetName();
        mode = 0;
    }
    m_f_b2 = (unsigned char)mode;
    m_48_b7 = (flags & 4) != 0;
}

// 18. 0x004add80 (101 B)
struct EPoolArr_4add80 {
    void ElementDeleteAll();
};
extern int g_poolStat0_4add80;
extern int g_poolStat1_4add80;
extern int g_poolStat2_4add80;
extern int g_poolStat3_4add80;
extern int g_poolStat4_4add80;
struct EParticleManager_4add80 {
    EPoolArr_4add80 *m_0;
    int pad4;
    int m_8;
    char padc[0x14 - 0xc];
    int m_14;
    char pad18[0x24 - 0x18];
    int m_24;
    void ResetFrame(); // 0x004add80
};

void EParticleManager_4add80::ResetFrame() // 0x004add80
{
    m_0->ElementDeleteAll();
    m_14 = 0;
    m_24 = 0;
    m_8 = 0;
    g_poolStat0_4add80 = 0;
    g_poolStat1_4add80 = 0;
    g_poolStat2_4add80 = 0;
    g_poolStat3_4add80 = 0;
    g_poolStat4_4add80 = 0;
}

// 20. 0x00490000 (100 B)
extern void __cdecl FreeFileName_490000(char *p, int tag, int flag);
extern char * __cdecl CopyFileName_490000(const char *s, int tag);
struct EAnimBuf_490000 {
    int m_0;
    static void operator delete(void *p) { _aligned_free(p); }
};
struct EAnimRes_490000 {
    char *m_0;
    int pad4;
    int pad8;
    EAnimBuf_490000 *m_c;
    inline void SetName(const char *s) {
        if (m_0) {
            FreeFileName_490000(m_0, 0xb, 1);
            m_0 = 0;
        }
        if (s) {
            m_0 = CopyFileName_490000(s, 0xb);
        }
    }
    ~EAnimRes_490000(); // 0x00490000
};

EAnimRes_490000::~EAnimRes_490000() // 0x00490000
{
    SetName(0);
    if (m_c) {
        delete m_c;
    }
}

// 21. 0x004941f0 (100 B)
struct EAnimObjB0_4941f0 {
    int m_4;
    int m_8;
    virtual void V0();
    inline EAnimObjB0_4941f0() { m_4 = 0; m_8 = 0; }
};
struct EAnimObjB1_4941f0 : public EAnimObjB0_4941f0 {
    virtual void V0();
    inline EAnimObjB1_4941f0() {}
};
struct EAnimObjB2_4941f0 : public EAnimObjB1_4941f0 {
    virtual void V0();
    inline EAnimObjB2_4941f0() {}
    static void *operator new(unsigned int sz) { return _aligned_malloc(sz, 0x10); }
};
struct EJointAnimAffector {
    EAnimObjB2_4941f0 *Instantiate(); // 0x004941f0
};

EAnimObjB2_4941f0 *EJointAnimAffector::Instantiate() // 0x004941f0
{
    return new EAnimObjB2_4941f0();
}

// 22. 0x00517b80 (100 B) - Issue #114
struct ERenderer_517b80 {
    void BeginScene();
    void RestoreTarget();
    void EndScene();
};
struct GameApp_517b80 {
    char pad0[0x194];
    ERenderer_517b80 *m_rend;
    char pad198[0x9034 - 0x198];
    unsigned char m_9034;
    void *GetScreenCopy(int a);
    void BlitTexture(int col, void *tex, int a, int b, int c, float d, int e, int f);
    void CopyFrameBuffer(); // 0x00517b80
};

void GameApp_517b80::CopyFrameBuffer() // 0x00517b80
{
    m_rend->BeginScene();
    BlitTexture(-1, GetScreenCopy(2), 0, 0, 0, 0.0f, 0, 0);
    m_rend->RestoreTarget();
    m_rend->EndScene();
    m_9034 = 0;
}

// 23. 0x0066f5d0 (100 B)
struct EMessageBox_66f5d0 {
    char pad0[0x14];
    char m_14[0xff];
    char pad113[0x118 - 0x113];
    int m_118;
    char pad11c[0x138 - 0x11c];
    float m_138;
    float m_13c;
    float m_140;
    int pad144;
    unsigned char m_148;
    char pad149[0x150 - 0x149];
    float m_150;
    void resetVars(); // 0x0066f5d0
};

void EMessageBox_66f5d0::resetVars() // 0x0066f5d0
{
    memset_501630(m_14, 0, 0xff);
    m_118 = 0;
    m_150 = 0.0f;
    m_138 = 0.0f;
    m_13c = 0.0f;
    m_140 = 0.0f;
    m_148 = 1;
}

// 24. 0x004123d0 (99 B) - Issue #110
struct EPolyRec_4123d0 {
    char pad0[0x10];
    unsigned int m_10;
};
struct EColMesh_4123d0 {
    char pad0[0xc];
    EPolyRec_4123d0 *m_polys;
};
struct EResInner_4123d0 {
    char pad0[0x80];
    EColMesh_4123d0 *m_80;
};
struct EMeshWrap_4123d0 {
    char pad0[0x18];
    EResInner_4123d0 *m_18;
};
struct ECollide {
    char pad0[0x84];
    int m_84;
    EMeshWrap_4123d0 *GetMesh();
    inline EPolyRec_4123d0 *GetPoly(int idx) {
        EColMesh_4123d0 *cm = GetMesh()->m_18->m_80;
        return &cm->m_polys[idx];
    }
    void GetNavPoly(int *outMat, int *outFlags); // 0x004123d0
};

void ECollide::GetNavPoly(int *outMat, int *outFlags) // 0x004123d0
{
    EPolyRec_4123d0 *poly = GetPoly(m_84);
    *outMat = poly->m_10 & 0xff;
    *outFlags = (poly->m_10 >> 8) & 0x7fffff;
}

// =========================================================================
// Batch 15 core engine helper functions
// =========================================================================

// 1. 0x0045c370 (98 B) & 4. 0x00462b80 (97 B)
struct ESubRec_45c370 {
    void *m_0;
    char pad4[0x20 - 4];
};
struct EResList_462b80 {
    void *FindFromBack(void *item, int a);
    void PushFront(void *item);
};
struct ECell_45c370 {
    char pad0[0x1c];
    unsigned int m_subBits;
    int pad20;
    ESubRec_45c370 *m_subs;
    char pad28[0x68 - 0x28];
    EResList_462b80 m_list;
    char pad69[0x80 - 0x69];
};
struct ENavMesh_45c370 {
    char pad0[0x4c];
    unsigned int m_bits;
    int pad50;
    ECell_45c370 *m_cells;
    void *NavPolyGroup(int idxA, int idxB); // 0x0045c370
    bool RegisterObject(void *item, int idx, int unused); // 0x00462b80
};

void *ENavMesh_45c370::NavPolyGroup(int idxA, int idxB) // 0x0045c370
{
    if (idxA >= (int)((m_bits >> 5) & 0x7ffffff)) {
        return 0;
    }
    ECell_45c370 *cell = &m_cells[idxA];
    if (idxB >= (int)((cell->m_subBits >> 5) & 0x7ffffff)) {
        return 0;
    }
    ESubRec_45c370 *sub = &cell->m_subs[idxB];
    return sub->m_0;
}

bool ENavMesh_45c370::RegisterObject(void *item, int idx, int unused) // 0x00462b80
{
    if (idx >= (int)((m_bits >> 5) & 0x7ffffff)) {
        return false;
    }
    ECell_45c370 *cell = &m_cells[idx];
    {
        void *found = cell->m_list.FindFromBack(item, 0);
        if (!found) {
            cell->m_list.PushFront(item);
        }
    }
    return true;
}

// 2. 0x006a2a00 (98 B)
struct ECurveA_6a2a00 {
    int pad0;
    int pad4;
    float m_8;
    char padc[0x58 - 0xc];
};
struct ECurveB_6a2a00 {
    char pad0[0x18];
    float m_18;
    int pad1c;
};
struct ESplinePath_6a2a00 {
    unsigned int m_countA;
    ECurveA_6a2a00 *m_arrA;
    int pad8;
    unsigned int m_countB;
    ECurveB_6a2a00 *m_arrB;
    float getKeyParametricValue(unsigned int idx); // 0x006a2a00
};

float ESplinePath_6a2a00::getKeyParametricValue(unsigned int idx) // 0x006a2a00
{
    if (m_countB <= 0) {
        if (idx > 0 && idx < m_countA) {
            return m_arrA[idx - 1].m_8;
        } else {
            return 0.0f;
        }
    }
    if (idx < m_countB) {
        return m_arrB[idx].m_18;
    } else {
        return 0.0f;
    }
}

// 6. 0x004d0340 (97 B)
struct EVec3_4d0340 {
    float x, y, z;
};
extern float __cdecl SafeDivide_4d0340(float a, float b);
struct ECamera_4d0340 {
    char pad0[0x15c];
    float m_15c;
    char pad160[0x16c - 0x160];
    float m_16c;
    char pad170[0x17c - 0x170];
    float m_17c;
    char pad180[0x18c - 0x180];
    float m_18c;
    float CalculateScreenExtent(const EVec3_4d0340 *p, float val); // 0x004d0340
};

float ECamera_4d0340::CalculateScreenExtent(const EVec3_4d0340 *p, float val) // 0x004d0340
{
    float d = ((m_15c * p->x) + (m_16c * p->y) + (m_17c * p->z)) + m_18c;
    return SafeDivide_4d0340(val, d);
}

// 7. 0x004fbd30 (97 B)
struct EAppDt_4fbd30 {
    char pad0[0x14c];
    float m_dt;
    inline float GetDtMs() { return (float)(m_dt * 1000.0); }
};
extern EAppDt_4fbd30 *g_appDt_4fbd30;
struct EGameTimer_4fbd30 {
    char pad0[0x140];
    float m_140;
    float m_144;
    void Advance(); // 0x004fbd30
};

void EGameTimer_4fbd30::Advance() // 0x004fbd30
{
    m_140 += g_appDt_4fbd30->GetDtMs();
    m_144 += g_appDt_4fbd30->GetDtMs();
}

// 8. 0x0052d1d0 (97 B)
struct ESubSys_52d1d0 {
    ~ESubSys_52d1d0();
    static void operator delete(void *p) { _aligned_free(p); }
};
extern ESubSys_52d1d0 *g_subSys_52d1d0;

bool ShutdownSub_52d1d0() // 0x0052d1d0
{
    if (g_subSys_52d1d0) {
        delete g_subSys_52d1d0;
        g_subSys_52d1d0 = 0;
    }
    return true;
}

// 9. 0x00533800 (97 B)
struct EPair2_533800 {
    int a, b;
};
struct ECamera_533800 {
    char pad0[0xa78];
    EPair2_533800 m_a78;
    EPair2_533800 m_a80;
    EPair2_533800 m_a88;
    EPair2_533800 m_a90;
    void SetMapCameraBounds(EPair2_533800 p0, EPair2_533800 p1, EPair2_533800 p2, EPair2_533800 p3); // 0x00533800
};

void ECamera_533800::SetMapCameraBounds(EPair2_533800 p0, EPair2_533800 p1, EPair2_533800 p2, EPair2_533800 p3) // 0x00533800
{
    m_a78 = p0;
    m_a80 = p1;
    m_a88 = p2;
    m_a90 = p3;
}

// 10. 0x0054d3c0 (97 B)
struct ERelObj_54d3c0 {
    virtual void V00();
    virtual void Release();
};
struct ERecordPlayback_54d3c0 {
    ERelObj_54d3c0 *m_0;
    char pad4[0x120 - 4];
    ERelObj_54d3c0 *m_120;
    void Close(); // 0x0054d3c0
};

void ERecordPlayback_54d3c0::Close() // 0x0054d3c0
{
    if (m_120) {
        m_120->Release();
        m_120 = 0;
    }
    if (m_0) {
        m_0->Release();
        m_0 = 0;
    }
}

// 11. 0x005f2cb0 (97 B)
struct EAppDel_5f2cb0 {
    void DeleteLater(void *ent);
};
extern EAppDel_5f2cb0 *g_appDel_5f2cb0;
struct EEntPtrArr_5f2cb0 {
    void *m_0;
    static void operator delete(void *p) { _aligned_free(p); }
};
struct EPsiBlastManager_5f2cb0 {
    EEntPtrArr_5f2cb0 *m_0;
    int m_4;
    void DestroyAll(); // 0x005f2cb0
};

void EPsiBlastManager_5f2cb0::DestroyAll() // 0x005f2cb0
{
    for (int i = 0; i < m_4; ++i) {
        g_appDel_5f2cb0->DeleteLater(m_0[i].m_0);
    }
    delete m_0;
    m_0 = (EEntPtrArr_5f2cb0 *)0xdeadbeef;
}

// 12. 0x006188f0 (97 B)
struct EScriptObj_6188f0 {
    void GetIntField(const char *name, int *out);
};
struct EPlayerWrap_6188f0 {
    char pad0[0xc];
    EScriptObj_6188f0 *m_c;
};
struct EAppHud_6188f0 {
    char pad0[0x818c];
    EPlayerWrap_6188f0 *m_818c;
};
extern EAppHud_6188f0 *g_appHud_6188f0;
struct EArrowHead {
    char pad0[0xc];
    int m_c;
    int m_10;
    void UpdateBase();
    void frameMove(); // 0x006188f0
};

void EArrowHead::frameMove() // 0x006188f0
{
    EScriptObj_6188f0 *scr;
    int val = 0;
    EPlayerWrap_6188f0 *pw = g_appHud_6188f0->m_818c;
    scr = pw->m_c;
    scr->GetIntField("stats.arrowheads", &val);
    if (val < m_c && m_10 == 0) {
        m_c = val;
    }
    UpdateBase();
}

// 13. 0x0069d3a0 (97 B)
struct EPairItem_69d3a0 {
    int m_0;
    static void operator delete(void *p) { _aligned_free(p); }
};
struct EOctree_69d3a0 {
    char pad0[0x2c];
    EPairItem_69d3a0 *m_2c;
    EPairItem_69d3a0 *m_30;
    void DeleteOldFormat(); // 0x0069d3a0
};

void EOctree_69d3a0::DeleteOldFormat() // 0x0069d3a0
{
    delete m_2c;
    m_2c = 0;
    delete m_30;
    m_30 = 0;
    m_2c = 0;
    m_30 = 0;
}

// 14. 0x0061f360 (96 B)
struct EChanData_61f360 {
    char pad0[0x20];
    int m_20;
    int pad24;
    unsigned char m_28;
    char pad29[0x34 - 0x29];
    int m_34;
    int pad38;
    unsigned char m_3c;
    char pad3d[0x48 - 0x3d];
    int m_48;
    int pad4c;
    unsigned char m_50;
};
struct EUserInterfaceManager_61f360 {
    EChanData_61f360 *m_0;
    void ResetProgrammableButton(int ch); // 0x0061f360
};

void EUserInterfaceManager_61f360::ResetProgrammableButton(int ch) // 0x0061f360
{
    EChanData_61f360 *d = m_0;
    if (ch == 0) {
        d->m_3c = 0;
        d->m_34 = 0;
    } else if (ch == 1) {
        d->m_28 = 0;
        d->m_20 = 0;
    } else if (ch == 2) {
        d->m_50 = 0;
        d->m_48 = 0;
    }
}

// 15. 0x00622f00 (96 B)
struct ESndLoad_622f00 {
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual void V0C();
    virtual void V10();
    virtual void V14();
    virtual void V18();
    virtual void V1C();
    virtual int LoadSound(const char *name);
};
struct EAppSndLoad_622f00 {
    char pad0[0x198];
    ESndLoad_622f00 *m_sound;
};
extern EAppSndLoad_622f00 *g_appSndLoad_622f00;
struct ENewGoalDisplay_622f00 {
    char pad0[0x5c];
    int m_5c;
    int m_60;
    void Startup(); // 0x00622f00
};

void ENewGoalDisplay_622f00::Startup() // 0x00622f00
{
    m_5c = g_appSndLoad_622f00->m_sound->LoadSound("GoalAppear");
    m_60 = g_appSndLoad_622f00->m_sound->LoadSound("GoalSlide");
}

// 16. 0x00636b50 (96 B)
struct EGoalSheet_636b50 {
    char pad0[0x174];
    int m_174;
    char pad178[0x184 - 0x178];
    int m_184;
    int m_188;
    void IncrementMenuSelectionRow(); // 0x00636b50
};

void EGoalSheet_636b50::IncrementMenuSelectionRow() // 0x00636b50
{
    if (m_174 > 11) {
        int maxOff = m_174 - 11;
        if (m_184 < maxOff) {
            m_184 += 1;
            m_188 = m_184 + 11;
        }
    }
}

// 17. 0x005e66c0 (95 B)
struct EStrRing_5e66c0 {
    char *m_0;
    char *m_4;
    char *m_8;
    char *Next(); // 0x005e66c0
};

char *EStrRing_5e66c0::Next() // 0x005e66c0
{
    char *p;
    char *res = m_8;
    p = res;
    while (*p) {
        p += 1;
    }
    p += 1;
    m_8 = p;
    if (m_8 >= m_4) {
        m_8 = m_0;
    }
    return res;
}

// 18. 0x005eab60 (95 B)
struct EMeshSubItem_5eab60 {
    int m_0;
    static void operator delete(void *p) { _aligned_free(p); }
};
struct EMeshSub_5eab60 {
    EMeshSubItem_5eab60 *m_0;
    int m_4;
    EMeshSubItem_5eab60 *m_8;
    int m_c;
    ~EMeshSub_5eab60(); // 0x005eab60
};

EMeshSub_5eab60::~EMeshSub_5eab60() // 0x005eab60
{
    delete m_8;
    m_8 = 0;
    m_c = 0;
    delete m_0;
    m_0 = 0;
    m_4 = 0;
}

// 19. 0x0060ff90 (95 B)
struct EVec4_60ff90 {
    float x, y, z, w;
    inline EVec4_60ff90(float _x, float _y, float _z, float _w) { x = _x; y = _y; z = _z; w = _w; }
};

EVec4_60ff90 operator*(float s, const EVec4_60ff90 &v) // 0x0060ff90
{
    return EVec4_60ff90(s * v.x, s * v.y, s * v.z, s * v.w);
}

// 20. 0x004f8f00 (94 B)
extern bool __cdecl CheckOverrideLang_4f8f00();
extern "C" __declspec(dllimport) unsigned short __stdcall GetUserDefaultLangID();

int GetSystemLang_4f8f00() // 0x004f8f00
{
    if (CheckOverrideLang_4f8f00()) {
        return 0;
    } else {
        unsigned short lang = GetUserDefaultLangID() & 0x3ff;
        switch (lang) {
        case 9:
            return 0;
        case 7:
            return 2;
        case 12:
            return 1;
        }
        return 0;
    }
}

// 21. 0x00564a20 (94 B)
struct ESndParam_564a20 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(); virtual void V54(); virtual void V58(); virtual void V5C();
    virtual void V60(); virtual void V64(); virtual void V68(); virtual void V6C();
    virtual void V70(); virtual void V74(); virtual void V78(); virtual void V7C();
    virtual void V80(); virtual void V84(); virtual void V88(); virtual void V8C();
    virtual void V90(); virtual void V94(); virtual void V98(); virtual void V9C();
    virtual void VA0(); virtual void VA4(); virtual void VA8(); virtual void VAC();
    virtual void VB0(); virtual void VB4(); virtual void VB8(); virtual void VBC();
    virtual void VC0(); virtual void VC4();
    virtual void SetParam(const char *name, float val, int handle, int bus);
};
struct EAppTK_564a20 {
    char pad0[0x198];
    ESndParam_564a20 *m_sound;
    char pad19c[0x841c - 0x19c];
    int m_841c;
};
extern EAppTK_564a20 *g_appTK_564a20;
struct ETKControlHandler_564a20 {
    char pad0[0x274];
    int m_274;
    void SetAmbientPitch(float d); // 0x00564a20
};

void ETKControlHandler_564a20::SetAmbientPitch(float d) // 0x00564a20
{
    if (m_274) {
        g_appTK_564a20->m_sound->SetParam("TK Distance", d, m_274, g_appTK_564a20->m_841c);
    }
}

// 22. 0x0063a150 (93 B)
struct EScrapBookPopup_63a150 {
    bool HasVaults(const char *code); // 0x0063a150
};

bool EScrapBookPopup_63a150::HasVaults(const char *code) // 0x0063a150
{
    if (_stricmp(code, "CA") == 0) {
        return false;
    }
    if (_stricmp(code, "AS") == 0) {
        return false;
    }
    if (_stricmp(code, "LL") == 0) {
        return false;
    }
    return true;
}

// 24. 0x005065b0 (92 B)
extern bool g_pausedFlag_5065b0;
extern int g_savedVal_5065b0;
struct GameApp_5065b0 {
    char pad0[0x9a30];
    int m_9a30;
    void OverrideIngameLoading(bool p); // 0x005065b0
};

void GameApp_5065b0::OverrideIngameLoading(bool p) // 0x005065b0
{
    if (p == g_pausedFlag_5065b0) {
        return;
    }
    if (p) {
        g_savedVal_5065b0 = m_9a30;
        m_9a30 = 0;
    } else {
        m_9a30 = g_savedVal_5065b0;
    }
    g_pausedFlag_5065b0 = p;
}

// =========================================================================
// Batch 16 core engine helper functions
// =========================================================================

// 1. 0x00490ef0 (91 B)
struct EBlendShape_490ef0 {
    int pad0;
    int m_4;
    char pad8[0x24 - 8];
    EBlendShape_490ef0(EBlendShape_490ef0 *src);
    static void *operator new(unsigned int sz) { return _aligned_malloc(sz, 0x10); }
    EBlendShape_490ef0 *Instantiate(); // 0x00490ef0
};

EBlendShape_490ef0 *EBlendShape_490ef0::Instantiate() // 0x00490ef0
{
    m_4 += 1;
    if (m_4 == 1) {
        return this;
    }
    return new EBlendShape_490ef0(this);
}

// 2. 0x005e1950 (91 B)
struct EPathArr_5e1950 {
    int pad0[3];
    EPathArr_5e1950(int a, int b);
};
struct ESayLineEntity {
    int pad0;
    float m_4;
    int pad8;
    EPathArr_5e1950 m_c;
    unsigned char m_18;
    char pad19[3];
    int m_1c;
    int m_20;
    int m_24;
    char pad28[0x58 - 0x28];
    int m_58;
    int pad5c;
    unsigned char m_60;
    ESayLineEntity(); // 0x005e1950
};

ESayLineEntity::ESayLineEntity() : m_c(0, 0) // 0x005e1950
{
    m_58 = 0;
    m_4 = 0.0f;
    m_60 = 0;
    m_18 = 1;
    m_1c = 0;
    m_20 = 0;
    m_24 = 0;
}

// 3. 0x005e5c60 (91 B)
struct ERingInit_5e5c60 {
    int m_0[16];
    int m_40;
    float m_44;
    float m_48;
    char pad4c[0x58 - 0x4c];
    int m_58;
    ERingInit_5e5c60(); // 0x005e5c60
};

ERingInit_5e5c60::ERingInit_5e5c60() // 0x005e5c60
{
    m_44 = 0.0f;
    m_48 = 1.0f;
    for (unsigned int i = 0; i < 16; ++i) {
        m_0[i] = 0;
    }
    m_40 = 0;
    m_58 = 0;
}

// 4. 0x0062c050 (91 B) & 5. 0x0062c0b0 (91 B)
struct EPageSub_62c050 {
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual void OnUpSub();
    virtual void OnDownSub();
};
struct EInGamePage_62c050 {
    char pad4[0x100 - 4];
    EInGamePage_62c050 *m_100;
    char pad104[0x188 - 0x104];
    EPageSub_62c050 *m_188;
    char pad18c[0x19c - 0x18c];
    int m_19c;
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18();
    virtual void IncrementMenuSelectionColumn(); // 0x0062c050
    virtual void DecrementMenuSelectionColumn(); // 0x0062c0b0
};

void EInGamePage_62c050::IncrementMenuSelectionColumn() // 0x0062c050
{
    if (m_100 == this) {
        if (m_19c == 4) {
            m_188->OnUpSub();
        }
    } else {
        m_100->IncrementMenuSelectionColumn();
    }
}

void EInGamePage_62c050::DecrementMenuSelectionColumn() // 0x0062c0b0
{
    if (m_100 == this) {
        if (m_19c == 4) {
            m_188->OnDownSub();
        }
    } else {
        m_100->DecrementMenuSelectionColumn();
    }
}

// 9. 0x00489eb0 (90 B)
struct EBitArr_489eb0 {
    int pad0;
    unsigned int *m_4;
    int pad8;
    unsigned int m_c;
    unsigned int m_10;
    void ClearTail(); // 0x00489eb0
};

void EBitArr_489eb0::ClearTail() // 0x00489eb0
{
    unsigned int rem = m_10 % 32;
    if (m_c > 0 && rem != 0) {
        m_4[m_c - 1] &= ~((unsigned int)-1 << rem);
    }
}

// 10. 0x0048bbb0 (90 B)
struct EBlendAnimShared {
    int m_0;
    int m_4;
    int pad8;
    unsigned char m_c;
    char padd[3];
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
    int m_20;
    EBlendAnimShared(); // 0x0048bbb0
};

EBlendAnimShared::EBlendAnimShared() // 0x0048bbb0
{
    m_0 = 0;
    m_4 = 0;
    m_10 = 0;
    m_c = 0;
    m_14 = 0;
    m_18 = 0;
    m_1c = 0;
    m_20 = 0;
}

// 11. 0x004e38e0 (90 B)
struct ECamera_4e38e0 {
    char pad0[0x908];
    int m_908;
    int pad90c;
    float m_910;
    char pad914[0x9f0 - 0x914];
    float m_9f0;
    float m_9f4;
    float m_9f8;
    char pad9fc[0xa24 - 0x9fc];
    float m_a24;
    void ResetSub();
    void SetCorrectionAzimuth(float val); // 0x004e38e0
};

void ECamera_4e38e0::SetCorrectionAzimuth(float val) // 0x004e38e0
{
    m_9f0 = 0.0f;
    m_9f4 = 0.0f;
    m_9f8 = 0.0f;
    m_a24 = 0.0f;
    ResetSub();
    m_908 = 1;
    m_910 = val;
}

// 12. 0x0050bcf0 (90 B) - Issue #114
struct ETimers_50bcf0 {
    void Start(const char *name, int cat);
    void Stop(const char *name);
    float GetTotalTime(const char *name);
};
struct GameApp_50bcf0 {
    char pad0[0x8904];
    ETimers_50bcf0 m_timers;
    void LoadVertexShaders();
    void LoadPixelShaders();
    bool InitShaders(); // 0x0050bcf0
};

bool GameApp_50bcf0::InitShaders() // 0x0050bcf0
{
    m_timers.Start("InitShaders", 2);
    LoadVertexShaders();
    LoadPixelShaders();
    m_timers.Stop("InitShaders");
    m_timers.GetTotalTime("InitShaders");
    return true;
}

// 13. 0x0054df90 (90 B)
struct ELoadSaveGame_54df90 {
    char pad0[0xc];
    int m_c;
    char pad10[0x46a4 - 0x10];
    int m_46a4;
    char pad46a8[0x46b0 - 0x46a8];
    unsigned char m_46b0;
    void Call552aa0(int a);
    void Call5517a0(int a, const char *name);
    void SaveFlag(int v);
    void InitDemoProfile(); // 0x0054df90
};

void ELoadSaveGame_54df90::InitDemoProfile() // 0x0054df90
{
    Call552aa0(0);
    if (!m_46b0) {
        Call5517a0(0, "Raz");
        m_46b0 = 1;
    }
    m_c = m_46a4;
    SaveFlag(m_c);
}

// 14. 0x00555210 (90 B)
struct E2DLinesManager_555210 {
    char pad0[0x18];
    float m_18;
    float m_1c;
    float m_20;
    int m_24;
    int m_28;
    int m_2c;
    unsigned char m_30;
    unsigned char m_31;
    E2DLinesManager_555210(); // 0x00555210
};

E2DLinesManager_555210::E2DLinesManager_555210() // 0x00555210
{
    m_18 = 0.8f;
    m_1c = 0.8f;
    m_20 = 1.0f;
    m_24 = 0;
    m_28 = 0;
    m_2c = 0;
    m_30 = 0;
    m_31 = 0;
}

// 15. 0x005594b0 (90 B)
struct ETextArr_5594b0 {
    void ElementDeleteAll();
};
struct EScriptTextManager_5594b0 {
    ETextArr_5594b0 *m_0;
    void *m_4;
    int m_8;
    ETextArr_5594b0 *m_c;
    void *m_10;
    int m_14;
    void PurgeAllLines(); // 0x005594b0
};

void EScriptTextManager_5594b0::PurgeAllLines() // 0x005594b0
{
    m_0->ElementDeleteAll();
    memset_501630(m_4, 0, 0x50);
    m_8 = 0;
    m_c->ElementDeleteAll();
    memset_501630(m_10, 0, 0x50);
    m_14 = 0;
}

// 16. 0x006a75c0 (90 B)
const char * __cdecl GetTimerCategoryName_6a75c0(int id) // 0x006a75c0
{
    if (id >= 6) {
        return "**ERROR**";
    }
    switch (id) {
    case 0:
        return "None";
    case 1:
        return "Top level";
    case 2:
        return "Misc";
    case 3:
        return "Physics";
    case 4:
        return "Render";
    case 5:
        return "Camera";
    }
    return "--unnamed--";
}

// 17. 0x00455db0 (89 B)
struct EModelFrag {
    char pad0[0x8c];
    char *m_8c;
    void SetSwitchLightName(const char *s); // 0x00455db0
};

void EModelFrag::SetSwitchLightName(const char *s) // 0x00455db0
{
    if (m_8c) {
        FreeFileName_490000(m_8c, 7, 1);
        m_8c = 0;
    }
    if (s) {
        m_8c = CopyFileName_490000(s, 7);
    }
}

// 18. 0x0043bec0 (88 B)
extern float g_scale_43bec0;
struct EVec3Out_43bec0 {
    float x, y, z;
    inline EVec3Out_43bec0(float _x, float _y, float _z) { x = _x; y = _y; z = _z; }
};
struct EVec3Scale_43bec0 {
    float x, y, z;
    EVec3Out_43bec0 Scaled(); // 0x0043bec0
};

EVec3Out_43bec0 EVec3Scale_43bec0::Scaled() // 0x0043bec0
{
    return EVec3Out_43bec0(x * g_scale_43bec0, y * g_scale_43bec0, z * g_scale_43bec0);
}

// 19. 0x0048c700 (88 B)
struct EJointSrc_48c700 {
    char pad0[0x28];
};
struct EJointSrcArr_48c700 {
    char pad0[0x10];
    unsigned int m_count;
    char pad14[0x1c - 0x14];
    EJointSrc_48c700 *m_data;
};
struct EJointDst_48c700 {
    char pad0[0xc];
    void Bind(EJointSrc_48c700 *src);
};
struct EBlendAnimShared_48c700 {
    int pad0;
    EJointDst_48c700 *m_4;
    void copyChannelNames(EJointSrcArr_48c700 *arr); // 0x0048c700
};

void EBlendAnimShared_48c700::copyChannelNames(EJointSrcArr_48c700 *arr) // 0x0048c700
{
    unsigned int count = arr->m_count;
    for (unsigned int i = 0; i < count; ++i) {
        EJointSrc_48c700 *src = &arr->m_data[i];
        m_4[i].Bind(src);
    }
}

// 20. 0x004a63f0 (88 B)
struct EOwnSub_4a63f0 {
    virtual ~EOwnSub_4a63f0();
};
struct EParticleEmitterEntity_4a63f0 {
    char pad0[0x150];
    EOwnSub_4a63f0 *m_150;
    void ReleaseDistribution(); // 0x004a63f0
};

void EParticleEmitterEntity_4a63f0::ReleaseDistribution() // 0x004a63f0
{
    if (m_150) {
        delete m_150;
        m_150 = 0;
    }
}

// 21. 0x00546870 (88 B)
struct EProfileControlHandler_546870 {
    char pad0[0x643];
    unsigned char m_643;
    char pad644[0x64c - 0x644];
    int m_64c;
    void CheckForCorruptMessage(); // 0x00546870
};

void EProfileControlHandler_546870::CheckForCorruptMessage() // 0x00546870
{
    if (m_643) {
        int res = g_appSave_546800->m_saveSys->PollOp(m_64c, 0);
        if (res != 7) {
            m_643 = 0;
            m_64c = 0;
        }
    }
}

// =========================================================================
// Batch 17 core engine helper functions (64.00% milestone push)
// =========================================================================

// 1. 0x006196b0 (88 B)
struct EPSICards {
    char pad0[0xc];
    int m_c;
    void UpdateBase();
    void frameMove(); // 0x006196b0
};

void EPSICards::frameMove() // 0x006196b0
{
    EScriptObj_6188f0 *scr;
    int val = 0;
    EPlayerWrap_6188f0 *pw = g_appHud_6188f0->m_818c;
    scr = pw->m_c;
    scr->GetIntField("stats.cardsInInv", &val);
    if (val < m_c) {
        m_c = val;
    }
    UpdateBase();
}

// 2. 0x00483e60 (87 B)
struct EStreamInner_483e60 {
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual int ReadBytes(void *dst, int sz);
    virtual void SeekRel(int sz, int mode);
};
struct EStreamRd_483e60 {
    char pad0[0xc];
    unsigned char m_c;
    char padd[3];
    EStreamInner_483e60 *m_10;
    void ReadOrSkip(void *dst, int sz); // 0x00483e60
};

void EStreamRd_483e60::ReadOrSkip(void *dst, int sz) // 0x00483e60
{
    if (dst) {
        if (m_10->ReadBytes(dst, sz) != sz) {
            m_c = 1;
        }
    } else {
        m_10->SeekRel(sz, 1);
    }
}

// 3. 0x00542480 (87 B) - Issue #111
struct EPoleControlHandler_542480 {
    char pad0[0x230];
    int m_230;
    char pad234[0x244 - 0x234];
    unsigned char m_244_b0 : 1;
    void BaseDeactivate();
    void ControlsNeedBothHands(int flag);
    void SetSlot(int idx);
    void SetAlpha(float a);
    bool Deactivate(); // 0x00542480
};

bool EPoleControlHandler_542480::Deactivate() // 0x00542480
{
    BaseDeactivate();
    ControlsNeedBothHands(0);
    SetSlot(-1);
    if (!m_244_b0) {
        SetAlpha(1.0f);
    }
    m_230 = 0;
    return true;
}

// 4. 0x005d0010 (87 B)
struct EMsgNode_5d0010 {
    int m_0;
    static void operator delete(void *p) { _aligned_free(p); }
};
struct EMsgList_5d0010 {
    void *m_head;
    inline void *GetHead() { return m_head; }
    EMsgNode_5d0010 *PopBack();
};
struct EScriptVM_5d0010 {
    char pad0[0x240];
    EMsgList_5d0010 m_240;
    void Process(EMsgNode_5d0010 *node, int a, int b, int c);
    void ProcessConsoleCommands(); // 0x005d0010
};

void EScriptVM_5d0010::ProcessConsoleCommands() // 0x005d0010
{
    while (m_240.GetHead()) {
        EMsgNode_5d0010 *node = m_240.PopBack();
        Process(node, 0, 0, 0);
        delete node;
    }
}

// 5. 0x005d0880 (87 B) & 6. 0x005d08e0 (87 B)
extern "C" void __cdecl lua_setlinehook_5d0880(void *L, void *fn);
extern "C" void __cdecl lua_setcallhook_5d08e0(void *L, void *fn);
extern void __cdecl LineHookCb_5d0880();
extern void __cdecl CallHookCb_5d08e0();
struct EScriptVM_5d0880 {
    unsigned char pad0[2];
    bool m_lineHook;
    bool m_callHook;
    int pad4;
    void *m_L;
    char padc[0x110 - 0xc];
    int m_110;
    void DebugInstallLineHook(bool en); // 0x005d0880
    void DebugInstallCallHook(bool en); // 0x005d08e0
};

void EScriptVM_5d0880::DebugInstallLineHook(bool en) // 0x005d0880
{
    if (m_110 || !en) {
        if (m_lineHook != en) {
            lua_setlinehook_5d0880(m_L, en ? (void *)&LineHookCb_5d0880 : 0);
            m_lineHook = en;
        }
    }
}

void EScriptVM_5d0880::DebugInstallCallHook(bool en) // 0x005d08e0
{
    if (m_110 || !en) {
        if (m_callHook != en) {
            lua_setcallhook_5d08e0(m_L, en ? (void *)&CallHookCb_5d08e0 : 0);
            m_callHook = en;
        }
    }
}

// 7. 0x0043b030 (86 B)
struct EMeshSubInfo_43b030 {
    char pad0[0x28];
    void *m_28;
};
struct EMeshSub_43b030 {
    char pad0[0x10];
    EMeshSubInfo_43b030 *m_10;
    char pad14[0x6c - 0x14];
    void *m_6c;
};
struct EMesh_43b030 {
    char pad0[0x3c];
    unsigned int m_bits;
    int pad40;
    EMeshSub_43b030 **m_44;
    inline EMeshSub_43b030 *GetSub(int i) { return m_44[i]; }
    void *GetBaseTexture(); // 0x0043b030
};

void *EMesh_43b030::GetBaseTexture() // 0x0043b030
{
    if (((m_bits >> 5) & 0x7ffffffu) != 0) {
        EMeshSub_43b030 *sub = GetSub(0);
        return sub->m_6c ? sub->m_6c : sub->m_10->m_28;
    }
    return 0;
}

// 8. 0x0048b070, 9. 0x0048b0d0, 10. 0x0048b130 (86 B x 3)
struct EResMgr_48b070 {
    void *LoadTexture(const char *path, int a, int b);
    void *GetTexture(void *id, int flags);
};
struct EAppRes_48b070 {
    char pad0[0x19c];
    EResMgr_48b070 *m_resMgr;
    char pad1a0[0x8144 - 0x1a0];
    void *m_defaultTex;
};
extern EAppRes_48b070 *g_appRes_48b070;
struct EWaterManager_48b070 {
    char pad0[0x114];
    void *m_114;
    char pad118[0x1a4 - 0x118];
    void *m_1a4;
    char pad1a8[0x1b0 - 0x1a8];
    void *m_1b0;
    void *GetWaterBumpTexture(); // 0x0048b070
    void *GetRefractionTexture(); // 0x0048b0d0
    void *GetFresnelTexture(); // 0x0048b130
};

void *EWaterManager_48b070::GetWaterBumpTexture() // 0x0048b070
{
    if (m_114) {
        return g_appRes_48b070->m_resMgr->GetTexture(m_114, 0);
    } else {
        return g_appRes_48b070->m_resMgr->GetTexture(g_appRes_48b070->m_defaultTex, 0);
    }
}

void *EWaterManager_48b070::GetRefractionTexture() // 0x0048b0d0
{
    if (m_1a4) {
        return g_appRes_48b070->m_resMgr->GetTexture(m_1a4, 0);
    } else {
        return g_appRes_48b070->m_resMgr->GetTexture(g_appRes_48b070->m_defaultTex, 0);
    }
}

void *EWaterManager_48b070::GetFresnelTexture() // 0x0048b130
{
    if (m_1b0) {
        return g_appRes_48b070->m_resMgr->GetTexture(m_1b0, 0);
    } else {
        return g_appRes_48b070->m_resMgr->GetTexture(g_appRes_48b070->m_defaultTex, 0);
    }
}

// 11. 0x004cf930 (86 B)
extern "C" __declspec(dllimport) char * __cdecl strncpy(char *dst, const char *src, unsigned int n);
struct ECamera_4cf930 {
    char pad0[0x488];
    char m_488[0x20];
    unsigned char m_4a8_b0 : 1;
    void SetPrimaryTargetJoint(const char *s); // 0x004cf930
};

void ECamera_4cf930::SetPrimaryTargetJoint(const char *s) // 0x004cf930
{
    if (s) {
        strncpy(m_488, s, 0x20);
        m_4a8_b0 = 1;
    } else {
        m_4a8_b0 = 0;
    }
}

// 13. 0x00621830 (86 B)
struct EPersistentHUD_621830 {
    char pad0[0x24];
    float m_24;
    char pad28[0x38 - 0x28];
    float m_38;
    char pad3c[0x4c - 0x3c];
    float m_4c;
    char pad50[0x75 - 0x50];
    unsigned char m_75;
    char pad76[2];
    float m_78;
    int pad7c;
    int m_80;
    void ActivatePower(int ch); // 0x00621830
};

void EPersistentHUD_621830::ActivatePower(int ch) // 0x00621830
{
    m_75 = 1;
    m_78 = 0.0f;
    m_80 = ch;
    if (ch == 1) {
        m_24 = 0.0f;
    } else if (ch == 0) {
        m_38 = 0.0f;
    } else if (ch == 2) {
        m_4c = 0.0f;
    }
}

// 14. 0x00494460 (85 B)
struct EQuat_494460 {
    float x, y, z, w;
    EQuat_494460 &operator+=(const EQuat_494460 &o); // 0x00494460
};

EQuat_494460 &EQuat_494460::operator+=(const EQuat_494460 &o) // 0x00494460
{
    w += o.w;
    x += o.x;
    y += o.y;
    z += o.z;
    return *this;
}

// 15. 0x004b5340 (85 B)
struct EBaseParent_4b5340 {
    EBaseParent_4b5340();
    virtual void V0();
};
struct ESplineDistribution_4b5340 : public EBaseParent_4b5340 {
    char pad4[0x14 - 4];
    int m_14;
    char pad18[0x2c - 0x18];
    float m_2c;
    float m_30;
    float m_34;
    int pad38;
    int m_3c;
    int m_40;
    ESplineDistribution_4b5340(); // 0x004b5340
};

ESplineDistribution_4b5340::ESplineDistribution_4b5340() // 0x004b5340
{
    m_2c = 0.0f;
    m_30 = 1.0f;
    m_34 = 0.0f;
    m_14 = 0;
    m_3c = 0;
    m_40 = 0;
}

// 16. 0x005155b0 (85 B)
struct EVec4_5155b0 {
    float x, y, z, w;
    EVec4_5155b0 &operator+=(const EVec4_5155b0 &o); // 0x005155b0
};

EVec4_5155b0 &EVec4_5155b0::operator+=(const EVec4_5155b0 &o) // 0x005155b0
{
    x += o.x;
    y += o.y;
    z += o.z;
    w += o.w;
    return *this;
}

// 17. 0x005e6660 (85 B)
struct ECharArr_5e6660 {
    static void *operator new[](unsigned int sz) { return _aligned_malloc(sz, 0x10); }
};
struct EMemFile_5e6660 {
    void Read(void *dst, int elemSz, int count);
    void ReadString(char **out); // 0x005e6660
};

void EMemFile_5e6660::ReadString(char **out) // 0x005e6660
{
    unsigned short len;
    Read(&len, 2, 1);
    *out = (char *)new ECharArr_5e6660[len];
    Read(*out, 1, len);
}

// 18. 0x005f8230 (85 B)
struct EVec3_5f8230 {
    float x, y, z;
};
struct ETri_5f8230 {
    EVec3_5f8230 m_0;
    EVec3_5f8230 m_c;
    EVec3_5f8230 m_18;
    void Set(const EVec3_5f8230 &a, const EVec3_5f8230 &b, const EVec3_5f8230 &c); // 0x005f8230
};

void ETri_5f8230::Set(const EVec3_5f8230 &a, const EVec3_5f8230 &b, const EVec3_5f8230 &c) // 0x005f8230
{
    m_0 = a;
    m_c = b;
    m_18 = c;
}

// 19. 0x0064cd00 (85 B)
void __cdecl decrementLastFrametime(float *t) // 0x0064cd00
{
    if (*t > 0.0) {
        *t -= g_appDt_4fbd30->GetDtMs();
    }
    if (*t < 0.0) {
        *t = 0.0f;
    }
}

// 20. 0x00670a60 (85 B)
struct EMsgDataArr_670a60 {
    char pad0[0x30];
    EMsgDataArr_670a60(const char *name, int a, int b, int c);
    static void *operator new(unsigned int sz) { return _aligned_malloc(sz, 0x10); }
};
struct EMessageBoxManager_670a60 {
    int pad0;
    EMsgDataArr_670a60 *m_4;
    int pad8;
    unsigned char m_c;
    EMessageBoxManager_670a60(); // 0x00670a60
};

EMessageBoxManager_670a60::EMessageBoxManager_670a60() // 0x00670a60
{
    m_4 = new EMsgDataArr_670a60("Message box's", 5, 0, 15);
    m_c = 0;
}

// 21. 0x00543e90 (84 B) - Issue #113
struct EProfileControlHandler_543e90 {
    char pad0[0x608];
    void *m_608;
    float m_60c;
    void Startup(); // 0x00543e90
};

void EProfileControlHandler_543e90::Startup() // 0x00543e90
{
    void *id = g_appRes_48b070->m_resMgr->LoadTexture("Workresource\\Textures\\UI\\arrow.tga", 1, 0);
    m_608 = g_appRes_48b070->m_resMgr->GetTexture(id, 0);
    m_60c = 0.0f;
}

// 22. 0x005bb240 (84 B)
struct ESortItem_5bb240 {
    int m_0;
    float m_4;
};

int __cdecl CompareRec_5bb240(const void *a, const void *b) // 0x005bb240
{
    const ESortItem_5bb240 *pa = (const ESortItem_5bb240 *)a;
    const ESortItem_5bb240 *pb = (const ESortItem_5bb240 *)b;
    if (pa->m_4 < pb->m_4) {
        return -1;
    } else if (pa->m_4 > pb->m_4) {
        return 1;
    } else {
        return 0;
    }
}

// 26. 0x004c2380 (83 B) - Issue #111
struct EScriptSend_4c2380 {
    void SendMessage(const char *msg, int a, int b, int c);
};
struct EPlayerWrap_4c2380 {
    char pad0[0xc];
    EScriptSend_4c2380 *m_c;
};
struct EAppPly_4c2380 {
    char pad0[0x818c];
    EPlayerWrap_4c2380 *m_818c;
};
extern EAppPly_4c2380 *g_appPly_4c2380;
struct EBubbleControlHandler_4c2380 {
    char pad0[0x238];
    int m_238;
    char pad23c[0x268 - 0x23c];
    const char *m_268;
    bool EndCharge_Shield(); // 0x004c2380
};

bool EBubbleControlHandler_4c2380::EndCharge_Shield() // 0x004c2380
{
    EPlayerWrap_4c2380 *pw = g_appPly_4c2380->m_818c;
    {
        EScriptSend_4c2380 *scr = pw->m_c;
        scr->SendMessage("ShieldDeactivate", 0, 0, 0);
    }
    m_268 = "Stand";
    m_238 = 0;
    return true;
}

// 27. 0x0045a0a0 (82 B)
struct EModelAnimInfo {
    int m_0;
    int m_4;
    int m_8;
    unsigned short m_c;
    unsigned short pade;
    int m_10;
    int m_14;
    int m_18;
    EModelAnimInfo(); // 0x0045a0a0
};

EModelAnimInfo::EModelAnimInfo() // 0x0045a0a0
{
    m_0 = 0;
    m_4 = 0;
    m_8 = 0;
    m_c = 0;
    m_10 = 0;
    m_14 = 0;
    m_18 = 0;
}

// 29. 0x0050c8b0 (82 B)
struct EDevCaps_50c8b0 {
    char pad0[0x3b0 - 0x2d8];
    ~EDevCaps_50c8b0();
};
struct EItem44_50c8b0 {
    char pad0[0x44];
    inline ~EItem44_50c8b0() {}
};
struct ERendDtor_50c8b0 {
    char pad0[0x2d8];
    EDevCaps_50c8b0 m_2d8;
    EItem44_50c8b0 m_3b0[4];
    ~ERendDtor_50c8b0(); // 0x0050c8b0
};

ERendDtor_50c8b0::~ERendDtor_50c8b0() // 0x0050c8b0
{
}

// 30. 0x00509a10 (81 B)
struct ESingle1_509a10 {
    ESingle1_509a10();
    static void *operator new(unsigned int sz) { return _aligned_malloc(sz, 0x10); }
};
extern ESingle1_509a10 *g_single1_509a10;

ESingle1_509a10 *GetSingle1_509a10() // 0x00509a10
{
    if (g_single1_509a10) {
        return g_single1_509a10;
    }
    g_single1_509a10 = new ESingle1_509a10();
    return g_single1_509a10;
}

// 31. 0x0050af00 (81 B)
struct ESingle60_50af00 {
    char pad0[0x60];
    ESingle60_50af00();
    static void *operator new(unsigned int sz) { return _aligned_malloc(sz, 0x10); }
};
extern ESingle60_50af00 *g_single60_50af00;

ESingle60_50af00 *GetSingle60_50af00() // 0x0050af00
{
    if (g_single60_50af00) {
        return g_single60_50af00;
    }
    g_single60_50af00 = new ESingle60_50af00();
    return g_single60_50af00;
}

// 34. 0x0064adc0 (81 B)
struct ENumberedKeypad_64adc0 {
    char pad0[0x12f];
    unsigned char m_12f;
    char pad130[0x240 - 0x130];
    int m_240;
    char pad244[0x24c - 0x244];
    unsigned char m_24c;
    char pad24d[0x260 - 0x24d];
    float m_260;
    int pad264;
    unsigned char m_268;
    char pad269[3];
    int m_26c;
    ENumberedKeypad_64adc0(); // 0x0064adc0
};

ENumberedKeypad_64adc0::ENumberedKeypad_64adc0() // 0x0064adc0
{
    m_240 = 0;
    m_24c = 0;
    m_12f = 0;
    m_260 = 0.0f;
    m_268 = 1;
    m_26c = 0;
}

// =========================================================================
// Batch 18 core engine helper functions (pushing toward 65.00%)
// =========================================================================

// 1. 0x0043a060 (80 B)
struct EAnimPlaySub_43a060 {
    bool PlayAnim(int a, bool b, bool c, int d, float e, bool f, bool g);
};
struct EMesh_43a060 {
    char pad0[0x1d4];
    EAnimPlaySub_43a060 *m_1d4;
    bool loadBlendAnim(int a, bool b, bool c, int d, float e, bool f, bool g); // 0x0043a060
};

bool EMesh_43a060::loadBlendAnim(int a, bool b, bool c, int d, float e, bool f, bool g) // 0x0043a060
{
    if (m_1d4) {
        return m_1d4->PlayAnim(a, b, c, d, e, f, g);
    } else {
        return false;
    }
}

// 2. 0x00464ea0 (80 B)
struct EVecPair2_464ea0 {
    char pad0[0x14];
    EVec3Zero_4a7c00 m_14;
    EVec3Zero_4a7c00 m_20;
    EVecPair2_464ea0(); // 0x00464ea0
};

EVecPair2_464ea0::EVecPair2_464ea0() // 0x00464ea0
{
}

// 3. 0x004aedb0 (80 B)
int __cdecl CompareFloatDesc_4aedb0(const void *a, const void *b) // 0x004aedb0
{
    const float *pb;
    {
        const float *pa = (const float *)a;
        pb = (const float *)b;
        if (*pa < *pb) {
            return 1;
        } else if (*pa > *pb) {
            return -1;
        } else {
            return 0;
        }
    }
}

// 4. 0x004d50e0 (80 B)
struct ECamCol_4d50e0 {
    char pad0[0x324];
    float m_324;
    char pad328[0x334 - 0x328];
    float m_334;
    char pad338[0x344 - 0x338];
    float m_344;
    EVec3Out_43bec0 GetCol(); // 0x004d50e0
};

EVec3Out_43bec0 ECamCol_4d50e0::GetCol() // 0x004d50e0
{
    return EVec3Out_43bec0(m_324, m_334, m_344);
}

// 5. 0x00558180 (80 B)
struct ECamera_558180 {
    char pad0[0x47c];
    int m_47c;
    int m_480;
    char pad484[0x4a8 - 0x484];
    unsigned char m_4a8_b0 : 1;
    unsigned char m_4a8_b1 : 1;
    EVec3_5f8230 GetTargetPoint(int flag);
    void ApplyTarget(const EVec3_5f8230 &pt);
    void MoveScriptCameraToIdeal(); // 0x00558180
};

void ECamera_558180::MoveScriptCameraToIdeal() // 0x00558180
{
    if (m_47c || m_480 || m_4a8_b1) {
        ApplyTarget(GetTargetPoint(1));
    }
}

// 6. 0x005368d0 (79 B)
struct ESndCtrlSub_5368d0 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18();
    virtual void V1C(int a);
    virtual void V20(); virtual void V24();
    virtual void V28();
};
struct PCGameApp_5368d0 {
    char pad0[0x9e6c];
    ESndCtrlSub_5368d0 *m_9e6c;
    void UnlockAchievement(int a); // 0x005368d0
};

void PCGameApp_5368d0::UnlockAchievement(int a) // 0x005368d0
{
    if (m_9e6c) {
        m_9e6c->V1C(a);
        m_9e6c->V28();
    }
}

// 7. 0x00546df0 (79 B)
extern int g_msgTag_546df0;
extern void __cdecl SendScriptMsg_546df0(EScriptObj_642170 *obj, const char *msg, int a, int b, void *tag, int arg);
struct EProfileControlHandler_546df0 {
    void sendBunkhouseMessage(const char *msg, int arg); // 0x00546df0
};

void EProfileControlHandler_546df0::sendBunkhouseMessage(const char *msg, int arg) // 0x00546df0
{
    EScriptObj_642170 *obj = g_appScr_642170->GetScriptMgr()->FindByName("LevelScript");
    if (obj) {
        SendScriptMsg_546df0(obj, msg, 0, 1, &g_msgTag_546df0, arg);
    }
}

// 8. 0x005cfa30 (79 B)
struct ECutObj_5cfa30 {
    void SendMessage(const char *msg, ECutObj_5cfa30 *sender, int a, int b);
};
struct ECutNode_5cfa30 {
    int m_0;
    int m_4;
    ECutObj_5cfa30 *m_8;
};
struct EScriptVM_5cfa30 {
    char pad0[0x258];
    int m_258;
    char pad25c[0x26c - 0x25c];
    ECutNode_5cfa30 *m_26c;
    inline bool IsEmpty() { return m_258 == 0; }
    bool CutsceneOverride(); // 0x005cfa30
};

bool EScriptVM_5cfa30::CutsceneOverride() // 0x005cfa30
{
    if (!IsEmpty()) {
        ECutObj_5cfa30 *obj;
        ECutNode_5cfa30 *node = m_26c;
        obj = node->m_8;
        obj->SendMessage("CutsceneOverride", obj, 0, 0);
    }
    return true;
}

// 9. 0x006448b0 (79 B)
struct EArr26_6448b0 {
    int pad0[3];
    EArr26_6448b0(int a, int b);
};
struct EArrWrap_6448b0 {
    EArr26_6448b0 m_arr;
    inline EArrWrap_6448b0() : m_arr(0x1a, 0) {}
};
struct EThreeArr_6448b0 {
    int pad0;
    EArrWrap_6448b0 m_4;
    EArrWrap_6448b0 m_10;
    EArrWrap_6448b0 m_1c;
    EThreeArr_6448b0(); // 0x006448b0
};

EThreeArr_6448b0::EThreeArr_6448b0() // 0x006448b0
{
}

// 10. 0x00489bb0 (78 B)
struct ERing4_489bb0 {
    int m_0[4];
    unsigned char m_10[4];
    unsigned int m_14;
    void Push(int val, unsigned char flag); // 0x00489bb0
};

void ERing4_489bb0::Push(int val, unsigned char flag) // 0x00489bb0
{
    m_0[m_14] = val;
    m_10[m_14] = flag;
    m_14 += 1;
    if (m_14 >= 4) {
        m_14 = 0;
    }
}

// 11. 0x004c1490 (78 B) - Issue #111
struct EMeshIdle_4c1490 {
    void ResetIdleAnimationTimer();
};
struct EBubbleControlHandler_4c1490 {
    char pad0[0x27c];
    int m_27c;
    EMeshIdle_4c1490 *GetPlayerControl();
    bool CallA();
    bool CallB();
    bool Charge_Power(); // 0x004c1490
};

bool EBubbleControlHandler_4c1490::Charge_Power() // 0x004c1490
{
    GetPlayerControl()->ResetIdleAnimationTimer();
    switch (m_27c) {
    case 3:
        return CallA();
        break;
    case 6:
        return CallB();
    }
    return true;
}

// 12. 0x004f21e0 (78 B)
struct EVarCalc_4f21e0 {
    float m_0[3];
    float m_c[3];
    float Variance(int i); // 0x004f21e0
};

float EVarCalc_4f21e0::Variance(int i) // 0x004f21e0
{
    float v = m_c[i] - m_0[i] * m_0[i];
    return (v < 0.0) ? 0.0f : v;
}

// 13. 0x0050e7b0 (78 B)
struct EChanInfo_50e7b0 {
    int m_0;
    unsigned int m_4;
    int m_8;
    int m_c;
    void *m_10;
};
struct GameApp_50e7b0 {
    char pad0[0x63];
    unsigned char m_63;
    char pad64[0x228 - 0x64];
    int m_228;
    EChanInfo_50e7b0 *GetChannel(int ch);
    void *GetMonitorChannelTexture(int ch); // 0x0050e7b0
};

void *GameApp_50e7b0::GetMonitorChannelTexture(int ch) // 0x0050e7b0
{
    if (!m_63 || m_228 == 2) {
        return 0;
    }
    EChanInfo_50e7b0 *c = GetChannel(ch);
    if (c->m_4 & 4) {
        return 0;
    }
    return c->m_10;
}

// 14. 0x004a3280 (77 B)
struct EMeshDistribution : public EBaseParent_4b5340 {
    int m_4;
    int m_8;
    int padc;
    float m_10;
    float m_14;
    int pad18;
    int m_1c;
    EMeshDistribution(); // 0x004a3280
};

EMeshDistribution::EMeshDistribution() // 0x004a3280
{
    m_10 = 0.0f;
    m_14 = 0.0f;
    m_1c = 0;
    m_4 = 1;
    m_8 = 2;
}

// 15. 0x004d5090 (77 B)
struct ECamNeg_4d5090 {
    char pad0[0x58];
    float m_58;
    char pad5c[0x68 - 0x5c];
    float m_68;
    char pad6c[0x78 - 0x6c];
    float m_78;
    EVec3Out_43bec0 GetNegCol(); // 0x004d5090
};

EVec3Out_43bec0 ECamNeg_4d5090::GetNegCol() // 0x004d5090
{
    return EVec3Out_43bec0(-m_58, -m_68, -m_78);
}

// 16. 0x00627170 (77 B)
struct EDebugObj_627170 {
    void Cleanup();
    static void operator delete(void *p) { _aligned_free(p); }
};
struct EInGameDebugPage_627170 {
    char pad0[0x130];
    EDebugObj_627170 *m_130;
    void Shutdown(); // 0x00627170
};

void EInGameDebugPage_627170::Shutdown() // 0x00627170
{
    if (m_130) {
        m_130->Cleanup();
        delete m_130;
        m_130 = 0;
    }
}

// 17. 0x0062a7b0 (77 B)
struct EStateVal_62a7b0 {
    int pad0;
    int pad4;
    int m_8;
    char padc[0x18 - 0xc];
    unsigned char m_18;
    char pad19[3];
    int m_1c;
    int m_20;
    void Update();
    int GetVal(); // 0x0062a7b0
};

int EStateVal_62a7b0::GetVal() // 0x0062a7b0
{
    Update();
    switch (m_8) {
    default:
        return m_1c;
    case 2:
    case 4:
        if (m_18) {
            return m_20;
        } else {
            return m_1c;
        }
    }
}

// 18. 0x00655580 (77 B) & 19. 0x006555d0 (77 B)
struct EPageFlag_655580 {
    char pad0[0x100];
    EPageFlag_655580 *m_100;
    char pad104[0x10c - 0x104];
    bool m_10c;
    bool m_10d;
    bool GetFlagA(); // 0x00655580
    bool GetFlagB(); // 0x006555d0
};

bool EPageFlag_655580::GetFlagA() // 0x00655580
{
    if (!m_100) {
        return false;
    }
    return (m_100 == this) ? m_10c : m_100->GetFlagA();
}

bool EPageFlag_655580::GetFlagB() // 0x006555d0
{
    if (!m_100) {
        return false;
    }
    return (m_100 == this) ? m_10d : m_100->GetFlagB();
}

// 20. 0x00674a60 (77 B)
struct EProfSub_674a60 {
    void Call552aa0(int a);
};
struct EAppProf_674a60 {
    char pad0[0x8c80];
    EProfSub_674a60 *m_8c80;
};
extern EAppProf_674a60 *g_appProf_674a60;
struct ELoadGamePage_674a60 {
    char pad0[0xe4];
    int m_e4;
    char pade8[0x134 - 0xe8];
    int m_134;
    void initSaveGameDir(); // 0x00674a60
};

void ELoadGamePage_674a60::initSaveGameDir() // 0x00674a60
{
    EProfSub_674a60 *p = g_appProf_674a60->m_8c80;
    p->Call552aa0(0);
    m_134 = 7;
    int n = m_134;
    m_e4 = n - 1;
}

// 21. 0x00470830 (76 B) - Issue #110
struct EPlayerPhysics_470830 {
    char pad0[0x184];
    int m_184;
    EVec3_5f8230 ComputeMove(int *p, float a, float b, float c);
    void MoveTo(const EVec3_5f8230 *v, int a, int b);
    void PlaneAlignTop(float a, float b); // 0x00470830
};

void EPlayerPhysics_470830::PlaneAlignTop(float a, float b) // 0x00470830
{
    EVec3_5f8230 v = ComputeMove(&m_184, a, b, -1.0f);
    MoveTo(&v, 3, 0);
}

// 22. 0x00490f50 (76 B)
struct EBlendShape_490f50 {
    int pad0;
    int m_4;
    EBlendShape_490f50 *m_8;
    void DestroyInstance(); // 0x00490f50
};

void EBlendShape_490f50::DestroyInstance() // 0x00490f50
{
    if (!m_8) {
        m_4 -= 1;
    } else if (m_8 == (EBlendShape_490f50 *)-1) {
        return;
    } else {
        EBlendShape_490f50 *p = m_8;
        p->m_4 -= 1;
    }
}

// 23. 0x004d4cd0 (76 B)
struct EVec3Neg_4d4cd0 {
    float x, y, z;
    EVec3Out_43bec0 Neg(); // 0x004d4cd0
};

EVec3Out_43bec0 EVec3Neg_4d4cd0::Neg() // 0x004d4cd0
{
    return EVec3Out_43bec0(-x, -y, -z);
}

// 24. 0x00503440 (76 B)
struct ESndDelSub_503440 {
    virtual ~ESndDelSub_503440();
};
struct GameApp_503440 {
    char pad0[0x198];
    ESndDelSub_503440 *m_198;
    void ShutdownSound(); // 0x00503440
};

void GameApp_503440::ShutdownSound() // 0x00503440
{
    delete m_198;
    m_198 = 0;
}

// 25. 0x006a72b0 (76 B)
struct ETripleSub_6a72b0 {
    char pad0[0x18];
    void Init(float v);
    inline ETripleSub_6a72b0() { Init(0.0f); }
};
struct ETripleInit_6a72b0 : public ETripleSub_6a72b0 {
    ETripleSub_6a72b0 m_18;
    ETripleSub_6a72b0 m_30;
    ETripleInit_6a72b0(); // 0x006a72b0
};

ETripleInit_6a72b0::ETripleInit_6a72b0() // 0x006a72b0
{
}

// ============================================================================
// Core Engine Functions Batch 19 (72-75 B)
// ============================================================================

extern "C" {
    __declspec(dllimport) void * __stdcall GetModuleHandleA(const char *lpModuleName);
    __declspec(dllimport) void * __stdcall GetProcAddress(void *hModule, const char *lpProcName);
    __declspec(dllimport) int __stdcall GetOverlappedResult(void *hFile, void *lpOverlapped, unsigned long *lpNumberOfBytesTransferred, int bWait);
    unsigned __int64 __rdtsc(void);
}
#pragma intrinsic(__rdtsc)

// 1. 0x00489c00 (75 B)
struct EVisibilityCache_489c00 {
    int m_0[4];
    unsigned char m_10[4];
    bool StoreResult(int key, unsigned char *out); // 0x00489c00
};

bool EVisibilityCache_489c00::StoreResult(int key, unsigned char *out) // 0x00489c00
{
    for (unsigned int i = 0; i < 4; ++i) {
        if (key == m_0[i]) {
            *out = m_10[i];
            return true;
        }
    }
    return false;
}

// 2. 0x005d8fe0 (75 B)
struct ETArray_5d8fe0 {
    char pad0[0xc];
    ETArray_5d8fe0(int a, int b);
};
struct EColor4_5d8fe0 {
    float r, g, b, a;
    inline EColor4_5d8fe0() { r = 1.0f; g = 1.0f; b = 1.0f; a = 1.0f; }
};
struct EColorArr_5d8fe0 : public ETArray_5d8fe0 {
    EColor4_5d8fe0 m_c;
    unsigned char m_1c;
    EColorArr_5d8fe0(); // 0x005d8fe0
};

EColorArr_5d8fe0::EColorArr_5d8fe0() // 0x005d8fe0
    : ETArray_5d8fe0(0, 0)
{
    m_1c = 0;
}

// 3. 0x00614d00 (75 B)
struct EVec3Dot_614d00 {
    float x, y, z;
    float Dot(const EVec3Dot_614d00 *o);
};
struct EDotSub_614d00 {
    char pad0[0x10];
    EVec3Dot_614d00 m_10;
};
struct ETrapezePhysics_614d00 {
    char pad0[0x10];
    EDotSub_614d00 m_10;
    char pad2c[0xb8 - 0x2c];
    EDotSub_614d00 *m_b8;
    char padbc[0x190 - 0xbc];
    EVec3Dot_614d00 m_190;
    float GetAngleCosine(); // 0x00614d00
};

float ETrapezePhysics_614d00::GetAngleCosine() // 0x00614d00
{
    EDotSub_614d00 *s = m_b8 ? m_b8 : &m_10;
    return m_190.Dot(&s->m_10);
}

// 4. 0x006ae700 (75 B)
struct EFileManager_6ae700 {
    float m_0[3];
    float m_c[3];
    void GetUniqueFilename(float v); // 0x006ae700
};

void EFileManager_6ae700::GetUniqueFilename(float v) // 0x006ae700
{
    float v2 = v * v;
    for (unsigned int i = 0; i < 3; ++i) {
        m_0[i] = v;
        m_c[i] = v2;
    }
}

// 5. 0x00418be0 (74 B)
struct EVec3Zero_418be0 {
    float x, y, z;
    inline EVec3Zero_418be0() { z = 0.0f; y = 0.0f; x = 0.0f; }
};
struct ETri3_418be0 {
    EVec3Zero_418be0 m_0[3];
    ETri3_418be0(); // 0x00418be0
};

ETri3_418be0::ETri3_418be0() // 0x00418be0
{
}

// 6. 0x00482e10 (74 B)
struct EStream_482e10 {
    int m_4;
    virtual void V00();
    virtual void V04();
    virtual void V08(void *p, int sz);
    inline bool IsSkipping() { return m_4 == 0; }
    void Transfer(void *p, int sz); // 0x00482e10
};

void EStream_482e10::Transfer(void *p, int sz) // 0x00482e10
{
    if (IsSkipping()) {
        V08(0, sz);
    } else {
        V08(p, sz);
    }
}

// 7. 0x00483500 (74 B)
struct EStreamBase_483500 {
    int m_4;
    char pad8[4];
    bool m_c;
    virtual void V00();
    inline EStreamBase_483500(int b) { m_4 = b; m_c = false; }
};
struct EFileStream_483500 : public EStreamBase_483500 {
    void *m_10;
    bool m_14;
    virtual void V00();
    EFileStream_483500(void *a, int b, int c); // 0x00483500
};

EFileStream_483500::EFileStream_483500(void *a, int b, int c) // 0x00483500
    : EStreamBase_483500(b)
{
    m_10 = a;
    m_14 = (c == 1);
}

// 8. 0x00494db0 (74 B)
struct ESkelOwner_494db0 {
    char pad0[0xc];
    EScriptObject *m_c;
};
struct ESkelAnim_494db0 {
    ESkelOwner_494db0 *GetOwner();
    const char *GetAnimName();
    void NotifyDone(); // 0x00494db0
};

void ESkelAnim_494db0::NotifyDone() // 0x00494db0
{
    ESkelOwner_494db0 *o = GetOwner();
    EScriptObject *s = o->m_c;
    if (s) {
        SendScriptMessage(s, "AnimCompleted", 0, 0, "s", GetAnimName());
    }
}

// 9. 0x00509d50 (74 B)
struct EScriptMgr_509d50 {
    void Shutdown();
};
bool CallHook_509d50(EScriptMgr_509d50 *mgr, const char *fn, const char *fmt, ...);
struct EGameApp_509d50 {
    char pad0[0x9a34];
    EScriptMgr_509d50 m_9a34;
    void SetState(int a, int b);
    void ShutdownScripts(); // 0x00509d50
};

void EGameApp_509d50::ShutdownScripts() // 0x00509d50
{
    bool ok = CallHook_509d50(&m_9a34, "run_hook", "s", "shutdown");
    m_9a34.Shutdown();
    SetState(2, 0);
}

// 10. 0x005e0130 (74 B)
struct ECodeStr_5e0130 {
    char m_0[3];
    char m_3[0xff];
    void Set(const char *a, const char *b); // 0x005e0130
};

void ECodeStr_5e0130::Set(const char *a, const char *b) // 0x005e0130
{
    strncpy(m_0, a, 3);
    m_0[2] = 0;
    strncpy(m_3, b, 0xff);
    m_3[0xfe] = 0;
}

// 12. 0x0040b9a0 (73 B)
struct EAppAsync_40b9a0 {
    char pad0[0x9587];
    unsigned char m_9587;
};
extern EAppAsync_40b9a0 *g_app_40b9a0;
struct EFileWait_40b9a0 {
    char pad0[0x28];
    void *m_28;
    char m_2c[0x14];
    bool Wait(); // 0x0040b9a0
};

bool EFileWait_40b9a0::Wait() // 0x0040b9a0
{
    if (g_app_40b9a0->m_9587) {
        int ok;
        unsigned long n;
        ok = GetOverlappedResult(m_28, &m_2c, &n, 1);
        return ok != 0;
    } else {
        return true;
    }
}

// 13. 0x0042c5b0 (73 B)
struct EEntDead_42c5b0 {
    char pad0[0x64];
    unsigned int m_64;
    inline bool IsDead() { return (m_64 & 3) != 0; }
};
struct ERefHold_42c5b0 {
    char pad0[0x20];
    EEntDead_42c5b0 *m_20;
};
struct ELight_42c5b0 {
    char pad0[0x78];
    ERefHold_42c5b0 *m_78;
    void CleanupReferences(); // 0x0042c5b0
};

void ELight_42c5b0::CleanupReferences() // 0x0042c5b0
{
    if (m_78 && m_78->m_20 && m_78->m_20->IsDead()) {
        m_78->m_20 = 0;
    }
}

// 14. 0x00494c20 (73 B)
struct ESkelAnim_494c20 {
    char pad0[0xc];
    unsigned char m_c;
    unsigned char m_d;
    unsigned char m_e;
    bool HasAnims(unsigned char x); // 0x00494c20
};

bool ESkelAnim_494c20::HasAnims(unsigned char x) // 0x00494c20
{
    return x >= m_c && x < m_c + m_e;
}

// 15 & 16. 0x0054d430 (73 B), 0x0054d480 (73 B)
struct ESubV_54d430 {
    virtual void V00();
    virtual void V04();
    virtual void V08(int a, int b);
    virtual void V0C(int a, int b);
};
struct ERecordPlayback_54d430 {
    char pad0[0x19];
    unsigned char m_19;
    unsigned char m_1a;
    char pad1b[0x120 - 0x1b];
    ESubV_54d430 *m_120;
    void RecordArbitrary(int a, int b); // 0x0054d430
    void PlaybackArbitrary(int a, int b); // 0x0054d480
};

void ERecordPlayback_54d430::RecordArbitrary(int a, int b) // 0x0054d430
{
    if (!m_19) {
        return;
    }
    if (m_120) {
        ESubV_54d430 *s = m_120;
        s->V0C(a, b);
    }
}

void ERecordPlayback_54d430::PlaybackArbitrary(int a, int b) // 0x0054d480
{
    if (!m_1a) {
        return;
    }
    if (m_120) {
        ESubV_54d430 *s = m_120;
        s->V08(a, b);
    }
}

// 17. 0x005e03b0 (73 B)
struct EPathData_5e03b0 {
    int m_0;
    float m_4;
    float m_8;
    unsigned int m_pad : 5;
    unsigned int m_count : 27;
};
struct ESayLineDisplayManager_5e03b0 {
    char pad0[0x3c];
    EPathData_5e03b0 *m_3c;
    void SetCurrentSaylineLineTime(float dur); // 0x005e03b0
};

void ESayLineDisplayManager_5e03b0::SetCurrentSaylineLineTime(float dur) // 0x005e03b0
{
    if (!m_3c) {
        return;
    }
    int n = m_3c->m_count;
    m_3c->m_4 = dur;
    m_3c->m_8 = dur / (float)n;
}

// 18. 0x0062c000 (73 B)
struct EPageTgt_62c000 {
    void Send(int msg);
};
struct EInGamePage_62c000 {
    char pad0[0x100];
    int m_100;
    char pad104[0x15c - 0x104];
    int m_15c;
    char pad160[0x190 - 0x160];
    EPageTgt_62c000 *m_190;
    char pad194[0x19c - 0x194];
    int m_19c;
    inline bool IsSelected() { return m_100 == m_15c; }
    void OffscreenRender(int msg); // 0x0062c000
};

void EInGamePage_62c000::OffscreenRender(int msg) // 0x0062c000
{
    if (m_19c == 5 && !IsSelected()) {
        m_190->Send(msg);
    }
}

// 19. 0x006a7140 (73 B)
struct EProfileOneShot {
    unsigned __int64 m_0;
    int m_8;
    EProfileOneShot(int tag); // 0x006a7140
};

EProfileOneShot::EProfileOneShot(int tag) // 0x006a7140
{
    m_0 = 0;
    m_8 = tag;
    unsigned __int64 t;
    __asm {
        rdtsc
        mov dword ptr [t+4], edx
        mov dword ptr [t], eax
    }
    m_0 -= t;
}

// 20. 0x0041b4c0 (72 B)
struct ERecCmp_41b4c0 {
    int m_0;
    unsigned int m_4;
    unsigned int m_8;
};

int CompareRec_41b4c0(const void *a, const void *b) // 0x0041b4c0
{
    const ERecCmp_41b4c0 *pa = (const ERecCmp_41b4c0 *)a;
    const ERecCmp_41b4c0 *pb = (const ERecCmp_41b4c0 *)b;
    if (pa->m_8 != pb->m_8) {
        return pa->m_8 > pb->m_8;
    } else {
        return pa->m_4 > pb->m_4;
    }
}

// 21. 0x00507860 (72 B)
struct ETArray_507860 {
    char pad0[0xc];
    ETArray_507860(int a, int b);
};
struct EArrWrap_507860 : public ETArray_507860 {
    inline EArrWrap_507860() : ETArray_507860(0x1a, 0) {}
};
struct EArrObj_507860 {
    int m_0;
    EArrWrap_507860 m_4;
    int m_10;
    char pad14[0x18];
    float m_2c;
    float m_30;
    EArrObj_507860(); // 0x00507860
};

EArrObj_507860::EArrObj_507860() // 0x00507860
{
    m_0 = 0;
    m_10 = 0;
    m_2c = 0.0f;
    m_30 = 0.0f;
}

// ============================================================================
// Core Engine Functions Batch 20 (65-71 B)
// ============================================================================

extern "C" {
    __declspec(dllimport) void __cdecl free(void *p);
    double __cdecl sqrt(double x);
}
#pragma intrinsic(sqrt)

// 1. 0x0044eda0 (71 B)
struct EMeshFrag_44eda0 : public EVec3Zero_418be0 {
    EVec3Zero_418be0 m_c;
    EMeshFrag_44eda0(); // 0x0044eda0
};

EMeshFrag_44eda0::EMeshFrag_44eda0() // 0x0044eda0
{
}

// 2. 0x004a97f0 (71 B)
struct EVecGap_4a97f0 : public EVec3Zero_418be0 {
    char padc[8];
    EVec3Zero_418be0 m_14;
    EVecGap_4a97f0(); // 0x004a97f0
};

EVecGap_4a97f0::EVecGap_4a97f0() // 0x004a97f0
{
}

// 3. 0x0052d240 (71 B)
struct EThreadMgr_52d240 {
    char pad0[0x4c];
    void *m_4c;
    unsigned char m_50;
    void PreStart();
};
extern EThreadMgr_52d240 *g_threadMgr_52d240;
unsigned long __stdcall ThreadProc_52d240(void *arg);

void StartThread_52d240() // 0x0052d240
{
    if (!g_threadMgr_52d240) {
        return;
    }
    g_threadMgr_52d240->m_50 = 0;
    g_threadMgr_52d240->PreStart();
    unsigned long tid;
    g_threadMgr_52d240->m_4c = CreateThread(0, 0, ThreadProc_52d240, 0, 0, &tid);
}

// 4. 0x005f6360 (71 B)
struct EVec3XYZ_5f6360 {
    float x, y, z;
    inline EVec3XYZ_5f6360() { x = 0.0f; y = 0.0f; z = 0.0f; }
};
struct EVecPairXYZ_5f6360 : public EVec3XYZ_5f6360 {
    EVec3XYZ_5f6360 m_c;
    EVecPairXYZ_5f6360(); // 0x005f6360
};

EVecPairXYZ_5f6360::EVecPairXYZ_5f6360() // 0x005f6360
{
}

// 5. 0x00612250 (71 B)
struct EVec2AddEq_612250 {
    float m[2];
    EVec2AddEq_612250 &operator+=(const EVec2AddEq_612250 &o); // 0x00612250
};

EVec2AddEq_612250 &EVec2AddEq_612250::operator+=(const EVec2AddEq_612250 &o) // 0x00612250
{
    for (unsigned int i = 0; i < 2; ++i) {
        m[i] += o.m[i];
    }
    return *this;
}

// 6. 0x0061c110 (71 B) -- Issue #112 (widget slot pruning)
struct EWidgetSlot_61c110 {
    void PruneDead();
};
struct EWidgetSub14_61c110 {
    void Prune14();
};
struct EUserInterfaceManager_61c110 {
    char pad0[8];
    EWidgetSlot_61c110 *m_8;
    EWidgetSlot_61c110 *m_c;
    int m_10;
    EWidgetSub14_61c110 *m_14;
    void CleanupReferences(); // 0x0061c110
};

void EUserInterfaceManager_61c110::CleanupReferences() // 0x0061c110
{
    if (m_c) {
        m_c->PruneDead();
    }
    if (m_8) {
        m_8->PruneDead();
    }
    if (m_14) {
        m_14->Prune14();
    }
}

// 7. 0x00492e20 (70 B)
struct EXVec4_492e20 {
    float v[4];
    void XVector3(void *m);
};
struct EXMat4_492e20 {
    EXVec4_492e20 m_0;
    EXVec4_492e20 m_10;
    EXVec4_492e20 m_20;
    EXVec4_492e20 m_30;
    void Transform(void *m); // 0x00492e20
};

void EXMat4_492e20::Transform(void *m) // 0x00492e20
{
    m_0.XVector3(m);
    m_10.XVector3(m);
    m_20.XVector3(m);
    m_30.XVector3(m);
}

// 8. 0x004aee00 (70 B)
struct EPoolRec_4aee00 {
    int m_0;
    int m_4;
    char pad8[8];
    float m_10;
};
struct EPoolArr_4aee00 {
    EPoolRec_4aee00 *ElementGet(int id);
};
extern float g_flt_4aee00;
struct EParticleManager_4aee00 {
    EPoolArr_4aee00 *m_0;
    int *m_4;
    void SubCall(int a, int b);
    void DrawEmitter(int idx); // 0x004aee00
};

void EParticleManager_4aee00::DrawEmitter(int idx) // 0x004aee00
{
    EPoolRec_4aee00 *e = m_0->ElementGet(m_4[idx]);
    g_flt_4aee00 = e->m_10;
    SubCall(e->m_4, 1);
}

// 9. 0x0048c850 (69 B)
struct EBlendAnim_48c850 {
    char pad0[0x104];
    float m_104;
    char pad108[0x14];
    int m_11c;
    void PreAdvance();
    void PostAdvance(float dt);
    void update(float dt); // 0x0048c850
};

void EBlendAnim_48c850::update(float dt) // 0x0048c850
{
    PreAdvance();
    if (m_11c == 0) {
        m_104 += dt;
        PostAdvance(dt);
    }
}

// 10. 0x004a12b0 (69 B)
void NativeDiag_4a12b0(const char *fmt, ...);
struct ELineParticleEntity_4a12b0 {
    char pad0[0x20];
    const char *m_20;
    char pad24[0xa4 - 0x24];
    int m_a4;
    int m_a8;
    char padac[0x1cc - 0xac];
    int m_1cc;
    void DebugDumpInfo(); // 0x004a12b0
};

void ELineParticleEntity_4a12b0::DebugDumpInfo() // 0x004a12b0
{
    const char *name = m_20;
    NativeDiag_4a12b0("%s: line particles %d/%d (max %d)", name, m_a8, m_a4, m_1cc);
}

// 11. 0x004c6340 (69 B)
struct ERand_4c6340 {
    int GetInt();
};
extern ERand_4c6340 g_rand_4c6340;
extern unsigned char g_flags_4c6340[];
struct EBubbleControlHandler_4c6340 {
    char pad0[0x24c];
    int m_24c;
    int PickRandomPower(); // 0x004c6340
};

int EBubbleControlHandler_4c6340::PickRandomPower() // 0x004c6340
{
    if (m_24c < 1) {
        return 0;
    }
    int r;
    do {
        r = g_rand_4c6340.GetInt() % m_24c;
    } while (!g_flags_4c6340[r]);
    return r;
}

// 12. 0x004c3760 (68 B)
struct ECtxBase_4c3760 {
    void Clear();
    ~ECtxBase_4c3760();
};
struct ECtxListDtor_4c3760 {
    ECtxBase_4c3760 m_4;
    virtual ~ECtxListDtor_4c3760(); // scalar deleting dtor 0x004c3760
};

inline ECtxListDtor_4c3760::~ECtxListDtor_4c3760()
{
    m_4.Clear();
}

void ForceDtor_4c3760(ECtxListDtor_4c3760 *p)
{
    delete p;
}

// 13. 0x005f1970 (68 B)
struct EScrStr_5f1970 {
    void GetStringField(const char *name, const char **out);
};
struct EPlayerEntity_5f1970 {
    char pad0[0xc];
    EScrStr_5f1970 *m_c;
    bool HasHeldItem(); // 0x005f1970
};

bool EPlayerEntity_5f1970::HasHeldItem() // 0x005f1970
{
    const char *s = 0;
    EScrStr_5f1970 *o = m_c;
    o->GetStringField("HeldItem", &s);
    if (!s || !s[0]) {
        return false;
    }
    return true;
}

// 14. 0x006135b0 (68 B)
struct ECmpU32Rec_6135b0 {
    int m_0;
    unsigned int m_4;
};

int CmpU32_6135b0(const void *a, const void *b) // 0x006135b0
{
    const ECmpU32Rec_6135b0 *pa = (const ECmpU32Rec_6135b0 *)a;
    const ECmpU32Rec_6135b0 *pb = (const ECmpU32Rec_6135b0 *)b;
    if (pa->m_4 > pb->m_4) {
        return 1;
    } else if (pa->m_4 < pb->m_4) {
        return -1;
    } else {
        return 0;
    }
}

// 15. 0x004a30f0 (67 B)
struct ESoftLineParticleEntity_4a30f0 {
    char pad0[0x1c4];
    unsigned int m_1c4;
    void SetActiveWaveyShape(unsigned int x); // 0x004a30f0
};

void ESoftLineParticleEntity_4a30f0::SetActiveWaveyShape(unsigned int x) // 0x004a30f0
{
    if (x < 0) {
        m_1c4 = (unsigned int)-1;
    } else if (x >= 10) {
        m_1c4 = 9;
    } else {
        m_1c4 = x;
    }
}

// 16. 0x004fa120 (67 B)
extern const char *g_langNames_4fa120[];
struct GameApp_4fa120 {
    char pad0[0x9554];
    char m_9554[0x1a];
    char pad956e[2];
    int m_9570;
    void GetLanguageString(int lang); // 0x004fa120
};

void GameApp_4fa120::GetLanguageString(int lang) // 0x004fa120
{
    m_9570 = lang;
    strncpy(m_9554, g_langNames_4fa120[lang], 0x1a);
    m_9554[0x19] = 0;
}

// 17. 0x00508b20 (67 B)
struct EGameApp_508b20 {
    char pad0[0x9e04];
    unsigned int m_9e04;
    void SetState(unsigned int mask, bool on); // 0x00508b20
};

void EGameApp_508b20::SetState(unsigned int mask, bool on) // 0x00508b20
{
    if (on) {
        m_9e04 |= mask;
    } else {
        m_9e04 &= ~mask;
    }
}

// 18. 0x005f5a50 (66 B)
struct EVec3Copy_5f5a50 {
    float x, y, z;
};
struct ERigidBody_5f5a50 {
    char pad0[0x78];
    EVec3Copy_5f5a50 m_78;
    EVec3Copy_5f5a50 m_84;
    void ApplyImpulse(const EVec3Copy_5f5a50 *a, const EVec3Copy_5f5a50 *b); // 0x005f5a50
};

void ERigidBody_5f5a50::ApplyImpulse(const EVec3Copy_5f5a50 *a, const EVec3Copy_5f5a50 *b) // 0x005f5a50
{
    m_78 = *a;
    m_84 = *b;
}

// 19. 0x00608dc0 (66 B)
struct EObj380_608dc0 {
    char pad0[0x380];
    EObj380_608dc0(int a, int b);
    inline void *operator new(unsigned int sz) { return _aligned_malloc(sz, 0x10); }
};

EObj380_608dc0 *Alloc380_608dc0(int a, int b) // 0x00608dc0
{
    return new EObj380_608dc0(a, b);
}

// 20. 0x00533400 (65 B)
struct EFactObj_533400 {
    char pad4[0x18];
    void *m_1c;
    virtual void V00(int a);
};
struct EFactory_533400 {
    char pad0[0x10];
    EFactObj_533400 *(__cdecl *m_10)(int a, int b);
    EFactObj_533400 *Create(int a, int b); // 0x00533400
};

EFactObj_533400 *EFactory_533400::Create(int a, int b) // 0x00533400
{
    EFactObj_533400 *o = m_10(a, b);
    o->m_1c = this;
    o->V00(a);
    return o;
}

// 26. 0x00550830 (65 B) -- Issue #112 (journal goals clear)
struct EGoals_550830 {
    void RemoveAllGoals();
};
struct EInGamePage_550830 {
    char pad0[0x184];
    EGoals_550830 *m_184;
};
struct EMenuMgr_550830 {
    EInGamePage_550830 *GetPage(const char *name);
};
struct EAppMenu_550830 {
    char pad0[0x8c64];
    EMenuMgr_550830 *m_8c64;
};
extern EAppMenu_550830 *g_app_550830;
struct ELoadSaveGame_550830 {
    void SubClear();
    void clearStatePriorToLoad(); // 0x00550830
};

void ELoadSaveGame_550830::clearStatePriorToLoad() // 0x00550830
{
    EInGamePage_550830 *p = g_app_550830->m_8c64->GetPage("InGameMenu");
    EGoals_550830 *g = p->m_184;
    g->RemoveAllGoals();
    SubClear();
}

// 27. 0x00608d70 (65 B)
struct EItemInit_608d70 {
    float m_0;
    int m_4;
    int m_8;
    unsigned char m_c;
    unsigned char m_d;
    char pade[2];
    int m_10;
    EItemInit_608d70(); // 0x00608d70
};

EItemInit_608d70::EItemInit_608d70() // 0x00608d70
{
    m_0 = 0.0f;
    m_4 = 0;
    m_8 = -1;
    m_c = 0;
    m_d = 0;
    m_10 = 0;
}

// 28. 0x00636b00 (65 B) -- Issue #112 (journal scroll)
struct EGoalSheet_636b00 {
    char pad0[0x184];
    int m_184;
    int m_188;
    void DecrementMenuSelectionRow(); // 0x00636b00
};

void EGoalSheet_636b00::DecrementMenuSelectionRow() // 0x00636b00
{
    if (m_184 > 0) {
        m_184 -= 1;
        m_188 = m_184 + 0xb;
    }
}

// ============================================================================
// Core Engine Functions Batch 21 (56-64 B, 65.00% Milestone!)
// ============================================================================

extern "C" {
    __declspec(dllimport) char * __cdecl _strlwr(char *s);
    __declspec(dllimport) int __cdecl _snprintf(char *buf, unsigned int count, const char *fmt, ...);
}

// 1. 0x005e8940 (64 B)
struct EVecHolder_5e8940 {
    char pad0[0x40];
    EVec3Copy_5f5a50 m_40;
};
struct EVecWrap_5e8940 {
    char pad0[0x10];
    EVecHolder_5e8940 *m_10;
};
struct EBallTrailEntity_5e8940 {
    char pad0[0x110];
    EVecWrap_5e8940 *m_110;
    EVec3Copy_5f5a50 GetAttachPos(); // 0x005e8940
};

EVec3Copy_5f5a50 EBallTrailEntity_5e8940::GetAttachPos() // 0x005e8940
{
    EVecWrap_5e8940 *w = m_110;
    EVecHolder_5e8940 *h = w->m_10;
    return h->m_40;
}

// 2. 0x0063a110 (64 B) -- Issue #112
struct EScrapBookPopup_63a110 {
    char pad0[0x114];
    int m_114;
    char pad118[0x130 - 0x118];
    int m_130;
    char pad134[0xc];
    int m_140;
    int m_144;
    void InitMenu(int v); // 0x0063a110
};

void EScrapBookPopup_63a110::InitMenu(int v) // 0x0063a110
{
    m_130 = v;
    m_140 = 0;
    m_144 = 0;
    m_114 = -1;
}

// 3. 0x0064d9b0 (64 B) -- Issue #112
struct EMenuSub_64d9b0 {
    char pad0[0x130];
    unsigned char m_130;
};
struct EMenuMgr_64d9b0 {
    char pad0[0x1cc];
    EMenuSub_64d9b0 *m_1cc;
};
struct EAppMenu_64d9b0 {
    char pad0[0x8c64];
    EMenuMgr_64d9b0 *m_8c64;
};
extern EAppMenu_64d9b0 *g_app_64d9b0;
struct EMenuHide_64d9b0 {
    char pad0[0x2e4];
    float m_2e4;
    char pad2e8[0x464 - 0x2e8];
    unsigned char m_464;
    void Hide(); // 0x0064d9b0
};

void EMenuHide_64d9b0::Hide() // 0x0064d9b0
{
    EMenuSub_64d9b0 *s = g_app_64d9b0->m_8c64->m_1cc;
    s->m_130 = 0;
    m_2e4 = 0.0f;
    m_464 = 0;
}

// 4. 0x0040de00 (63 B)
struct ECollisionManager_40de00 {
    int Step1(int a, int r);
    int Step2(int a, int r);
    int MultiCheckCollision(int a); // 0x0040de00
};

int ECollisionManager_40de00::MultiCheckCollision(int a) // 0x0040de00
{
    int r = 0;
    r = Step1(a, r);
    r = Step2(a, r);
    return r;
}

// 5. 0x0042fae0 (63 B)
struct EPool54_42fae0 {
    char pad0[0x10];
    int m_10;
    void *ElementGet(int id);
};
struct EPoolGet_42fae0 {
    EPool54_42fae0 *m_0;
    int *m_4;
    void *Get(int idx); // 0x0042fae0
};

void *EPoolGet_42fae0::Get(int idx) // 0x0042fae0
{
    if (idx < m_0->m_10) {
        void *p = m_0->ElementGet(m_4[idx]);
        return p;
    } else {
        return 0;
    }
}

// 6. 0x004c14e0 (63 B) -- Issue #111 (EShieldCtrl)
struct EBubbleControlHandler_4c14e0 {
    char pad0[0x27c];
    int m_27c;
    bool Exit3();
    bool Deactivate();
    bool EndCharge(); // 0x004c14e0
};

bool EBubbleControlHandler_4c14e0::EndCharge() // 0x004c14e0
{
    switch (m_27c) {
    case 3:
        return Exit3();
        break;
    case 6:
        return Deactivate();
    }
    return true;
}

// 7. 0x005e5300 (63 B)
struct EEventAnim_5e5300 {
    int m_0;
    int m_4;
    int m_8;
    int m_c;
    int m_10;
    EEventAnim_5e5300(); // 0x005e5300
};

EEventAnim_5e5300::EEventAnim_5e5300() // 0x005e5300
{
    m_0 = 0;
    m_4 = 0;
    m_8 = 0;
    m_c = 0;
    m_10 = 0;
}

// 8. 0x004d4fe0 (62 B)
struct EQuatAssign_4d4fe0 {
    float x, y, z, w;
    EQuatAssign_4d4fe0 &operator=(const EQuatAssign_4d4fe0 &o); // 0x004d4fe0
};

EQuatAssign_4d4fe0 &EQuatAssign_4d4fe0::operator=(const EQuatAssign_4d4fe0 &o) // 0x004d4fe0
{
    x = o.x;
    y = o.y;
    z = o.z;
    w = o.w;
    return *this;
}

// 9. 0x00535670 (62 B) -- Issue #112
void GlobalSetFlag_535670(bool on);
struct EMenuTimer_535670 {
    char pad0[8];
    float m_8;
};
struct EAppTimer_535670 {
    char pad0[0x8c64];
    EMenuTimer_535670 *m_8c64;
};
extern EAppTimer_535670 *g_app_535670;
struct PCGameApp_535670 {
    void SetWindowActive(bool on); // 0x00535670
};

void PCGameApp_535670::SetWindowActive(bool on) // 0x00535670
{
    GlobalSetFlag_535670(on);
    if (g_app_535670->m_8c64) {
        g_app_535670->m_8c64->m_8 = 400.0f;
    }
}

// 10. 0x004a3ca0 (61 B)
struct EMeshDistribution_4a3ca0 {
    char pad0[0x1c];
    EEntDead_42c5b0 *m_1c;
    bool CleanupReferences(); // 0x004a3ca0
};

bool EMeshDistribution_4a3ca0::CleanupReferences() // 0x004a3ca0
{
    if (m_1c && m_1c->IsDead()) {
        m_1c = 0;
        return true;
    }
    return false;
}

// 11. 0x00554a20 (61 B)
struct EScreenFade {
    char pad0[0x174];
    float m_174;
    char pad178[0xc];
    float m_184;
    bool FadeIsTransparent(); // 0x00554a20
};

bool EScreenFade::FadeIsTransparent() // 0x00554a20
{
    if (m_184 <= 0.0 && m_174 <= 0.0) {
        return true;
    }
    return false;
}

// 12. 0x0064cc50 (61 B) -- Issue #112
struct EKeyboardUI {
    char pad0[0x134];
    unsigned char m_134;
    char m_135[0xff];
    void initErrorMessage(const char *s); // 0x0064cc50
};

void EKeyboardUI::initErrorMessage(const char *s) // 0x0064cc50
{
    strncpy(m_135, s, 0xff);
    m_135[0xfe] = 0;
    m_134 = 1;
}

// 13. 0x006a3b70 (61 B)
struct EMemUse_6a3b70 {
    int m_0;
    char pad4[8];
    int m_c;
    void *m_10;
    int GetBytes(); // 0x006a3b70
};

int EMemUse_6a3b70::GetBytes() // 0x006a3b70
{
    int total = 0;
    if (m_10) {
        total += m_c * 32;
    }
    total += m_0 * 0x58;
    return total;
}

// 14. 0x00472420 (60 B) -- Issue #110 (EPhysics)
struct EVecScale_472420 {
    float x, y, z;
    void Scale(float s);
};
struct EPlayerPhysicsInt_472420 {
    char pad0[0x80];
    EVecScale_472420 m_80;
    void Move_Animation(int a, float dt, int b, int c);
    void Move_Cantilever(int a, float dt); // 0x00472420
};

void EPlayerPhysicsInt_472420::Move_Cantilever(int a, float dt) // 0x00472420
{
    m_80.Scale(2.0f);
    Move_Animation(a, dt, 0, 0);
}

// 15. 0x006113f0 (60 B)
struct ETightropeEntity_6113f0 {
    char pad0[0x124];
    float m_124;
    float m_128;
    float m_12c;
    void AddVelocity(const float *p); // 0x006113f0
};

void ETightropeEntity_6113f0::AddVelocity(const float *p) // 0x006113f0
{
    m_124 += p[0];
    m_12c += p[1];
}

// 16. 0x0063efe0 (60 B)
struct EVecArrCtor_63efe0 : public EVec3Zero_418be0 {
    EArrWrap_507860 m_c;
    EVecArrCtor_63efe0(); // 0x0063efe0
};

EVecArrCtor_63efe0::EVecArrCtor_63efe0() // 0x0063efe0
{
}

// 17. 0x006a2a70 (60 B)
struct EHashEnt_6a2a70 {
    char pad0[0x1c];
    unsigned int m_1c;
};
struct ESplinePath_6a2a70 {
    char pad0[0xc];
    unsigned int m_c;
    EHashEnt_6a2a70 *m_10;
    unsigned int getWaypoint(unsigned int idx); // 0x006a2a70
};

unsigned int ESplinePath_6a2a70::getWaypoint(unsigned int idx) // 0x006a2a70
{
    if (m_c <= 0) {
        return idx;
    }
    if (idx < m_c) {
        return m_10[idx].m_1c;
    } else {
        return 0;
    }
}

// 18. 0x0040b9f0 (59 B)
struct EFileDone_40b9f0 {
    char pad0[0x2c];
    unsigned int m_2c;
    bool IsDone(); // 0x0040b9f0
};

bool EFileDone_40b9f0::IsDone() // 0x0040b9f0
{
    return g_app_40b9a0->m_9587 ? (m_2c != 0x103) : true;
}

// 19. 0x004a4870 (59 B)
struct EMeshEmitterEntity_4a4870 {
    char pad0[0x20];
    const char *m_20;
    char pad24[0xa4 - 0x24];
    int m_a4;
    int m_a8;
    void DebugDumpInfo(); // 0x004a4870
};

void EMeshEmitterEntity_4a4870::DebugDumpInfo() // 0x004a4870
{
    const char *name = m_20;
    NativeDiag_4a12b0("%s: mesh particles %d/%d", name, m_a8, m_a4);
}

// 20. 0x004d4f10 (59 B)
struct EQuatCtor_4d4f10 {
    float x, y, z, w;
    EQuatCtor_4d4f10(const EVec3Copy_5f5a50 &v, float wIn); // 0x004d4f10
};

EQuatCtor_4d4f10::EQuatCtor_4d4f10(const EVec3Copy_5f5a50 &v, float wIn) // 0x004d4f10
{
    x = v.x;
    y = v.y;
    z = v.z;
    w = wIn;
}

// 21. 0x00553de0 (59 B)
struct EScrCall5_553de0 {
    void Call5(int a, int *pb, const char *scope, void *ctx, int flag);
};
struct EAppScr5_553de0 {
    char pad0[0x9a34];
    EScrCall5_553de0 m_9a34;
};
extern EAppScr5_553de0 *g_app_553de0;
extern int g_flag_553de0;
struct ELoadSaveGame_553de0 {
    char pad0[0x4680];
    int m_4680;
    void SaveLuaSaveableState(int a, int b); // 0x00553de0
};

void ELoadSaveGame_553de0::SaveLuaSaveableState(int a, int b) // 0x00553de0
{
    g_app_553de0->m_9a34.Call5(a, &b, "Global", &m_4680, g_flag_553de0);
}

// 22. 0x005ebfe0 (59 B)
bool IsNibble_5ebfe0(unsigned int x) // 0x005ebfe0
{
    unsigned int n = (x >> 28) & 0xf;
    return n == 0xe || n == 0xf || n == 8;
}

// 23. 0x0042c880 (58 B)
struct EPoolNew_42c880 {
    int ElementNew();
    void *ElementGet(int id);
};
struct ELightManager_42c880 {
    char pad0[0x48];
    EPoolNew_42c880 *m_48;
    void *AddLight(); // 0x0042c880
};

void *ELightManager_42c880::AddLight() // 0x0042c880
{
    void *p;
    int id = m_48->ElementNew();
    if (!id) {
        return 0;
    }
    p = m_48->ElementGet(id);
    return p;
}

// 24. 0x004875e0 (58 B)
struct ETriggerOBB_4875e0 {
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual void V0C();
    virtual void V10();
    virtual void V14();
    virtual void V18();
    virtual void V1C();
    virtual void V20();
    virtual void V24();
    virtual void V28();
    virtual void V2C();
    virtual const char *V30();
    const char *GetName();
    void Describe(char *buf, int n); // 0x004875e0
};

void ETriggerOBB_4875e0::Describe(char *buf, int n) // 0x004875e0
{
    _snprintf(buf, n, "%s/%s", V30(), GetName());
}

// 25. 0x0048bd90 (58 B)
struct ESrc_48bd90 {
    char pad0[8];
    int m_8;
    int m_c;
};
struct EBlendAnimShared_48bd90 {
    char pad0[0x10];
    ESrc_48bd90 *m_10;
    void Init(int b, int a);
    void loadFromMemory(ESrc_48bd90 *p); // 0x0048bd90
};

void EBlendAnimShared_48bd90::loadFromMemory(ESrc_48bd90 *p) // 0x0048bd90
{
    m_10 = p;
    int a = p->m_8;
    int b = p->m_c;
    Init(b, a);
}

// 26. 0x0048d3e0 (58 B)
struct EBlendAnimChannel_48d3e0 {
    int m_0;
    unsigned int m_4;
    bool IsDone(float t); // 0x0048d3e0
};

bool EBlendAnimChannel_48d3e0::IsDone(float t) // 0x0048d3e0
{
    if (t * 30.0 > (double)m_4) {
        return true;
    }
    return false;
}

// 27. 0x004e5310 (58 B)
struct ECamera_4e5310 {
    char pad0[0x480];
    void *m_480;
    char pad484[0x90c - 0x484];
    unsigned int m_90c;
    bool testAutoRotateMode(); // 0x004e5310
};

bool ECamera_4e5310::testAutoRotateMode() // 0x004e5310
{
    return m_480 != 0 && (m_90c & 1) != 0;
}

// 28. 0x004ffa00 (58 B)
struct ESub19c_4ffa00 {
    void Reset19c();
};
struct GameApp_4ffa00 {
    char pad0[0x19c];
    ESub19c_4ffa00 *m_19c;
    char pad1a0[0x200 - 0x1a0];
    int m_200;
    void Step2();
    void Step3(int x);
    bool EndFrame(); // 0x004ffa00
};

bool GameApp_4ffa00::EndFrame() // 0x004ffa00
{
    m_19c->Reset19c();
    Step2();
    Step3(0);
    m_200 = 0;
    return true;
}

// 29. 0x00553cb0 (57 B)
struct ELoadSaveGame_553cb0 {
    unsigned int ConvertBytesToBlocks(unsigned int sz); // 0x00553cb0
};

unsigned int ELoadSaveGame_553cb0::ConvertBytesToBlocks(unsigned int sz) // 0x00553cb0
{
    unsigned int ps = 0x1000;
    unsigned int n = sz / ps;
    if (sz % ps > 0) {
        n += 1;
    }
    return n;
}

// 30. 0x00622050 (57 B) -- Issue #112
struct EPageBase_622050 {
    char pad4[0x1f4 - 4];
    virtual void V00();
    EPageBase_622050();
};
struct EHUDCounter_622050 : public EPageBase_622050 {
    int m_1f4;
    int m_1f8;
    virtual void V00();
    EHUDCounter_622050(); // 0x00622050
};

EHUDCounter_622050::EHUDCounter_622050() // 0x00622050
{
    m_1f4 = 0;
    m_1f8 = 0;
}

// 31. 0x00635110 (57 B) -- Issue #112
struct EGoalSheet_635110 {
    int m_4;
    virtual void V00();
    virtual void V04();
    virtual void V08();
    void ItemSelected(); // 0x00635110
};

void EGoalSheet_635110::ItemSelected() // 0x00635110
{
    if (m_4 == 0) {
        V04();
    } else if (m_4 == 1) {
        V08();
    }
}

// 32. 0x005f3cb0 (56 B)
struct EPsiBlastManager_5f3cb0 {
    char pad0[8];
    int m_8;
    int m_c;
    char pad10[0xc];
    int m_1c;
    int m_20;
    float m_24;
    unsigned char m_28;
    void AttractModeReset(); // 0x005f3cb0
};

void EPsiBlastManager_5f3cb0::AttractModeReset() // 0x005f3cb0
{
    m_8 = 0;
    m_c = -1;
    m_1c = 0;
    m_24 = 0.0f;
    m_28 = 0;
}

// 43. 0x0061ab20 (56 B) -- Issue #112 (EUserItems)
struct EPair8_61ab20 {
    int a, b;
};
struct ERankCounter_61ab20 {
    char pad0[0x3c];
    EPair8_61ab20 m_3c;
    char pad44[0xc];
    EPair8_61ab20 m_50;
    char pad58[0x21c - 0x58];
    float m_21c;
    void SubReset();
    void ResetBase();
    void UnloadLevel(); // 0x0061ab20
};

void ERankCounter_61ab20::UnloadLevel() // 0x0061ab20
{
    m_50 = m_3c;
    m_21c = 0.0f;
    SubReset();
    ResetBase();
}

// 44. 0x006226a0 (56 B) -- Issue #112
struct EJournalDisplay_6226a0 {
    float m_0;
    float m_4;
    float m_8;
    float m_c;
    char pad10[0x13c - 0x10];
    unsigned char m_13c;
    void ShowJournalIcon(float a, float b); // 0x006226a0
};

void EJournalDisplay_6226a0::ShowJournalIcon(float a, float b) // 0x006226a0
{
    m_0 = a;
    m_8 = b;
    m_4 = 0.0f;
    m_c = 0.0f;
    m_13c = 1;
}

// 45. 0x00627340 (56 B) -- Issue #112
struct EInGameDebugPage_627340 {
    char pad0[0xf0];
    int m_f0;
    void Wrap();
    void DecrementMenuSelectionColumn(); // 0x00627340
};

void EInGameDebugPage_627340::DecrementMenuSelectionColumn() // 0x00627340
{
    if (m_f0 - 10 >= 0) {
        m_f0 -= 10;
    } else {
        Wrap();
    }
}

// 46. 0x00655540 (56 B) -- Issue #112
struct EPageFlag_655540 {
    char pad0[0xf8];
    bool m_f8;
    char padf9[7];
    EPageFlag_655540 *m_100;
    bool GetFlag(); // 0x00655540
};

bool EPageFlag_655540::GetFlag() // 0x00655540
{
    if (m_100 == this) {
        return m_f8;
    } else {
        return m_100->GetFlag();
    }
    return false;
}

// 37. 0x004305e0 (55 B)
struct ELineCollision_4305e0 {
    char pad0[0xb0];
    unsigned int m_pad : 5;
    unsigned int m_count : 27;
    int m_b4;
    unsigned char *m_b8;
    unsigned char IsSkipped(unsigned int i); // 0x004305e0
};

unsigned char ELineCollision_4305e0::IsSkipped(unsigned int i) // 0x004305e0
{
    if (i >= m_count) {
        return 0;
    }
    return m_b8[i];
}

// 38. 0x0043a180 (55 B)
struct ESub1d4_43a180 {
    int Get();
};
struct EMesh_43a180 {
    char pad0[0x1d4];
    ESub1d4_43a180 *m_1d4;
    void getBlendWeights(int *out); // 0x0043a180
};

void EMesh_43a180::getBlendWeights(int *out) // 0x0043a180
{
    if (m_1d4) {
        *out = m_1d4->Get();
    } else {
        *out = 0;
    }
}

// 39. 0x0055c810 (55 B)
struct ESlideshowControlHandler_55c810 {
    char pad0[0x23c];
    int m_23c;
    int m_240;
    int m_244;
    int GetNextSlide(); // 0x0055c810
};

int ESlideshowControlHandler_55c810::GetNextSlide() // 0x0055c810
{
    int n = m_23c + 1;
    if (n > m_244 - 1) {
        n = 0;
    }
    return n;
}

// 40. 0x005f6750 (55 B)
extern float *g_fltPtr_5f6750;
extern float g_fltScale_5f6750;
struct ERBTorqueSpring_5f6750 {
    int m_0;
    float m_4;
    void SetK(float x); // 0x005f6750
};

void ERBTorqueSpring_5f6750::SetK(float x) // 0x005f6750
{
    float v = *g_fltPtr_5f6750;
    *(unsigned int *)&v &= 0x7fffffff;
    m_4 = x * v * g_fltScale_5f6750;
}

// 41. 0x00623ef0 (55 B) -- Issue #112
struct EFontMgr_623ef0 {
    void *LoadFont(const char *name, int a, int b);
};
struct EAppFont_623ef0 {
    char pad0[0x19c];
    EFontMgr_623ef0 *m_19c;
};
extern EAppFont_623ef0 *g_app_623ef0;
struct EFontWrap_623ef0 {
    void *m_0;
    EFontWrap_623ef0(const char *name); // 0x00623ef0
};

EFontWrap_623ef0::EFontWrap_623ef0(const char *name) // 0x00623ef0
{
    m_0 = 0;
    m_0 = g_app_623ef0->m_19c->LoadFont(name, 8, 0);
}

// 42. 0x00636fb0 (55 B) -- Issue #112
void CountGoals_636fb0(int a, void *b, int *out);
struct EGoalSheet_636fb0 {
    char pad0[0x118];
    int m_118;
    int m_11c;
    int m_120;
    int GetNumGoals(); // 0x00636fb0
};

int EGoalSheet_636fb0::GetNumGoals() // 0x00636fb0
{
    int count = 0;
    CountGoals_636fb0(m_118, &m_120, &count);
    return count;
}

// 43. 0x0041c9b0 (54 B)
struct EDomain_41c9b0 {
    char pad0[0x68];
    EDomain_41c9b0 *m_68;
    bool IsChildOf(const EDomain_41c9b0 *target); // 0x0041c9b0
};

bool EDomain_41c9b0::IsChildOf(const EDomain_41c9b0 *target) // 0x0041c9b0
{
    for (EDomain_41c9b0 *p = this; p != 0; p = p->m_68) {
        if (p == target) {
            return true;
        }
    }
    return false;
}

// ============================================================================
// Core Engine Functions Batch 22 (50-54 B, toward 66.00%!)
// ============================================================================

extern "C" {
    __declspec(dllimport) unsigned long __stdcall FormatMessageA(unsigned long dwFlags, const void *lpSource, unsigned long dwMessageId, unsigned long dwLanguageId, char *lpBuffer, unsigned long nSize, void *Arguments);
}

// 1. 0x005c9f20 (54 B)
struct EScriptMessage_5c9f20 {
    char pad0[0x28];
    char m_28[0xc];
    int m_34[3];
    bool SetArg(int idx, int val); // 0x005c9f20
};

bool EScriptMessage_5c9f20::SetArg(int idx, int val) // 0x005c9f20
{
    if (idx < 0 || idx >= 3) {
        return false;
    }
    m_28[idx] = 'i';
    m_34[idx] = val;
    return true;
}

// 2. 0x00623830 (54 B) -- Issue #112
struct EResLoader_623830 {
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual void V0C();
    virtual void V10();
    virtual void V14();
    virtual void V18();
    virtual void V1C();
    virtual void *V20(const char *name);
};
struct EAppRes_623830 {
    char pad0[0x198];
    EResLoader_623830 *m_198;
};
extern EAppRes_623830 *g_app_623830;
struct ECompletedGoalDisplay {
    char pad0[0x58];
    void *m_58;
    void Startup(); // 0x00623830
};

void ECompletedGoalDisplay::Startup() // 0x00623830
{
    m_58 = g_app_623830->m_198->V20("GoalScratch");
}

// 3. 0x0062af90 (54 B) -- Issue #112
struct EInGamePage_62af90 {
    char pad0[0x100];
    int m_100;
    char pad104[0x15c - 0x104];
    int m_15c;
    char pad160[0x204 - 0x160];
    bool m_204;
    bool IsMenuAnimDone(); // 0x0062af90
};

bool EInGamePage_62af90::IsMenuAnimDone() // 0x0062af90
{
    return (m_15c == m_100) ? true : m_204;
}

// 4. 0x00495a70 (54 B)
char *StrDup_495a70(const char *s, int tag);
struct ESkelAnim_495a70 {
    char pad0[0x5c];
    char *m_5c;
    void HACK_SetAnimCompletionName(const char *s); // 0x00495a70
};

void ESkelAnim_495a70::HACK_SetAnimCompletionName(const char *s) // 0x00495a70
{
    char *p = StrDup_495a70(s, 9);
    _strlwr(p);
    m_5c = p;
}

// 5. 0x004f32b0 (54 B) -- Issue #111
struct EFigmentControlHandler {
    char pad4[0x230 - 4];
    unsigned char m_230;
    unsigned char m_231;
    unsigned char m_232;
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual void V0C();
    virtual void V10();
    virtual void V14();
    virtual void V18();
    void UnloadAssets(); // 0x004f32b0
};

void EFigmentControlHandler::UnloadAssets() // 0x004f32b0
{
    m_230 = 0;
    m_231 = 0;
    m_232 = 0;
    V18();
}

// 6. 0x00553b40 (54 B)
struct ELoadSaveGame_553b40 {
    int GetSlot();
    void Submit(int slot, int flag);
    void HasSpaceForSaveGame(int *outSlot); // 0x00553b40
};

void ELoadSaveGame_553b40::HasSpaceForSaveGame(int *outSlot) // 0x00553b40
{
    int slot = GetSlot();
    if (outSlot) {
        *outSlot = slot;
    }
    Submit(slot, 0);
}

// 7. 0x004a5030 (53 B)
struct EParticleDistribution {
    int m_4;
    int m_8;
    int m_c;
    virtual void V00();
    EParticleDistribution(); // 0x004a5030
};

EParticleDistribution::EParticleDistribution() // 0x004a5030
{
    m_4 = 1;
    m_8 = 0;
    m_c = 0;
}

// 8. 0x004b5fb0 (53 B)
struct ETextDistribution_4b5fb0 {
    char pad0[0x20];
    EVec3Copy_5f5a50 m_20;
    void InitFrame(int a, int b); // 0x004b5fb0
};

void ETextDistribution_4b5fb0::InitFrame(int a, int b) // 0x004b5fb0
{
    EVec3Copy_5f5a50 z;
    z.x = 0.0f;
    z.y = 0.0f;
    z.z = 0.0f;
    m_20 = z;
}

// 9. 0x005507f0 (53 B)
struct EEntScr_5507f0 {
    char pad0[0xc];
    EScriptObject *m_c;
};
struct EAppEnt_5507f0 {
    char pad0[0x818c];
    EEntScr_5507f0 *m_818c;
};
extern EAppEnt_5507f0 *g_app_5507f0;
struct ELoadSaveGame_5507f0 {
    void ensureStateReadyForSave(); // 0x005507f0
};

void ELoadSaveGame_5507f0::ensureStateReadyForSave() // 0x005507f0
{
    EScriptObject *s = g_app_5507f0->m_818c->m_c;
    SendScriptMessage(s, "Saving", 0, 1, 0);
}

// 10. 0x005c9ae0 (53 B)
void ClearArgs_5c9ae0(void *a, void *b);
struct EScriptMessage_5c9ae0 {
    char pad0[0x28];
    int m_28;
    int m_2c;
    int m_30;
    int m_34;
    void Free(); // 0x005c9ae0
};

void EScriptMessage_5c9ae0::Free() // 0x005c9ae0
{
    ClearArgs_5c9ae0(&m_28, &m_34);
    m_2c = 0;
    m_30 = 0;
}

// 11. 0x005e7c40 (53 B)
struct ESub20_5e7c40 {
    void Dispatch(int id, int a, int b, int c);
};
struct EPathAIManager {
    char pad0[0x20];
    ESub20_5e7c40 m_20;
    void GetBoidParameters(int id, int a, int b, int c, int d); // 0x005e7c40
};

void EPathAIManager::GetBoidParameters(int id, int a, int b, int c, int d) // 0x005e7c40
{
    int adj = id - 0x8000;
    m_20.Dispatch(adj, a, b, c);
}

// 12. 0x005e8560 (53 B) -- Issue #110 (EMeshManager::Destroy)
struct EMeshMgr_5e8560 {
    void Destroy(void *m);
};
extern EMeshMgr_5e8560 *g_meshMgr_5e8560;
void CreateMeshMgr_5e8560();
struct MiniBall {
    char pad0[0x14];
    void *m_14;
    void ReleaseMesh(); // 0x005e8560
};

void MiniBall::ReleaseMesh() // 0x005e8560
{
    if (!g_meshMgr_5e8560) {
        CreateMeshMgr_5e8560();
    }
    g_meshMgr_5e8560->Destroy(m_14);
    m_14 = 0;
}

// 13. 0x00636080 (53 B) -- Issue #112
void WalkGoals_636080(int a, void *b, void *cb);
struct EGoalSheet_636080 {
    char pad0[0x118];
    int m_118;
    int m_11c;
    int m_120;
    void GetAllGoals(void *cb); // 0x00636080
};

void EGoalSheet_636080::GetAllGoals(void *cb) // 0x00636080
{
    if (!cb) {
        return;
    }
    WalkGoals_636080(m_118, &m_120, cb);
}

// 14. 0x0065b650 (53 B) -- Issue #112
struct ELevelPage_65b650 {
    char pad0[0xf4];
    void *m_f4;
    void InitAfter();
    void ReInit(); // 0x0065b650
};

void ELevelPage_65b650::ReInit() // 0x0065b650
{
    m_f4 = g_app_623ef0->m_19c->LoadFont("Workresource\\Textures\\MenuUi\\LoadScreen_right.tga", 0, 0);
    InitAfter();
}

// 15. 0x0048f7a0 (52 B)
struct EPoolElem_48f7a0 {
    int m_0;
    inline bool IsValid() { return m_0 != 0; }
};
struct EPoolDel_48f7a0 {
    void ElementDelete(EPoolElem_48f7a0 *e);
};
struct EBlendAnimManager_48f7a0 {
    char pad0[0x5c];
    EPoolDel_48f7a0 *m_5c;
    void AbortAsyncRequest(EPoolElem_48f7a0 *e); // 0x0048f7a0
};

void EBlendAnimManager_48f7a0::AbortAsyncRequest(EPoolElem_48f7a0 *e) // 0x0048f7a0
{
    if (e && e->IsValid()) {
        m_5c->ElementDelete(e);
    }
}

// 16. 0x004f6a50 (52 B) -- Issue #111 (EControlHandler::Deactivate)
struct EApp204_4f6a50 {
    char pad0[0x204];
    unsigned char m_204;
};
extern EApp204_4f6a50 *g_app_4f6a50;
struct EFigmentControlHandler_4f6a50 {
    char pad0[0x230];
    unsigned char m_230;
    unsigned char m_231;
    void BaseDeactivate();
    void Deactivate(); // 0x004f6a50
};

void EFigmentControlHandler_4f6a50::Deactivate() // 0x004f6a50
{
    m_230 = 0;
    m_231 = 1;
    g_app_4f6a50->m_204 = 1;
    BaseDeactivate();
}

// 17. 0x005e2330 (52 B)
struct ESub98_5e2330 {
    void SetParam(int a, float b);
};
struct ESplineController_5e2330 {
    char pad0[0x98];
    ESub98_5e2330 *m_98;
    void createAdaptivePath(int a, float b); // 0x005e2330
};

void ESplineController_5e2330::createAdaptivePath(int a, float b) // 0x005e2330
{
    if (!m_98) {
        return;
    }
    m_98->SetParam(a, b);
}

// 18. 0x00696cc0 (52 B)
float Vec3Dot_696cc0(const EVec3Copy_5f5a50 *a, const EVec3Copy_5f5a50 *b) // 0x00696cc0
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

// 19. 0x00696d00 (52 B)
float Vec3LenSq_696d00(const EVec3Copy_5f5a50 *a) // 0x00696d00
{
    return a->x * a->x + a->y * a->y + a->z * a->z;
}

// 20. 0x0040b2d0 (51 B)
const char *FormatWinErr_40b2d0(unsigned long err) // 0x0040b2d0
{
    char *msg;
    if (!FormatMessageA(0x1100, 0, err, 0, (char *)&msg, 0, 0)) {
        return "Unknown";
    } else {
        return msg;
    }
}

// 21. 0x00445a90 (51 B)
struct EVec4Ctor_445a90 {
    float x, y, z, w;
    EVec4Ctor_445a90(float a, float b, float c, float d); // 0x00445a90
};

EVec4Ctor_445a90::EVec4Ctor_445a90(float a, float b, float c, float d) // 0x00445a90
{
    x = a;
    y = b;
    z = c;
    w = d;
}

// 22. 0x004c35e0 (51 B)
struct EClamp24_4c35e0 {
    char pad0[0x1c];
    int m_1c;
    int m_20;
    int m_24;
    void Set24(int v); // 0x004c35e0
    void Set20(int v); // 0x004c3720
};

void EClamp24_4c35e0::Set24(int v) // 0x004c35e0
{
    m_24 = v;
    if (m_24 >= m_1c) {
        m_24 = m_1c - 1;
    }
}

// 23. 0x004c3720 (51 B)
void EClamp24_4c35e0::Set20(int v) // 0x004c3720
{
    m_20 = v;
    if (m_20 >= m_1c) {
        m_20 = m_1c - 1;
    }
}

// 24. 0x00553c40 (51 B)
struct ELoadSaveGame_553c40 {
    int Find(int a);
    void Exec(int b, int idx, bool flag);
    void CanSaveGameInSlot(int a, int b, bool flag); // 0x00553c40
};

void ELoadSaveGame_553c40::CanSaveGameInSlot(int a, int b, bool flag) // 0x00553c40
{
    int idx = Find(a);
    Exec(b, idx, flag);
}

// 25. 0x00675090 (51 B) -- Issue #112
struct ESaveGamePage_675090 {
    char pad0[0x135];
    char m_135[0xff];
    void SetSaveGameDesc(const char *s); // 0x00675090
};

void ESaveGamePage_675090::SetSaveGameDesc(const char *s) // 0x00675090
{
    strncpy(m_135, s, 0xff);
    m_135[0xfe] = 0;
}

// ============================================================================
// Core Engine Functions Batch 23 (45-50 B, crossing 31.00% code bytes!)
// ============================================================================

// 1. 0x004270a0 (50 B)
void FreeFileName_4270a0(void *p, int a, int b);
struct FFrozenEntity {
    int m_0;
    void *m_4;
    char pad8[0x28];
    int m_30;
    void SetState(int s); // 0x004270a0
};

void FFrozenEntity::SetState(int s) // 0x004270a0
{
    if (m_30 == 1) {
        FreeFileName_4270a0(m_4, 0x1a, 1);
    }
    m_30 = s;
}

// 2. 0x0048a170 (50 B)
struct EReset3_48a170 {
    char pad0[0x114];
    int m_114;
    char pad118[0x1a4 - 0x118];
    int m_1a4;
    char pad1a8[8];
    int m_1b0;
    void Reset(); // 0x0048a170
};

void EReset3_48a170::Reset() // 0x0048a170
{
    m_1a4 = 0;
    m_114 = 0;
    m_1b0 = 0;
}

// 3. 0x0051ca60 (50 B)
struct EZero4_51ca60 {
    int m_0;
    int m_4;
    unsigned __int64 m_8;
    EZero4_51ca60(); // 0x0051ca60
};

EZero4_51ca60::EZero4_51ca60() // 0x0051ca60
{
    m_0 = 0;
    m_4 = 0;
    m_8 = 0;
}

// 4. 0x005cb5a0 (50 B)
struct EScriptObject_5cb5a0 {
    void TableWriteToFile(int a, int b, int c, int d, int e); // 0x005cb5a0
};
struct EScrMgr5_5cb5a0 {
    void Call5(int a, int b, int c, int d, int e);
};
struct EAppScr5_5cb5a0 {
    char pad0[0x9a34];
    EScrMgr5_5cb5a0 m_9a34;
};
extern EAppScr5_5cb5a0 *g_app_5cb5a0;

void EScriptObject_5cb5a0::TableWriteToFile(int a, int b, int c, int d, int e) // 0x005cb5a0
{
    g_app_5cb5a0->m_9a34.Call5(a, b, c, d, e);
}

// 5. 0x005f06c0 (50 B)
struct EFacialAnim_5f06c0 {
    void Load(const char *path);
};
struct EFacialWrap_5f06c0 {
    char pad0[0x1d4];
    EFacialAnim_5f06c0 *m_1d4;
};
struct EPlayerEntity_5f06c0 {
    char pad0[0xa8];
    EFacialWrap_5f06c0 *m_a8;
    void ProcessFrame_DefaultBlendAnim(); // 0x005f06c0
};

void EPlayerEntity_5f06c0::ProcessFrame_DefaultBlendAnim() // 0x005f06c0
{
    EFacialAnim_5f06c0 *s = m_a8->m_1d4;
    if (s) {
        s->Load("Anims/DartNew/GeneralFacial/Default.pba");
    }
}

// 6. 0x00611370 (50 B)
struct ETightropeEntity_611370 {
    bool GetScriptInt(const char *name, int *out);
    bool IsCantilever(); // 0x00611370
};

bool ETightropeEntity_611370::IsCantilever() // 0x00611370
{
    int v;
    if (GetScriptInt("bCantilever", &v)) {
        return v != 0;
    }
    return false;
}

// 7. 0x00627130 (50 B) -- Issue #112
struct EInGameDebugPage_627130 {
    char pad0[0xf0];
    int m_f0;
    char padf4[0x134 - 0xf4];
    int m_134;
    int m_138;
    void ResetMenuSelection(); // 0x00627130
};

void EInGameDebugPage_627130::ResetMenuSelection() // 0x00627130
{
    m_134 = 2;
    m_f0 = 0;
    m_138 = 0;
}

// 8. 0x00412230 (49 B)
struct ERect16_412230 {
    int a, b, c, d;
};
struct EGetB0_412230 {
    char pad0[0xb0];
    ERect16_412230 m_b0;
    ERect16_412230 Get(); // 0x00412230
};

ERect16_412230 EGetB0_412230::Get() // 0x00412230
{
    return m_b0;
}

// 9. 0x0048d2b0 (49 B)
struct EBlendAnim_48d2b0 {
    char pad0[0x104];
    float m_104;
    char pad108[4];
    unsigned char m_10c;
    char pad10d[0xb];
    float m_118;
    void sync(unsigned char a, float b, float c); // 0x0048d2b0
};

void EBlendAnim_48d2b0::sync(unsigned char a, float b, float c) // 0x0048d2b0
{
    m_10c = a;
    m_118 = b;
    m_104 = c;
}

// 10. 0x004f1880 (49 B)
struct EDumpStrm_4f1880 {
    virtual void __cdecl V00(const char *fmt, ...);
    virtual void V04();
    virtual void V08(int n);
};
struct GameApp_4f1880 {
    void ShowDebugEvents(EDumpStrm_4f1880 *s); // 0x004f1880
};

void GameApp_4f1880::ShowDebugEvents(EDumpStrm_4f1880 *s) // 0x004f1880
{
    s->V00("Event Animation Info");
    s->V08(1);
}

// 11. 0x00503670 (49 B)
struct EVaTgt_503670 {
    void Call(int a, int b, int c, int d, char *ap);
};

void FwdVa5_503670(EVaTgt_503670 *o, int a, int b, int c, int d, ...) // 0x00503670
{
    char *ap = (char *)(&d + 1);
    o->Call(a, b, c, d, ap);
    ap = 0;
}

// 12. 0x00421e20 (48 B)
struct EEntity_421e20 {
    char pad0[0x18];
    EEntity_421e20 *m_18;
    inline EEntity_421e20 *GetParent() { return m_18; }
    EEntity_421e20 *GetUltimateParentEntity(); // 0x00421e20
};

EEntity_421e20 *EEntity_421e20::GetUltimateParentEntity() // 0x00421e20
{
    EEntity_421e20 *p = this;
    while (p->GetParent()) {
        p = p->m_18;
    }
    return p;
}

// 13. 0x00509d20 (48 B)
struct EGameApp_509d20 {
    char pad0[0x9a34];
    EScriptMgr_509d50 m_9a34;
    void StartupScripts(); // 0x00509d20
};

void EGameApp_509d20::StartupScripts() // 0x00509d20
{
    bool ok = CallHook_509d50(&m_9a34, "run_hook", "s", "startup");
}

// 14. 0x005d96d0 (48 B)
struct EColorSet_5d96d0 {
    float r, g, b, a;
    void Set(float rIn, float gIn, float bIn, float aIn); // 0x005d96d0
};

void EColorSet_5d96d0::Set(float rIn, float gIn, float bIn, float aIn) // 0x005d96d0
{
    r = rIn;
    g = gIn;
    b = bIn;
    a = aIn;
}

// 15. 0x00629410 (48 B) -- Issue #112
struct ETabItem_629410 {
    int m_0;
    int m_4;
    void Init(int a, int b, int mode);
    void Refresh();
    void Init_00629410(int a, int b, int c); // 0x00629410
};

void ETabItem_629410::Init_00629410(int a, int b, int c) // 0x00629410
{
    Init(a, b, 2);
    m_4 = c;
    Refresh();
}

// 16. 0x0045c6a0 (47 B)
struct ESlotRec_45c6a0 {
    int m_0;
    int m_4;
    char pad8[0x18];
};
struct ENavMesh_45c6a0 {
    char pad0[0x24];
    ESlotRec_45c6a0 *m_24;
    bool HasCollisionPoly(int idx); // 0x0045c6a0
};

bool ENavMesh_45c6a0::HasCollisionPoly(int idx) // 0x0045c6a0
{
    ESlotRec_45c6a0 *r = &m_24[idx];
    if (r->m_4 == -1) {
        return false;
    } else {
        return true;
    }
}

// 17. 0x0041fe70 (46 B) -- Issue #110 (ECollisionManager::LineCheck)
struct ESceneSph_41fe70 {
    void TestSphere(int a, int b, int c, int d, float e);
};
struct EDomain_41fe70 {
    ESceneSph_41fe70 *m_0;
    void LineCheck(int a, int b, int c, int d, float e); // 0x0041fe70
};

void EDomain_41fe70::LineCheck(int a, int b, int c, int d, float e) // 0x0041fe70
{
    m_0->TestSphere(a, b, c, d, e);
}

// 18. 0x00489c70 (46 B)
struct ECbObj_489c70 {
    char pad0[0x28];
    unsigned char m_28;
    bool Check(int e);
};

bool ECb_489c70(int a, ECbObj_489c70 *o, int c, int d, int e) // 0x00489c70
{
    ECbObj_489c70 *p = o;
    if (p->Check(e)) {
        p->m_28 = 1;
        return false;
    }
    return true;
}

// 22. 0x00553c80 (46 B)
struct ELoadSaveGame {
    int Calc(const char *name, int a, int b);
    int GetCurSaveSize(); // 0x00553c80
};

int ELoadSaveGame::GetCurSaveSize() // 0x00553c80
{
    int sz = 0;
    sz += Calc("Autosave", 0, 0);
    return sz;
}

// 23. 0x005cb5e0 (46 B)
struct EScrMgr4_5cb5e0 {
    void Call4(void *self, int a, int b, int c);
};
struct EAppScr4_5cb5e0 {
    char pad0[0x9a34];
    EScrMgr4_5cb5e0 m_9a34;
};
extern EAppScr4_5cb5e0 *g_app_5cb5e0;
struct EScriptObject_5cb5e0 {
    void GetScriptNamesFromTable(int a, int b, int c); // 0x005cb5e0
};

void EScriptObject_5cb5e0::GetScriptNamesFromTable(int a, int b, int c) // 0x005cb5e0
{
    g_app_5cb5e0->m_9a34.Call4(this, a, b, c);
}

// 24. 0x005d9740 (46 B)
struct EDialogLine {
    char pad0[0xc];
    EArrWrap_507860 m_c;
    unsigned short m_18;
    EDialogLine(); // 0x005d9740
};

EDialogLine::EDialogLine() // 0x005d9740
{
    m_18 = 0;
}

// 25. 0x005ec7a0 (46 B)
struct EPairSub_5ec7a0 {
    char pad0[0x18c];
    ERigidBody_5f5a50 m_18c;
};
struct EMoverEntity_5ec7a0 {
    char pad0[0x10];
    EPairSub_5ec7a0 *m_10;
    void ApplyImpulse(const EVec3Copy_5f5a50 *a, const EVec3Copy_5f5a50 *b); // 0x005ec7a0
};

void EMoverEntity_5ec7a0::ApplyImpulse(const EVec3Copy_5f5a50 *a, const EVec3Copy_5f5a50 *b) // 0x005ec7a0
{
    EPairSub_5ec7a0 *s = m_10;
    s->m_18c.ApplyImpulse(a, b);
}

// 26. 0x005f5930 (46 B)
struct ERigidBody_5f5930 {
    char pad0[0x6c];
    EVec3Copy_5f5a50 m_6c;
    void Update();
    void SetMassDistribution(const EVec3Copy_5f5a50 *v); // 0x005f5930
};

void ERigidBody_5f5930::SetMassDistribution(const EVec3Copy_5f5a50 *v) // 0x005f5930
{
    m_6c = *v;
    Update();
}

// 27. 0x0042c600 (45 B)
struct ESpotLight {
    float x, y, z, w;
    ESpotLight(); // 0x0042c600
};

ESpotLight::ESpotLight() // 0x0042c600
{
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    w = 0.0f;
}

// ============================================================================
// Core Engine Functions Batch 24 (38-44 B, toward 66.00%!)
// ============================================================================

extern "C" {
    __declspec(dllimport) int __cdecl _vsnprintf(char *buf, unsigned int count, const char *fmt, char *ap);
}

// 1. 0x0047ae50 (44 B)
char *CopyFileName_47ae50(const char *s, int tag);
struct SceneRuntimeReference {
    int m_0;
    char *m_4;
    SceneRuntimeReference(int a, const char *name); // 0x0047ae50
};

SceneRuntimeReference::SceneRuntimeReference(int a, const char *name) // 0x0047ae50
{
    m_0 = a;
    m_4 = CopyFileName_47ae50(name, 0x1a);
}

// 2. 0x0050e690 (44 B)
struct GameApp_50e690 {
    char pad0[0x8168];
    int m_8168;
    void PopStencilStack(); // 0x0050e690
    int PushStencilStack(); // 0x0050e660
};

void GameApp_50e690::PopStencilStack() // 0x0050e690
{
    if (m_8168 != 0) {
        m_8168 -= 1;
    }
}

// 3. 0x0050e660 (41 B)
int GameApp_50e690::PushStencilStack() // 0x0050e660
{
    m_8168 += 1;
    return m_8168;
}

// 4. 0x00609630 (44 B)
struct ESub128_609630 {
    void SetFlag(bool v);
};
struct EThoughtBubbleEntity_609630 {
    char pad0[0x128];
    ESub128_609630 *m_128;
    void EnableTrail(bool v); // 0x00609630
};

void EThoughtBubbleEntity_609630::EnableTrail(bool v) // 0x00609630
{
    if (m_128) {
        m_128->SetFlag(v);
    }
}

// 5. 0x006242d0 (44 B) -- Issue #112
struct EFontMgr_6242d0 {
    void SetMode(int m);
};
struct EAppFont_6242d0 {
    char pad0[0x19c];
    EFontMgr_6242d0 *m_19c;
};
extern EAppFont_6242d0 *g_app_6242d0;
struct EIngameCreditsInterface {
    char pad0[0x32];
    unsigned char m_32;
    char pad33[0x54 - 0x33];
    unsigned char m_54;
    void UnloadLevel(); // 0x006242d0
};

void EIngameCreditsInterface::UnloadLevel() // 0x006242d0
{
    m_32 = 0;
    g_app_6242d0->m_19c->SetMode(1);
    m_54 = 0;
}

// 6. 0x0048d330 (43 B)
struct EZero3B_48d330 {
    int m_0;
    int m_4;
    int m_8;
    EZero3B_48d330(); // 0x0048d330
};

EZero3B_48d330::EZero3B_48d330() // 0x0048d330
{
    m_4 = 0;
    m_8 = 0;
    m_0 = 0;
}

// 7. 0x005d6640 (43 B)
struct EDialogChoiceControlHandler_5d6640 {
    char pad0[0x279];
    unsigned char m_279;
    void Step1();
    void Step2();
    void Render(); // 0x005d6640
};

void EDialogChoiceControlHandler_5d6640::Render() // 0x005d6640
{
    if (!m_279) {
        return;
    }
    Step1();
    Step2();
}

// 8. 0x0041ee10 (42 B)
struct EResList_41ee10 {
    void PushFront(void *p);
};
struct EItem_41ee10 {
    void Attach(int a, void *owner);
};
struct EDomain_41ee10 {
    char pad0[0x1c];
    EResList_41ee10 m_1c;
    void AddMesh(EItem_41ee10 *item); // 0x0041ee10
};

void EDomain_41ee10::AddMesh(EItem_41ee10 *item) // 0x0041ee10
{
    m_1c.PushFront(item);
    item->Attach(0, this);
}

// 9. 0x0053d9f0 (42 B)
struct ESub68_53d9f0 {
    char pad0[0x68];
    EVec3Copy_5f5a50 m_68;
};
struct EWrap10_53d9f0 {
    char pad0[0x10];
    ESub68_53d9f0 *m_10;
};

void SetSub68_53d9f0(EWrap10_53d9f0 *w, const EVec3Copy_5f5a50 *v) // 0x0053d9f0
{
    ESub68_53d9f0 *s = w->m_10;
    s->m_68 = *v;
}

// 10. 0x00543ef0 (42 B) -- Issue #111 (EControlHandler derived dtor)
struct ECtrlBase_543ef0 {
    char pad4[0x244 - 4];
    virtual ~ECtrlBase_543ef0();
};
struct EOwner244_543ef0 {
    ~EOwner244_543ef0();
};
struct EProfileControlHandler_543ef0 : public ECtrlBase_543ef0 {
    EOwner244_543ef0 m_244;
    virtual ~EProfileControlHandler_543ef0(); // 0x00543ef0
};

EProfileControlHandler_543ef0::~EProfileControlHandler_543ef0() // 0x00543ef0
{
}

// 11. 0x0061e420 (42 B) -- Issue #112
struct EUserInterfaceManager_61e420 {
    char pad0[0x18];
    EJournalDisplay_6226a0 *m_18;
    void DisplayGoalIndicator(); // 0x0061e420
};

void EUserInterfaceManager_61e420::DisplayGoalIndicator() // 0x0061e420
{
    m_18->ShowJournalIcon(300.0f, 1600.0f);
}

// 12. 0x0063dc30 (42 B) -- Issue #112
struct EBaseV_63dc30 {
    virtual void V00();
    inline EBaseV_63dc30() {}
};
struct EMapSheet : public EBaseV_63dc30 {
    char pad4[0x1c - 4];
    int m_1c;
    virtual void V00();
    EMapSheet(); // 0x0063dc30
};

EMapSheet::EMapSheet() // 0x0063dc30
{
    m_1c = 0;
}

// 13. 0x0047f320 (41 B)
struct EPool4c_47f320 {
    void ElementDeleteAll();
};
struct EText3DManager_47f320 {
    EPool4c_47f320 *m_0;
    int m_4;
    int m_8;
    int m_c;
    void ResetFrame(); // 0x0047f320
};

void EText3DManager_47f320::ResetFrame() // 0x0047f320
{
    m_0->ElementDeleteAll();
    m_8 = 0;
    m_c = 0;
}

// 14. 0x0049acf0 (41 B)
struct ELineParticleEntity_49acf0 {
    void Call3(float a, float b, float c);
    void fakeRandFloat(float a, float c); // 0x0049acf0
};

void ELineParticleEntity_49acf0::fakeRandFloat(float a, float c) // 0x0049acf0
{
    Call3(a, 0.0f, c);
}

// 15. 0x004a4820 (41 B)
struct EMeshEmitterEntity_4a4820 {
    void Pre();
    void Mid(int a);
    void Post();
    void SetMaxParticles(int a); // 0x004a4820
};

void EMeshEmitterEntity_4a4820::SetMaxParticles(int a) // 0x004a4820
{
    Pre();
    Mid(a);
    Post();
}

// 16. 0x004ad2f0 (41 B)
extern int g_cntA_4ad2f0;
extern int g_cntB_4ad2f0;
extern int g_cntC_4ad2f0;
struct EParticleManager_4ad2f0 {
    int GetMemUsage(); // 0x004ad2f0
};

int EParticleManager_4ad2f0::GetMemUsage() // 0x004ad2f0
{
    return g_cntA_4ad2f0 * 20 + g_cntB_4ad2f0 * 32 + g_cntC_4ad2f0 * 64;
}

// 17. 0x004eb350 (41 B)
struct EDebugHooks_4eb350 {
    char pad0[0xd0];
    unsigned char m_d0;
    void CycleLODLevelDisplay(); // 0x004eb350
};

void EDebugHooks_4eb350::CycleLODLevelDisplay() // 0x004eb350
{
    m_d0 = (unsigned char)((m_d0 + 1) % 5);
}

// 18 & 19. 0x0050dbc0 (41 B), 0x0050dbf0 (41 B) -- Issue #114 (ERenderer::DrawUnindexedVertexBuffer)
struct ERenderDraw_50dbc0 {
    void Draw(void *buf, int prim, int count, int start);
};
struct GameApp_50dbc0 {
    char pad0[0x194];
    ERenderDraw_50dbc0 *m_194;
    char pad198[0x815c - 0x198];
    void *m_815c;
    void *m_8160;
    void RenderUnitWorldQuad(); // 0x0050dbc0
    void RenderUnitWorldBox(); // 0x0050dbf0
};

void GameApp_50dbc0::RenderUnitWorldQuad() // 0x0050dbc0
{
    m_194->Draw(m_815c, 3, 6, 0);
}

void GameApp_50dbc0::RenderUnitWorldBox() // 0x0050dbf0
{
    m_194->Draw(m_8160, 3, 0x24, 0);
}

// 20. 0x00623f90 (41 B) -- Issue #112
struct ESwapPtr_623f90 {
    void *m_0;
    void Swap(ESwapPtr_623f90 &o); // 0x00623f90
};

void ESwapPtr_623f90::Swap(ESwapPtr_623f90 &o) // 0x00623f90
{
    void *tmp = m_0;
    m_0 = o.m_0;
    o.m_0 = tmp;
}

// 21. 0x0063dd20 (41 B) -- Issue #112
struct ESub1c_63dd20 {
    void Update();
};
struct ESub8fa0_63dd20 {
    void SetMode(int m);
};
struct EApp8fa0_63dd20 {
    char pad0[0x8fa0];
    ESub8fa0_63dd20 *m_8fa0;
};
extern EApp8fa0_63dd20 *g_app_63dd20;
struct EMapSheet_63dd20 {
    char pad0[0x1c];
    ESub1c_63dd20 *m_1c;
    void ReInit(); // 0x0063dd20
};

void EMapSheet_63dd20::ReInit() // 0x0063dd20
{
    m_1c->Update();
    g_app_63dd20->m_8fa0->SetMode(2);
}

// 22. 0x005544b0 (40 B) -- Issue #112
struct ESlotArg_5544b0 {
    char pad0[8];
    int m_8;
};
struct ELoadSaveGame_5544b0 {
    void Clear();
    void Load(int a, int b, int c);
    void LoadLuaSaveableStateFromString(ESlotArg_5544b0 *arg); // 0x005544b0
};

void ELoadSaveGame_5544b0::LoadLuaSaveableStateFromString(ESlotArg_5544b0 *arg) // 0x005544b0
{
    Clear();
    Load(arg->m_8, -1, 1);
}

// 23. 0x0069b910 (40 B)
void InitGlobal_69b910(int a);
struct EObjCtor_69b910 {
    void Step1();
    void Step2();
    EObjCtor_69b910(); // 0x0069b910
};

EObjCtor_69b910::EObjCtor_69b910() // 0x0069b910
{
    InitGlobal_69b910(0);
    Step1();
    Step2();
}

// 24. 0x0047c610 (39 B)
struct ESub0_47c610 {
    void *Find(int a);
};
struct ESceneManager_47c610 {
    ESub0_47c610 *m_0;
    void *FindMesh(int a); // 0x0047c610
};

void *ESceneManager_47c610::FindMesh(int a) // 0x0047c610
{
    if (m_0) {
        return m_0->Find(a);
    }
    return 0;
}

// 25. 0x0048d3b0 (39 B)
struct EStrBuf32_48d3b0 {
    char *m_0;
    void Set(const char *s); // 0x0048d3b0
};

void EStrBuf32_48d3b0::Set(const char *s) // 0x0048d3b0
{
    _snprintf(m_0, 0x20, "%s", s);
}

// 26. 0x0048d700 (39 B)
struct EBlendAnimChannel {
    char pad0[8];
    unsigned char *m_8;
    void setSample(int idx, float v); // 0x0048d700
};

void EBlendAnimChannel::setSample(int idx, float v) // 0x0048d700
{
    m_8[idx] = (unsigned char)(int)(v * 255.0);
}

// 27. 0x004a32d0 (39 B)
struct EParticleDistribution_4a32d0 {
    EVec3Out_43bec0 GetTangent(); // 0x004a32d0
};

EVec3Out_43bec0 EParticleDistribution_4a32d0::GetTangent() // 0x004a32d0
{
    return EVec3Out_43bec0(1.0f, 0.0f, 0.0f);
}

// 28. 0x004c3ef0 (39 B)
struct EVecRet0_4c3ef0 {
    EVec3Out_43bec0 GetZero(int unused); // 0x004c3ef0
};

EVec3Out_43bec0 EVecRet0_4c3ef0::GetZero(int unused) // 0x004c3ef0
{
    return EVec3Out_43bec0(0.0f, 0.0f, 0.0f);
}

// 33. 0x005ed180 (39 B)
struct EMoverPhysics_5ed180 {
    char pad0[0x22c];
    int m_22c;
    void SetAnchorSpring(int v); // 0x005ed180
};

void EMoverPhysics_5ed180::SetAnchorSpring(int v) // 0x005ed180
{
    if (m_22c >= 0) {
        return;
    }
    m_22c = v;
}

// 34. 0x00614b90 (39 B)
struct ETrapezeEntity_614b90 {
    char pad0[0x110];
    float m_110;
    float m_114;
    void SetWidth(float v); // 0x00614b90
};

void ETrapezeEntity_614b90::SetWidth(float v) // 0x00614b90
{
    m_110 = -v;
    m_114 = v;
}

// 35. 0x00653da0 (39 B) -- Issue #112
struct EMenuGrp_653da0 {
    void RefreshAll();
};
struct EDbgMenu_653da0 {
    void RefreshSubMenus();
};
struct EUIMenu_653da0 {
    char pad0[0x1cc];
    EDbgMenu_653da0 *m_1cc;
    EMenuGrp_653da0 *m_1d0;
    void ResetAllMenuSelection(); // 0x00653da0
};

void EUIMenu_653da0::ResetAllMenuSelection() // 0x00653da0
{
    m_1d0->RefreshAll();
    m_1cc->RefreshSubMenus();
}

// 36. 0x00654180 (39 B) -- Issue #112
struct EUIMenu_654180 {
    int m_0;
    char pad4[0x1d0 - 4];
    EInGamePage_62c000 *m_1d0;
    void OffScreenRender(int msg); // 0x00654180
};

void EUIMenu_654180::OffScreenRender(int msg) // 0x00654180
{
    if (m_0 == 1) {
        m_1d0->OffscreenRender(msg);
    }
}

// 37. 0x0047f370 (38 B)
int CmpU32Gt_47f370(const void *a, const void *b) // 0x0047f370
{
    const ECmpU32Rec_6135b0 *pa = (const ECmpU32Rec_6135b0 *)a;
    const ECmpU32Rec_6135b0 *pb = (const ECmpU32Rec_6135b0 *)b;
    return pa->m_4 > pb->m_4;
}

// ============================================================================
// Core Engine Functions Batch 25 (33-38 B) -- 66% Milestone
// ============================================================================

extern "C" {
    __declspec(dllimport) int __stdcall ShowWindow(void *hWnd, int nCmdShow);
    __declspec(dllimport) int __stdcall DestroyWindow(void *hWnd);
    __declspec(dllimport) void __cdecl SteamAPI_RunCallbacks();
    __declspec(dllimport) void __cdecl SteamAPI_Shutdown();
}

// 1. 0x0048a140 (38 B)
struct ERangeCall_48a140 {
    float m_0;
    float m_4;
    void Apply(float a, float b);
    void ApplySelf(); // 0x0048a140
};

void ERangeCall_48a140::ApplySelf() // 0x0048a140
{
    Apply(m_0, m_4);
}

// 2. 0x006348d0 (38 B) -- Issue #112
struct EMenuSubV20_6348d0 {
    virtual void V00();
    virtual void V04();
    virtual void V08();
    virtual void V0C();
    virtual void V10();
    virtual void V14();
    virtual void V18();
    virtual void V1C();
    virtual void V20();
};
struct EInGamePage_6348d0 {
    char pad0[0x190];
    EMenuSubV20_6348d0 *m_190;
    void ReInit(); // 0x006348d0
};

void EInGamePage_6348d0::ReInit() // 0x006348d0
{
    m_190->V20();
}

// 3. 0x004450a0 (37 B)
struct EVec3ZeroCtor_4450a0 {
    float x, y, z;
    EVec3ZeroCtor_4450a0(); // 0x004450a0
};

EVec3ZeroCtor_4450a0::EVec3ZeroCtor_4450a0() // 0x004450a0
{
    z = 0.0f;
    y = 0.0f;
    x = 0.0f;
}

// 4. 0x004f3460 (37 B)
struct EFigmentControlHandler_4f3460 {
    char pad0[0x240];
    float m_240;
    char pad244[8];
    float m_24c;
    void resetZoom(); // 0x004f3460
};

void EFigmentControlHandler_4f3460::resetZoom() // 0x004f3460
{
    m_240 = 0.0f;
    m_24c = 250.0f;
}

// 5. 0x005287b0 (37 B)
struct GameApp_5287b0 {
    void SetScale(float sx, float sy, int flags);
    void SetShaderZSprite(int flags); // 0x005287b0
};

void GameApp_5287b0::SetShaderZSprite(int flags) // 0x005287b0
{
    SetScale(1.0f, 1.0f, flags);
}

// 6. 0x005d5b20 (37 B)
struct EDialogChoiceControlHandler {
    char pad0[0x279];
    unsigned char m_279;
    void LoadBase(int arg);
    bool Activate(int arg); // 0x005d5b20
};

bool EDialogChoiceControlHandler::Activate(int arg) // 0x005d5b20
{
    LoadBase(arg);
    m_279 = 1;
    return true;
}

// 7. 0x00611b00 (37 B)
float _calcEfromXmin(float v0, float a, float t) // 0x00611b00
{
    float d = (float)(a * 0.5 * t * t + v0 * t);
    return d;
}

// 8. 0x00623f30 (37 B) -- Issue #112
struct EMenuCtor_623f30 {
    int m_0;
    void Init(int a);
    EMenuCtor_623f30(int a); // 0x00623f30
};

EMenuCtor_623f30::EMenuCtor_623f30(int a) // 0x00623f30
{
    m_0 = 0;
    Init(a);
}

// 9. 0x006292f0 (37 B) -- Issue #112
struct ETab_6292f0 {
    char pad0[0x24];
    int m_24;
    int m_28;
    int GetTextureId(bool second); // 0x006292f0
};

int ETab_6292f0::GetTextureId(bool second) // 0x006292f0
{
    if (second) {
        return m_28;
    } else {
        return m_24;
    }
}

// 10. 0x0066cd30 (37 B) -- Issue #112
struct EPCSoundOptionsWidget_66cd30 {
    char pad0[0xc0];
    unsigned char m_c0;
    void CloseBase();
    void CloseSelf();
    void Open(); // 0x0066cd30
};

void EPCSoundOptionsWidget_66cd30::Open() // 0x0066cd30
{
    CloseBase();
    CloseSelf();
    m_c0 = 0;
}

// 11. 0x0042c8c0 (36 B) -- Issue #110
struct EPhysSub_42c8c0 {
    void Remove(void *p);
};
struct ELightManager_42c8c0 {
    char pad0[0x48];
    EPhysSub_42c8c0 *m_48;
    void DeleteLight(void *p); // 0x0042c8c0
};

void ELightManager_42c8c0::DeleteLight(void *p) // 0x0042c8c0
{
    if (!p) {
        return;
    }
    m_48->Remove(p);
}

// 12. (0x004a3f60 skipped - reloc-identical dtor twin)

// 13. 0x00504ac0 (36 B)
struct EScrExec_504ac0 {
    void DoString(const char *s, int a, int b, int c);
};
struct GameApp_504ac0 {
    char pad0[0x9a34];
    EScrExec_504ac0 m_9a34;
    void UnloadLocalizedLevelTextBank(); // 0x00504ac0
};

void GameApp_504ac0::UnloadLocalizedLevelTextBank() // 0x00504ac0
{
    m_9a34.DoString("Global.StringTable.Level = {}", 0, 0, 0);
}

// 14. 0x005d0240 (36 B)
struct EScriptVM_5d0240 {
    char pad0[0x28c];
    int m_28c;
    float m_290;
    int GetMostExpensiveScript(float *out); // 0x005d0240
};

int EScriptVM_5d0240::GetMostExpensiveScript(float *out) // 0x005d0240
{
    *out = m_290;
    return m_28c;
}

// 15. 0x00615c30 (36 B)
struct EWinHide_615c30 {
    int pad0;
    int m_4;
    char pad8[8];
    void *m_10;
    void Hide(); // 0x00615c30
};

void EWinHide_615c30::Hide() // 0x00615c30
{
    ShowWindow(m_10, 0);
    m_4 = 0;
}

// 16. 0x00623f60 (36 B) -- Issue #112
struct EAppSub_623f60 {
    void Release(int id, int flag);
};
struct EApp_623f60 {
    char pad0[0x19c];
    EAppSub_623f60 *m_19c;
};
extern EApp_623f60 *g_app_623f60;
struct EMenuRel_623f60 {
    int m_0;
    void Release(); // 0x00623f60
};

void EMenuRel_623f60::Release() // 0x00623f60
{
    g_app_623f60->m_19c->Release(m_0, 1);
}

// 17. 0x00676350 (36 B) -- Issue #112
struct ESaveGamePage_676350 {
    char pad0[0x130];
    float m_130;
    void SetVisible(int v);
    void saveGame(); // 0x00676350
};

void ESaveGamePage_676350::saveGame() // 0x00676350
{
    SetVisible(1);
    m_130 = 350.0f;
}

// 18. 0x00437ba0 (35 B)
struct EMesh_437ba0 {
    char pad0[0x1d0];
    int m_1d0;
    void Forward(int a, int b);
    void SetOwnerDomain(int b); // 0x00437ba0
};

void EMesh_437ba0::SetOwnerDomain(int b) // 0x00437ba0
{
    Forward(m_1d0, b);
}

// 19. 0x00489a30 (35 B)
void CallbackA_489a30();
void CallbackB_489a30();
struct ERegSub_489a30 {
    void Register(void (*a)(), void (*b)(), int c, int d);
};
struct EVisibilityTree_489a30 {
    ERegSub_489a30 *m_0;
    void RequestRender(); // 0x00489a30
};

void EVisibilityTree_489a30::RequestRender() // 0x00489a30
{
    m_0->Register(CallbackA_489a30, CallbackB_489a30, 0, 0);
}

// 20. 0x004a45e0 (35 B)
struct EMeshEmitterEntity {
    void Step1();
    void Step2();
    void Step3();
    void InitParticleEmitter(); // 0x004a45e0
};

void EMeshEmitterEntity::InitParticleEmitter() // 0x004a45e0
{
    Step1();
    Step2();
    Step3();
}

// 21. 0x004f2770 (35 B)
struct DisplayTextHelper_4f2770 {
    char pad0[0x10];
    int m_10;
    int m_14;
    void Newline(int n); // 0x004f2770
};

void DisplayTextHelper_4f2770::Newline(int n) // 0x004f2770
{
    m_10 += n * m_14;
}

// 22. 0x0055bf90 (35 B)
struct ESlideshowControlHandler {
    char pad0[0x410];
    unsigned char m_410;
    void DoWork();
    void RequestRender(); // 0x0055bf90
};

void ESlideshowControlHandler::RequestRender() // 0x0055bf90
{
    if (!m_410) {
        return;
    }
    DoWork();
}

// 23. 0x004a1400 (34 B)
struct EClearV70_4a1400 {
    char pad0[0x240];
    unsigned char m_244;
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(); virtual void V54(); virtual void V58(); virtual void V5C();
    virtual void V60(); virtual void V64(); virtual void V68(); virtual void V6C();
    virtual void V70();
    void Clear(); // 0x004a1400
};

void EClearV70_4a1400::Clear() // 0x004a1400
{
    m_244 = 0;
    V70();
}

// 24. 0x004c5840 (34 B) -- Issue #111
struct ECtrlSub_4c5840 {
    char pad0[0x20];
    int m_20;
};
struct EBubbleControlHandler_4c5840 {
    char pad0[0x260];
    ECtrlSub_4c5840 *m_260;
    int GetSelectedPower(int unused); // 0x004c5840
};

int EBubbleControlHandler_4c5840::GetSelectedPower(int unused) // 0x004c5840
{
    int ret = -1;
    return m_260->m_20;
}

// 25 & 26. 0x004eb1d0 (34 B), 0x004eb200 (34 B)
struct EDebugHooks_4eb1d0 {
    char pad0[8];
    int m_8;
    int m_c;
    void CycleLabelDisplay(); // 0x004eb1d0
    void CycleTimingDisplay(); // 0x004eb200
};

void EDebugHooks_4eb1d0::CycleLabelDisplay() // 0x004eb1d0
{
    m_8 = (m_8 + 1) % 3;
}

void EDebugHooks_4eb1d0::CycleTimingDisplay() // 0x004eb200
{
    m_c = (m_c + 1) % 6;
}

// 27. 0x00534df0 (34 B)
struct EPair8_534df0 {
    int a, b;
};
struct PCGameApp_534df0 {
    char pad0[0x9e58];
    EPair8_534df0 m_9e58;
    void SetMousePoint(EPair8_534df0 v); // 0x00534df0
};

void PCGameApp_534df0::SetMousePoint(EPair8_534df0 v) // 0x00534df0
{
    m_9e58 = v;
}

// 28. 0x00549a60 (34 B)
struct RailControlHandler_549a60 {
    char pad0[0x240];
    float m_240;
    void AlterDesiredHeight(float d); // 0x00549a60
};

void RailControlHandler_549a60::AlterDesiredHeight(float d) // 0x00549a60
{
    m_240 += d;
}

// 29. 0x00559390 (34 B)
struct EScriptTextManager_559390 {
    char pad0[8];
    int m_8;
    char padc[8];
    int m_14;
    EScriptTextManager_559390(); // 0x00559390
};

EScriptTextManager_559390::EScriptTextManager_559390() // 0x00559390
{
    m_8 = 0;
    m_14 = 0;
}

// 30. 0x00560290 (34 B)
struct ETightropeControlHandler_560290 {
    char pad0[0x238];
    float m_238;
    void Apply(float v);
    void PostHandleControls_Internal(int unused); // 0x00560290
};

void ETightropeControlHandler_560290::PostHandleControls_Internal(int unused) // 0x00560290
{
    Apply(m_238);
}

// 31. 0x005dcfa0 (34 B)
struct ESubSet_5dcfa0 {
    char pad0[0x20];
    int m_20;
};
struct ESayLineDisplayManager_5dcfa0 {
    char pad0[0x3c];
    ESubSet_5dcfa0 *m_3c;
    void SetCurrentSaylineTexture(int v); // 0x005dcfa0
};

void ESayLineDisplayManager_5dcfa0::SetCurrentSaylineTexture(int v) // 0x005dcfa0
{
    if (m_3c) {
        m_3c->m_20 = v;
    }
}

// 32. 0x00622020 (34 B) -- Issue #112
struct EHUDCounter_622020 {
    char pad0[0x1fc];
    EPair8_534df0 m_1fc;
    void SetPosition(EPair8_534df0 v); // 0x00622020
};

void EHUDCounter_622020::SetPosition(EPair8_534df0 v) // 0x00622020
{
    m_1fc = v;
}

// 33. 0x00508b70 (33 B)
struct GameApp_508b70 {
    char pad0[0x9e04];
    unsigned int m_9e04;
    bool IsInitialized(unsigned int mask); // 0x00508b70
};

bool GameApp_508b70::IsInitialized(unsigned int mask) // 0x00508b70
{
    return (m_9e04 & mask) == mask;
}

// 34 & 35. 0x00535120 (33 B), 0x00535150 (33 B)
struct PCGameApp {
    bool BaseUpdate();
    bool BaseShutdown();
    bool InitFrame(); // 0x00535120
    bool Shutdown(); // 0x00535150
};

bool PCGameApp::InitFrame() // 0x00535120
{
    bool ok = BaseUpdate();
    SteamAPI_RunCallbacks();
    return ok;
}

bool PCGameApp::Shutdown() // 0x00535150
{
    bool ok = BaseShutdown();
    SteamAPI_Shutdown();
    return ok;
}

// 36. 0x005cc2c0 (33 B)
struct EScrErr_5cc2c0 {
    void ReportError(const char *msg, void *L);
};
struct EAppScr_5cc2c0 {
    char pad0[0x9a34];
    EScrErr_5cc2c0 m_9a34;
};
extern EAppScr_5cc2c0 *g_appScr_5cc2c0;

int Lua_ROTable_SetTableTagMethod(void *L) // 0x005cc2c0
{
    g_appScr_5cc2c0->m_9a34.ReportError("Tried to set value in shared base class table", L);
    return 0;
}

// 37. 0x00615aa0 (33 B)
struct EWinDtor_615aa0 {
    char pad4[0xc];
    void *m_10;
    virtual ~EWinDtor_615aa0(); // 0x00615aa0
};

EWinDtor_615aa0::~EWinDtor_615aa0() // 0x00615aa0
{
    DestroyWindow(m_10);
}

// 38. 0x00655ea0 (33 B) -- Issue #112
struct ESubRefr_655ea0 {
    void Refresh();
};
struct EUIMenu_655ea0 {
    char pad0[0x1cc];
    ESubRefr_655ea0 *m_1cc;
    void RefreshBase();
    void StartGame(); // 0x00655ea0
};

void EUIMenu_655ea0::StartGame() // 0x00655ea0
{
    m_1cc->Refresh();
    RefreshBase();
}

// ============================================================================
// Core Engine Functions Batch 26 (76-87 B + 27-30 B)
// ============================================================================

// 1. 0x0045ab00 (78 B)
struct EVec2Out_45ab00 {
    float x, y;
    inline EVec2Out_45ab00(float a, float b) { x = a; y = b; }
};
struct EVec2Short_45ab00 {
    short x, y;
    EVec2Out_45ab00 ToFloat(); // 0x0045ab00
};

EVec2Out_45ab00 EVec2Short_45ab00::ToFloat() // 0x0045ab00
{
    return EVec2Out_45ab00((float)(x * (1.0 / 32767.0)), (float)(y * (1.0 / 32767.0)));
}

// 2. 0x004e5bc0 (78 B)
struct EResetGlob_4e5bc0 {
    int m_0;
    unsigned char m_4;
    unsigned char m_5;
    unsigned char pad6[2];
    float m_8;
    float m_c;
    int m_10;
    int m_14;
    float m_18;
};
extern EResetGlob_4e5bc0 g_reset_4e5bc0;
void FinishReset_4e5bc0();

void ResetGlob_4e5bc0() // 0x004e5bc0
{
    g_reset_4e5bc0.m_10 = 0;
    g_reset_4e5bc0.m_14 = 0;
    g_reset_4e5bc0.m_18 = 0.0f;
    g_reset_4e5bc0.m_c = 0.0f;
    g_reset_4e5bc0.m_8 = 0.0f;
    g_reset_4e5bc0.m_0 = 0;
    g_reset_4e5bc0.m_5 = 0;
    g_reset_4e5bc0.m_4 = 0;
    FinishReset_4e5bc0();
}

// 3. 0x00535620 (78 B)
void SndInit_535620(int a);
void SndSetup_535620();
void SndSetA_535620(int a);
void SndSetB_535620(int a);
struct PCGameApp_535620 {
    char pad0[0x9e48];
    int m_9e48;
    bool InitInput(int a); // 0x00535620
};

bool PCGameApp_535620::InitInput(int a) // 0x00535620
{
    m_9e48 = a;
    SndInit_535620(0);
    SndSetup_535620();
    SndSetA_535620(m_9e48);
    SndSetB_535620(m_9e48);
    return true;
}

// 4. 0x00553d60 (78 B)
struct ELoadSaveGame_553d60 {
    unsigned int GetUsed();
    unsigned int GetAvail(unsigned int used);
    bool CheckForDiskFreeSpace(unsigned int req, unsigned int *outMissing); // 0x00553d60
};

bool ELoadSaveGame_553d60::CheckForDiskFreeSpace(unsigned int req, unsigned int *outMissing) // 0x00553d60
{
    if (!req) {
        return true;
    }
    unsigned int avail = GetAvail(GetUsed());
    if (outMissing) {
        *outMissing = req - avail;
    }
    if (avail < req) {
        return false;
    } else {
        return true;
    }
}

// 5. 0x005c98b0 (78 B)
struct EScriptMessage_5c98b0 {
    char m_0[0x28];
    unsigned char m_28[4];
    int m_2c;
    int m_30;
    EScriptMessage_5c98b0(); // 0x005c98b0
};

EScriptMessage_5c98b0::EScriptMessage_5c98b0() // 0x005c98b0
{
    m_2c = 0;
    m_30 = 0;
    m_0[0] = 0;
    for (unsigned int i = 0; i < 4; ++i) {
        m_28[i] = 0;
    }
}

// 6. 0x005cdaf0 (78 B)
struct EScriptVM_5cdaf0 {
    void Dispatch(int a, int b, int e, int d, int zero, bool f2, bool nf4, bool nf8);
    void CreateScriptObject1(int a, int b, unsigned int flags, int d, int e); // 0x005cdaf0
};

void EScriptVM_5cdaf0::CreateScriptObject1(int a, int b, unsigned int flags, int d, int e) // 0x005cdaf0
{
    Dispatch(a, b, e, d, 0, (flags & 2) != 0, (flags & 4) == 0, (flags & 8) == 0);
}

// 7. 0x0064b0e0 (78 B) -- Issue #112
struct EMenuItem_64b0e0 {
    char pad0[0x1e];
    unsigned char m_1e;
    inline bool IsDone() { return m_1e != 0; }
};
struct ENumberedKeypad {
    char pad0[0x24c];
    unsigned char m_24c;
    char pad24d[0x26c - 0x24d];
    EMenuItem_64b0e0 *m_26c;
    void CleanupReferences(); // 0x0064b0e0
};

void ENumberedKeypad::CleanupReferences() // 0x0064b0e0
{
    if (!m_26c || !m_24c) {
        return;
    }
    if (m_26c->IsDone()) {
        m_26c = 0;
    }
}

// 8. 0x004f2420 (79 B)
struct ETextOut_4f2420 {
    void DrawV(int a, int b, int c, const char *fmt, char *ap);
};
struct DisplayTextHelper_4f2420 {
    int pad0;
    ETextOut_4f2420 *m_4;
    int m_8;
    int m_c;
    int m_10;
    int m_14;
    void __cdecl Printf(const char *fmt, ...); // 0x004f2420
};

void __cdecl DisplayTextHelper_4f2420::Printf(const char *fmt, ...) // 0x004f2420
{
    char *ap = (char *)(&fmt + 1);
    m_4->DrawV(m_8, m_c, m_10, fmt, ap);
    ap = 0;
    m_10 += m_14;
}

// 9. 0x00509cd0 (79 B)
struct EScrSys_509cd0 {
    void Init();
    void AddPath(const char *p, int flag);
    void DoFile(const char *f, int flag);
};
struct EGameApp_509cd0 {
    char pad0[0x9a34];
    EScrSys_509cd0 m_9a34;
    void SetState(int a, int b);
    void InitScripts(); // 0x00509cd0
};

void EGameApp_509cd0::InitScripts() // 0x00509cd0
{
    m_9a34.Init();
    m_9a34.AddPath("common", 1);
    m_9a34.DoFile("scripts/boot.lua", 0);
    SetState(2, 1);
}

// 10. 0x00432380 (80 B) -- Issue #110
struct ELineCollision_432380 {
    void EvalRaw(float t, EVec3Zero_418be0 *out, int a, int b, int flag);
    EVec3Zero_418be0 ParametricToPointTCB(float t, int flag); // 0x00432380
};

EVec3Zero_418be0 ELineCollision_432380::ParametricToPointTCB(float t, int flag) // 0x00432380
{
    EVec3Zero_418be0 v;
    EvalRaw(t, &v, 0, 0, flag);
    return v;
}

// 11 & 12. 0x0061fe80 (81 B), 0x0061fee0 (81 B) -- Issue #112
struct EAppDt_61fe80 {
    char pad0[0x14c];
    float m_14c;
};
extern EAppDt_61fe80 *g_appDt_61fe80;
struct EPersistentHUD {
    int pad0;
    float m_4;
    void SetCutsceneHide(); // 0x0061fe80
    void SetCutsceneShow(); // 0x0061fee0
};

extern float g_fadeDur_61fe80;
void EPersistentHUD::SetCutsceneHide() // 0x0061fe80
{
    m_4 -= (float)(g_appDt_61fe80->m_14c * 1000.0) / g_fadeDur_61fe80;
    if (m_4 < 0.0) {
        m_4 = 0.0f;
    }
}

void EPersistentHUD::SetCutsceneShow() // 0x0061fee0
{
    m_4 += (float)(g_appDt_61fe80->m_14c * 1000.0) / g_fadeDur_61fe80;
    if (m_4 > 1.0) {
        m_4 = 1.0f;
    }
}

// 13. 0x00664700 (81 B) -- Issue #112
float GetVolA_664700();
float GetVolB_664700();
struct ESliderV4C_664700 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48();
    virtual void V4C(float v);
};
struct ESoundOpt_664700 {
    char pad0[0x9c];
    ESliderV4C_664700 *m_9c;
    ESliderV4C_664700 *m_a0;
    void SyncSliders(); // 0x00664700
};

void ESoundOpt_664700::SyncSliders() // 0x00664700
{
    m_9c->V4C(GetVolA_664700());
    m_a0->V4C(GetVolB_664700());
}

// 17. 0x00654360 (84 B) -- Issue #112
bool PtInBox(float x, float y, float x0, float y0, float x1, float y1) // 0x00654360
{
    bool r1, r2;
    if (x > x0 && y > y0 && x < x1 && y < y1) {
        r1 = true;
        return r1;
    }
    r2 = false;
    return r2;
}

// 18. 0x004908c0 (85 B)
struct ECopySrc_4908c0 {
    char pad0[8];
    ECopySrc_4908c0 *m_8;
    int padc;
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
    int m_20;
    ECopySrc_4908c0(ECopySrc_4908c0 *o); // 0x004908c0
};

ECopySrc_4908c0::ECopySrc_4908c0(ECopySrc_4908c0 *o) // 0x004908c0
{
    m_8 = o;
    m_10 = o->m_10;
    m_1c = o->m_1c;
    m_18 = o->m_18;
    m_14 = o->m_14;
    m_20 = o->m_20;
}

// 19. 0x004f6c80 (85 B)
float _KillDeadzone(float v, float dz) // 0x004f6c80
{
    if (v > dz) {
        v = (v - dz) / (1.0f - dz);
    } else if (v < -dz) {
        v = (v + dz) / (1.0f - dz);
    } else {
        v = 0.0f;
    }
    return v;
}

// 20. 0x0052d310 (85 B)
struct EOverlay_52d310 {
    char pad0[0xd4];
    float m_d4;
    void *m_d8;
};
struct EAppTex_52d310 {
    void *CreateMsg(const char *txt);
};
struct EApp_52d310 {
    char pad0[0x88d8];
    EAppTex_52d310 *m_88d8;
    const char *Localize(const char *id, int a, int b, int c);
};
extern EOverlay_52d310 *g_overlay_52d310;
extern EApp_52d310 *g_app_52d310;

void ShowNotice_52d310() // 0x0052d310
{
    if (!g_overlay_52d310) {
        return;
    }
    g_overlay_52d310->m_d4 = 4.0f;
    g_overlay_52d310->m_d8 = g_app_52d310->m_88d8->CreateMsg(g_app_52d310->Localize("/GLZD587TO/", 8, 0, 1));
}

// 24. 0x0047ae80 (30 B)
void ClearSlot_47ae80(void *p, int n, int v);
struct SceneRuntimeReference_47ae80 {
    int pad0;
    void *m_4;
    void Clear(); // 0x0047ae80
};

void SceneRuntimeReference_47ae80::Clear() // 0x0047ae80
{
    ClearSlot_47ae80(m_4, 0x1a, 0);
}

// 25. 0x00482df0 (30 B)
struct EFmtOut_482df0 {
    void VPrint(const char *fmt, char *ap);
    void __cdecl Printf(const char *fmt, ...); // 0x00482df0
};

void __cdecl EFmtOut_482df0::Printf(const char *fmt, ...) // 0x00482df0
{
    char *ap = (char *)(&fmt + 1);
    VPrint(fmt, ap);
}

// 27. 0x004b5420 (30 B)
struct ESplineDistribution {
    char pad0[0x34];
    float m_34;
    int m_38;
    void InitFrame(int unused, int b); // 0x004b5420
};

void ESplineDistribution::InitFrame(int unused, int b) // 0x004b5420
{
    m_34 = 0.0f;
    m_38 = b;
}

// 28. 0x0054c2a0 (30 B)
struct EAppStop_54c2a0 {
    void Stop();
};
extern EAppStop_54c2a0 *g_appStop_54c2a0;
struct ERecordPlayback_54c2a0 {
    void Cleanup();
    void OverrideAttractMode(); // 0x0054c2a0
};

void ERecordPlayback_54c2a0::OverrideAttractMode() // 0x0054c2a0
{
    Cleanup();
    g_appStop_54c2a0->Stop();
}

// 29. 0x006ae7a0 (30 B)
struct ESubDtor_6ae7a0 {
    ~ESubDtor_6ae7a0();
};
struct ETiming_6ae7a0 {
    char pad0[0x10];
    ESubDtor_6ae7a0 m_10;
    void Cleanup();
    ~ETiming_6ae7a0(); // 0x006ae7a0
};

ETiming_6ae7a0::~ETiming_6ae7a0() // 0x006ae7a0
{
    Cleanup();
}

// 31. 0x00616390 (29 B)
struct EHealthBar {
    char pad0[8];
    float m_8;
    char padc[0x24 - 0xc];
    int m_24;
    void SetCutsceneHide(); // 0x00616390
};

void EHealthBar::SetCutsceneHide() // 0x00616390
{
    m_24 = 1;
    m_8 = 0.0f;
}

// 32. 0x00485700 (28 B)
struct ESub24_485700 {
    char pad0[0x24];
    int m_24;
};
struct ETriggerBase_485700 {
    void Process(int v);
    void Init(ESub24_485700 *s); // 0x00485700
};

void ETriggerBase_485700::Init(ESub24_485700 *s) // 0x00485700
{
    Process(s->m_24);
}

// 33. 0x005d9790 (28 B)
struct EDialogLine_5d9790 {
    char pad0[0x18];
    unsigned short m_18;
    char pad1a[2];
    float m_1c;
    void Free(); // 0x005d9790
};

void EDialogLine_5d9790::Free() // 0x005d9790
{
    m_18 = 0;
    m_1c = 0.0f;
}

// 34. 0x005f2600 (90 B)
struct EAppTime_5f2600 {
    char pad0[0x150];
    double m_150;
    inline double GetTime() { return m_150; }
};
extern EAppTime_5f2600 *g_appTime_5f2600;
struct ECooldown_5f2600 {
    char pad0[0x130];
    int m_130;
    float m_134;
    bool IsActive(int id); // 0x005f2600
};

bool ECooldown_5f2600::IsActive(int id) // 0x005f2600
{
    return m_130 == id && m_134 > (float)g_appTime_5f2600->GetTime();
}

// 37. 0x00513bd0 (92 B)
struct GameApp_513bd0 {
    char pad0[0xc5];
    unsigned char m_c5;
    unsigned char m_c6;
    unsigned char m_c7;
    unsigned int GetIdealRendererFlags(); // 0x00513bd0
};

unsigned int GameApp_513bd0::GetIdealRendererFlags() // 0x00513bd0
{
    unsigned int mask = 0;
    if (m_c5) {
        mask |= 1;
    }
    if (m_c6) {
        mask |= 2;
    }
    if (m_c7) {
        mask |= 4;
    }
    return mask;
}

// 38. 0x005e2140 (92 B)
struct ESubPlay_5e2140 {
    void Play(bool loop, int c, int d, int e, int f);
};
struct ESplineController_5e2140 {
    char pad0[0x98];
    ESubPlay_5e2140 *m_98;
    void Start(int b, float a);
    void createSplinePath(float a, int b, int c, int d, int e); // 0x005e2140
};

void ESplineController_5e2140::createSplinePath(float a, int b, int c, int d, int e) // 0x005e2140
{
    if (!m_98) {
        return;
    }
    e = 0;
    m_98->Play(b == 1, c, d, e, 1);
    Start(b, a);
}

// ============================================================================
// Core Engine Functions Batch 27 (96-113 B + 18-45 B, guaranteed-unique)
// ============================================================================

extern "C" {
    __declspec(dllimport) void * __stdcall GetForegroundWindow();
    __declspec(dllimport) bool __cdecl SteamAPI_Init();
    __declspec(dllimport) int __cdecl _snprintf(char *buf, unsigned int count, const char *fmt, ...);
    __declspec(dllimport) int __cdecl vsprintf_s(char *buf, unsigned int size, const char *fmt, char *ap);
}

// 1. 0x006adac0 (96 B)
struct EU32Rec_6adac0 {
    char pad0[0x10];
    unsigned int m_10;
    inline unsigned int GetKey() const { return m_10; }
};

int CmpKey_6adac0(const void *a, const void *b) // 0x006adac0
{
    const EU32Rec_6adac0 *pa = *(const EU32Rec_6adac0 * const *)a;
    const EU32Rec_6adac0 *pb = *(const EU32Rec_6adac0 * const *)b;
    if (pa->GetKey() > pb->GetKey()) {
        return 1;
    } else if (pa->GetKey() < pb->GetKey()) {
        return -1;
    } else {
        return 0;
    }
}

// 2. 0x004525a0 (103 B)
struct EAppSub_4525a0 {
    int pad0;
    unsigned int m_4;
};
struct EApp_4525a0 {
    char pad0[0x8c94];
    EAppSub_4525a0 *m_8c94;
    inline EAppSub_4525a0 *GetSub() { return m_8c94; }
};
extern EApp_4525a0 *g_app_4525a0;
struct EEntFlags_4525a0 {
    char pad0[0xa4];
    unsigned int m_a4;
};
struct EMeshFrag_4525a0 {
    char pad0[0x10];
    EEntFlags_4525a0 *m_10;
    bool testValidMonitorFragment(); // 0x004525a0
};

bool EMeshFrag_4525a0::testValidMonitorFragment() // 0x004525a0
{
    unsigned int flags = g_app_4525a0->GetSub() ? g_app_4525a0->GetSub()->m_4 : 0;
    if ((flags & 2) && !(m_10->m_a4 & 8)) {
        return false;
    }
    return true;
}

// 3. 0x00670970 (103 B) -- Issue #112
struct ESndSys_670970 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual int V20(const char *name, int a, int b);
    virtual void V24(); virtual void V28();
    virtual void V2C(int id);
};
struct EAppSnd_670970 {
    char pad0[0x198];
    ESndSys_670970 *m_198;
};
extern EAppSnd_670970 *g_appSnd_670970;
struct EMessageBox_670970 {
    char pad0[0x140];
    float m_140;
    int pad144;
    unsigned char m_148;
    void Cancel(); // 0x00670970
};

void EMessageBox_670970::Cancel() // 0x00670970
{
    m_140 = 0.0f;
    m_148 = 0;
    g_appSnd_670970->m_198->V2C(g_appSnd_670970->m_198->V20("JournalDown", 0, 0));
}

// 4. 0x005cdfb0 (106 B)
struct EScriptVM_5cdfb0 {
    char pad0[0x238];
    unsigned int m_238[2];
    inline bool TestBit(unsigned int i) { unsigned int b = i; return (m_238[b >> 5] & (1u << (b & 31))) != 0; }
    unsigned int GetNumUsedThreads(); // 0x005cdfb0
};

unsigned int EScriptVM_5cdfb0::GetNumUsedThreads() // 0x005cdfb0
{
    unsigned int cnt = 0;
    for (unsigned int i = 0; i < 64; ++i) {
        if (TestBit(i)) {
            ++cnt;
        }
    }
    return cnt;
}

// 5. 0x004526c0 (111 B)
extern int g_arrA_4526c0[];
extern int g_arrB_4526c0[];
extern int g_cntA_4526c0;
extern int g_cntB_4526c0;
inline bool IsSpecial_4526c0(int id) { return id >= 9 && id <= 0x15; }
struct EMeshFrag_4526c0 {
    void addPostModulationPass(int id); // 0x004526c0
};

void EMeshFrag_4526c0::addPostModulationPass(int id) // 0x004526c0
{
    g_arrA_4526c0[g_cntA_4526c0] = id;
    g_arrB_4526c0[g_cntA_4526c0] = 0;
    g_cntA_4526c0 += 1;
    if (IsSpecial_4526c0(id)) {
        g_cntB_4526c0 += 1;
    }
}

// 6. 0x0050afd0 (111 B)
struct ESlot20_50afd0 {
    float x, y, z;
    float a, b;
    inline ESlot20_50afd0() { z = 0.0f; y = 0.0f; x = 0.0f; a = 100.0f; b = 200.0f; }
};
struct ESlotArr_50afd0 {
    ESlot20_50afd0 m_0[16];
    char pad140[0x1c0 - 0x140];
    int m_1c0;
    ESlotArr_50afd0(); // 0x0050afd0
};

ESlotArr_50afd0::ESlotArr_50afd0() // 0x0050afd0
{
    m_1c0 = 0;
}

// 7. 0x00490530 (112 B)
struct EBaseV_490530 {
    int m_4;
    int m_8;
    virtual void V00();
    inline EBaseV_490530() { m_4 = 0; m_8 = 0; }
};
struct EBlendShape : public EBaseV_490530 {
    int m_c;
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
    int m_20;
    virtual void V00();
    EBlendShape(); // 0x00490530
};

EBlendShape::EBlendShape() // 0x00490530
{
    m_10 = 0;
    m_14 = 0;
    m_18 = 0;
    m_1c = 0;
    m_20 = 0;
    m_c = 100;
}

// 8. 0x004ea030 (113 B)
struct EV40Sub_4ea030 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40();
};
struct EApp_4ea030 {
    char pad0[0x8238];
    EV40Sub_4ea030 *m_8238;
    int Check();
    void Clear(int a, int b);
};
extern EApp_4ea030 *g_app_4ea030;
struct ESub170_4ea030 {
    char pad0[0x170];
    int m_170;
};
struct EWrap10_4ea030 {
    char pad0[0x10];
    ESub170_4ea030 *m_10;
};
struct EControlHandler_4ea030 {
    EWrap10_4ea030 *GetWrap();
    void attachToLedge(); // 0x004ea030
};

void EControlHandler_4ea030::attachToLedge() // 0x004ea030
{
    EWrap10_4ea030 *w = GetWrap();
    EV40Sub_4ea030 *v;
    ESub170_4ea030 *s2;
    ESub170_4ea030 *s1;
    s1 = w->m_10;
    s2 = w->m_10;
    s2->m_170 = 2;
    if (g_app_4ea030->Check()) {
        g_app_4ea030->Clear(0, 0);
    }
    v = g_app_4ea030->m_8238;
    v->V40();
}

// 9. 0x00535180 (18 B)
void StopAudio_535180();
struct PCGameApp_535180 {
    void IsJoystickPresent(int unused); // 0x00535180
};

void PCGameApp_535180::IsJoystickPresent(int unused) // 0x00535180
{
    StopAudio_535180();
}

// 10. 0x00534dd0 (19 B)
struct PCGameApp_534dd0 {
    char pad0[0x9e58];
    int m_9e58;
    int *GetMousePoint(); // 0x00534dd0
};

int *PCGameApp_534dd0::GetMousePoint() // 0x00534dd0
{
    return &m_9e58;
}

// 11. 0x00618500 (19 B) -- Issue #112
struct EUserItems_618500 {
    char pad0[0x70];
    float m_70;
    void initAnimation(); // 0x00618500
};

void EUserItems_618500::initAnimation() // 0x00618500
{
    m_70 = 0.0f;
}

// 12. 0x005546d0 (21 B)
void ReplaceChar_5546d0(char *s, int from, int to);
void SanitizeColon_5546d0(char *s) // 0x005546d0
{
    ReplaceChar_5546d0(s, ':', '-');
}

// 13. 0x0063dd50 (22 B) -- Issue #112
struct ESub1C_63dd50 {
    void Clear();
};
struct EMapSheet_63dd50 {
    char pad0[0x1c];
    ESub1C_63dd50 *m_1c;
    void Shutdown(); // 0x0063dd50
};

void EMapSheet_63dd50::Shutdown() // 0x0063dd50
{
    m_1c->Clear();
}

// 14. 0x0040b980 (23 B)
struct EQueuedReloadAnim {
    char pad0[0x14];
    int m_14;
    char pad18[0xc];
    int m_24;
    int GetData(); // 0x0040b980
};

int EQueuedReloadAnim::GetData() // 0x0040b980
{
    return m_14 + m_24;
}

// 15. 0x0047c5f0 (23 B)
struct ESceneManager_47c5f0 {
    int m_0;
    bool SetCurrentScene(int v); // 0x0047c5f0
};

bool ESceneManager_47c5f0::SetCurrentScene(int v) // 0x0047c5f0
{
    m_0 = v;
    return true;
}

// 16. 0x00465440 (24 B)
extern void *g_mainHwnd_465440;
bool IsForegroundWindow_465440() // 0x00465440
{
    return GetForegroundWindow() == g_mainHwnd_465440;
}

// 17. 0x005cc3b0 (26 B)
struct EScrPop_5cc3b0 {
    void Pop(void *L);
};
struct EAppScr_5cc3b0 {
    char pad0[0x9a34];
    EScrPop_5cc3b0 m_9a34;
};
extern EAppScr_5cc3b0 *g_appScr_5cc3b0;

void ScriptPop_5cc3b0(void *L) // 0x005cc3b0
{
    g_appScr_5cc3b0->m_9a34.Pop(L);
}

// 18. 0x00553cf0 (27 B)
struct ELoadSaveGame_553cf0 {
    unsigned int ConvertBlocksToBytes(unsigned int pages); // 0x00553cf0
};

unsigned int ELoadSaveGame_553cf0::ConvertBlocksToBytes(unsigned int pages) // 0x00553cf0
{
    unsigned int n = pages << 12;
    return n;
}

// 19. 0x006173d0 (27 B) -- Issue #112
struct EBrainLobe {
    EPair8_534df0 m_0;
    void Startup(EPair8_534df0 v); // 0x006173d0
};

void EBrainLobe::Startup(EPair8_534df0 v) // 0x006173d0
{
    m_0 = v;
}

// 20. 0x004bc7e0 (28 B) -- Issue #111
extern float g_negBase_4bc7e0;
struct EBubbleControlHandler_4bc7e0 {
    char pad0[0x298];
    float m_298;
    void LevelInit(); // 0x004bc7e0
};

void EBubbleControlHandler_4bc7e0::LevelInit() // 0x004bc7e0
{
    m_298 = -g_negBase_4bc7e0;
}

// 21. 0x00418fd0 (31 B)
struct ESub0_418fd0 {
    void Close();
};
struct EDecalManager_418fd0 {
    ESub0_418fd0 *m_0;
    int pad4;
    int pad8;
    int m_c;
    void Clear(); // 0x00418fd0
};

void EDecalManager_418fd0::Clear() // 0x00418fd0
{
    m_0->Close();
    m_c = 0;
}

// 22. 0x0047c3d0 (31 B)
struct ESub164_47c3d0 {
    void Push(int a);
};
struct EScene_47c3d0 {
    char pad0[0x164];
    ESub164_47c3d0 *m_164;
    void FindMesh(int a); // 0x0047c3d0
};

void EScene_47c3d0::FindMesh(int a) // 0x0047c3d0
{
    m_164->Push(a);
}

// 23. 0x00489b90 (32 B)
struct EVisibilityCache {
    char pad0[0x14];
    int m_14;
    void Clear();
    EVisibilityCache(); // 0x00489b90
};

EVisibilityCache::EVisibilityCache() // 0x00489b90
{
    m_14 = 0;
    Clear();
}

// 24. 0x00534680 (39 B)
extern unsigned char g_steamTried_534680;
extern bool g_steamOk_534680;

bool PCGameApp_IsSteamEnabled() // 0x00534680
{
    if (!g_steamTried_534680) {
        g_steamTried_534680 = 1;
        g_steamOk_534680 = SteamAPI_Init();
    }
    return g_steamOk_534680;
}

// 25. 0x00503920 (40 B)
struct EFileMgr_503920 {
    void FindFiles(void *out, const char *dir, const char *pat, int flag);
};
extern EFileMgr_503920 *g_fileMgr_503920;
struct GameApp_503920 {
    void GetSavedGamesDirectory(void *out); // 0x00503920
};

void GameApp_503920::GetSavedGamesDirectory(void *out) // 0x00503920
{
    g_fileMgr_503920->FindFiles(out, "Workresource\\SavedGames", "*.csv", 1);
}

// 26. 0x00536bd0 (40 B)
void __cdecl FormatPath_536bd0(char *dst, const char *fmt, ...) // 0x00536bd0
{
    char *ap = (char *)(&fmt + 1);
    vsprintf_s(dst, 0x104, fmt, ap);
}

// 27. 0x004fb230 (42 B)
extern char g_tbl_4fb230[0x30];
extern int g_cntA_4fb230;
extern int g_cntB_4fb230;

void InitDbgCollideStats() // 0x004fb230
{
    memset(g_tbl_4fb230, 0, 0x30);
    g_cntB_4fb230 = 0;
    g_cntA_4fb230 = 0;
}

// 28. 0x005f1e00 (42 B)
extern char g_animPath_5f1e00[0x50];

char *MakeDartAnimPath_5f1e00(const char *name) // 0x005f1e00
{
    _snprintf(g_animPath_5f1e00, 0x50, "anims/dartnew/%s.jan", name);
    g_animPath_5f1e00[0x4f] = 0;
    return g_animPath_5f1e00;
}

// 30. 0x00553a40 (45 B)
struct ELoadSaveGame_553a40 {
    unsigned int GetA();
    unsigned int GetB();
    int HasSpaceToCreateProfile(); // 0x00553a40
};

int ELoadSaveGame_553a40::HasSpaceToCreateProfile() // 0x00553a40
{
    unsigned int a = GetA();
    unsigned int b = GetB();
    return a < b;
}

// 31. 0x00627de0 (45 B) -- Issue #112
struct ESub130_627de0 {
    void Select(int a, int b);
};
struct EInGameDebugPage_627de0 {
    char pad0[0xf0];
    int m_f0;
    char padf4[0x130 - 0xf4];
    ESub130_627de0 *m_130;
    int m_134;
    void ItemSelected(); // 0x00627de0
};

void EInGameDebugPage_627de0::ItemSelected() // 0x00627de0
{
    m_130->Select(m_134, m_f0);
}

// ============================================================================
// Core Engine Functions Batch 28 (47-71 B, guaranteed-unique)
// ============================================================================

// 1. 0x004da060 (47 B)
struct ECantileverControlHandler_4da060 {
    char pad0[0x2d0];
    unsigned char m_2d0;
    void ResetA(int a);
    void ResetB(int a);
    void PostHandleControls_Internal(int unused); // 0x004da060
};

void ECantileverControlHandler_4da060::PostHandleControls_Internal(int unused) // 0x004da060
{
    if (m_2d0) {
        ResetA(0);
        ResetB(0);
    }
}

// 2. 0x004ad2c0 (48 B)
struct EEntDead_4ad2c0 {
    char pad0[0x64];
    unsigned int m_64;
    inline bool IsDead() { return (m_64 & 3) != 0; }
};
extern EEntDead_4ad2c0 *g_ent_4ad2c0;

void ClearDeadEnt_4ad2c0() // 0x004ad2c0
{
    if (g_ent_4ad2c0 && g_ent_4ad2c0->IsDead()) {
        g_ent_4ad2c0 = 0;
    }
}

// 3. 0x005cda30 (48 B)
void LowercaseBeforeDot_5cda30(char *s);
void CopyAndNorm_5cda30(const char *src, char *dst, int n) // 0x005cda30
{
    strncpy(dst, src, n);
    dst[n - 1] = 0;
    LowercaseBeforeDot_5cda30(dst);
}

// 4. 0x0061f320 (50 B) -- Issue #112
struct EMenuFlags_61f320 {
    char pad0[0x28];
    unsigned char m_28;
    char pad29[0x3c - 0x29];
    unsigned char m_3c;
    char pad3d[0x50 - 0x3d];
    unsigned char m_50;
};
struct EUserInterfaceManager_61f320 {
    EMenuFlags_61f320 *m_0;
    void ResetProgrammableButtons(); // 0x0061f320
};

void EUserInterfaceManager_61f320::ResetProgrammableButtons() // 0x0061f320
{
    if (m_0) {
        EMenuFlags_61f320 *p = m_0;
        p->m_28 = 0;
        p->m_3c = 0;
        p->m_50 = 0;
    }
}

// 5. 0x005d9700 (51 B)
struct EVec3Copy30_5d9700 {
    char pad0[0x30];
    float x, y, z;
    EVec3Copy30_5d9700(const EVec3_5f8230 *v); // 0x005d9700
};

EVec3Copy30_5d9700::EVec3Copy30_5d9700(const EVec3_5f8230 *v) // 0x005d9700
{
    x = v->x;
    y = v->y;
    z = v->z;
}

// 6. 0x00629330 (51 B) -- Issue #112
struct ETabItem_629330 {
    int pad0;
    int m_4;
    int m_8;
    int padc[2];
    int m_14;
    unsigned char m_18;
    ETabItem_629330(); // 0x00629330
};

ETabItem_629330::ETabItem_629330() // 0x00629330
{
    m_4 = -1;
    m_8 = 0;
    m_14 = 0;
    m_18 = 0;
}

// 7. 0x005291b0 (52 B)
float ClampF_5291b0(float v, float lo, float hi) // 0x005291b0
{
    if (v > hi) {
        return hi;
    } else if (v < lo) {
        return lo;
    } else {
        return v;
    }
}

// 8. 0x0054dee0 (52 B)
struct EListClr_54dee0 {
    void Clear();
};
struct ELoadSaveGame_54dee0 {
    char pad0[0xc];
    int m_c;
    char pad10[0x4680 - 0x10];
    EListClr_54dee0 m_4680;
    void Register(EListClr_54dee0 *l);
    void Startup(); // 0x0054dee0
};

void ELoadSaveGame_54dee0::Startup() // 0x0054dee0
{
    m_4680.Clear();
    Register(&m_4680);
    m_c = 0;
}

// 9. 0x005c9ee0 (54 B)
struct EScriptMessage_5c9ee0 {
    char pad0[0x28];
    char m_28[4];
    char pad2c[8];
    float m_34[3];
    bool SetArg(int idx, float v); // 0x005c9ee0
};

bool EScriptMessage_5c9ee0::SetArg(int idx, float v) // 0x005c9ee0
{
    if (idx < 0 || idx >= 3) {
        return false;
    }
    m_28[idx] = 'f';
    m_34[idx] = v;
    return true;
}

// 10. 0x005e5d30 (57 B)
struct ESub40_5e5d30 {
    int pad0[2];
    void *m_8;
};
struct EAnimUpd_5e5d30 {
    char pad0[0x40];
    ESub40_5e5d30 *m_40;
    void UpdateInner(float dt);
    void Update(float dt); // 0x005e5d30
};

void EAnimUpd_5e5d30::Update(float dt) // 0x005e5d30
{
    if (m_40) {
        void *p = m_40->m_8;
        if (p) {
            UpdateInner(dt);
        }
    }
}

// 11. 0x005e7b00 (57 B)
struct ESub18_5e7b00 {
    void Setup(int a, int b, float c, float d);
};
struct EPathAIManager_5e7b00 {
    char pad0[0x18];
    ESub18_5e7b00 *m_18;
    int CreateAIPath(int a, int b); // 0x005e7b00
};

int EPathAIManager_5e7b00::CreateAIPath(int a, int b) // 0x005e7b00
{
    m_18->Setup(a, b, 100.0f, 200.0f);
    return 0xc000;
}

// 12. 0x004121d0 (58 B)
struct ETreeNode_4121d0 {
    char pad0[0x10];
    ETreeNode_4121d0 *m_10;
};
struct ETreeOwner_4121d0 {
    char pad0[0x8c];
    ETreeNode_4121d0 *m_8c;
    ETreeNode_4121d0 *GetRoot(); // 0x004121d0
};

ETreeNode_4121d0 *ETreeOwner_4121d0::GetRoot() // 0x004121d0
{
    ETreeNode_4121d0 *n = m_8c;
    if (!n) {
        return 0;
    }
    while (n->m_10) {
        n = n->m_10;
    }
    return n;
}

// 13. 0x00610220 (59 B)
struct EPos2D_610220 {
    char pad0[0x124];
    float m_124;
    float pad128;
    float m_12c;
    EVec2Out_45ab00 GetXZ(); // 0x00610220
};

EVec2Out_45ab00 EPos2D_610220::GetXZ() // 0x00610220
{
    return EVec2Out_45ab00(m_124, m_12c);
}

// 14. 0x0065b7d0 (59 B) -- Issue #112
struct ELevelPage_65b7d0 {
    char pad4[0xec];
    int m_f0;
    char padf4[0x10];
    int m_104;
    char pad108[0x134 - 0x108];
    int m_134;
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38();
    virtual void V3C();
    int GoBack(); // 0x0065b7d0
};

int ELevelPage_65b7d0::GoBack() // 0x0065b7d0
{
    m_f0 = 0;
    m_134 = 0;
    V3C();
    return m_104;
}

// 15. 0x00534ab0 (60 B)
struct EArrLast_534ab0 {
    unsigned int m_pad : 5;
    unsigned int m_count : 27;
    unsigned int GetLast(); // 0x00534ab0
};

unsigned int EArrLast_534ab0::GetLast() // 0x00534ab0
{
    return m_count ? (m_count - 1) : 0;
}

// 16. 0x0055c850 (60 B)
struct ESlideshowControlHandler_55c850 {
    char pad0[0x23c];
    int m_23c;
    int pad240;
    int m_244;
    int GetPrevSlide(); // 0x0055c850
};

int ESlideshowControlHandler_55c850::GetPrevSlide() // 0x0055c850
{
    int idx = m_23c - 1;
    if (m_23c - 1 < 0) {
        idx = m_244 - 1;
    }
    return idx;
}

// 17. 0x005016a0 (62 B)
void ToUpper_5016a0(char *s) // 0x005016a0
{
    while (*s) {
        if (*s >= 'a' && *s <= 'z') {
            *s = (char)(*s - 0x20);
        }
        ++s;
    }
}

// 18. 0x005f25c0 (63 B)
struct ECooldownSet_5f25c0 {
    char pad0[0x130];
    int m_130;
    float m_134;
    void Start(int id, float dur); // 0x005f25c0
};

void ECooldownSet_5f25c0::Start(int id, float dur) // 0x005f25c0
{
    m_130 = id;
    m_134 = (float)g_appTime_5f2600->GetTime() + dur;
}

// 19. 0x006540a0 (63 B) -- Issue #112
struct EMenuV28_6540a0 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24();
    virtual void V28();
};
struct EUIMenu_6540a0 {
    char pad0[0x1cc];
    EMenuV28_6540a0 *m_1cc;
    EMenuV28_6540a0 *m_1d0;
    void ReInit(); // 0x006540a0
};

void EUIMenu_6540a0::ReInit() // 0x006540a0
{
    m_1cc->V28();
    m_1d0->V28();
}

// 20. 0x0065cf80 (63 B) -- Issue #112
struct EArrA_65cf80 {
    char pad0[0xc];
    EArrA_65cf80(int a, int b);
};
struct EArrB_65cf80 {
    char pad0[0xc];
    EArrB_65cf80(int a, int b);
};
struct EMenuArrs_65cf80 : public EArrA_65cf80 {
    EArrB_65cf80 m_c;
    EArrB_65cf80 m_18;
    unsigned char m_24;
    EMenuArrs_65cf80(); // 0x0065cf80
};

EMenuArrs_65cf80::EMenuArrs_65cf80() // 0x0065cf80
    : EArrA_65cf80(0x1a, 0), m_c(0, 0), m_18(0, 0)
{
    m_24 = 0;
}

// 22. 0x004f2470 (64 B)
struct DisplayTextHelper_4f2470 {
    int pad0;
    ETextOut_4f2420 *m_4;
    int m_8;
    int m_c;
    int m_10;
    void __cdecl Printf_table(int dx, const char *fmt, ...); // 0x004f2470
};

void __cdecl DisplayTextHelper_4f2470::Printf_table(int dx, const char *fmt, ...) // 0x004f2470
{
    char *ap = (char *)(&fmt + 1);
    m_4->DrawV(m_8, m_c + dx, m_10, fmt, ap);
    ap = 0;
}

// 23. 0x004f23d0 (66 B)
extern const char *g_flagNames_4f23d0[32];

const char *GetFlagName_4f23d0(unsigned int flags) // 0x004f23d0
{
    for (unsigned int i = 0; i < 32; ++i) {
        if (flags & (1u << i)) {
            return g_flagNames_4f23d0[i];
        }
    }
    return "Unknown flag";
}

// 24. 0x005f58e0 (67 B)
extern float g_scale_5f58e0;
struct ERigidBody_5f58e0 {
    char pad0[0x44];
    float m_44;
    void Refresh();
    void SetMass(float s); // 0x005f58e0
};

void ERigidBody_5f58e0::SetMass(float s) // 0x005f58e0
{
    m_44 = s * g_scale_5f58e0;
    if (m_44 <= 0.0) {
        m_44 = 10.0f;
    }
    Refresh();
}

// 27. 0x005e5c10 (71 B)
struct EStreamRead_5e5c10 {
    void Read(void *dst, int sz, int cnt);
};
struct EEventAnimKey {
    float m_0;
    unsigned int m_4;
    void loadFromMemory(EStreamRead_5e5c10 *s); // 0x005e5c10
};

void EEventAnimKey::loadFromMemory(EStreamRead_5e5c10 *s) // 0x005e5c10
{
    unsigned int v;
    s->Read(&v, 4, 1);
    s->Read(&m_4, 4, 1);
    m_0 = (float)v;
}

// 29. 0x00627f80 (72 B) -- Issue #112
struct ETabCtrl_627f80 {
    int pad0;
    int m_4;
    int pad8;
    int m_c;
    int pad10;
    int m_14;
    int m_18;
    int m_1c;
    int pad20;
    float m_24;
    ETabCtrl_627f80(); // 0x00627f80
};

ETabCtrl_627f80::ETabCtrl_627f80() // 0x00627f80
{
    m_4 = 0;
    m_c = 0;
    m_14 = 0;
    m_18 = 0;
    m_1c = 0;
    m_24 = 0.0f;
}

// 32. 0x006a6d70 (83 B)
void CopyReplaceChar_6a6d70(char *dst, const char *src, char from, char to) // 0x006a6d70
{
    if (!src) {
        return;
    }
    while (*src) {
        if (*src == from) {
            *dst = to;
        } else {
            *dst = *src;
        }
        ++src;
        ++dst;
    }
    *dst = 0;
}

// 39. 0x005d4d50 (121 B)
unsigned int CountTrailingZeros_5d4d50(unsigned int x) // 0x005d4d50
{
    x = (x & (x - 1)) ^ x;
    x -= 1;
    x -= (x >> 1) & 0x55555555;
    x = ((x >> 2) & 0x33333333) + (x & 0x33333333);
    x = ((x >> 4) + x) & 0x0f0f0f0f;
    x += x >> 8;
    x += x >> 16;
    return x & 0x3f;
}

// 42. 0x00642520 (123 B) -- Issue #112
struct ESndV2C_642520 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28();
    virtual void V2C(int id, int a, int b);
};
struct EAppSnd2_642520 {
    char pad0[0x198];
    ESndV2C_642520 *m_198;
    char pad19c[0x8444 - 0x19c];
    int m_8444;
};
extern EAppSnd2_642520 *g_appSnd2_642520;
struct EScavengerHuntPage_642520 {
    char pad0[0xf0];
    int m_f0;
    char padf4[0x144 - 0xf4];
    unsigned int m_pad : 5;
    unsigned int m_count : 27;
    void DecrementTabSelectionColumn(); // 0x00642520
};

void EScavengerHuntPage_642520::DecrementTabSelectionColumn() // 0x00642520
{
    m_f0 -= 1;
    if (m_f0 < 0) {
        m_f0 = m_count - 1;
    }
    g_appSnd2_642520->m_198->V2C(g_appSnd2_642520->m_8444, 0, 0);
}

// 43. 0x004e54e0 (125 B)
struct EEntry12_4e54e0 {
    int m_0;
    float m_4;
    float m_8;
};
struct animState_t {
    EEntry12_4e54e0 m_0[5];
    void Init(); // 0x004e54e0
};

void animState_t::Init() // 0x004e54e0
{
    for (unsigned int i = 0; i < 5; ++i) {
        m_0[i].m_4 = 0.0f;
        m_0[i].m_8 = 0.0f;
        m_0[i].m_0 = 0;
    }
    m_0[0].m_8 = m_0[1].m_8 = m_0[2].m_8 = m_0[3].m_8 = m_0[4].m_8 = 0.0f;
}

// ============================================================================
// Core Engine Functions Batch 29 (135-171 B tiny-frame) -- 67% Milestone
// ============================================================================

// 1. 0x00674f80 (135 B) -- Issue #112
struct ESaveGamePage_674f80 {
    char pad0[0xe4];
    int m_e4;
    char pade8[8];
    int m_f0;
    char padf4[0xc];
    ESaveGamePage_674f80 *m_100;
    char pad104[0x21];
    unsigned char m_125;
    void IncrementMenuSelectionRow(); // 0x00674f80
};

void ESaveGamePage_674f80::IncrementMenuSelectionRow() // 0x00674f80
{
    if (m_125) {
        return;
    }
    if (m_100 == this && m_f0 < m_e4 - 1) {
        g_appSnd2_642520->m_198->V2C(g_appSnd2_642520->m_8444, 0, 0);
        m_f0 += 1;
    }
}

// 4. 0x005588e0 (142 B)
struct EQuadColor_5588e0 {
    int a, b, c, d;
};
struct ETexMgr_5588e0 {
    void *LoadTex(const char *name, int a, int b);
};
struct EAppTex_5588e0 {
    char pad0[0x19c];
    ETexMgr_5588e0 *m_19c;
};
extern EAppTex_5588e0 *g_appTex_5588e0;
struct EScriptSpriteManager_5588e0 {
    void AddTex(void *tex, int b, int c, float f1, float f2, float f3, float f4, float f5, float f6, bool flag, int extra, EQuadColor_5588e0 col);
    void AddSprite(const char *name, int b, int c, float f1, float f2, float f3, float f4, float f5, float f6, bool flag, int extra, EQuadColor_5588e0 col); // 0x005588e0
};

void EScriptSpriteManager_5588e0::AddSprite(const char *name, int b, int c, float f1, float f2, float f3, float f4, float f5, float f6, bool flag, int extra, EQuadColor_5588e0 col) // 0x005588e0
{
    void *tex = g_appTex_5588e0->m_19c->LoadTex(name, 1, 0);
    AddTex(tex, b, c, f1, f2, f3, f4, f5, f6, flag, extra, col);
}

// 6. 0x00546760 (146 B)
struct EModalMgr_546760 {
    int Poll(int id, int a);
};
struct EProfDel_546760 {
    void DeleteSlot(int idx);
};
struct EAppDel_546760 {
    char pad0[0x88d8];
    EModalMgr_546760 *m_88d8;
    char pad88dc[0x8c80 - 0x88dc];
    EProfDel_546760 *m_8c80;
};
extern EAppDel_546760 *g_appDel_546760;
struct EProfileControlHandler_546760 {
    char pad0[0x61c];
    int m_61c;
    char pad620[0x22];
    unsigned char m_642;
    char pad643[9];
    int m_64c;
    void Notify(const char *msg, int idx);
    void CheckForDeleteProfileconfirmation(); // 0x00546760
};

void EProfileControlHandler_546760::CheckForDeleteProfileconfirmation() // 0x00546760
{
    if (m_642) {
        int res = g_appDel_546760->m_88d8->Poll(m_64c, 0);
        if (res != 7) {
            m_642 = 0;
            m_64c = 0;
            if (res == 0) {
                g_appDel_546760->m_8c80->DeleteSlot(m_61c);
                Notify("DeleteProfile", m_61c + 1);
            }
        }
    }
}

// 7. 0x006420b0 (146 B) -- Issue #112
struct EQuickPage_6420b0 {
    char pad0[0xf0];
    int m_f0;
    char padf4[0x140 - 0xf4];
    int m_140;
    char pad144[0x158 - 0x144];
    int m_158;
    void DecrementMenuSelectionRow(); // 0x006420b0
};

void EQuickPage_6420b0::DecrementMenuSelectionRow() // 0x006420b0
{
    if (!m_158) {
        return;
    }
    if (m_f0 > 0) {
        g_appSnd2_642520->m_198->V2C(g_appSnd2_642520->m_8444, 0, 0);
        m_f0 -= 1;
    }
    if (m_f0 < m_140) {
        m_140 -= 1;
    }
}

// 8. 0x005f2d20 (147 B)
struct EPsiBlastManager_5f2d20 {
    EEntDead_4ad2c0 **m_0;
    int m_4;
    char pad8[0x14];
    EEntDead_4ad2c0 *m_1c;
    void CleanupReferences(); // 0x005f2d20
};

void EPsiBlastManager_5f2d20::CleanupReferences() // 0x005f2d20
{
    for (int i = 0; i < m_4; ++i) {
        if (m_0[i] && m_0[i]->IsDead()) {
            m_0[i] = 0;
        }
    }
    if (m_1c && m_1c->IsDead()) {
        m_1c = 0;
    }
}

// 9. 0x0045ab60 (156 B)
struct ENavQuery {
    int m_0, m_4, m_8, m_c;
    int m_10, m_14, m_18, m_1c;
    float m_20;
    int m_24, m_28;
    int m_2c, m_30, m_34, m_38;
    int pad3c, pad40;
    int m_44;
    void Init(int a, int b, int c, int d,
                int e, int f, int g, int h,
                float flt, int i, int j, int k,
                int l, int m, int n, int o); // 0x0045ab60
};

void ENavQuery::Init(int a, int b, int c, int d,
                            int e, int f, int g, int h,
                            float flt, int i, int j, int k,
                            int l, int m, int n, int o) // 0x0045ab60
{
    m_2c = a;
    m_30 = b;
    m_34 = c;
    m_38 = d;
    m_0 = e;
    m_4 = f;
    m_8 = g;
    m_c = h;
    m_20 = flt;
    m_24 = i;
    m_28 = j;
    m_44 = k;
    m_10 = l;
    m_14 = m;
    m_18 = n;
    m_1c = o;
}

// 11. 0x004c13f0 (157 B) -- Issue #111
struct ECtrlRange_4c13f0 {
    char pad0[0x80];
    int m_80;
    int m_84;
    char pad88[8];
    int m_90;
    int pad94;
    int m_98;
    int m_9c[16];
    void SelectRange(int idx); // 0x004c13f0
};

void ECtrlRange_4c13f0::SelectRange(int idx) // 0x004c13f0
{
    if (idx >= m_98) {
        idx = m_98 - 1;
    } else if (idx < 0) {
        idx = 0;
    }
    m_90 = idx;
    m_80 = (m_90 > 0) ? (m_9c[m_90 - 1] + 1) : 0;
    m_84 = m_9c[m_90];
}

// 12. 0x00639c40 (159 B) -- Issue #112
struct EScrapBookSheet_639c40 {
    int pad0;
    int m_4;
    int m_8;
    char padc[0x94 - 0xc];
    int m_94;
    char pad98[0x10];
    float m_a8;
    void IncrementMenuSelectionRow(); // 0x00639c40
};

void EScrapBookSheet_639c40::IncrementMenuSelectionRow() // 0x00639c40
{
    m_a8 = 300.0f;
    if (m_8 == 0) {
        return;
    }
    if (m_4 == m_8 - 1) {
        return;
    }
    m_4 += 1;
    if (m_4 >= m_94 + 5) {
        m_94 += 1;
    }
    g_appSnd2_642520->m_198->V2C(g_appSnd2_642520->m_8444, 0, 0);
}

// 13. 0x00627450 (161 B) -- Issue #112
struct EInGameDebugPage_627450 {
    char pad0[0xf0];
    int m_f0;
    char padf4[0x134 - 0xf4];
    int m_134;
    int m_138;
    void DebugDecrementColumnSelection(); // 0x00627450
};

void EInGameDebugPage_627450::DebugDecrementColumnSelection() // 0x00627450
{
    if (m_134 > 0) {
        m_134 -= 1;
        m_f0 = 0;
        if (m_134 < m_138 && m_134 >= 0) {
            m_138 -= 1;
        }
        g_appSnd2_642520->m_198->V2C(g_appSnd2_642520->m_8444, 0, 0);
    }
}

// 15. 0x0065a2e0 (166 B) -- Issue #112
struct ELevelPage_65a2e0 {
    char pad0[0xe4];
    int m_e4;
    char pade8[8];
    int m_f0;
    char padf4[0x134 - 0xf4];
    int m_134;
    void IncrementMenuSelectionRow(); // 0x0065a2e0
};

void ELevelPage_65a2e0::IncrementMenuSelectionRow() // 0x0065a2e0
{
    if (m_f0 < m_e4) {
        g_appSnd2_642520->m_198->V2C(g_appSnd2_642520->m_8444, 0, 0);
        m_f0 += 1;
    }
    if (m_f0 >= m_134 + 10 && m_134 + 10 <= m_e4) {
        m_134 += 1;
    }
}

// 16. 0x0048d020 (167 B)
struct EBlendAnim_48d020 {
    int m_0;
    char pad4[0x100];
    float m_104;
    float m_108;
    unsigned char m_10c;
    unsigned char m_10d;
    unsigned char m_10e;
    unsigned char m_10f;
    unsigned char m_110;
    unsigned char m_111;
    unsigned char m_112;
    unsigned char pad113;
    float m_114;
    float m_118;
    int m_11c;
    int m_120;
    EBlendAnim_48d020(); // 0x0048d020
};

EBlendAnim_48d020::EBlendAnim_48d020() // 0x0048d020
{
    m_104 = 0.0f;
    m_108 = -1.0f;
    m_11c = 0;
    m_10c = 1;
    m_10e = 0;
    m_118 = 1.0f;
    m_10f = 0;
    m_114 = 0.0f;
    m_110 = 0;
    m_0 = 0;
    m_120 = 0;
    m_10d = 1;
    m_111 = 0;
    m_112 = 0;
}

// 17. 0x004fa2e0 (168 B)
struct EMenuMgr_4fa2e0 {
    char pad0[0x90];
    unsigned char m_90;
    inline void ClearFlag() { m_90 = 0; }
    void Show(const char *name);
};
struct GameApp_4fa2e0 {
    char pad0[0x8c64];
    EMenuMgr_4fa2e0 *m_8c64;
    char pad8c68[0x9576 - 0x8c68];
    unsigned char m_9576;
    unsigned char m_9577;
    unsigned char m_9578;
    char pad9579[0x9583 - 0x9579];
    unsigned char m_9583;
    void initUIMenu(); // 0x004fa2e0
};

void GameApp_4fa2e0::initUIMenu() // 0x004fa2e0
{
    if (m_9583 || m_9578) {
        m_8c64->ClearFlag();
        m_9577 = 1;
        m_8c64->Show("MainMenu");
    } else if (m_9576) {
        m_9577 = 1;
        m_8c64->Show("MainMenu");
    } else {
        m_8c64->Show("MainMenu");
        m_9577 = 1;
    }
}

// 18. 0x005ef2e0 (170 B)
void CallScrHook_5ef2e0(void *scr, const char *fn, const char *fmt, ...);
extern char g_emAttach_5ef2e0[];
struct EEmitter_5ef2e0 {
    void SetActive(int v);
    void Attach(void *parent, const char *joint, int flag);
};
struct EPlayerEntity_5ef2e0 {
    char pad0[0xc];
    void *m_c;
    char pad10[0x100];
    EEmitter_5ef2e0 *m_110;
    EEmitter_5ef2e0 *m_114;
    void SetupEmitters(); // 0x005ef2e0
};

void EPlayerEntity_5ef2e0::SetupEmitters() // 0x005ef2e0
{
    void *s = m_c;
    CallScrHook_5ef2e0(s, "initEmitters", "II", m_110, m_114);
    if (m_110) {
        m_110->SetActive(0);
        m_110->Attach(this, g_emAttach_5ef2e0, 0);
    }
    if (m_114) {
        m_114->SetActive(0);
        m_114->Attach(this, g_emAttach_5ef2e0, 0);
    }
}

// 19. 0x004f24b0 (171 B)
struct EVecPrint_4f24b0 {
    virtual void V00();
    virtual void __cdecl PrintAt(int x, const char *fmt, ...);
    void PrintVec3(int x, int dx, const char *label, const EVec3_5f8230 *v); // 0x004f24b0
};

void EVecPrint_4f24b0::PrintVec3(int x, int dx, const char *label, const EVec3_5f8230 *v) // 0x004f24b0
{
    PrintAt(x, "%s", label);
    PrintAt(x + dx, "%0.1f", (double)v->x);
    PrintAt(x + dx * 2, "%0.1f", (double)v->y);
    PrintAt(x + dx * 3, "%0.1f", (double)v->z);
}

// ============================================================================
// Core Engine Functions Batch 30 (180-204 B tiny-frame, ~2.14 KB)
// ============================================================================

// 1. 0x00535560 (180 B)
struct EPadState_535560 {
    int m_0, m_4, m_8, m_c;
    unsigned char m_10[12];
    unsigned char m_1c[12];
    unsigned char m_28[12];
    char pad34[0x4c - 0x34];
    int m_4c[4];
    int m_5c[4];
    int m_6c[4];
    unsigned char m_7c;
};

void ResetPadState_535560(EPadState_535560 *p) // 0x00535560
{
    p->m_0 = 0;
    p->m_4 = 0;
    p->m_8 = 0;
    p->m_c = 0;
    for (unsigned int i = 0; i < 12; ++i) {
        p->m_10[i] = 0;
        p->m_1c[i] = 0;
        p->m_28[i] = 0;
    }
    for (int j = 0; j < 4; ++j) {
        p->m_4c[j] = -1;
        p->m_5c[j] = -1;
        p->m_6c[j] = -1;
    }
    p->m_7c = 0;
}

// 2. 0x005ccc00 (184 B)
void LuaPushNil_5ccc00(void *L);
int LuaNext_5ccc00(void *L, int idx);
int LuaType_5ccc00(void *L, int idx);
int LuaTag_5ccc00(void *L, int idx);
void LuaSetTag_5ccc00(void *L, int tag);
void LuaSetTop_5ccc00(void *L, int idx);
extern int g_tagA_5ccc00;
extern int g_tagB_5ccc00;
struct EScriptVM_5ccc00 {
    char pad0[8];
    void *m_8;
    void MarkContainedTablesAsReadOnly(bool recurse); // 0x005ccc00
};

void EScriptVM_5ccc00::MarkContainedTablesAsReadOnly(bool recurse) // 0x005ccc00
{
    LuaPushNil_5ccc00(m_8);
    while (LuaNext_5ccc00(m_8, -2)) {
        if (LuaType_5ccc00(m_8, -1) == 4) {
            int tag = LuaTag_5ccc00(m_8, -1);
            if (tag != g_tagA_5ccc00 && tag != g_tagB_5ccc00) {
                LuaSetTag_5ccc00(m_8, g_tagB_5ccc00);
                if (recurse) {
                    MarkContainedTablesAsReadOnly(recurse);
                }
            }
        }
        LuaSetTop_5ccc00(m_8, -2);
    }
}

// 3. 0x00413610 (187 B)
struct EMat4Init_413610 {
    float m[4][4];
    EMat4Init_413610(const EVec3_5f8230 *r0, const EVec3_5f8230 *r1, const EVec3_5f8230 *r2, const EVec3_5f8230 *r3); // 0x00413610
};

EMat4Init_413610::EMat4Init_413610(const EVec3_5f8230 *r0, const EVec3_5f8230 *r1, const EVec3_5f8230 *r2, const EVec3_5f8230 *r3) // 0x00413610
{
    m[0][0] = r0->x; m[0][1] = r0->y; m[0][2] = r0->z; m[0][3] = 0.0f;
    m[1][0] = r1->x; m[1][1] = r1->y; m[1][2] = r1->z; m[1][3] = 0.0f;
    m[2][0] = r2->x; m[2][1] = r2->y; m[2][2] = r2->z; m[2][3] = 0.0f;
    m[3][0] = r3->x; m[3][1] = r3->y; m[3][2] = r3->z; m[3][3] = 1.0f;
}

// 4. 0x006aa780 (187 B)
struct ETstNode_6aa780 {
    unsigned char ch;
    unsigned char pad1;
    unsigned short left;
    unsigned short right;
    unsigned short mid;
    unsigned short valA;
    unsigned short valB;
};
struct ETstHdr_6aa780 {
    char pad0[0x10];
    ETstNode_6aa780 *nodes;
};

void TstLookup_6aa780(ETstHdr_6aa780 *hdr, const char *key, unsigned int *outA, unsigned int *outB) // 0x006aa780
{
    ETstNode_6aa780 *node;
    int idx = 0;
    do {
        node = &hdr->nodes[idx];
        if (*key == node->ch) {
            ++key;
            if (*key == 0) {
                *outA = node->valA;
                *outB = node->valB;
                return;
            }
            idx = node->mid;
        } else if (*key < node->ch) {
            idx = node->left;
        } else if (*key > node->ch) {
            idx = node->right;
        }
    } while (idx != 0);
    *outB = 0;
    *outA = 0;
}

// 5. 0x005cc2f0 (190 B)
void LuaPushStr_5cc2f0(void *L, const char *s);
void LuaRawGet_5cc2f0(void *L, int idx);
void LuaPushVal_5cc2f0(void *L, int idx);
void LuaRemove_5cc2f0(void *L, int idx);

int LuaInheritIndex_5cc2f0(void *L) // 0x005cc2f0
{
    LuaPushStr_5cc2f0(L, "Parent");
    LuaRawGet_5cc2f0(L, 1);
    while (LuaType_5ccc00(L, -1) != 1) {
        LuaPushVal_5cc2f0(L, 2);
        LuaRawGet_5cc2f0(L, -2);
        if (LuaType_5ccc00(L, -1) != 1) {
            return 1;
        }
        LuaSetTop_5ccc00(L, -2);
        LuaPushStr_5cc2f0(L, "Parent");
        LuaRawGet_5cc2f0(L, -2);
        LuaRemove_5cc2f0(L, -2);
    }
    LuaPushNil_5ccc00(L);
    return 1;
}

// 6. 0x0052d060 (200 B)
struct EDomRef_52d060 {
    void *GetPtr();
};
struct EDomMgr_52d060 {
    EDomRef_52d060 *Find(const char *name, int flag);
};
struct EAppLoad_52d060 {
    char pad0[0x1cc];
    EDomMgr_52d060 *m_1cc;
    const char *Localize(const char *id);
};
extern EAppLoad_52d060 *g_appLoad_52d060;
struct EArrA_52d060 {
    char pad0[0xc];
    EArrA_52d060(int a, int b);
};
struct EArrB_52d060 {
    char pad0[0xc];
    EArrB_52d060(int a, int b);
};
struct ELoadingScreen : public EArrA_52d060 {
    EArrB_52d060 m_c;
    char pad18[8];
    int m_20;
    int pad24;
    int m_28;
    char pad2c[0x54 - 0x2c];
    int m_54;
    void *m_58;
    char m_5c[0x31];
    unsigned char m_8d;
    unsigned char pad8e;
    unsigned char m_8f;
    int m_90;
    char pad94[0xd4 - 0x94];
    float m_d4;
    void *m_d8;
    ELoadingScreen(); // 0x0052d060
};

ELoadingScreen::ELoadingScreen() // 0x0052d060
    : EArrA_52d060(0, 0), m_c(0, 0)
{
    m_20 = -1;
    m_28 = -1;
    m_54 = 0;
    m_8f = 0;
    m_58 = g_appLoad_52d060->m_1cc->Find("LoadingScreenDomain", 0)->GetPtr();
    strncpy(m_5c, g_appLoad_52d060->Localize("/GLZJ005TO/"), 0x32);
    m_8d = 0;
    m_90 = 0;
    m_d4 = 0.0f;
    m_d8 = 0;
}

// 7. 0x00617920 (200 B) -- Issue #112
struct EMenuSlot34_617920 {
    int m_0;
    unsigned char m_4;
    char pad5[3];
    float m_8;
    int padc;
    int m_10;
    int m_14;
    char pad18[0x34 - 0x18];
};
struct EUserItems_617920 {
    char pad0[0xc];
    int m_c;
    int m_10;
    char pad14[6];
    unsigned char m_1a;
    unsigned char pad1b;
    float m_1c;
    unsigned char pad20;
    unsigned char m_21;
    char pad22[2];
    float m_24;
    float m_28;
    float m_2c;
    float m_30;
    char pad34[0x74 - 0x34];
    float m_74;
    int pad78;
    float m_7c;
    char pad80[0x100 - 0x80];
    EMenuSlot34_617920 m_slots[4];
    void SetVarsCollectibleCollected(int idx); // 0x00617920
};

void EUserItems_617920::SetVarsCollectibleCollected(int idx) // 0x00617920
{
    m_30 = 0.0f;
    m_21 = 1;
    m_24 = 0.0f;
    m_28 = 0.0f;
    m_2c = 0.0f;
    m_slots[idx].m_8 = 0.0f;
    m_c += m_slots[idx].m_14;
    m_10 = 0;
    m_1c = 1.0f;
    m_74 = 3000.0f;
    m_slots[idx].m_0 = 2;
    m_slots[idx].m_4 = 0;
    m_1a = 0;
    m_7c = 0.0f;
    m_slots[idx].m_10 = 0;
}

// 8. 0x00627380 (200 B) -- Issue #112
struct EInGameDebugPage_627380 {
    char pad0[0xe4];
    int m_e4;
    char pade8[8];
    int m_f0;
    char padf4[0x134 - 0xf4];
    int m_134;
    int m_138;
    void DebugIncrementColumnSelection(); // 0x00627380
};

void EInGameDebugPage_627380::DebugIncrementColumnSelection() // 0x00627380
{
    int rel = m_134 - m_138;
    if (m_134 < m_e4) {
        m_134 += 1;
        m_f0 = 0;
        if (m_134 - m_138 >= 5 && m_138 + 5 < 4) {
            m_138 += 1;
        }
        g_appSnd2_642520->m_198->V2C(g_appSnd2_642520->m_8444, 0, 0);
    }
}

// 9. 0x004fecd0 (203 B) -- Issue #114
struct ERenderPass_4fecd0 {
    void BeginA();
    void BeginB();
    void EndA();
    void EndB();
    void Present(int flag);
};
struct EAppSubA4_4fecd0 {
    void Clear(int a, int b);
};
struct EAppSubA8_4fecd0 {
    void Update();
};
struct EAppSub88CC_4fecd0 {
    void Draw();
};
struct EAppRendGlob_4fecd0 {
    char pad0[0x194];
    ERenderPass_4fecd0 *m_194;
};
extern EAppRendGlob_4fecd0 *g_appRend_4fecd0;
struct GameApp_4fecd0 {
    char pad0[0x194];
    ERenderPass_4fecd0 *m_194;
    char pad198[0xc];
    EAppSubA4_4fecd0 *m_1a4;
    EAppSubA8_4fecd0 *m_1a8;
    char pad1ac[0x88cc - 0x1ac];
    EAppSub88CC_4fecd0 *m_88cc;
    int GetMode();
    void ApplyMode(int m);
    void *MakeCtx(int a, int b, int c, int d, int e, float f, int g, int h);
    void DrawScene(void *ctx);
    void PostDraw();
    bool InGameMenuRenderFrame(); // 0x004fecd0
};

bool GameApp_4fecd0::InGameMenuRenderFrame() // 0x004fecd0
{
    int m = GetMode();
    ApplyMode(m);
    m_194->BeginA();
    m_194->BeginB();
    DrawScene(MakeCtx(-1, 2, 0, 0, 0, 0.0f, 0, 0));
    m_1a8->Update();
    m_1a4->Clear(0, 0);
    m_88cc->Draw();
    g_appRend_4fecd0->m_194->EndA();
    m_194->EndB();
    m_194->Present(1);
    PostDraw();
    return true;
}

// 10. 0x00666940 (204 B) -- Issue #112
struct EPCControlsWidget_666940 {
    char pad4[0x88];
    int m_8c;
    int m_90;
    int m_94;
    int m_98;
    int m_9c;
    int m_a0;
    int m_a4;
    int m_a8;
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(int a);
    void BaseClick(int btn);
    void OnClicked(int btn); // 0x00666940
};

void EPCControlsWidget_666940::OnClicked(int btn) // 0x00666940
{
    BaseClick(btn);
    if (btn == m_90) {
        V50(1);
    } else if (btn == m_94) {
        m_8c = m_a0;
        V50(0);
    } else if (btn == m_98) {
        m_8c = m_a4;
        V50(0);
    } else if (btn == m_9c) {
        m_8c = m_a8;
        V50(0);
    }
}

// 11. 0x0066b7c0 (204 B) -- Issue #112
struct EPCOptionsWidget_66b7c0 {
    char pad4[0x88];
    int m_8c;
    int pad90;
    int m_94;
    int m_98;
    int m_9c;
    int m_a0;
    int m_a4;
    int m_a8;
    int m_ac;
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(int a);
    void BaseClick(int btn);
    void OnClicked(int btn); // 0x0066b7c0
};

void EPCOptionsWidget_66b7c0::OnClicked(int btn) // 0x0066b7c0
{
    BaseClick(btn);
    if (btn == m_94) {
        V50(0);
    } else if (btn == m_9c) {
        m_8c = m_a8;
        V50(0);
    } else if (btn == m_a0) {
        V50(0);
        m_8c = m_ac;
    } else if (btn == m_98) {
        m_8c = m_a4;
        V50(0);
    }
}

// 12. 0x00413c30 (207 B)
struct EBBox_413c30 {
    float minX, minY, minZ;
    float maxX, maxY, maxZ;
    void Union(const EBBox_413c30& other); // 0x00413c30
};

void EBBox_413c30::Union(const EBBox_413c30& other) // 0x00413c30
{
    if (other.minX < minX) minX = other.minX;
    if (other.minY < minY) minY = other.minY;
    if (other.minZ < minZ) minZ = other.minZ;
    if (other.maxX > maxX) maxX = other.maxX;
    if (other.maxY > maxY) maxY = other.maxY;
    if (other.maxZ > maxZ) maxZ = other.maxZ;
}

// 13. 0x00403f00 (208 B)
extern bool g_keyMode_403f00;
extern const char* g_keyA0_403f00;
extern const char* g_keyA1_403f00;
extern const char* g_keyA2_403f00;
extern const char* g_keyA3_403f00;
extern const char* g_keyA4_403f00;
extern const char* g_keyA5_403f00;
extern const char* g_keyA6_403f00;
extern const char* g_keyA7_403f00;
extern const char* g_keyB0_403f00;
extern const char* g_keyB1_403f00;
extern const char* g_keyB2_403f00;
extern const char* g_keyB3_403f00;
extern const char* g_keyB4_403f00;
extern const char* g_keyB5_403f00;
extern const char* g_keyB6_403f00;
extern const char* g_keyB7_403f00;
extern const char* g_keyB8_403f00;
extern const char* g_keyB9_403f00;
extern const char* g_keyB10_403f00;

void InitKeyLayout_403f00() // 0x00403f00
{
    if (g_keyMode_403f00) {
        g_keyA0_403f00 = "k0";
        g_keyA1_403f00 = "/'/";
        g_keyA2_403f00 = "k2";
        g_keyA3_403f00 = "k3";
        g_keyA4_403f00 = "/^/";
        g_keyA5_403f00 = "/#/";
        g_keyA6_403f00 = "k6";
        g_keyA7_403f00 = "/+/";
    } else {
        g_keyB0_403f00 = "k0";
        g_keyB1_403f00 = "/'/";
        g_keyB2_403f00 = "k2";
        g_keyB3_403f00 = "k3";
        g_keyB4_403f00 = "/^/";
        g_keyB5_403f00 = "/#/";
        g_keyB6_403f00 = "k6";
        g_keyB7_403f00 = "/+/";
        g_keyB8_403f00 = "/-/";
        g_keyB9_403f00 = "/Y/";
        g_keyB10_403f00 = "/Z/";
    }
}

// 14. 0x005d5a50 (208 B)
struct ERefDeadA_5d5a50 {
    char pad[0x1e];
    unsigned char m_1e;
    inline bool IsDead() const { return m_1e != 0; }
};

struct ERefEntA_5d5a50 {
    char pad[0x64];
    unsigned int m_64;
    inline bool IsDestroyed() const { return (m_64 & 3) != 0; }
};

struct EDialogChoiceControlHandler_5d5a50 {
    char pad0[0x23c];
    ERefEntA_5d5a50* m_23c;
    ERefEntA_5d5a50* m_240[3];
    char pad24c[0x18];
    ERefDeadA_5d5a50* m_264;
    void CleanupReferences(); // 0x005d5a50
};

void EDialogChoiceControlHandler_5d5a50::CleanupReferences() // 0x005d5a50
{
    if (m_264 && m_264->IsDead()) {
        m_264 = 0;
    }
    if (m_23c && m_23c->IsDestroyed()) {
        m_23c = 0;
    }
    for (unsigned int i = 0; i < 3; i++) {
        if (m_240[i] && m_240[i]->IsDestroyed()) {
            m_240[i] = 0;
        }
    }
}

// 15. 0x00405470 (210 B)
typedef bool (*KeyCbFn_405470)(int key, bool down, void* ctx);
extern unsigned char g_keyState_405470[256];
extern KeyCbFn_405470 g_keyCb_405470;
extern void* g_keyCbCtx_405470;
extern void ClearMouseInput_405470(int a);

void SetKeyState_405470(int key, bool down) // 0x00405470
{
    if (down && !(g_keyState_405470[key] & 1)) {
        g_keyState_405470[key] |= 3;
        if (g_keyCb_405470) {
            if (!g_keyCb_405470(key, true, g_keyCbCtx_405470)) {
                g_keyCb_405470 = 0;
                g_keyCbCtx_405470 = 0;
            }
            ClearMouseInput_405470(0);
        }
    } else if (!down && (g_keyState_405470[key] & 1)) {
        g_keyState_405470[key] = 4;
        if (g_keyCb_405470) {
            if (!g_keyCb_405470(key, false, g_keyCbCtx_405470)) {
                g_keyCb_405470 = 0;
                g_keyCbCtx_405470 = 0;
            }
        }
    }
}

// 16. 0x00634e50 (211 B)
struct EMenuBase_634e50 {
    inline EMenuBase_634e50() {}
    virtual void V0();
};

struct EGoalSheet_634e50 : EMenuBase_634e50 {
    int m_04;
    char pad08[8];
    int m_10;
    unsigned char m_14;
    char pad15[0xff];
    int m_114;
    int m_118;
    int m_11c;
    char pad120[0x54];
    int m_174;
    float m_178;
    float m_17c;
    int m_180;
    int m_184;
    int m_188;
    int m_18c;
    char pad190[8];
    int m_198;
    EGoalSheet_634e50(); // 0x00634e50
};

EGoalSheet_634e50::EGoalSheet_634e50() // 0x00634e50
{
    m_11c = 0;
    m_118 = 0;
    m_10 = 0;
    m_114 = 0;
    m_198 = 0;
    m_04 = 0;
    m_14 = 0;
    m_178 = 0.0f;
    m_180 = 0;
    m_17c = 0.0f;
    m_118 = 0;
    m_184 = 0;
    m_188 = 0xb;
    m_174 = 0;
    m_18c = 0;
}

// 17. 0x005330e0 (213 B)
struct ERend_5330e0 {
    void RestoreTarget();
    void BeginScene();
    void EndScene();
    void EndFrame(int a);
};
struct ESprMgr_5330e0 {
    void Clear();
    void FillVertices();
    void DrawAll(int a, int b);
};
struct EApp_5330e0 {
    char pad0[0x194];
    ERend_5330e0* m_rend;
    char pad198[0xc];
    ESprMgr_5330e0* m_spr;
    void* GetScreenCopy();
    void BlitTexture(void* tex, int a, int b, int c, int d, int e, float f, int g, int h);
};
struct ELoadScrDraw_5330e0 {
    void Draw(float dt);
};
extern bool g_skipLoadDraw_5330e0;
extern ELoadScrDraw_5330e0* g_pLoadScr_5330e0;
extern EApp_5330e0* g_pApp_5330e0;

void DrawLoadingScreen_5330e0() // 0x005330e0
{
    if (g_skipLoadDraw_5330e0 || !g_pLoadScr_5330e0) {
        return;
    }
    g_pApp_5330e0->m_rend->RestoreTarget();
    g_pApp_5330e0->m_rend->BeginScene();
    g_pApp_5330e0->m_spr->Clear();
    g_pApp_5330e0->BlitTexture(g_pApp_5330e0->GetScreenCopy(), -1, 2, 0, 0, 0, 0.0f, 0, 0);
    g_pLoadScr_5330e0->Draw(0.0f);
    g_pApp_5330e0->m_spr->FillVertices();
    g_pApp_5330e0->m_spr->DrawAll(0, 0);
    g_pApp_5330e0->m_rend->EndScene();
    g_pApp_5330e0->m_rend->EndFrame(1);
}

// 18. 0x00403d20 (215 B)
extern const char* g_actionNames_403d20[21];

void InitGameActionNames() // 0x00403d20
{
    g_actionNames_403d20[0] = "MoveForward";
    g_actionNames_403d20[1] = "MoveBackward";
    g_actionNames_403d20[2] = "MoveLeft";
    g_actionNames_403d20[3] = "MoveRight";
    g_actionNames_403d20[4] = "Jump";
    g_actionNames_403d20[5] = "Attack";
    g_actionNames_403d20[6] = "Use";
    g_actionNames_403d20[7] = "Cancel";
    g_actionNames_403d20[8] = "LockOn/Float";
    g_actionNames_403d20[9] = "PsiPower1";
    g_actionNames_403d20[10] = "PsiPower2";
    g_actionNames_403d20[11] = "PsiPower3";
    g_actionNames_403d20[12] = "InventoryMenu";
    g_actionNames_403d20[13] = "PsiPowersMenu";
    g_actionNames_403d20[14] = "FirstPerson";
    g_actionNames_403d20[15] = "Journal";
    g_actionNames_403d20[16] = "Stats";
    g_actionNames_403d20[17] = "LookUp";
    g_actionNames_403d20[18] = "LookDown";
    g_actionNames_403d20[19] = "LookLeft";
    g_actionNames_403d20[20] = "LookRight";
}

// 19. 0x005ca790 (217 B)
struct EScrSlot_5ca790 {
    int f0, f1, f2, f3, f4;
    char pad14[0xc];
    int m_20;
    int m_24;
};

struct EScriptThread_5ca790 {
    char pad0[0x40];
    EScrSlot_5ca790* m_40;
    EScrSlot_5ca790* m_44;
    EScrSlot_5ca790* m_48;
    char pad4c[0x14];
    int m_60;
    int m_64;
    void FreeThread(); // 0x005ca790
};

void EScriptThread_5ca790::FreeThread() // 0x005ca790
{
    m_40->f0 = m_48->f0;
    m_40->f1 = m_48->f1;
    m_40->f2 = m_48->f2;
    m_40->f3 = m_48->f3;
    m_40->f4 = m_48->f4;
    m_48->f0 = m_44->f0;
    m_48->f1 = m_44->f1;
    m_48->f2 = m_44->f2;
    m_48->f3 = m_44->f3;
    m_48->f4 = m_44->f4;
    m_48->m_24 = m_64;
    m_48->m_20 = m_60;
}

// 21. 0x005c9920 (218 B)
struct EScriptMessage {
    char pad0[0x28];
    char m_28[4];
    ERefDeadA_5d5a50* m_2c;
    ERefDeadA_5d5a50* m_30;
    ERefEntA_5d5a50* m_34[4];
    bool CleanupReferences(); // 0x005c9920
};

bool EScriptMessage::CleanupReferences() // 0x005c9920
{
    if (m_2c && m_2c->IsDead()) {
        m_2c = 0;
    }
    if (m_30 && m_30->IsDead()) {
        m_30 = 0;
    }
    for (unsigned int i = 0; i < 4; i++) {
        if (!m_28[i]) {
            break;
        }
        if (m_28[i] == 'E' && m_34[i] && m_34[i]->IsDestroyed()) {
            m_28[i] = '-';
        }
    }
    return m_2c == 0;
}

// 22. 0x004d18f0 (223 B)
struct ECamera_4d18f0 {
    char pad0[0x210];
    ERefEntA_5d5a50* m_210;
    char pad214[0x268];
    ERefEntA_5d5a50* m_47c;
    ERefEntA_5d5a50* m_480;
    ERefEntA_5d5a50* m_484;
    void CleanupReferences(); // 0x004d18f0
};

void ECamera_4d18f0::CleanupReferences() // 0x004d18f0
{
    if (m_210 && m_210->IsDestroyed()) {
        m_210 = 0;
    }
    if (m_47c && m_47c->IsDestroyed()) {
        m_47c = 0;
    }
    if (m_480 && m_480->IsDestroyed()) {
        m_480 = 0;
    }
    if (m_484 && m_484->IsDestroyed()) {
        m_484 = 0;
    }
}

// 23. 0x00664240 (227 B) -- Issue #112
struct ESlider_664240 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual float GetValue();
};

extern void SetMouseSensitivity_664240(float v);
extern void SetJoystickDeadzone_664240(float v);

struct EAdvancedOptionsWidget {
    char pad4[0x8c];
    void* m_90;
    void* m_94;
    void* m_98;
    ESlider_664240* m_9c;
    ESlider_664240* m_a0;
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(int a);
    void OnA();
    void OnB();
    void OnC();
    void OnClicked(void* ctrl); // 0x00664240
};

void EAdvancedOptionsWidget::OnClicked(void* ctrl) // 0x00664240
{
    if (ctrl == m_90) {
        OnA();
        V50(1);
    } else if (ctrl == m_94) {
        OnB();
        V50(1);
    } else if (ctrl == m_98) {
        OnC();
    } else if (ctrl == m_9c) {
        SetMouseSensitivity_664240(m_9c->GetValue());
    } else if (ctrl == m_a0) {
        SetJoystickDeadzone_664240(m_a0->GetValue());
    }
}

// === Batch 31 (241-654 B, +5.1 KB) ===

// 1. 0x00403e00 (241 B)
extern bool g_keyMode_403e00;
extern const char* g_frA0_403e00;
extern const char* g_frA1_403e00;
extern const char* g_frA2_403e00;
extern const char* g_frA3_403e00;
extern const char* g_frA4_403e00;
extern const char* g_frA5_403e00;
extern const char* g_frA6_403e00;
extern const char* g_frA7_403e00;
extern const char* g_frB0_403e00;
extern const char* g_frB1_403e00;
extern const char* g_frB2_403e00;
extern const char* g_frB3_403e00;
extern const char* g_frB4_403e00;
extern const char* g_frB5_403e00;
extern const char* g_frB6_403e00;
extern const char* g_frB7_403e00;
extern const char* g_frB8_403e00;
extern const char* g_frB9_403e00;
extern const char* g_frB10_403e00;
extern const char* g_frB11_403e00;
extern const char* g_frB12_403e00;
extern const char* g_frB13_403e00;

void InitFrenchKeyNames_403e00() // 0x00403e00
{
    if (g_keyMode_403e00) {
        g_frA0_403e00 = "f0";
        g_frA1_403e00 = "/^/";
        g_frA2_403e00 = "/$/";
        g_frA3_403e00 = "f3";
        g_frA4_403e00 = "/*/";
        g_frA5_403e00 = "/;/";
        g_frA6_403e00 = "/!/";
        g_frA7_403e00 = "/:/";
    } else {
        g_frB0_403e00 = "f0";
        g_frB1_403e00 = "/^/";
        g_frB2_403e00 = "/$/";
        g_frB3_403e00 = "f3";
        g_frB4_403e00 = "/*/";
        g_frB5_403e00 = "/;/";
        g_frB6_403e00 = "/!/";
        g_frB7_403e00 = "/:/";
        g_frB8_403e00 = "/,/";
        g_frB9_403e00 = "/M/";
        g_frB10_403e00 = "/Q/";
        g_frB11_403e00 = "/A/";
        g_frB12_403e00 = "/W/";
        g_frB13_403e00 = "/Z/";
    }
}

// 2. 0x00403c20 (243 B)
struct IDIDev_403c20 {
    virtual int __stdcall QueryInterface();
    virtual int __stdcall AddRef();
    virtual int __stdcall Release();
    virtual int __stdcall V0C();
    virtual int __stdcall V10();
    virtual int __stdcall V14();
    virtual int __stdcall V18();
    virtual int __stdcall V1C();
    virtual int __stdcall Unacquire();
};
extern IDIDev_403c20* g_pDI_403c20;
extern IDIDev_403c20* g_pKbd_403c20;
extern IDIDev_403c20* g_pMouse_403c20;
extern IDIDev_403c20* g_pJoy_403c20;

void ShutdownDirectInput_403c20() // 0x00403c20
{
    if (g_pJoy_403c20) {
        g_pJoy_403c20->Unacquire();
    }
    if (g_pKbd_403c20) {
        g_pKbd_403c20->Unacquire();
    }
    if (g_pMouse_403c20) {
        g_pMouse_403c20->Unacquire();
    }
    if (g_pMouse_403c20) {
        g_pMouse_403c20->Release();
        g_pMouse_403c20 = 0;
    }
    if (g_pKbd_403c20) {
        g_pKbd_403c20->Release();
        g_pKbd_403c20 = 0;
    }
    if (g_pDI_403c20) {
        g_pDI_403c20->Release();
        g_pDI_403c20 = 0;
    }
    if (g_pJoy_403c20) {
        g_pJoy_403c20->Release();
        g_pJoy_403c20 = 0;
    }
}

// 3. 0x005ca690 (244 B)
struct EScriptThread_5ca690 {
    char pad0[0x40];
    EScrSlot_5ca790* m_40;
    EScrSlot_5ca790* m_44;
    EScrSlot_5ca790* m_48;
    char pad4c[0xc];
    int m_58;
    int pad5c;
    int m_60;
    int m_64;
    void BindThread(); // 0x005ca690
};

void EScriptThread_5ca690::BindThread() // 0x005ca690
{
    m_44->f0 = m_48->f0;
    m_44->f1 = m_48->f1;
    m_44->f2 = m_48->f2;
    m_44->f3 = m_48->f3;
    m_44->f4 = m_48->f4;
    m_48->f0 = m_40->f0;
    m_48->f1 = m_40->f1;
    m_48->f2 = m_40->f2;
    m_48->f3 = m_40->f3;
    m_48->f4 = m_40->f4;
    m_64 = m_48->m_24;
    m_60 = m_48->m_20;
    m_48->m_24 = (int)this;
    m_48->m_20 = m_58;
}

// 4. 0x0055a240 (247 B)
struct EVec3_55a240 { float x, y, z; };
struct EVec4_55a240 { float x, y, z, w; };
struct UEText3D_55a240 {
    int m_00;
    char m_text[0xfe];
    char m_102;
    char pad103;
    EVec3_55a240 m_104;
    EVec3_55a240 m_110;
    int pad11c;
    EVec4_55a240 m_120;
    EVec4_55a240 m_130;
    EVec3_55a240 m_140;
};
struct ETextPool_55a240 {
    UEText3D_55a240* ElementTryToGet(int id);
};
struct EAppText_55a240 {
    const char* GetText(const char* key);
};
extern EAppText_55a240* g_pAppText_55a240;

struct EScriptTextManager_55a240 {
    char pad0[0xc];
    ETextPool_55a240* m_pool;
    void AdjustLine3(int id, const EVec3_55a240& a, const EVec3_55a240& b,
                    const EVec4_55a240& c, const EVec4_55a240& d,
                    const char* text, const EVec3_55a240& e); // 0x0055a240
};

void EScriptTextManager_55a240::AdjustLine3(int id, const EVec3_55a240& a, const EVec3_55a240& b,
                                   const EVec4_55a240& c, const EVec4_55a240& d,
                                   const char* text, const EVec3_55a240& e) // 0x0055a240
{
    UEText3D_55a240* elem = m_pool->ElementTryToGet(id);
    if (!elem) {
        return;
    }
    elem->m_104 = a;
    elem->m_110 = b;
    elem->m_120 = c;
    elem->m_130 = d;
    elem->m_140 = e;
    if (text) {
        strncpy(elem->m_text, g_pAppText_55a240->GetText(text), 0xff);
        elem->m_102 = 0;
    }
}

// 5. 0x0068b410 (247 B) -- Issue #113
struct EAudioObjA_68b410 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(); virtual void V54(); virtual void V58(); virtual void V5C();
    virtual void V60(); virtual void V64(); virtual void V68(); virtual void V6C();
    virtual void V70(); virtual void V74(); virtual void V78(); virtual void V7C();
    virtual void V80(); virtual void V84(); virtual void V88(); virtual void V8C();
    virtual void V90(); virtual void V94(); virtual void V98(); virtual void V9C();
    virtual void VA0(); virtual void VA4();
};
extern EAudioObjA_68b410* g_pAudioA_68b410;
extern EAudioObjA_68b410* g_pAudioB_68b410;

struct EISACTSoundManager_68b410 {
    char pad4[0x478];
    void (*m_fnCloseDev)(void*);
    int pad480;
    void (*m_fnDestroyCtx)(void*);
    void (*m_fnMakeCurrent)(void*);
    char pad48c[0x24];
    void* m_dev;
    void* m_ctx;
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual bool IsInit();
    void CloseISACT(); // 0x0068b410
};

void EISACTSoundManager_68b410::CloseISACT() // 0x0068b410
{
    if (!IsInit()) {
        return;
    }
    if (g_pAudioA_68b410) {
        g_pAudioA_68b410->V08();
        g_pAudioA_68b410->VA4();
        g_pAudioA_68b410 = 0;
    }
    if (g_pAudioB_68b410) {
        g_pAudioB_68b410->V20();
        g_pAudioB_68b410 = 0;
    }
    if (m_ctx) {
        m_fnMakeCurrent(0);
        m_fnDestroyCtx(m_ctx);
        m_ctx = 0;
    }
    if (m_dev) {
        m_fnCloseDev(m_dev);
        m_dev = 0;
    }
}

// 6. 0x006659f0 (254 B) -- Issue #112
struct ECheckBox_6659f0 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48();
    virtual bool GetChecked();
    virtual void SetChecked(bool v);
};
struct EAppDisp_6659f0 {
    char pad0[0xad];
    bool m_ad;
    bool m_ae;
    bool m_af;
    char padb0[0x3b];
    bool m_eb;
    char padec[2];
    bool m_ee;
    bool m_ef;
};
extern EAppDisp_6659f0* g_pAppDisp_6659f0;

struct ECameraOptionsWidget_6659f0 {
    char pad4[0x8c];
    void* m_90;
    void* m_94;
    void* m_98;
    ECheckBox_6659f0* m_9c;
    ECheckBox_6659f0* m_a0;
    ECheckBox_6659f0* m_a4;
    ECheckBox_6659f0* m_a8;
    ECheckBox_6659f0* m_ac;
    ECheckBox_6659f0* m_b0;
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(int a);
    void OnA();
    void OnB();
    void OnC();
    void RefreshSettings(); // 0x006659f0
    void OnClicked(void* ctrl); // 0x00665080
};

void ECameraOptionsWidget_6659f0::RefreshSettings() // 0x006659f0
{
    m_9c->SetChecked(g_pAppDisp_6659f0->m_ad);
    m_a0->SetChecked(g_pAppDisp_6659f0->m_ae);
    m_a4->SetChecked(g_pAppDisp_6659f0->m_af);
    m_a8->SetChecked(g_pAppDisp_6659f0->m_eb);
    m_ac->SetChecked(g_pAppDisp_6659f0->m_ee);
    m_b0->SetChecked(g_pAppDisp_6659f0->m_ef);
}

// 12. 0x00665080 (449 B) -- Issue #112
void ECameraOptionsWidget_6659f0::OnClicked(void* ctrl) // 0x00665080
{
    if (ctrl == m_90) {
        OnA();
        V50(1);
    } else if (ctrl == m_94) {
        OnB();
        V50(1);
    } else if (ctrl == m_98) {
        OnC();
    } else if (ctrl == m_9c) {
        g_pAppDisp_6659f0->m_ad = m_9c->GetChecked();
    } else if (ctrl == m_a0) {
        g_pAppDisp_6659f0->m_ae = m_a0->GetChecked();
    } else if (ctrl == m_a4) {
        g_pAppDisp_6659f0->m_af = m_a4->GetChecked();
    } else if (ctrl == m_a8) {
        g_pAppDisp_6659f0->m_eb = m_a8->GetChecked();
    } else if (ctrl == m_ac) {
        g_pAppDisp_6659f0->m_ee = m_ac->GetChecked();
    } else if (ctrl == m_b0) {
        g_pAppDisp_6659f0->m_ef = m_b0->GetChecked();
    }
}

// 7. 0x0063a010 (255 B) -- Issue #112
struct EResMgr_63a010 {
    int LoadTexture(const char* path, int a, int b);
    void* GetTexture(int id, int a);
};
struct EAppRes_63a010 {
    char pad0[0x19c];
    EResMgr_63a010* m_res;
};
extern EAppRes_63a010* g_pAppRes_63a010;

struct EScrapBookPopup_63a010 {
    char pad0[0x134];
    void* m_134;
    void* m_138;
    void* m_13c;
    int pad140;
    int pad144;
    void* m_148;
    void Startup(); // 0x0063a010
};

void EScrapBookPopup_63a010::Startup() // 0x0063a010
{
    int id = g_pAppRes_63a010->m_res->LoadTexture("WorkResource\\Textures\\tutorialbox.tga", 1, 0);
    m_134 = g_pAppRes_63a010->m_res->GetTexture(id, 0);
    id = g_pAppRes_63a010->m_res->LoadTexture("WorkResource\\Textures\\Objects\\Vault_reel_front.tga", 1, 0);
    m_138 = g_pAppRes_63a010->m_res->GetTexture(id, 0);
    id = g_pAppRes_63a010->m_res->LoadTexture("WorkResource\\Textures\\Objects\\Vault_reel_front_2.tga", 1, 0);
    m_13c = g_pAppRes_63a010->m_res->GetTexture(id, 0);
    id = g_pAppRes_63a010->m_res->LoadTexture("WorkResource/Textures/MenuUI/Journal/Projector_IconBIG.tga", 1, 0);
    m_148 = g_pAppRes_63a010->m_res->GetTexture(id, 0);
}

// 8. 0x0049ad20 (258 B)
struct ERand_49ad20 {
    int GetInt();
};
extern ERand_49ad20 g_rand_49ad20;
extern float g_dt_49ad20;

struct EAnimCtrlBase_49ad20 {
    EAnimCtrlBase_49ad20(int a, int b);
    virtual void V0();
};

struct ELineParticleEntity_49ad20 : EAnimCtrlBase_49ad20 {
    char pad04[0x19c];
    float m_1a0;
    float m_1a4;
    float m_1a8;
    float m_1ac;
    float m_1b0;
    float m_1b4;
    float m_1b8;
    int m_1bc;
    int pad1c0;
    int pad1c4;
    float m_1c8;
    int m_1cc;
    unsigned char m_1d0;
    unsigned char m_1d1;
    char pad1d2[2];
    int m_1d4;
    int m_1d8;
    int m_1dc;
    ELineParticleEntity_49ad20(int a, int b); // 0x0049ad20
};

ELineParticleEntity_49ad20::ELineParticleEntity_49ad20(int a, int b) // 0x0049ad20
    : EAnimCtrlBase_49ad20(a, b)
{
    m_1a8 = g_dt_49ad20;
    m_1a0 = g_dt_49ad20;
    m_1a4 = g_dt_49ad20;
    m_1ac = 1.0f / g_dt_49ad20;
    m_1b0 = g_dt_49ad20 * 2.0f;
    m_1b4 = 1.0f;
    m_1b8 = 1.0f;
    m_1bc = g_rand_49ad20.GetInt() % 360;
    m_1c8 = 15.0f;
    m_1cc = 0;
    m_1d1 = 0;
    m_1d4 = 0;
    m_1d8 = 0;
    m_1dc = 0;
    m_1d0 = 0;
}

// 9. 0x00670fc0 (268 B)
struct EPoolElem_670fc0 {
    int m_id;
    char pad4[0x150];
};
struct EPoolArr_670fc0 {
    char pad0[0x10];
    int m_count;
    int m_lastIdx;
    EPoolElem_670fc0* m_data;
    void ElementDelete(int id);
};
struct EActiveList_670fc0 {
    int m_count;
    inline bool HasItems() const { return (m_count != 0) ? true : false; }
};
struct EPlayerAct_670fc0 {
    bool IsCurrentAction(int id);
};
struct ESndMgr_670fc0 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(); virtual void V54(); virtual void V58(); virtual void V5C();
    virtual void V60(); virtual void V64(); virtual void V68(); virtual void V6C();
    virtual void V70(); virtual void V74(); virtual void V78(); virtual void V7C();
    virtual void V80(); virtual void V84(); virtual void V88();
    virtual void V8C(); virtual void V90(); virtual void V94(); virtual void V98();
    virtual void SetMusicVol(float v, float fade);
    virtual void SetSfxVol(float v, float fade);
    virtual void SetVoiceVol(float v, float fade);
    virtual void SetMasterVol(float v, float fade);
};
struct EAppGoal_670fc0 {
    char pad0[0x198];
    ESndMgr_670fc0* m_snd;
    char pad19c[0x7ff4];
    EPlayerAct_670fc0* m_player;
    char pad8194[0xad0];
    EActiveList_670fc0* m_active;
};
extern EAppGoal_670fc0* g_pAppGoal_670fc0;
extern int g_actA_670fc0;
extern int g_actB_670fc0;

struct EMessageBoxManager_670fc0 {
    int pad0;
    EPoolArr_670fc0* m_pool;
    int m_curId;
    bool m_flag;
    void DeleteMessageBox(int id, int* nextPtr); // 0x00670fc0
};

void EMessageBoxManager_670fc0::DeleteMessageBox(int id, int* nextPtr) // 0x00670fc0
{
    if (!id) {
        return;
    }
    m_pool->ElementDelete(id);
    if (nextPtr) {
        m_curId = *nextPtr;
    } else if (m_pool->m_lastIdx > -1) {
        m_curId = m_pool->m_data[m_pool->m_lastIdx].m_id;
    } else {
        m_curId = 0;
    }
    if (!m_flag && m_pool->m_count == 0
        && !g_pAppGoal_670fc0->m_active->HasItems()
        && !g_pAppGoal_670fc0->m_player->IsCurrentAction(g_actA_670fc0)
        && !g_pAppGoal_670fc0->m_player->IsCurrentAction(g_actB_670fc0)) {
        g_pAppGoal_670fc0->m_snd->V88();
    }
}

// 10. 0x0066c840 (359 B) -- Issue #112
struct EPCSoundOptionsWidget {
    char pad0[0x9c];
    ESlider_664240* m_9c;
    ESlider_664240* m_a0;
    ESlider_664240* m_a4;
    ESlider_664240* m_a8;
    void OnDragged(void* ctrl); // 0x0066c840
};

void EPCSoundOptionsWidget::OnDragged(void* ctrl) // 0x0066c840
{
    if (ctrl == m_9c) {
        g_pAppGoal_670fc0->m_snd->SetMasterVol(m_9c->GetValue(), 0.0f);
    } else if (ctrl == m_a0) {
        g_pAppGoal_670fc0->m_snd->SetSfxVol(m_a0->GetValue(), 0.0f);
    } else if (ctrl == m_a4) {
        g_pAppGoal_670fc0->m_snd->SetMusicVol(m_a4->GetValue(), 0.0f);
    } else if (ctrl == m_a8) {
        g_pAppGoal_670fc0->m_snd->SetVoiceVol(m_a8->GetValue(), 0.0f);
    }
}

// 11. 0x006070b0 (423 B)
struct ETelekinesisEntity_6070b0 {
    char pad0[0x114];
    int m_114;
    ERefEntA_5d5a50* m_118;
    ERefEntA_5d5a50* m_11c;
    ERefEntA_5d5a50* m_120;
    ERefEntA_5d5a50* m_124;
    ERefEntA_5d5a50* m_128;
    ERefEntA_5d5a50* m_12c;
    ERefEntA_5d5a50* m_130;
    void BaseUpdate();
    void Release(ERefEntA_5d5a50* e, int a);
    void CleanupReferences(); // 0x006070b0
};

void ETelekinesisEntity_6070b0::CleanupReferences() // 0x006070b0
{
    BaseUpdate();
    if (m_11c && m_11c->IsDestroyed()) {
        Release(m_11c, 0);
        m_11c = 0;
    }
    if (m_12c && m_12c->IsDestroyed()) {
        m_12c = 0;
        m_114 = 0;
    }
    if (m_130 && m_130->IsDestroyed()) {
        m_130 = 0;
    }
    if (m_118 && m_118->IsDestroyed()) {
        m_118 = 0;
    }
    if (m_120 && m_120->IsDestroyed()) {
        m_120 = 0;
    }
    if (m_124 && m_124->IsDestroyed()) {
        m_124 = 0;
    }
    if (m_128 && m_128->IsDestroyed()) {
        m_128 = 0;
    }
}

// 13. 0x006381e0 (471 B) -- Issue #112
struct EScrapBookSheet {
    char pad0[0xac];
    void* m_ac;
    void* m_b0;
    void* m_b4;
    void* m_b8;
    void* m_bc;
    void* m_c0;
    void* m_c4;
    void* m_c8;
    void* m_cc;
    void* m_d0;
    void* m_d4;
    void* m_d8;
    void* m_dc;
    void* getMovieCountFromPrefix(const char* name); // 0x006381e0
};

void* EScrapBookSheet::getMovieCountFromPrefix(const char* name) // 0x006381e0
{
    if (strstr(name, "CA")) return m_ac;
    if (strstr(name, "BB")) return m_b0;
    if (strstr(name, "NI")) return m_b4;
    if (strstr(name, "SA")) return m_b8;
    if (strstr(name, "LL")) return m_bc;
    if (strstr(name, "LO")) return m_c0;
    if (strstr(name, "MM")) return m_c4;
    if (strstr(name, "TH")) return m_c8;
    if (strstr(name, "WW")) return m_cc;
    if (strstr(name, "AS")) return m_d4;
    if (strstr(name, "MC")) return m_d8;
    if (strstr(name, "MI")) return m_dc;
    if (strstr(name, "BV")) return m_d0;
    return 0;
}

// 14. 0x0051a8e0 (525 B) -- Issue #114
struct ERendVS_51a8e0 {
    void ClearVertexShader();
    void DeleteVertexShader(void* vs);
};
struct GameApp_51a8e0 {
    char pad0[0x194];
    ERendVS_51a8e0* m_rend;
    char pad198[0x1a0];
    void* m_338;
    void* m_33c;
    void* m_340;
    void* m_344;
    void* m_348;
    void* m_34c;
    void* m_350;
    void* m_354;
    void* m_358;
    void* m_35c;
    void ClearExtra();
    bool ShutdownVertexShaders(); // 0x0051a8e0
};

bool GameApp_51a8e0::ShutdownVertexShaders() // 0x0051a8e0
{
    m_rend->ClearVertexShader();
    ClearExtra();
    if (m_338) { m_rend->DeleteVertexShader(m_338); m_338 = 0; }
    if (m_33c) { m_rend->DeleteVertexShader(m_33c); m_33c = 0; }
    if (m_340) { m_rend->DeleteVertexShader(m_340); m_340 = 0; }
    if (m_344) { m_rend->DeleteVertexShader(m_344); m_344 = 0; }
    if (m_348) { m_rend->DeleteVertexShader(m_348); m_348 = 0; }
    if (m_34c) { m_rend->DeleteVertexShader(m_34c); m_34c = 0; }
    if (m_350) { m_rend->DeleteVertexShader(m_350); m_350 = 0; }
    if (m_354) { m_rend->DeleteVertexShader(m_354); m_354 = 0; }
    if (m_358) { m_rend->DeleteVertexShader(m_358); m_358 = 0; }
    if (m_35c) { m_rend->DeleteVertexShader(m_35c); m_35c = 0; }
    return true;
}

// 15. 0x00407870 (654 B)
bool _StringToPhysicsFlag(const char* name, bool* outIsBit, int* outBit, int* outMask) // 0x00407870
{
    *outBit = -1;
    *outMask = 0;
    if (0) {
    } else if (!_stricmp(name, "APPLYGRAVITY")) {
        *outMask = 8;
    } else if (!_stricmp(name, "COLLIDER")) {
        *outMask = 2;
    } else if (!_stricmp(name, "COLLIDEE")) {
        *outMask = 1;
    } else if (!_stricmp(name, "JUMPING")) {
        *outBit = 0x14;
    } else if (!_stricmp(name, "MOUNTINGBALL")) {
        *outBit = 7;
    } else if (!_stricmp(name, "RIDINGBALL")) {
        *outBit = 8;
    } else if (!_stricmp(name, "IgnoreGravity")) {
        *outBit = 0x36;
    } else if (!_stricmp(name, "CLIMBING")) {
        *outBit = 4;
    } else if (!_stricmp(name, "HANGING")) {
        *outBit = 6;
    } else if (!_stricmp(name, "DROPDOWNLEDGE")) {
        *outBit = 5;
    } else if (!_stricmp(name, "PSIFLOAT")) {
        *outBit = 0xe;
    } else if (!_stricmp(name, "MOUNTING_LEDGE")) {
        *outBit = 0xc;
    } else if (!_stricmp(name, "ONGROUND")) {
        *outBit = 0;
    } else if (!_stricmp(name, "LADDERDISMOUNTTOP")) {
        *outBit = 0x23;
    } else if (!_stricmp(name, "LADDERMOUNTTOP")) {
        *outBit = 0x22;
    } else if (!_stricmp(name, "FIREDPSIBLAST")) {
        *outBit = 0x16;
    } else if (!_stricmp(name, "KeepBase")) {
        *outBit = 0x3a;
    } else {
        return false;
    }
    *outIsBit = (*outBit != -1);
    return true;
}

// === Batch 32 (MEGA-FUNCTIONS: 981-2920 B, +7.4 KB in 4 functions!) ===

// 1. 0x0051aaf0 (2920 B) -- Issue #114 (GameApp::DestroyPixelShaders)
struct ERendPS_51aaf0 {
    void SetPixelShader(void* ps);
    void DeletePixelShader(void* ps);
};

struct GameApp_51aaf0 {
    char pad0[0x194];
    ERendPS_51aaf0* m_rend;
    char pad198[0x7e18];
    void* m_ps[59]; // 0x7fb0 .. 0x8098
    bool ShutdownPixelShaders(); // 0x0051aaf0
};

#define DEL_PS_51AAF0(idx) if (m_ps[idx]) { m_rend->DeletePixelShader(m_ps[idx]); m_ps[idx] = 0; }
bool GameApp_51aaf0::ShutdownPixelShaders() // 0x0051aaf0
{
    m_rend->SetPixelShader(0);
    DEL_PS_51AAF0(0);  DEL_PS_51AAF0(1);  DEL_PS_51AAF0(2);  DEL_PS_51AAF0(3);
    DEL_PS_51AAF0(4);  DEL_PS_51AAF0(5);  DEL_PS_51AAF0(6);  DEL_PS_51AAF0(7);
    DEL_PS_51AAF0(8);  DEL_PS_51AAF0(9);  DEL_PS_51AAF0(10); DEL_PS_51AAF0(11);
    DEL_PS_51AAF0(12); DEL_PS_51AAF0(13); DEL_PS_51AAF0(14); DEL_PS_51AAF0(15);
    DEL_PS_51AAF0(16); DEL_PS_51AAF0(17); DEL_PS_51AAF0(18); DEL_PS_51AAF0(19);
    DEL_PS_51AAF0(20); DEL_PS_51AAF0(21); DEL_PS_51AAF0(22); DEL_PS_51AAF0(23);
    DEL_PS_51AAF0(24); DEL_PS_51AAF0(25); DEL_PS_51AAF0(26); DEL_PS_51AAF0(27);
    DEL_PS_51AAF0(28); DEL_PS_51AAF0(29); DEL_PS_51AAF0(30); DEL_PS_51AAF0(31);
    DEL_PS_51AAF0(32); DEL_PS_51AAF0(33); DEL_PS_51AAF0(34); DEL_PS_51AAF0(35);
    DEL_PS_51AAF0(36); DEL_PS_51AAF0(37); DEL_PS_51AAF0(38); DEL_PS_51AAF0(39);
    DEL_PS_51AAF0(40); DEL_PS_51AAF0(41); DEL_PS_51AAF0(42); DEL_PS_51AAF0(43);
    DEL_PS_51AAF0(44); DEL_PS_51AAF0(45); DEL_PS_51AAF0(46); DEL_PS_51AAF0(47);
    DEL_PS_51AAF0(48); DEL_PS_51AAF0(49); DEL_PS_51AAF0(50); DEL_PS_51AAF0(51);
    DEL_PS_51AAF0(52); DEL_PS_51AAF0(53); DEL_PS_51AAF0(54); DEL_PS_51AAF0(55);
    DEL_PS_51AAF0(56); DEL_PS_51AAF0(57); DEL_PS_51AAF0(58);
    return true;
}
#undef DEL_PS_51AAF0

// 2. 0x00404cd0 (1803 B)
struct EBtnAlias_404cd0 {
    const char* name;
    const char* upper;
    const char* val;
    int pad0c;
    int actionId;
    bool isStr;
    char pad15[3];
};
extern EBtnAlias_404cd0 g_btnAliases_404cd0[20];
extern const char* GetActionName_404cd0(int actionId);

#define ADD_BTN_ALIAS_404CD0(a, b, aid) \
    g_btnAliases_404cd0[idx].name = (a); \
    g_btnAliases_404cd0[idx].upper = (b); \
    g_btnAliases_404cd0[idx].actionId = (aid); \
    g_btnAliases_404cd0[idx].val = GetActionName_404cd0(g_btnAliases_404cd0[idx].actionId); \
    g_btnAliases_404cd0[idx].isStr = false; \
    idx++;

void InitPCTextButtonMappings() // 0x00404cd0
{
    int idx = 0;
    ADD_BTN_ALIAS_404CD0("/AButton/", "/ABUTTON/", 4);
    ADD_BTN_ALIAS_404CD0("/BButton/", "/BBUTTON/", 7);
    ADD_BTN_ALIAS_404CD0("/XButton/", "/XBUTTON/", 5);
    ADD_BTN_ALIAS_404CD0("/YButton/", "/YBUTTON/", 6);
    ADD_BTN_ALIAS_404CD0("/DPadLeft/", "/DPADLEFT/", 0xc);
    ADD_BTN_ALIAS_404CD0("/DPadRight/", "/DPADRIGHT/", 0xd);
    ADD_BTN_ALIAS_404CD0("/LeftFlipper/", "/LEFTFLIPPER/", 8);
    ADD_BTN_ALIAS_404CD0("/RightFlipper/", "/RIGHTFLIPPER/", 9);
    ADD_BTN_ALIAS_404CD0("/BlackButton/", "/BLACKBUTTON/", 0xa);
    ADD_BTN_ALIAS_404CD0("/WhiteButton/", "/WHITEBUTTON/", 0xb);
    ADD_BTN_ALIAS_404CD0("/StartButton/", "/STARTBUTTON/", 0xf);
    ADD_BTN_ALIAS_404CD0("/JournalButton/", "/JOURNALBUTTON/", 0xf);
    ADD_BTN_ALIAS_404CD0("/BackButton/", "/BACKBUTTON/", 0xd);
    ADD_BTN_ALIAS_404CD0("/RClick/", "/RCLICK/", 0xe);
    ADD_BTN_ALIAS_404CD0("/LClick/", "/LCLICK/", 0x10);
    g_btnAliases_404cd0[idx].name = "/MovementControls/";
    g_btnAliases_404cd0[idx].upper = "/MOVEMENTCONTROLS/";
    g_btnAliases_404cd0[idx].val = "Left";
    g_btnAliases_404cd0[idx].isStr = true;
    idx++;
    g_btnAliases_404cd0[idx].name = "/LookControls/";
    g_btnAliases_404cd0[idx].upper = "/LOOKCONTROLS/";
    g_btnAliases_404cd0[idx].val = "Right";
    g_btnAliases_404cd0[idx].isStr = true;
    idx++;
    ADD_BTN_ALIAS_404CD0("/MeleeButton/", "/MELEEBUTTON/", 5);
}
#undef ADD_BTN_ALIAS_404CD0

// 3. 0x00502da0 (1685 B) -- Issue #113 / #114 (GameApp::LoadCommonSounds)
struct EFileMgr_502da0 {
    void FindFiles(void* outList, const char* dir, const char* pat, int flags);
};
extern EFileMgr_502da0* g_pFileMgr_502da0;

struct ESndLoader_502da0 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void* LoadSound(const char* name);
};

struct GameApp_502da0 {
    char pad0[0x198];
    ESndLoader_502da0* m_snd;
    char pad19c[0x8220];
    void* m_83bc; void* m_83c0; void* m_83c4; void* m_83c8;
    void* m_83cc; void* m_83d0; void* m_83d4; void* m_83d8;
    void* m_83dc; void* m_83e0; void* m_83e4; void* m_83e8;
    void* m_83ec; void* m_83f0; void* m_83f4; void* m_83f8;
    void* m_83fc; void* m_8400; void* m_8404; void* m_8408;
    void* m_840c; void* m_8410; void* m_8414; void* m_8418;
    void* m_841c; void* m_8420; void* m_8424; void* m_8428;
    void* m_842c; void* m_8430; void* m_8434; void* m_8438;
    void* m_843c; void* m_8440; void* m_8444; void* m_8448;
    void* m_844c; void* m_8450; void* m_8454; void* m_8458;
    char pad845c[0x1124];
    bool m_9580;
    char pad9581[0x847];
    int m_9dc8;
    char pad9dcc[0x14];
    int m_9de0;
    void LoadBank(const char* name, int a, int b);
    void InitSoundFiles(int unused); // 0x00502da0
};

void GameApp_502da0::InitSoundFiles(int unused) // 0x00502da0
{
    g_pFileMgr_502da0->FindFiles(&m_9dc8, ".\\WorkResource\\Sounds", "*.isb", 9);
    g_pFileMgr_502da0->FindFiles(&m_9de0, ".\\WorkResource\\Sounds", "*.icb", 9);
    if (m_9580) {
        LoadBank("common", 1, 0);
    } else {
        LoadBank(0, 1, 0);
    }
    m_83bc = m_snd->LoadSound("DoubleJumpBubble");
    m_83c0 = m_snd->LoadSound("Dirt_jump_2");
    m_83c4 = m_snd->LoadSound("TubeSlide");
    m_83c8 = m_snd->LoadSound("PsiBlastCharge");
    m_83cc = m_snd->LoadSound("PsiBlast");
    m_83d0 = m_snd->LoadSound("psi_blast_fire_fullycharged");
    m_83d4 = m_snd->LoadSound("psi_blast_collide");
    m_83d8 = m_snd->LoadSound("thought_balloon_appear");
    m_83dc = m_snd->LoadSound("thought_balloon_climb");
    m_83e0 = m_snd->LoadSound("TBBounce");
    m_83e4 = m_snd->LoadSound("TBBounce");
    m_83e8 = m_snd->LoadSound("thought_balloon_pop");
    m_83ec = m_snd->LoadSound("WorkResource\\Sounds\\FX\\inventory_loop.sgt");
    m_83f0 = m_snd->LoadSound("MenuBubbleHum");
    m_83f4 = m_snd->LoadSound("PsiBubbleHum");
    m_83f8 = m_snd->LoadSound("PsiBubbleRoll");
    m_83fc = m_snd->LoadSound("tb_chuteopen01");
    m_8400 = m_snd->LoadSound("Ledge_Grab");
    m_8404 = m_snd->LoadSound("CantileverSwing");
    m_8408 = m_snd->LoadSound("Ledge_Grab");
    m_840c = m_snd->LoadSound("LadderMount");
    m_8410 = m_snd->LoadSound("Ledge_Grab");
    m_8414 = m_snd->LoadSound("ledge_climb");
    m_8418 = m_snd->LoadSound("TightropeJump");
    m_841c = m_snd->LoadSound("TK_HoldingLoop");
    m_8420 = m_snd->LoadSound("TK_Grab");
    m_8424 = m_snd->LoadSound("TK_Throw");
    m_8428 = m_snd->LoadSound("flower_off");
    m_842c = m_snd->LoadSound("Janitor'sSacredHall");
    m_8430 = m_snd->LoadSound("Menu_Toggle_Bubble");
    m_8434 = m_snd->LoadSound("raz_melee_swipe");
    m_8444 = m_snd->LoadSound("MenuLetterToggle");
    m_8438 = m_snd->LoadSound("ZTarget_On");
    m_843c = m_snd->LoadSound("ZTarget_Off");
    m_8440 = m_snd->LoadSound("ZTarget_Switch");
    m_8448 = m_snd->LoadSound("Negative");
    m_844c = m_snd->LoadSound("JournalMapZoomIn");
    m_8450 = m_snd->LoadSound("JournalMapZoomOut");
    m_8454 = m_snd->LoadSound("JournalMapScroll");
    m_8458 = m_snd->LoadSound("Popup");
}

// 4. 0x004bc3a0 (981 B) -- Issue #111 / #112 (EInventoryMenuControlHandler ctor)
extern float g_invLim_4bc3a0;

struct EInvSlot_4bc3a0 {
    int m_00; // +0x2dc
    unsigned char m_04; // +0x2e0
    char pad05[3];
    int m_08; // +0x2e4
    char pad0c[0x64];
    int m_70; // +0x34c
};

struct EInvBase_4bc3a0 {
    EInvBase_4bc3a0(void* p);
    virtual void V0();
};

struct EBubbleControlHandler_4bc3a0 : EInvBase_4bc3a0 {
    char pad04[0x19];
    unsigned char m_1d;
    char pad1e[0x212];
    int m_230;
    char pad234[8];
    int m_23c;
    int m_240;
    char pad244[0x18];
    int m_25c;
    char pad260[8];
    int m_268;
    int m_26c;
    int m_270;
    unsigned char m_274;
    unsigned char m_275;
    unsigned char m_276;
    char pad277;
    int m_278;
    int pad27c;
    int m_280;
    int m_284;
    int m_288;
    int pad28c;
    unsigned char m_290;
    char pad291[3];
    float m_294;
    float m_298;
    int pad29c;
    int m_2a0;
    int m_2a4;
    int m_2a8;
    int m_2ac;
    int pad2b0;
    int m_2b4;
    int m_2b8;
    int m_2bc;
    int m_2c0;
    int m_2c4;
    int m_2c8;
    int m_2cc;
    int m_2d0;
    int m_2d4;
    int pad2d8;
    EInvSlot_4bc3a0 m_slots[3]; // 0x2dc, 0x350, 0x3c4 (0x74 each -> ends at 0x438)
    char pad438[0x15c];
    float m_594;
    unsigned char m_598;
    char pad599[7];
    int m_5a0;
    int m_5a4;
    void InitIcons();
    EBubbleControlHandler_4bc3a0(void* p); // 0x004bc3a0
};

EBubbleControlHandler_4bc3a0::EBubbleControlHandler_4bc3a0(void* p) // 0x004bc3a0
    : EInvBase_4bc3a0(p)
{
    m_230 = 0;
    m_23c = 0;
    m_240 = 0;
    m_25c = 0;
    m_268 = 0;
    m_26c = -1;
    m_270 = 0;
    m_274 = 0;
    m_275 = 1;
    m_276 = 0;
    m_278 = -1;
    m_280 = 3;
    m_284 = -1;
    m_288 = -1;
    m_290 = 0;
    m_294 = g_invLim_4bc3a0;
    m_298 = -g_invLim_4bc3a0;
    m_594 = 1.0f;
    m_598 = 0;
    m_5a0 = 0;
    m_5a4 = 0;
    m_1d = 1;
    for (unsigned int i = 0; i < 3; i++) {
        m_slots[i].m_04 = 0;
        m_slots[i].m_08 = -1;
        m_slots[i].m_00 = -1;
        m_slots[i].m_70 = 0;
    }
    m_slots[0].m_00 = 2;
    m_slots[1].m_00 = 5;
    m_slots[2].m_00 = 7;
    m_slots[1].m_08 = 0;
    m_slots[1].m_04 = 0;
    m_slots[0].m_08 = 1;
    m_slots[0].m_04 = 0;
    m_slots[2].m_08 = -1;
    m_slots[2].m_04 = 0;
    m_2a0 = g_pAppRes_63a010->m_res->LoadTexture("Textures/icons/LtriggerArrow_PC_01.tga", 1, 0);
    m_2a4 = g_pAppRes_63a010->m_res->LoadTexture("Textures/icons/RtriggerArrow_PC_01.tga", 1, 0);
    m_2a8 = g_pAppRes_63a010->m_res->LoadTexture("Workresource\\Textures\\icons\\ui_icons\\UI_Dpad_LEFT.tga", 1, 0);
    m_2ac = g_pAppRes_63a010->m_res->LoadTexture("Workresource\\Textures\\icons\\ui_icons\\UI_Dpad_RIGHT.tga", 1, 0);
    m_2b4 = g_pAppRes_63a010->m_res->LoadTexture("Textures/icons/Bubble/EmptySlot.tga", 1, 0);
    m_2bc = g_pAppRes_63a010->m_res->LoadTexture("Textures/icons/Bubble/Bracket.tga", 1, 0);
    m_2c0 = g_pAppRes_63a010->m_res->LoadTexture("Textures/bubble.tga", 1, 0);
    m_2c4 = g_pAppRes_63a010->m_res->LoadTexture("textures/fxtextures/fog shapes/fog_shapes_bubble_01.atx", 1, 0);
    m_2c8 = g_pAppRes_63a010->m_res->LoadTexture("Textures/icons/Bubble/BackpackInv.tga", 1, 0);
    m_2b8 = g_pAppRes_63a010->m_res->LoadTexture("Textures/icons/Bubble/BackpackInv_EmptySlot.tga", 1, 0);
    m_2cc = g_pAppRes_63a010->m_res->LoadTexture("Textures/icons/Bubble/Clairvoyanceable_Eye.tga", 1, 0);
    m_2d0 = g_pAppRes_63a010->m_res->LoadTexture("Textures/icons/Bubble/Clairvoyanceable_Burst.tga", 1, 0);
    m_2d4 = g_pAppRes_63a010->m_res->LoadTexture("Textures/icons/InventoryArrow.tga", 1, 0);
    InitIcons();
}

// 5 & 6. 0x00658ff0 (278 B) & 0x00659110 (251 B) -- Issue #112
struct EProfMgrSimple_658ff0 {
    char pad0[0x46b0];
    bool m_46b0;
};

struct ESndPlay_658ff0 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void* LoadSound(const char* name);
    virtual void V24(); virtual void V28();
    virtual void Play(void* snd, int a, int b);
    virtual void V30();
    virtual bool IsPlaying(void* snd);
};

struct EPopupMgr_658ff0 {
    int Show(const char* txt, int a, int b, int c);
    void Hide(int id);
};

struct EAppUI_658ff0 {
    char pad0[0x14c];
    float m_dt;
    char pad150[0x48];
    ESndPlay_658ff0* m_snd;
    char pad19c[0x82a8];
    void* m_8444;
    char pad8448[0x490];
    EPopupMgr_658ff0* m_popup;
    char pad88dc[0x3a4];
    EProfMgrSimple_658ff0* m_prof;
    const char* GetText(const char* key);
};
extern EAppUI_658ff0* g_pAppUI_658ff0;

struct EMenuChild_658ff0 {
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10();
    virtual void OnDown();
    virtual void OnUp();
    virtual void V1C(); virtual void V20(); virtual void V24(); virtual void V28();
    virtual void V2C(); virtual void V30();
    virtual void Close();
};

struct EMainPage_658ff0 {
    char pad0[0xe4];
    int m_e4;
    char pade8[8];
    int m_f0;
    char padf4[0xc];
    EMenuChild_658ff0* m_100;
    char pad104[0x4c];
    EMenuChild_658ff0* m_150;
    void IncrementTabSelectionColumn(); // 0x00658ff0
    void DecrementTabSelectionColumn();   // 0x00659110
};

void EMainPage_658ff0::IncrementTabSelectionColumn() // 0x00658ff0
{
    if (m_100 == (EMenuChild_658ff0*)this) {
        bool flag = g_pAppUI_658ff0->m_prof->m_46b0;
        if (!flag) {
            if (m_f0 < 2) {
                m_f0 = m_e4;
                g_pAppUI_658ff0->m_snd->Play(g_pAppUI_658ff0->m_8444, 0, 0);
            }
        } else if (m_f0 < m_e4) {
            m_f0++;
            g_pAppUI_658ff0->m_snd->Play(g_pAppUI_658ff0->m_8444, 0, 0);
        }
    } else if (m_100 == m_150) {
        m_100->OnDown();
    }
}

void EMainPage_658ff0::DecrementTabSelectionColumn() // 0x00659110
{
    if (m_100 == (EMenuChild_658ff0*)this) {
        bool flag = g_pAppUI_658ff0->m_prof->m_46b0;
        if (!flag) {
            m_f0 = 0;
            g_pAppUI_658ff0->m_snd->Play(g_pAppUI_658ff0->m_8444, 0, 0);
        } else if (m_f0 > 0) {
            g_pAppUI_658ff0->m_snd->Play(g_pAppUI_658ff0->m_8444, 0, 0);
            m_f0--;
        }
    } else if (m_100 == m_150) {
        m_100->OnUp();
    }
}

// 7. 0x00671ce0 (311 B) -- Issue #112
extern float g_badgeFade_671ce0;
extern float g_badgeHold_671ce0;

struct EResListNode_671ce0 {
    int pad0;
    int pad4;
    void* m_val;
};
struct EResList_671ce0 {
    EResListNode_671ce0* GetFromBack(int idx);
};
struct EAppBadge_671ce0 {
    char pad0[0x19c];
    EResMgr_63a010* m_res;
    char pad1a0[0x6c];
    EResList_671ce0 m_list;
    char pad20d[0x819f];
    int m_83ac;
    const char* GetText(const char* key);
};
extern EAppBadge_671ce0* g_pAppBadge_671ce0;

struct EVec2_671ce0 { int x, y; };

struct ERankupCheering_671ce0 {
    int m_00;
    int m_04;
    float m_08;
    EVec2_671ce0 m_0c;
    char m_text[0xfe];
    char m_112;
    char pad113;
    EVec2_671ce0 m_114;
    void* m_11c;
    char pad120[0x18];
    void* m_138;
    int pad13c;
    int m_140;
    float m_144;
    float m_148;
    float m_14c;
    int pad150;
    float m_154;
    float m_158;
    void SetCheerToBling(); // 0x00671ce0
};

void ERankupCheering_671ce0::SetCheerToBling() // 0x00671ce0
{
    m_00 = 2;
    m_140 = g_pAppBadge_671ce0->m_res->LoadTexture("WorkResource/Textures/UI/Sayline Heads/Ford_BadgeHintIcon.tga", 1, 0);
    m_138 = g_pAppBadge_671ce0->m_res->GetTexture(m_140, 0);
    strncpy(m_text, g_pAppBadge_671ce0->GetText("/GLZF027TO/"), 0xff);
    m_112 = 0;
    m_144 = 0.0f;
    m_148 = 0.0f;
    m_158 = 0.0f;
    m_154 = 100.0f;
    m_04 = 3;
    m_08 = g_badgeFade_671ce0 + g_badgeHold_671ce0 + g_badgeFade_671ce0;
    m_0c = m_114;
    EResListNode_671ce0* node = g_pAppBadge_671ce0->m_list.GetFromBack(g_pAppBadge_671ce0->m_83ac - 1);
    m_11c = node->m_val;
    m_14c = 0.0f;
}

// === Batch 33 (18 functions, 45-394 B, crosses 32.00% code bytes!) ===
#include <stdarg.h>
#include <stdio.h>

// 1. 0x00506710 (394 B) -- Issue #114 (GameApp::UpdateMenus)
struct EAppSubA_506710 {
    char pad0[0x230];
    bool m_230;
    char pad231[7];
    bool m_238;
    void On238();
    void On230();
};
struct EAppSubB_506710 {
    char pad0[0x230];
    bool m_230;
    bool m_231;
    void On231();
    void On230();
};
struct EAppSubC_506710 {
    bool m_00;
    void On20a();
    void On00();
};
struct EAppSubD_506710 {
    void On207();
    void On204();
};
struct GameApp_506710 {
    char pad0[0x204];
    bool m_204;
    bool m_205;
    bool m_206;
    bool m_207;
    char pad208[2];
    bool m_20a;
    char pad20b[0x86c1];
    EAppSubB_506710* m_88cc;
    int pad88d0;
    EAppSubA_506710* m_88d4;
    char pad88d8[0x84];
    EAppSubC_506710* m_895c;
    char pad8960[0x304];
    EAppSubD_506710* m_8c64;
    bool HasActiveType(int t);
    void ui_assetSwap(); // 0x00506710
};

void GameApp_506710::ui_assetSwap() // 0x00506710
{
    if (m_207) {
        m_8c64->On207();
    }
    if (m_88d4->m_238) {
        m_88d4->On238();
    }
    if (m_88cc->m_231) {
        m_88cc->On231();
    }
    if (m_20a) {
        m_895c->On20a();
    }
    if (m_205) {
        g_pAppGoal_670fc0->m_snd->V88();
    }
    if (m_204) {
        m_8c64->On204();
    }
    if (HasActiveType(0x11)) {
        if (m_88d4->m_230) {
            m_88d4->On230();
        }
    } else if (HasActiveType(0x13)) {
        if (m_88cc->m_230) {
            m_88cc->On230();
        }
    }
    if (m_895c->m_00) {
        m_895c->On00();
    }
    m_204 = false;
    m_206 = false;
    m_207 = false;
    m_205 = false;
    m_20a = false;
}

// 2. 0x00453c80 (380 B)
struct EAppRendMode_453c80 {
    char pad0[0x228];
    int m_mode;
    int m_22c;
    char pad230[0x8dbc];
    int m_8fec;
    inline bool IsZero8fec() const { return m_8fec == 0; }
};
extern EAppRendMode_453c80* g_pAppRM_453c80;

struct EMeshEnt_453c80 {
    int pad0;
    unsigned int m_flags;
    inline bool HasFlag(unsigned int mask) const { return (m_flags & mask) != 0; }
    float GetVisibleInvisibility();
    float GetSolidColorIntensity();
};

struct EMeshFrag_453c80 {
    char pad0[0x18];
    EMeshEnt_453c80* m_ent;
    char pad1c[0x54];
    unsigned int m_70;
    inline bool HasFlag70() const { return (m_70 & 0x10) != 0; }
    void DrawInvisA();
    void DrawInvisB();
    void DrawFlag28();
    void DrawFlag30();
    void DrawSolid();
    bool renderInlineEntityEffect(); // 0x00453c80
};

bool EMeshFrag_453c80::renderInlineEntityEffect() // 0x00453c80
{
    if (HasFlag70() && g_pAppRM_453c80->m_mode == 0 && g_pAppRM_453c80->m_22c == -1) {
        if (m_ent->GetVisibleInvisibility() != 0.0) {
            DrawInvisA();
        } else {
            DrawInvisB();
        }
        return true;
    }
    if (m_ent->HasFlag(0x10000000)) {
        DrawFlag28();
        return true;
    }
    if (m_ent->HasFlag(0x40000000) && g_pAppRM_453c80->m_mode != 6 && !g_pAppRM_453c80->IsZero8fec()) {
        DrawFlag30();
        return true;
    }
    if (m_ent->HasFlag(0x20000000)) {
        return true;
    }
    if (m_ent->GetSolidColorIntensity() != 0.0 && g_pAppRM_453c80->m_mode == 0 && g_pAppRM_453c80->m_22c == -1) {
        DrawSolid();
        return true;
    }
    if (m_ent->HasFlag(0x400) && g_pAppRM_453c80->m_mode != 4) {
        return true;
    }
    return false;
}

// 3. 0x006a7090 (45 B)
char* FormatStr_6a7090(char* buf, const char* fmt, ...) // 0x006a7090
{
    va_list args;
    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
    return buf;
}

// 8. 0x006122a0 (53 B)
struct EVec2F_6122a0 {
    float x, y;
    inline EVec2F_6122a0(float a, float b) { x = a; y = b; }
};

EVec2F_6122a0 MulVec2_6122a0(const EVec2F_6122a0& v, float s) // 0x006122a0
{
    float nx = v.x * s;
    float ny = v.y * s;
    return EVec2F_6122a0(nx, ny);
}

// 10. 0x005cd9f0 (59 B)
extern void (*g_fnNoExt_5cd9f0)(char*);

void RemoveExtCall_5cd9f0(char* s) // 0x005cd9f0
{
    char* dot = strrchr(s, '.');
    if (!dot) {
        return;
    }
    *dot = 0;
    g_fnNoExt_5cd9f0(s);
    *dot = '.';
}

// 13. 0x004c3760 (68 B)
struct ECtxList_4c3760 {
    void Clear();
    ~ECtxList_4c3760();
};
struct ECtxHolder_4c3760 {
    ECtxList_4c3760 m_list;
    virtual ~ECtxHolder_4c3760() { m_list.Clear(); }
};
static void ForceEmit_4c3760(ECtxHolder_4c3760* p) { delete p; }

// 14. 0x00489f10 (79 B)
struct ERefArr_489f10 {
    int* m_data;
    int pad8;
    unsigned int m_cap;
    virtual ~ERefArr_489f10() {
        if (m_cap > 1) {
            delete m_data;
        }
    }
};
static void ForceEmit_489f10(ERefArr_489f10* p) { delete p; }

// 15. 0x00402810 (80 B)
extern void InitActionNames_402810();
extern void InitKeyTables_402810();
extern void InitBtnAliases_402810();
extern void ClearMouseInput_402810(int a);
extern void* (__stdcall *g_GetModuleHandle_402810)(const char*);
extern int __stdcall DirectInput8Create_402810(void* hinst, int ver, void* riid, void** out, void* unk);
extern char g_iidDI8_402810[16];
extern void* g_pDI8_402810;

int InitDirectInput_402810() // 0x00402810
{
    InitActionNames_402810();
    InitKeyTables_402810();
    InitBtnAliases_402810();
    int hr = DirectInput8Create_402810(g_GetModuleHandle_402810(0), 0x800, g_iidDI8_402810, &g_pDI8_402810, 0);
    if (hr < 0) {
        return hr;
    }
    ClearMouseInput_402810(0);
    return 0;
}

// 18. 0x00431ea0 (94 B)
struct EVec3_431ea0 { float x, y, z; };
struct ELineCollision_431ea0 {
    char pad0[0xd4];
    unsigned int m_d4;
    int pad_d8;
    EVec3_431ea0* m_dc;
    void Rebuild();
    EVec3_431ea0 GetTCBTangent(int idx, bool high); // 0x00431ea0
};

EVec3_431ea0 ELineCollision_431ea0::GetTCBTangent(int idx, bool high) // 0x00431ea0
{
    if (((m_d4 >> 5) & 0x7ffffff) == 0) {
        Rebuild();
    }
    return m_dc[idx * 2 + (high ? 0 : 1)];
}

// === Batch 34 (16 frame=0/4 functions, 110-176 B, +2.3 KB) ===

// 1. 0x004f3f90 (130 B)
struct ESub88cc_4f3f90 {
    char pad0[0x23c];
    float m_23c;
    float m_240;
};
struct EApp_4f3f90 {
    char pad0[0x198];
    ESndPlay_658ff0* m_snd;
    char pad19c[0x82a8];
    void* m_8444;
    char pad8448[0x484];
    ESub88cc_4f3f90* m_88cc;
};
extern EApp_4f3f90* g_pApp_4f3f90;

bool TriggerScrollSnd_4f3f90() // 0x004f3f90
{
    if (g_pApp_4f3f90->m_88cc->m_23c <= 0.0) {
        g_pApp_4f3f90->m_88cc->m_23c = 600.0f;
        g_pApp_4f3f90->m_snd->Play(g_pApp_4f3f90->m_8444, 0, 0);
        g_pApp_4f3f90->m_88cc->m_240 = 0.0f;
    }
    return true;
}

// 2. 0x004d3670 (139 B)
extern bool g_hudInit_4d3670;
extern float g_hudBufA_4d3670[60];
extern float g_hudBufB_4d3670[60];
extern float g_hudBaseA_4d3670;
extern float g_hudBaseB_4d3670;
extern int g_hudCnt_4d3670;
extern void InitHudExtra_4d3670();

void ResetHudState_4d3670() // 0x004d3670
{
    g_hudInit_4d3670 = true;
    memset(g_hudBufA_4d3670, 0, 0xf0);
    memset(g_hudBufB_4d3670, 0, 0xf0);
    g_hudBufA_4d3670[7] = (float)(g_hudBaseA_4d3670 + 120.0);
    g_hudBufA_4d3670[8] = (float)(g_hudBaseA_4d3670 + 120.0);
    g_hudBufB_4d3670[7] = (float)(g_hudBaseB_4d3670 + 8.0);
    g_hudBufB_4d3670[8] = (float)(g_hudBaseB_4d3670 + 8.0);
    InitHudExtra_4d3670();
    g_hudCnt_4d3670 = 0;
}

// 4. 0x005f1b50 (110 B)
struct EParent_5f1b50 {
    void RemoveChild(void* c);
};
struct EPlayerEntity_5f1b50 {
    char pad0[0x30];
    void* m_30;
    char pad34[0x30];
    unsigned int m_pad : 3;
    unsigned int m_bit3 : 1;
    char pad68[0x40];
    EParent_5f1b50* m_a8;
    char padac[0xda];
    unsigned char m_186;
    void PreDetach();
    void OnUnloadLevel(); // 0x005f1b50
};

void EPlayerEntity_5f1b50::OnUnloadLevel() // 0x005f1b50
{
    PreDetach();
    if (m_bit3) {
        m_bit3 = 0;
        if (m_a8 && m_30) {
            m_a8->RemoveChild(m_30);
            m_30 = 0;
        }
    }
    m_186 = 1;
}

// 5. 0x00413ee0 (115 B)
struct EDbgPrint_413ee0 {
    virtual void Print(const char* fmt, ...);
    virtual void V04();
    virtual void Flush(int a);
};
extern int g_collVerts_413ee0;
extern int g_collPolys_413ee0;
extern int g_collNodes_413ee0;
extern int g_collLeaves_413ee0;
extern int g_collPrims_413ee0;

void PrintCollisionStats_413ee0(EDbgPrint_413ee0* out) // 0x00413ee0
{
    out->Print("Collision Verts/Polys = %d/%d", g_collVerts_413ee0, g_collPolys_413ee0);
    out->Print("Collision Node/Leaf = %d/%d", g_collNodes_413ee0, g_collLeaves_413ee0);
    out->Print("Collision Primitives = %d", g_collPrims_413ee0);
    out->Flush(1);
}

// 6. 0x00490840 (116 B)
struct EBaseCopy_490840 {
    int m_04;
    int m_08;
    inline EBaseCopy_490840() { m_04 = 0; m_08 = 0; }
    virtual void V0();
};
struct EBlendShape_490840 : EBaseCopy_490840 {
    int pad0c;
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
    int m_20;
    void CopyFrom(const void* src);
    EBlendShape_490840(const void* src); // 0x00490840
};

EBlendShape_490840::EBlendShape_490840(const void* src) // 0x00490840
{
    m_10 = 0;
    m_14 = 0;
    m_18 = 0;
    m_1c = 0;
    m_20 = 0;
    CopyFrom(src);
}

// 7. 0x00642420 (116 B) -- Issue #112
struct EScavengerHuntPage {
    char pad0[0xf0];
    int m_f0;
    void DecrementMenuSelectionRow(); // 0x00642420
};

void EScavengerHuntPage::DecrementMenuSelectionRow() // 0x00642420
{
    if (m_f0 - 8 < 0) {
        m_f0 += 8;
    } else {
        m_f0 -= 8;
    }
    g_pAppUI_658ff0->m_snd->Play(g_pAppUI_658ff0->m_8444, 0, 0);
}

// 10. 0x0064dfc0 (149 B) -- Issue #112
struct EVec3Z_64dfc0 {
    float x, y, z;
};
struct EAnimRec_64dfc0 {
    int m_00;
    int m_04;
    int m_08;
    int m_0c;
    EVec3Z_64dfc0 m_10;
    EVec3Z_64dfc0 m_1c;
    EVec3Z_64dfc0 m_28;
    char pad34[0xc];
    EVec3Z_64dfc0 m_40;
};
extern char g_animBuf_64dfc0[0x2c];
extern float g_animTime_64dfc0;

struct EMenuControlHandler {
    void clearUneedeedControls(EAnimRec_64dfc0* r, bool full); // 0x0064dfc0
};

void EMenuControlHandler::clearUneedeedControls(EAnimRec_64dfc0* r, bool full) // 0x0064dfc0
{
    memset(&r->m_1c, 0, sizeof(EVec3Z_64dfc0));
    memset(&r->m_10, 0, sizeof(EVec3Z_64dfc0));
    memset(&r->m_28, 0, sizeof(EVec3Z_64dfc0));
    memset(&r->m_40, 0, sizeof(EVec3Z_64dfc0));
    memset(g_animBuf_64dfc0, 0, 0x2c);
    r->m_04 = 0;
    r->m_08 = 0;
    if (full) {
        r->m_00 = 0;
        r->m_0c = 0;
        g_animTime_64dfc0 = 0.0f;
    }
}

// 11. 0x0061c960 (154 B) -- Issue #112
struct EMenuObj_61c960 {
    virtual void V00();
    virtual void V04();
    virtual void Reset();
};
struct EMenuSub_61c960 {
    void ResetA();
    void ResetB();
    void ResetC();
};
struct EAppFlag_61c960 {
    char pad0[0xd6];
    bool m_d6;
};
extern EAppFlag_61c960* g_pAppFlag_61c960;

struct EUserInterfaceManager_61c960 {
    char pad0[8];
    EMenuObj_61c960* m_08;
    EMenuObj_61c960* m_0c;
    EMenuObj_61c960* m_10;
    int pad14;
    EMenuSub_61c960* m_18;
    char pad1c[8];
    EMenuSub_61c960* m_24;
    EMenuSub_61c960* m_28;
    char pad2c[0x98];
    bool m_c4;
    char padc5[0x263];
    bool m_328;
    void UnloadLevel(); // 0x0061c960
};

void EUserInterfaceManager_61c960::UnloadLevel() // 0x0061c960
{
    m_10->Reset();
    m_08->Reset();
    m_0c->Reset();
    m_10->Reset();
    m_18->ResetA();
    m_24->ResetB();
    m_28->ResetC();
    m_328 = false;
    m_c4 = false;
    g_pAppFlag_61c960->m_d6 = false;
}

// 12. 0x005d5b50 (155 B)
char* getnextline(char** pp) // 0x005d5b50
{
    while (**pp == ' ' || **pp == '\n' || **pp == '\r') {
        (*pp)++;
    }
    char* start = *pp;
    while (**pp != '\n' && **pp != '\0' && **pp != '\r') {
        (*pp)++;
    }
    if (*pp) {
        **pp = '\0';
        (*pp)++;
    }
    return start;
}

// 13. 0x004fb2d0 (165 B) -- Issue #114 (GameApp::ClearFrameManagers)
struct EMgrClr_4fb2d0 {
    void Clear0(); void Clear1(); void Clear2(); void Clear3();
    void Clear4(); void Clear5(); void Clear6(); void Clear7();
    void Clear8(); void Clear9(); void Clear10();
};
struct GameApp_4fb2d0 {
    char pad0[0x1a0];
    EMgrClr_4fb2d0* m_1a0;
    EMgrClr_4fb2d0* m_1a4;
    EMgrClr_4fb2d0* m_1a8;
    int pad1ac;
    EMgrClr_4fb2d0* m_1b0;
    EMgrClr_4fb2d0* m_1b4;
    int pad1b8;
    EMgrClr_4fb2d0* m_1bc;
    int pad1c0;
    EMgrClr_4fb2d0* m_1c4;
    EMgrClr_4fb2d0* m_1c8;
    int pad1cc;
    EMgrClr_4fb2d0* m_1d0;
    EMgrClr_4fb2d0* m_1d4;
    EMgrClr_4fb2d0* m_1d8;
    void ResetFrame(); // 0x004fb2d0
};

void GameApp_4fb2d0::ResetFrame() // 0x004fb2d0
{
    m_1b0->Clear0();
    m_1b4->Clear1();
    m_1a4->Clear2();
    m_1a8->Clear3();
    m_1bc->Clear4();
    m_1a0->Clear5();
    m_1d0->Clear6();
    m_1d4->Clear7();
    m_1d8->Clear8();
    m_1c4->Clear9();
    m_1c8->Clear10();
}

// 14. 0x00642000 (165 B) -- Issue #112
struct EQuickPage_642000 {
    char pad0[0xe4];
    int m_e4;
    char pade8[8];
    int m_f0;
    char padf4[0x4c];
    int m_140;
    char pad144[0x14];
    int m_158;
    void IncrementMenuSelectionRow(); // 0x00642000
};

void EQuickPage_642000::IncrementMenuSelectionRow() // 0x00642000
{
    if (!m_158) {
        return;
    }
    if (m_f0 < m_e4 - 1) {
        m_f0++;
        g_pAppUI_658ff0->m_snd->Play(g_pAppUI_658ff0->m_8444, 0, 0);
    }
    if (m_f0 - m_140 >= 10) {
        m_140++;
    }
}

// 15. 0x0069c9c0 (165 B)
struct EVec3Ctor_69c9c0 {
    float x, y, z;
    inline EVec3Ctor_69c9c0() { z = 0.0f; y = 0.0f; x = 0.0f; }
};
extern EVec3Ctor_69c9c0 g_defVec_69c9c0;

struct EOctree_69c9c0 {
    EVec3Ctor_69c9c0 m_pos;
    float m_0c;
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
    int m_20;
    int m_24;
    int m_28;
    int m_2c;
    int m_30;
    EOctree_69c9c0(int a); // 0x0069c9c0
};

EOctree_69c9c0::EOctree_69c9c0(int a) // 0x0069c9c0
{
    m_pos = g_defVec_69c9c0;
    m_0c = 0.0f;
    m_10 = a;
    m_14 = 0;
    m_18 = 0;
    m_1c = 0;
    m_20 = 0;
    m_24 = 0;
    m_28 = 0;
    m_2c = 0;
    m_30 = 0;
}

// 16. 0x0052e520 (176 B)
struct EPopupArr_52e520 {
    char pad0[0x10];
    int m_count;
};
struct EPopupMgr_52e520 {
    int pad0;
    EPopupArr_52e520* m_arr;
    inline bool HasPopups() const { return m_arr->m_count > 0; }
    void Update();
    void Hide(int id);
};
struct EAppPop_52e520 {
    char pad0[0x88d8];
    EPopupMgr_52e520* m_popup;
};
extern EAppPop_52e520* g_pAppPop_52e520;

struct ELoadingScreen_52e520 {
    char pad0[0xd4];
    float m_d4;
    int m_d8;
    void updateMessageBoxes(float dt); // 0x0052e520
};

void ELoadingScreen_52e520::updateMessageBoxes(float dt) // 0x0052e520
{
    m_d4 -= dt;
    if (m_d4 < 0.0) {
        m_d4 = 0.0f;
    }
    if (g_pAppPop_52e520->m_popup->HasPopups()) {
        g_pAppPop_52e520->m_popup->Update();
        if (m_d4 == 0.0) {
            g_pAppPop_52e520->m_popup->Hide(m_d8);
            m_d8 = 0;
        }
    }
}

// === Batch 35 (17 functions, 94-194 B, +2.3 KB) ===

// 1. 0x0060f590 (178 B)
struct EMat3_60f590 {
    float m[9];
};
struct EMat4_60f590 {
    float m[16];
    EMat4_60f590(const EMat3_60f590& src); // 0x0060f590
};

EMat4_60f590::EMat4_60f590(const EMat3_60f590& src) // 0x0060f590
{
    m[0] = src.m[0]; m[1] = src.m[1]; m[2] = src.m[2]; m[3] = 0.0f;
    m[4] = src.m[3]; m[5] = src.m[4]; m[6] = src.m[5]; m[7] = 0.0f;
    m[8] = src.m[6]; m[9] = src.m[7]; m[10] = src.m[8]; m[11] = 0.0f;
    m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f; m[15] = 1.0f;
}

// 3. 0x005e7c80 (194 B)
struct EVec3_5e7c80 { float x, y, z; };
struct EMat4_5e7c80 {
    int d[16];
    void SetAxes(const EVec3_5e7c80& a, const EVec3_5e7c80& b, const EVec3_5e7c80& c);
};
struct EJointSlot_5e7c80 {
    EVec3_5e7c80 m_00; // +0x30
    EVec3_5e7c80 m_0c; // +0x3c
    char pad18[0x18];
    EMat4_5e7c80 m_30; // +0x60
    EVec3_5e7c80 m_70; // +0xa0
    EVec3_5e7c80 m_7c; // +0xac
    EVec3_5e7c80 m_88; // +0xb8
    char pad94[0xc];   // total 0xa0
};
struct EJoint_5e7c80 {
    char pad0[0x30];
    EJointSlot_5e7c80 m_slots[4];
    void GetTransform(int idx, EVec3_5e7c80* outA, EVec3_5e7c80* outB, EMat4_5e7c80* outM); // 0x005e7c80
};

void EJoint_5e7c80::GetTransform(int idx, EVec3_5e7c80* outA, EVec3_5e7c80* outB, EMat4_5e7c80* outM) // 0x005e7c80
{
    m_slots[idx].m_30.SetAxes(m_slots[idx].m_70, m_slots[idx].m_7c, m_slots[idx].m_88);
    *outA = m_slots[idx].m_00;
    *outB = m_slots[idx].m_0c;
    *outM = m_slots[idx].m_30;
}

// 4. 0x00639b90 (176 B) -- Issue #112
struct EScrapBookSheet_639b90 {
    int pad0;
    int m_04;
    int m_08;
    char pad0c[0x88];
    int m_94;
    char pad98[0x10];
    float m_a8;
    void DecrementMenuSelectionRow(); // 0x00639b90
};

void EScrapBookSheet_639b90::DecrementMenuSelectionRow() // 0x00639b90
{
    m_a8 = 300.0f;
    if (!m_08) {
        return;
    }
    if (!m_04) {
        return;
    }
    m_04--;
    if (m_04 - m_94 < 0) {
        m_94--;
    }
    if (m_94 < 0) {
        m_94 = 0;
    }
    g_pAppUI_658ff0->m_snd->Play(g_pAppUI_658ff0->m_8444, 0, 0);
}

// 5. 0x00655480 (177 B) -- Issue #112
struct EColorFade_655480 {
    float r, g, b, a;
    void SubClamp(float dt); // 0x00655480
};

void EColorFade_655480::SubClamp(float dt) // 0x00655480
{
    a -= dt;
    r -= dt;
    g -= dt;
    b -= dt;
    if (r <= 0.0) r = 0.0f;
    if (g <= 0.0) g = 0.0f;
    if (b <= 0.0) b = 0.0f;
    if (a <= 0.0) a = 0.0f;
}

// 6. 0x006271c0 (131 B) -- Issue #112
struct EMenuListSet_6271c0 {
    int GetItemCount(int cat);
};
struct EInGameDebugPage_6271c0 {
    char pad0[0xf0];
    int m_f0;
    char padf4[0xc];
    void* m_100;
    char pad104[0x2c];
    EMenuListSet_6271c0* m_130;
    int m_134;
    void IncrementMenuSelectionRow();   // 0x006271c0
    void IncrementMenuSelectionColumn();   // 0x006272c0
    void StepDown();
};

void EInGameDebugPage_6271c0::IncrementMenuSelectionRow() // 0x006271c0
{
    if (m_100 == this) {
        if (m_f0 < m_130->GetItemCount(m_134) - 1) {
            m_f0++;
            g_pAppUI_658ff0->m_snd->Play(g_pAppUI_658ff0->m_8444, 0, 0);
        }
    }
}

// 14. 0x006272c0 (116 B) -- Issue #112
void EInGameDebugPage_6271c0::IncrementMenuSelectionColumn() // 0x006272c0
{
    int cnt = m_130->GetItemCount(m_134);
    if (cnt < 10) {
        StepDown();
    } else if (m_f0 != 0 && m_f0 + 10 < cnt) {
        m_f0 += 10;
    } else {
        StepDown();
    }
}

// 7. 0x00674cf0 (134 B) -- Issue #112
struct ELoadGamePage {
    char pad4[0xf7];
    unsigned char m_fb;
    char padfc[0x20];
    float m_11c;
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38();
    virtual void OnClose();
    ELoadGamePage* GoBack(); // 0x00674cf0
};

ELoadGamePage* ELoadGamePage::GoBack() // 0x00674cf0
{
    if (m_fb == 1) {
        OnClose();
        m_11c = 0.0f;
        m_fb = 0;
    }
    g_pAppUI_658ff0->m_snd->Play(g_pAppUI_658ff0->m_snd->LoadSound("JournalDown"), 0, 0);
    return this;
}

// 8. 0x0045c310 (94 B)
struct EAnimCell_45c310 {
    char pad0[0x1c];
    unsigned int m_1c;
    char pad20[0x60]; // total 0x80
    bool Call(int b, int c);
};
struct ENavMesh_45c310 {
    char pad0[0x4c];
    unsigned int m_4c;
    int pad50;
    EAnimCell_45c310* m_54;
    bool GetCollisionPoly(int a, int b, int c); // 0x0045c310
};

bool ENavMesh_45c310::GetCollisionPoly(int a, int b, int c) // 0x0045c310
{
    if (a >= (int)((m_4c >> 5) & 0x7ffffff)) {
        return false;
    }
    EAnimCell_45c310* cell = &m_54[a];
    if (b >= (int)((cell->m_1c >> 5) & 0x7ffffff)) {
        return false;
    }
    return cell->Call(b, c);
}

// 9. 0x004531b0 (99 B)
struct EMeshEnt_4531b0 {
    int pad0;
    unsigned int m_flags;
    char pad8[0x2c];
    void* m_34;
    inline bool HasFlag21() const { return (m_flags & 0x200000) != 0; }
};
struct EAppDom_4531b0 {
    char pad0[0x81b0];
    void* m_81b0;
};
extern EAppDom_4531b0* g_pAppDom_4531b0;

struct EMeshFrag_4531b0 {
    char pad0[0x18];
    EMeshEnt_4531b0* m_ent;
    EMeshEnt_4531b0* getLightRigTarget(); // 0x004531b0
};

EMeshEnt_4531b0* EMeshFrag_4531b0::getLightRigTarget() // 0x004531b0
{
    if (!m_ent) {
        return 0;
    }
    if (m_ent->HasFlag21()) {
        return m_ent;
    }
    void* dom = m_ent->m_34;
    if (dom == g_pAppDom_4531b0->m_81b0) {
        return m_ent;
    }
    return 0;
}

// 10. 0x0068e9d0 (113 B) -- Issue #113
struct EVoiceElem_68e9d0 {
    char pad[0x1c];
    void DestroyVoice();
    void CreateVoice();
};
struct EVoicePool_68e9d0 {
    char pad0[0xc];
    int m_cap;
    char pad10[8];
    EVoiceElem_68e9d0* m_data;
};
struct EISACTSoundManager_68e9d0 {
    char pad4[0x5c];
    EVoicePool_68e9d0* m_pool;
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C();
    virtual void V10(); virtual void V14(); virtual void V18(); virtual void V1C();
    virtual void V20(); virtual void V24(); virtual void V28(); virtual void V2C();
    virtual void V30(); virtual void V34(); virtual void V38(); virtual void V3C();
    virtual void V40(); virtual void V44();
    virtual bool IsInit();
    void ReInitChannels(); // 0x0068e9d0
};

void EISACTSoundManager_68e9d0::ReInitChannels() // 0x0068e9d0
{
    if (!IsInit()) {
        return;
    }
    for (int i = 0; i < m_pool->m_cap; i++) {
        m_pool->m_data[i].DestroyVoice();
        m_pool->m_data[i].CreateVoice();
    }
}

// 11. 0x00554650 (114 B)
struct EStrArr_554650 {
    unsigned int m_hdr;
    int pad4;
    char* m_data;
    inline unsigned int Count() const { return (m_hdr >> 5) & 0x7ffffff; }
    inline unsigned int Len() const { return Count() ? Count() - 1 : 0; }
};

void ReplaceChar_554650(EStrArr_554650* s, char from, char to) // 0x00554650
{
    if (s->Len() == 0) {
        return;
    }
    char* p = s->m_data;
    while (*p) {
        if (*p == from) {
            *p = to;
        }
        p++;
    }
}

// 12. 0x005d59d0 (115 B)
struct EAppDel_5d59d0 {
    void DeleteLater(void* e);
};
extern EAppDel_5d59d0* g_pAppDel_5d59d0;

struct EDialogChoiceControlHandler_5d59d0 {
    char pad0[0x23c];
    void* m_23c;
    void* m_240[3];
    void ShutdownEntities(); // 0x005d59d0
};

void EDialogChoiceControlHandler_5d59d0::ShutdownEntities() // 0x005d59d0
{
    g_pAppDel_5d59d0->DeleteLater(m_23c);
    m_23c = 0;
    for (unsigned int i = 0; i < 3; i++) {
        g_pAppDel_5d59d0->DeleteLater(m_240[i]);
        m_240[i] = 0;
    }
}

// 13. 0x004f27e0 (116 B)
struct EFigmentInfo {
    int m_val;
    int m_col;
    void ParseData(const char* text); // 0x004f27e0
};

void EFigmentInfo::ParseData(const char* text) // 0x004f27e0
{
    const char* p = strstr(text, "self.value");
    if (p) {
        sscanf(p, "self.value = %d", &m_val);
    }
    p = strstr(text, "self.GIOColNum");
    if (p) {
        sscanf(p, "self.GIOColNum=%d", &m_col);
    }
}

// 15. 0x00489620 (117 B)
extern void (__stdcall *g_EnterCS_489620)(void*);
extern void (__stdcall *g_LeaveCS_489620)(void*);
extern char g_cs_489620[24];

struct ELockGuard_489620 {
    inline ELockGuard_489620() { g_EnterCS_489620(g_cs_489620); }
    inline ~ELockGuard_489620() { g_LeaveCS_489620(g_cs_489620); }
};

struct GameApp_489620 {
    char pad0[0xe5];
    unsigned char m_e5;
    bool InvokeInner(int a, int b, bool c, float d, int e, bool f, int g);
    bool PlayVideoFromMemory(int a, int b, bool c, float d, int e, bool f); // 0x00489620
};

bool GameApp_489620::PlayVideoFromMemory(int a, int b, bool c, float d, int e, bool f) // 0x00489620
{
    ELockGuard_489620 lock;
    if (m_e5 == 1) {
        return false;
    }
    return InvokeInner(a, b, c, d, e, f, 1);
}

// 16. 0x004bc800 (128 B) -- Issue #111 / #112
struct EInvSub_4bc800 {
    char pad0[0x20];
    int m_20;
};
struct EBubbleControlHandler_4bc800 {
    char pad0[0x260];
    EInvSub_4bc800* m_260;
    char pad264[8];
    int m_26c;
    char pad270[6];
    unsigned char m_276;
    char pad277;
    int m_278;
    char pad27c[0x60];
    EInvSlot_4bc3a0 m_slots[3]; // 0x2dc
    void ResetInventorySelection(); // 0x004bc800
};

void EBubbleControlHandler_4bc800::ResetInventorySelection() // 0x004bc800
{
    m_260->m_20 = 0;
    m_26c = -1;
    m_278 = -1;
    m_276 = 0;
    for (unsigned int i = 0; i < 3; i++) {
        m_slots[i].m_04 = 0;
        m_slots[i].m_08 = -1;
    }
}

// 17. 0x0055bfc0 (129 B)
struct EResRel_55bfc0 {
    void ReleaseTexture(void* tex, int a);
};
struct EAppRel_55bfc0 {
    char pad0[0x19c];
    EResRel_55bfc0* m_res;
};
extern EAppRel_55bfc0* g_pAppRel_55bfc0;

struct ETexPair_55bfc0 {
    void* m_tex;
    int m_val;
};
struct ESlideshowControlHandler_55bfc0 {
    char pad4[0x234];
    bool m_238;
    char pad239[0xb];
    int m_244;
    int pad248;
    ETexPair_55bfc0 m_pairs[32]; // 0x24c
    char pad34c[0xc4];
    bool m_410;
    virtual void V00(); virtual void V04(); virtual void V08();
    virtual void V0C(); virtual void V10(); virtual void V14();
    virtual void OnRelease();
    void UnloadAssets(); // 0x0055bfc0
};

void ESlideshowControlHandler_55bfc0::UnloadAssets() // 0x0055bfc0
{
    for (int i = 0; i < m_244; i++) {
        g_pAppRel_55bfc0->m_res->ReleaseTexture(m_pairs[i].m_tex, 1);
        m_pairs[i].m_tex = 0;
    }
    OnRelease();
    m_238 = false;
    m_410 = false;
}

// =========================================================================
// Batch 36: Core Engine Helpers (33 functions, targeting 68% milestone)
// =========================================================================

// 0x0042ca60 (164 B): ELightManager_42ca60::UnregisterLight
struct EItem_42ca60 {
    unsigned char m_pad0[0x58];
    void *m_58;
};
struct ESubMgr_42ca60 {
    void Unregister(void *p);
};
struct EApp_42ca60 {
    unsigned char m_pad0[0x1bc];
    ESubMgr_42ca60 *m_1bc;
};
extern EApp_42ca60 *g_pApp_42ca60;
struct EResList_42ca60 {
    unsigned char m_pad[0x18];
    void *FindFromBack(EItem_42ca60 *item, void *start);
    void RemoveNode(void *node);
};
struct ELightManager_42ca60 {
    EResList_42ca60 m_list0;
    EResList_42ca60 m_list1;
    EResList_42ca60 m_list2;
    void UnregisterLight(EItem_42ca60 *item);
};
void ELightManager_42ca60::UnregisterLight(EItem_42ca60 *item) // 0x0042ca60
{
    if (item->m_58) {
        g_pApp_42ca60->m_1bc->Unregister(item->m_58);
    }
    void *node = m_list0.FindFromBack(item, 0);
    if (node) {
        m_list0.RemoveNode(node);
    }
    node = m_list1.FindFromBack(item, 0);
    if (node) {
        m_list1.RemoveNode(node);
    }
    node = m_list2.FindFromBack(item, 0);
    if (node) {
        m_list2.RemoveNode(node);
    }
}

// 0x006ae100 (132 B): EHashSlot_6ae100::Insert
struct EPair_6ae100 {
    int key;
    int val;
};
struct EHashSlot_6ae100 {
    unsigned char m_pad0[8];
    unsigned int m_count;
    unsigned char m_padc[4];
    unsigned int m_cap;
    unsigned char m_pad14[8];
    EPair_6ae100 *m_arr;
    bool Insert(int key, int val);
};
bool EHashSlot_6ae100::Insert(int key, int val) // 0x006ae100
{
    if (m_count >= m_cap) {
        return false;
    }
    for (unsigned int i = 0; i < m_cap; i++) {
        if (m_arr[i].val == 0) {
            m_arr[i].key = key;
            m_arr[i].val = val;
            m_count++;
            return true;
        }
    }
    return false;
}

// 0x00647940 (147 B): EKidBrainPage::DecrementMenuSelectionRow
struct ESndSys_647940 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void PlaySound(int snd, int a, int b);
};
struct EApp_647940 {
    unsigned char m_pad0[0x198];
    ESndSys_647940 *m_198;
    unsigned char m_pad19c[0x8444 - 0x19c];
    int m_8444;
};
extern EApp_647940 *g_pApp_647940;
struct EKidBrainPage {
    unsigned char m_pad0[0xf0];
    int m_f0;
    void DecrementMenuSelectionRow();
};
void EKidBrainPage::DecrementMenuSelectionRow() // 0x00647940
{
    if (m_f0 - 7 < 0) {
        int idx = m_f0;
        idx += 14;
        while (idx >= 19) {
            idx -= 7;
        }
        m_f0 = idx;
    } else {
        m_f0 -= 7;
    }
    g_pApp_647940->m_198->PlaySound(g_pApp_647940->m_8444, 0, 0);
}

// 0x00486620 (150 B): ETriggerOBBData_486620::operator=
struct EBlk24_486620 {
    int a[6];
};
struct EBlk16_486620 {
    int a[4];
};
struct ETriggerOBBData_486620 {
    const char *m_name;
    EBlk24_486620 m_4;
    EBlk16_486620 m_1c;
    int m_bit0 : 1;
    void SetName(const char *s);
    ETriggerOBBData_486620 &operator=(const ETriggerOBBData_486620 &rhs);
};
ETriggerOBBData_486620 &ETriggerOBBData_486620::operator=(const ETriggerOBBData_486620 &rhs) // 0x00486620
{
    const char *name = rhs.m_name;
    SetName(name);
    m_1c = rhs.m_1c;
    m_bit0 = rhs.m_bit0;
    m_4 = rhs.m_4;
    return *this;
}

// 0x004c3e10 (179 B): ESliderAnim_4c3e10::SetState
struct ESliderAnim_4c3e10 {
    unsigned char m_pad0[0x28];
    int m_28;
    float m_2c;
    float m_30;
    float m_34;
    int m_38;
    float m_3c;
    unsigned char m_pad40[0xc];
    float m_4c;
    void SetState(int state);
};
void ESliderAnim_4c3e10::SetState(int state) // 0x004c3e10
{
    switch (state) {
    case 2:
        if (m_28 == 1) {
            m_28 = 3;
            m_30 = 0.0f;
            m_34 = (float)((m_30 - m_2c) / 100.0);
        }
        break;
    case 1:
        if (m_28 == 2) {
            m_28 = 0;
            m_2c = 0.0f;
            m_4c = 0.0f;
            m_30 = 1.0f;
            m_34 = (float)((m_30 - m_2c) / 100.0);
            m_3c = 10000.0f;
        }
        break;
    }
    m_28 = state;
}

// 0x00517360 (191 B): GameApp_517360::CreateDownsampledZBuffer
struct EProfScope_517360 {
    char m_pad;
    EProfScope_517360(const char *name, void *tag);
    ~EProfScope_517360();
};
extern char g_profTag_517360;
extern int g_clearCol_517360;
struct ERend_517360 {
    void SetTarget(void *color, void *depth, int flag);
    void Clear(void *col, int a, int b, int c, float z);
    void RestoreTarget();
};
struct ESubA_517360 { void Fn(); };
struct ESubB_517360 { void Fn(); };
struct EFragList_517360 { void DrawZ(int pass); };
struct GameApp_517360 {
    unsigned char m_pad0[0x194];
    ERend_517360 *m_194;
    unsigned char m_pad198[0x18];
    EFragList_517360 *m_1b0;
    unsigned char m_pad1b4[0x1c];
    ESubA_517360 *m_1d0;
    ESubB_517360 *m_1d4;
    unsigned char m_pad1d8[0x58];
    int m_230;
    void *GetScreenCopy();
    void *GetScreenCopyDepth();
    void CreateDownsampledZBuffer();
};
void GameApp_517360::CreateDownsampledZBuffer() // 0x00517360
{
    EProfScope_517360 prof("Create Downsampled Z-Buffer", &g_profTag_517360);
    m_194->SetTarget(GetScreenCopy(), GetScreenCopyDepth(), 0);
    m_194->Clear(&g_clearCol_517360, 0, 1, 1, 1.0f);
    m_1d0->Fn();
    m_1d4->Fn();
    m_1b0->DrawZ(0);
    m_1b0->DrawZ(1);
    m_230 = 0;
    m_194->RestoreTarget();
}

// 0x005e69b0 (192 B): EFlock::doIt
struct EVec3_5e69b0 { float x, y, z; };
struct EClothNode_5e69b0 {
    EVec3_5e69b0 m_pos;
    unsigned char m_padc[0x64];
    EVec3_5e69b0 m_target;
    unsigned char m_pad7c[0x24];
};
struct EFlock {
    unsigned int m_count;
    unsigned char m_pad4[0x18];
    EVec3_5e69b0 m_1c;
    unsigned char m_pad28[0x20];
    EClothNode_5e69b0 m_nodes[1];
    void Fn1(unsigned int i);
    void Fn2(unsigned int i);
    void Fn3(unsigned int i);
    void Fn4(unsigned int i);
    void Fn5(unsigned int i);
    void Finish();
    void doIt(const EVec3_5e69b0 &v);
};
void EFlock::doIt(const EVec3_5e69b0 &v) // 0x005e69b0
{
    m_1c = v;
    for (unsigned int i = 0; i < m_count; i++) {
        m_nodes[i].m_pos = m_nodes[i].m_target;
        Fn1(i);
        Fn2(i);
        Fn3(i);
        Fn4(i);
        Fn5(i);
    }
    Finish();
}

// 0x005cc6f0 (194 B): EScriptVM_5cc6f0::onRunAllScripts
struct EScrMgr_5cc6f0 {
    void SetFlag(int f);
    void PushObj(int f, void *obj);
};
struct EApp_5cc6f0 {
    unsigned char m_pad0[0x9a34];
    EScrMgr_5cc6f0 m_scrMgr;
};
extern EApp_5cc6f0 *g_pApp_5cc6f0;
extern const char *g_evNames_5cc6f0[];
extern void SendScriptMsg_5cc6f0(void *obj, const char *msg, int a, int b, int c);
struct EScriptVM_5cc6f0 {
    unsigned char m_pad0[0x1c];
    unsigned char m_1c_bit0 : 1;
    unsigned char m_1d;
    void onRunAllScripts(int idx);
};
void EScriptVM_5cc6f0::onRunAllScripts(int idx) // 0x005cc6f0
{
    if (m_1c_bit0) {
        return;
    }
    int bit = 1 << idx;
    if (!(m_1d & bit)) {
        g_pApp_5cc6f0->m_scrMgr.SetFlag(1);
        g_pApp_5cc6f0->m_scrMgr.PushObj(1, this);
        SendScriptMsg_5cc6f0(this, g_evNames_5cc6f0[idx], 0, 1, 0);
        g_pApp_5cc6f0->m_scrMgr.PushObj(0, this);
        g_pApp_5cc6f0->m_scrMgr.SetFlag(0);
        m_1d |= bit;
    }
}

// 0x0062b5a0 (53 B): EInGamePage_62b5a0::ClearJournalData
struct EGoals_62b5a0 { void RemoveAllGoals(); };
struct ENotes_62b5a0 { void RemoveAll(); };
struct EInGamePage_62b5a0 {
    unsigned char m_pad0[0x184];
    EGoals_62b5a0 *m_184;
    ENotes_62b5a0 *m_188;
    void ClearJournalData();
};
void EInGamePage_62b5a0::ClearJournalData() // 0x0062b5a0
{
    EGoals_62b5a0 *g = m_184;
    g->RemoveAllGoals();
    ENotes_62b5a0 *n = m_188;
    n->RemoveAll();
}

// 0x00616340 (68 B): EHealthBar_616340::ResetHealth
struct EScrObj_616340 {
    void GetFloatField(const char *name, float *out);
};
struct EPlr_616340 {
    unsigned char m_pad0[0xc];
    EScrObj_616340 *m_c;
    EScrObj_616340 *GetScriptObj() { return m_c; }
};
struct EApp_616340 {
    unsigned char m_pad0[0x818c];
    EPlr_616340 *m_818c;
    EPlr_616340 *GetPlayer() { return m_818c; }
};
extern EApp_616340 *g_pApp_616340;
struct EHealthBar_616340 {
    unsigned char m_pad0[0x1c];
    float m_1c;
    float m_20;
    void ResetHealth();
};
void EHealthBar_616340::ResetHealth() // 0x00616340
{
    EScrObj_616340 *so = g_pApp_616340->GetPlayer()->GetScriptObj();
    so->GetFloatField("stats.psiHealth", &m_1c);
    m_20 = m_1c;
}

// 0x005eb6f0 (69 B): EKnapsackEntity_5eb6f0::deflect
struct EVec3_5eb6f0 {
    float x, y, z;
    void Set(float a, float b, float c) { x = a; y = b; z = c; }
};
struct EVert_5eb6f0 {
    unsigned char m_pad0[0x1c];
    EVec3_5eb6f0 m_1c;
    unsigned char m_pad28[0x14];
};
struct EVertArr_5eb6f0 {
    EVert_5eb6f0 *m_data;
    EVert_5eb6f0 &operator[](int i) { return m_data[i]; }
};
struct EKnapsackEntity_5eb6f0 {
    unsigned char m_pad0[0x70];
    EVertArr_5eb6f0 *m_70;
    void deflect(float x, float y);
};
void EKnapsackEntity_5eb6f0::deflect(float x, float y) // 0x005eb6f0
{
    (*m_70)[4].m_1c.Set(x, y, 0.0f);
}

// 0x00546e40 (70 B): EProfileControlHandler_546e40::sendBunkhouseMessage_00546e40
struct EScrObj_546e40 {
    void SendMessage(const char *msg, int a, int b, int c);
};
struct EScrMgr_546e40 {
    EScrObj_546e40 *FindByName(const char *name);
    EScrObj_546e40 *GetLevelScript() { return FindByName("LevelScript"); }
};
struct EApp_546e40 {
    unsigned char m_pad0[0x9a34];
    EScrMgr_546e40 m_scrMgr;
};
extern EApp_546e40 *g_pApp_546e40;
struct EProfileControlHandler_546e40 {
    void sendBunkhouseMessage(const char *msg, int arg);
};
void EProfileControlHandler_546e40::sendBunkhouseMessage(const char *msg, int arg) // 0x00546e40
{
    EScrObj_546e40 *obj = g_pApp_546e40->m_scrMgr.GetLevelScript();
    if (obj) {
        obj->SendMessage(msg, 0, arg, 0);
    }
}

// 0x0053dde0 (75 B) & 0x0053de30 (75 B): EPlayerControlHandler_53dde0
struct EMesh_53dde0 {
    unsigned char m_pad0[0xc];
    void *m_c;
    void *GetScriptObj() { return m_c; }
    void ResetIdleAnimationTimer();
};
struct EActor_53dde0 {
    unsigned char m_pad0[0x20];
    EMesh_53dde0 *m_20;
};
extern void SendScriptMsg_53dde0(void *a, const char *msg, void *b, int c, int d);
struct EPlayerControlHandler_53dde0 {
    void HC_MeleeCharge(EActor_53dde0 *a);
    void HC_MeleeRelease(EActor_53dde0 *a);
};
void EPlayerControlHandler_53dde0::HC_MeleeCharge(EActor_53dde0 *a) // 0x0053dde0
{
    SendScriptMsg_53dde0(a->m_20->GetScriptObj(), "MeleeCharge", a->m_20->GetScriptObj(), 0, 0);
    a->m_20->ResetIdleAnimationTimer();
}
void EPlayerControlHandler_53dde0::HC_MeleeRelease(EActor_53dde0 *a) // 0x0053de30
{
    SendScriptMsg_53dde0(a->m_20->GetScriptObj(), "MeleeRelease", a->m_20->GetScriptObj(), 0, 0);
    a->m_20->ResetIdleAnimationTimer();
}

// 0x00564330 (84 B): ETKControlHandler_564330::GetTKValue
struct EScrObj_564330 {
    bool GetIntField(const char *name, int *out);
};
struct EEnt_564330 {
    unsigned char m_pad0[0xc];
    EScrObj_564330 *m_c;
};
struct ETKControlHandler_564330 {
    int GetTKValue(EEnt_564330 *ent);
};
int ETKControlHandler_564330::GetTKValue(EEnt_564330 *ent) // 0x00564330
{
    if (!ent) {
        return 0;
    }
    EScrObj_564330 *so = ent->m_c;
    if (!so) {
        return 0;
    }
    int val = 0;
    if (so->GetIntField("Telekinesis", &val)) {
        return val;
    } else {
        return 0;
    }
}

// 0x005cb610 (87 B): EScriptObject_5cb610::DebugAppendClassPath
struct EScrMgr_5cb610 {
    unsigned char m_pad0[8];
    void *m_L;
    void *GetLuaState() { return m_L; }
};
struct EApp_5cb610 {
    unsigned char m_pad0[0x9a34];
    EScrMgr_5cb610 m_scrMgr;
    EScrMgr_5cb610 *GetScriptMgr() { return &m_scrMgr; }
};
extern EApp_5cb610 *g_pApp_5cb610;
extern void lua_getref_5cb610(void *L, int ref);
extern void DumpFn_5cb610(void *L, void *out);
extern void lua_settop_5cb610(void *L, int idx);
struct EScriptObject_5cb610 {
    unsigned char m_pad0[0x20];
    short m_20;
    void DebugAppendClassPath(void *out);
};
void EScriptObject_5cb610::DebugAppendClassPath(void *out) // 0x005cb610
{
    void *L = g_pApp_5cb610->GetScriptMgr()->GetLuaState();
    lua_getref_5cb610(L, m_20);
    DumpFn_5cb610(L, out);
    lua_settop_5cb610(L, -2);
}

// 0x00673660 (92 B) & 0x00674f00 (95 B): ESaveMenu_673660
struct ESaveEnt_673660 {
    unsigned char m_pad[0x2f4];
};
struct EProfSlot_673660 {
    unsigned char m_pad0[0x231];
    ESaveEnt_673660 m_saves[1];
    unsigned char m_pad_end[0x1724 - 0x231 - 0x2f4];
};
struct ESaveMgr_673660 {
    unsigned char m_pad0[0xc];
    int m_cur;
    unsigned char m_pad10[4];
    EProfSlot_673660 m_slots[3];
    void *GetSave(int idx) { return &m_slots[m_cur].m_saves[idx]; }
    void DeleteSave(void *save);
};
struct EApp_673660 {
    unsigned char m_pad0[0x8c80];
    ESaveMgr_673660 *m_8c80;
};
extern EApp_673660 *g_pApp_673660;
struct ESaveMenu_673660 {
    unsigned char m_pad0[0xf0];
    int m_f0;
    void DeleteSlot();
    void DeleteNextSlot();
};
void ESaveMenu_673660::DeleteSlot() // 0x00673660
{
    void *save = g_pApp_673660->m_8c80->GetSave(m_f0);
    g_pApp_673660->m_8c80->DeleteSave(save);
}
void ESaveMenu_673660::DeleteNextSlot() // 0x00674f00
{
    void *save = g_pApp_673660->m_8c80->GetSave(m_f0 + 1);
    g_pApp_673660->m_8c80->DeleteSave(save);
}

// 0x0063dd70 (93 B): EMapSheet_63dd70::OffscreenRender
struct ESub_63dd70 {
    bool Check();
};
struct EMenuMgr_63dd70 {
    unsigned char m_pad0[0x1d0];
    ESub_63dd70 *m_1d0;
};
struct EApp_63dd70 {
    unsigned char m_pad0[0x8c64];
    EMenuMgr_63dd70 *m_8c64;
};
extern EApp_63dd70 *g_pApp_63dd70;
struct EWid_63dd70 {
    virtual void V0();
    virtual void V1(int a, int b, int c, int d, int e, float f);
};
struct EMapSheet_63dd70 {
    unsigned char m_pad0[0x1c];
    EWid_63dd70 *m_1c;
    void OffscreenRender(int a);
};
void EMapSheet_63dd70::OffscreenRender(int a) // 0x0063dd70
{
    ESub_63dd70 *sub = g_pApp_63dd70->m_8c64->m_1d0;
    bool ok = sub->Check();
    if (!ok) {
        return;
    }
    m_1c->V1(a, 1, 0, 0, 0, 0.0f);
}

// 0x00488940 (96 B): EHandlePool_488940::Free
struct EHdlSlot_488940 {
    int m_ptr;
    unsigned short m_next;
    unsigned short m_gen;
};
struct EHandlePool_488940 {
    unsigned char m_pad0[8];
    EHdlSlot_488940 *m_arr;
    unsigned short m_used;
    unsigned short m_freeHead;
    void Free(unsigned int h);
};
void EHandlePool_488940::Free(unsigned int h) // 0x00488940
{
    unsigned short idx = (unsigned short)(h & 0x7fff);
    EHdlSlot_488940 *s = &m_arr[idx];
    s->m_next = (unsigned short)(((m_freeHead & 0x7fff) << 1) | 1);
    m_freeHead = idx;
    m_used--;
}

// 0x00428100 (124 B): EPool34_428100::Free
struct EItem34_428100 {
    unsigned short m_next;
    unsigned char m_pad[0x32];
    ~EItem34_428100();
    static void operator delete(void *p) { _aligned_free(p); }
};
struct EPool34_428100 {
    unsigned char m_pad0[8];
    EItem34_428100 *m_arr;
    unsigned short m_used;
    unsigned short m_freeHead;
    void Free(unsigned short h);
};
void EPool34_428100::Free(unsigned short h) // 0x00428100
{
    unsigned short idx = (unsigned short)(h & 0x7fff);
    EItem34_428100 *p = &m_arr[idx];
    p->~EItem34_428100();
    p->m_next = (unsigned short)(((m_freeHead & 0x7fff) << 1) | 1);
    m_freeHead = idx;
    m_used--;
}

// 0x00670b30 (135 B): EMessageBoxManager::ItemSelected
struct EDlg_670b30 {
    int m_id;
    unsigned char m_pad[0x150];
    bool IsValid() { return m_id != 0; }
    void HandleInput();
};
struct EDlgPool_670b30 {
    unsigned char m_pad0[0x14];
    int m_maxIdx;
    EDlg_670b30 *m_items;
};
struct EMessageBoxManager {
    int m_0;
    EDlgPool_670b30 *m_4;
    int m_activeId;
    void ItemSelected();
};
void EMessageBoxManager::ItemSelected() // 0x00670b30
{
    EDlg_670b30 *cur = 0;
    int i = 0;
    for (i = 0, cur = &m_4->m_items[i]; i <= m_4->m_maxIdx; i++, cur++) {
        if (!cur->IsValid()) {
            continue;
        }
        if (cur->m_id == m_activeId) {
            cur->HandleInput();
        }
    }
}

// 0x0047e220 (110 B): EText3DManager_47e220::EText3DManager_47e220
struct EFont_47e220 {
    unsigned char m_pad[0x30];
    EFont_47e220(const char *name, int a, int b, int c);
    static void *operator new(unsigned int sz) { return _aligned_malloc(sz, 0x10); }
};
struct EText3DManager_47e220 {
    EFont_47e220 *m_0;
    int m_4;
    int m_8;
    int m_c;
    EText3DManager_47e220();
};
EText3DManager_47e220::EText3DManager_47e220() // 0x0047e220
{
    m_4 = 0;
    m_8 = 0;
    m_c = 0;
    m_0 = new EFont_47e220("Text3D", 0x80, 1, 0x13);
}

// 0x0050d120 (114 B): GameApp_50d120::createZeroAlphaTexture
struct ERend_50d120 {
    void *CreateTexture(int fmt, int w, int h, int mips, int a, int b);
    unsigned char *LockTexture(void *tex, int a, int b, int c, int d);
    void UnlockTexture(void *tex, int a, int b, int c);
};
struct GameApp_50d120 {
    unsigned char m_pad0[0x194];
    ERend_50d120 *m_194;
    void *createZeroAlphaTexture();
};
void *GameApp_50d120::createZeroAlphaTexture() // 0x0050d120
{
    void *tex = m_194->CreateTexture(6, 1, 1, 1, 0, 0);
    if (!tex) {
        return 0;
    }
    unsigned char *p = m_194->LockTexture(tex, 0, 0, 0, 0);
    *p = 0;
    m_194->UnlockTexture(tex, 0, 1, 0);
    return tex;
}

// 0x00568a00 (114 B): EWallControlHandler_568a00::Detach
struct EPhys_568a00 { void AddEffectiveAnimationVelocity(); };
struct EPlrCtrl_568a00 {
    unsigned char m_pad0[0x10];
    EPhys_568a00 *m_10;
    EPhys_568a00 *GetPhysics() { return m_10; }
};
struct EApp_568a00 {
    void SetControlHandler(void *h, int f);
};
extern EApp_568a00 *g_pApp_568a00;
extern void Detach_DisableAirControl_568a00(float t);
struct EWallControlHandler_568a00 {
    EPlrCtrl_568a00 *GetPlayerControl();
    void Detach_JumpBackwards();
    void Detach_DisableAttach(float t);
    void Detach(bool disableAttach, bool jumpBack);
};
void EWallControlHandler_568a00::Detach(bool disableAttach, bool jumpBack) // 0x00568a00
{
    EPhys_568a00 *phys = GetPlayerControl()->GetPhysics();
    if (jumpBack) {
        Detach_JumpBackwards();
        Detach_DisableAirControl_568a00(0.0f);
        phys->AddEffectiveAnimationVelocity();
    }
    if (disableAttach) {
        Detach_DisableAttach(0.5f);
    }
    g_pApp_568a00->SetControlHandler(0, 0);
}

// 0x006733a0 (119 B): EAnimBar_6733a0::Update
struct EApp_6733a0 {
    unsigned char m_pad0[0x148];
    float m_148;
};
extern EApp_6733a0 *g_pApp_6733a0;
static inline float GetDeltaMs_6733a0() { return (float)(g_pApp_6733a0->m_148 * 1000.0); }
struct EAnimBar_6733a0 {
    int m_state;
    int m_4;
    float m_time;
    void Step1(float t);
    void Step2(float t);
    void Update();
};
void EAnimBar_6733a0::Update() // 0x006733a0
{
    if (!m_state) {
        return;
    }
    m_time += GetDeltaMs_6733a0();
    switch (m_state) {
    case 1:
        Step1(m_time);
        break;
    case 2:
        Step2(m_time);
        break;
    }
}

// =========================================================================
// Batch 37: Core Engine Helpers (16 functions, 138-172 B)
// =========================================================================
#include <math.h>

// 0x0041b430 (138 B): EDecalManager_41b430::CleanupReferences
struct EEntFlag_41b430 {
    unsigned char m_pad0[0x64];
    unsigned int m_flags;
    bool IsFlagged() { return (m_flags & 3) != 0; }
};
struct EDecal_41b430 {
    int m_id;
    unsigned char m_pad4[0x3c];
    EEntFlag_41b430 *m_ent;
    unsigned char m_pad44[0x28];
    bool IsValid() { return m_id != 0; }
};
struct EDecalArr_41b430 {
    unsigned char m_pad0[0x14];
    int m_maxIdx;
    EDecal_41b430 *m_items;
    void ElementDelete(EDecal_41b430 *d);
};
struct EDecalManager_41b430 {
    EDecalArr_41b430 *m_arr;
    void CleanupReferences();
};
void EDecalManager_41b430::CleanupReferences() // 0x0041b430
{
    int i;
    EDecal_41b430 *cur;
    for (i = 0, cur = &m_arr->m_items[i]; i <= m_arr->m_maxIdx; i++, cur++) {
        if (cur->IsValid() && cur->m_ent && cur->m_ent->IsFlagged()) {
            m_arr->ElementDelete(cur);
        }
    }
}

// 0x0065b590 (182 B): ELevelPage_65b590::StartUp
struct EVec2Z_65b590 {
    float x, y;
    void Zero() { x = 0.0f; y = 0.0f; }
};
struct EResMgr_65b590 {
    int LoadTex(const char *path, int a, int b);
    void *GetTexture(int id, int a);
};
struct EApp_65b590 {
    unsigned char m_pad0[0x19c];
    EResMgr_65b590 *m_19c;
};
extern EApp_65b590 *g_pApp_65b590;
struct ELevelPage_65b590 {
    unsigned char m_pad0[0xe8];
    EVec2Z_65b590 m_e8;
    int m_f0;
    int m_f4;
    unsigned char m_padf8[0x158 - 0xf8];
    void *m_158;
    void BaseInit();
    void SetTitle(const char *s);
    void SetName(const char *s);
    void SetOwner(void *o);
    void StartUp(void *owner);
};
void ELevelPage_65b590::StartUp(void *owner) // 0x0065b590
{
    BaseInit();
    m_f4 = g_pApp_65b590->m_19c->LoadTex("Workresource\\Textures\\MenuUi\\LoadScreen_right.tga", 0, 0);
    int id = g_pApp_65b590->m_19c->LoadTex("Workresource\\Textures\\UI\\arrow.tga", 1, 0);
    m_158 = g_pApp_65b590->m_19c->GetTexture(id, 0);
    m_e8.Zero();
    SetTitle("MainMenu");
    SetName("LevelMenu");
    SetOwner(owner);
}

// 0x005f3b40 (186 B): EPsiBlastManager_5f3b40::StandDown
struct ESndSys_5f3b40 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void StopSound(int snd, int a, int b);
};
struct EScrObj_5f3b40 {
    void SendMessage(const char *msg, int a, int b, int c);
};
struct EPlr_5f3b40 {
    unsigned char m_pad0[0xc];
    EScrObj_5f3b40 *m_c;
    EScrObj_5f3b40 *GetScriptObj() { return m_c; }
};
struct EApp_5f3b40 {
    unsigned char m_pad0[0x198];
    ESndSys_5f3b40 *m_198;
    unsigned char m_pad19c[0x818c - 0x19c];
    EPlr_5f3b40 *m_818c;
    unsigned char m_pad8190[0x83c8 - 0x8190];
    int m_83c8;
};
extern EApp_5f3b40 *g_pApp_5f3b40;
struct ESlot_5f3b40 {
    unsigned char m_pad0[0x110];
    int m_110;
    float m_114;
};
struct EPsiBlastManager_5f3b40 {
    ESlot_5f3b40 **m_slots;
    int m_4;
    int m_8;
    int m_cur;
    void StandDown();
};
void EPsiBlastManager_5f3b40::StandDown() // 0x005f3b40
{
    if (m_cur != -1) {
        if (g_pApp_5f3b40->m_198) {
            g_pApp_5f3b40->m_198->StopSound(g_pApp_5f3b40->m_83c8, 0, 0);
        }
        m_slots[m_cur]->m_110 = 0;
        m_slots[m_cur]->m_114 = 0.0f;
        m_cur = -1;
        EPlr_5f3b40 *p = g_pApp_5f3b40->m_818c;
        EScrObj_5f3b40 *so = p->m_c;
        so->SendMessage("EndPsiBlastCharge", 0, 0, 1);
    }
}

// 0x005f5fc0 (188 B): EPartCopy_5f5fc0::EPartCopy_5f5fc0
struct EVec3C_5f5fc0 { float x, y, z; };
struct ECol4C_5f5fc0 {
    float r, g, b, a;
    ECol4C_5f5fc0(const ECol4C_5f5fc0 &o) { r = o.r; g = o.g; b = o.b; a = o.a; }
};
struct EPartCopy_5f5fc0 {
    EVec3C_5f5fc0 m_0;
    EVec3C_5f5fc0 m_c;
    ECol4C_5f5fc0 m_18;
    EVec3C_5f5fc0 m_28;
    EVec3C_5f5fc0 m_34;
    EPartCopy_5f5fc0(const EPartCopy_5f5fc0 &o);
};
EPartCopy_5f5fc0::EPartCopy_5f5fc0(const EPartCopy_5f5fc0 &o) // 0x005f5fc0
    : m_0(o.m_0), m_c(o.m_c), m_18(o.m_18), m_28(o.m_28), m_34(o.m_34)
{
}

// 0x006736c0 (140 B) & 0x00674e70 (143 B): ESaveMenu_6736c0
struct ESaveEnt_6736c0 {
    unsigned char m_valid;
    unsigned char m_pad[0x2f3];
};
struct EProfSlot_6736c0 {
    unsigned char m_pad0[0x231];
    ESaveEnt_6736c0 m_saves[1];
    unsigned char m_pad_end[0x1724 - 0x231 - 0x2f4];
};
struct ESaveMgr_6736c0 {
    unsigned char m_pad0[0xc];
    int m_cur;
    unsigned char m_pad10[4];
    EProfSlot_6736c0 m_slots[3];
    ESaveEnt_6736c0 *GetSave(int idx) { return &m_slots[m_cur].m_saves[idx]; }
};
struct EDlgSys_6736c0 {
    int ShowConfirm(const char *txt, int a, int b, int c);
};
struct EApp_6736c0 {
    unsigned char m_pad0[0x88d8];
    EDlgSys_6736c0 *m_88d8;
    unsigned char m_pad88dc[0x8c80 - 0x88dc];
    ESaveMgr_6736c0 *m_8c80;
    const char *GetText(const char *key);
};
extern EApp_6736c0 *g_pApp_6736c0;
struct ESaveMenu_6736c0 {
    unsigned char m_pad0[0xf0];
    int m_f0;
    unsigned char m_padf4[0x131 - 0xf4];
    bool m_131;
    unsigned char m_pad132[2];
    bool m_134;
    unsigned char m_pad135[0x244 - 0x135];
    int m_244;
    unsigned char m_pad248[0x1078 - 0x248];
    int m_1078;
    void ConfirmDelete();
    void ConfirmDeleteNext();
};
void ESaveMenu_6736c0::ConfirmDelete() // 0x006736c0
{
    ESaveEnt_6736c0 *s = g_pApp_6736c0->m_8c80->GetSave(m_f0);
    if (s->m_valid) {
        m_131 = true;
        m_1078 = g_pApp_6736c0->m_88d8->ShowConfirm(g_pApp_6736c0->GetText("/GLZD343TO/"), 1, 0, 0);
    }
}
void ESaveMenu_6736c0::ConfirmDeleteNext() // 0x00674e70
{
    ESaveEnt_6736c0 *s = g_pApp_6736c0->m_8c80->GetSave(m_f0 + 1);
    if (s->m_valid) {
        m_134 = true;
        m_244 = g_pApp_6736c0->m_88d8->ShowConfirm(g_pApp_6736c0->GetText("/GLZD343TO/"), 1, 0, 0);
    }
}

// 0x006ae5c0 (140 B): UpdateDecayTable_6ae5c0
extern double g_lastVal_6ae5c0;
extern double g_divisors_6ae5c0[3];
extern double g_results_6ae5c0[3];
void StringToLower(double val) // 0x006ae5c0
{
    if (g_lastVal_6ae5c0 != val) {
        g_lastVal_6ae5c0 = val;
        for (unsigned int i = 0; i < 3; i++) {
            if (g_divisors_6ae5c0[i] <= 0.0) {
                g_results_6ae5c0[i] = 0.0;
            } else {
                float e = (float)(val / g_divisors_6ae5c0[i]);
                g_results_6ae5c0[i] = (float)pow(0.1f, e);
            }
        }
    }
}

// 0x005e5d70 (145 B): EAnimNode_5e5d70::Update
struct EFlagObj_5e5d70 {
    int m_0;
    unsigned int m_4;
    bool HasFlag() { return (m_4 & 0x4000000) != 0; }
};
struct EAnimTgt_5e5d70 {
    void Step(void *node, bool flag);
};
struct EAnimNode_5e5d70 {
    unsigned char m_pad0[0x40];
    EAnimTgt_5e5d70 *m_40;
    float m_44;
    float m_48;
    unsigned char m_pad4c[8];
    EFlagObj_5e5d70 *m_54;
    void Update(float dt);
};
void EAnimNode_5e5d70::Update(float dt) // 0x005e5d70
{
    if (m_40) {
        m_44 += dt;
        m_40->Step(this, (m_54 && m_54->HasFlag()) ? (m_48 > 0.5) : true);
    }
}

// 0x00617770 (151 B): EUserItems_617770::show
struct EApp_617770 {
    unsigned char m_pad0[0x148];
    float m_148;
};
extern EApp_617770 *g_pApp_617770;
extern float g_fadeDur_617770;
static inline float GetDtMs_617770() { return (float)(g_pApp_617770->m_148 * 1000.0); }
struct EUserItems_617770 {
    unsigned char m_pad0[0x1a];
    bool m_1a;
    unsigned char m_pad1b;
    float m_1c;
    unsigned char m_pad20[0x54];
    float m_74;
    void show();
};
void EUserItems_617770::show() // 0x00617770
{
    m_74 -= GetDtMs_617770();
    if (m_74 <= 0.0) {
        m_74 = 0.0f;
        m_1a = true;
    }
    m_1c = GetDtMs_617770() / g_fadeDur_617770 + m_1c;
    if (m_1c >= 1.0) {
        m_1c = 1.0f;
    }
}

// 0x00629370 (151 B): ETabItem_629370::Init_00629370
struct ETexMgr_629370 {
    void *LoadTex(const char *path, int a, int b);
};
struct EApp_629370 {
    unsigned char m_pad0[0x19c];
    ETexMgr_629370 *m_19c;
};
extern EApp_629370 *g_pApp_629370;
struct ETabItem_629370 {
    int m_0;
    int m_4;
    int m_8;
    unsigned char m_padc[0x10];
    void *m_1c;
    void *m_20;
    int m_24;
    int m_28;
    char m_2c[0x100];
    void Refresh();
    void Init(int a, const char *name, int b);
};
void ETabItem_629370::Init(int a, const char *name, int b) // 0x00629370
{
    const char *texOff = "Workresource\\Textures\\MenuUi\\Debug\\TabItemOff.tga";
    const char *texOn = "Workresource\\Textures\\MenuUi\\Debug\\TabItemOn.tga";
    m_24 = a;
    m_8 = b;
    m_20 = g_pApp_629370->m_19c->LoadTex(texOn, 1, 0);
    m_1c = g_pApp_629370->m_19c->LoadTex(texOff, 1, 0);
    strncpy(m_2c, name, 0xff);
    m_4 = -1;
    Refresh();
}

// 0x006ae190 (160 B): EHashSlot_6ae190::Compact
struct EPair_6ae190 {
    int key;
    int val;
};
struct EHashSlot_6ae190 {
    unsigned char m_pad0[0xc];
    unsigned int m_count;
    unsigned char m_pad10[4];
    unsigned int m_cap;
    unsigned char m_pad18[8];
    EPair_6ae190 *m_arr;
    void Compact();
};
void EHashSlot_6ae190::Compact() // 0x006ae190
{
    unsigned int dst = 0;
    for (unsigned int i = 0; i < m_cap; i++) {
        if (m_arr[i].val != 0) {
            if (dst != i) {
                m_arr[dst] = m_arr[i];
                m_arr[i].key = 0;
                m_arr[i].val = 0;
            }
            dst++;
        }
    }
    m_count = dst;
}

// 0x004a4770 (168 B): EMeshEmitterEntity_4a4770::PurgeMeshes
struct EMeshMgr_4a4770 {
    void Destroy(void *m);
};
extern EMeshMgr_4a4770 *g_pMeshMgr_4a4770;
extern void CreateMeshManager_4a4770();
struct EMeshPtrArr_4a4770 {
    static void operator delete[](void *p) { _aligned_free(p); }
};
struct EMeshEmitterEntity_4a4770 {
    unsigned char m_pad0[0xa4];
    int m_count;
    unsigned char m_pada8[0x1a4 - 0xa8];
    void **m_meshes;
    void PurgeMeshes();
};
void EMeshEmitterEntity_4a4770::PurgeMeshes() // 0x004a4770
{
    if (m_meshes) {
        for (int i = 0; i < m_count; i++) {
            if (!m_meshes[i]) {
                continue;
            }
            if (!g_pMeshMgr_4a4770) {
                CreateMeshManager_4a4770();
            }
            g_pMeshMgr_4a4770->Destroy(m_meshes[i]);
            m_meshes[i] = 0;
        }
        EMeshPtrArr_4a4770::operator delete[](m_meshes);
    }
}

// 0x00410d00 (169 B): EBoxState_410d00::EBoxState_410d00
struct EVec3Z_410d00 {
    float x, y, z;
    EVec3Z_410d00() { z = 0.0f; y = 0.0f; x = 0.0f; }
};
struct EBoxState_410d00 {
    EVec3Z_410d00 m_0;
    EVec3Z_410d00 m_c;
    EVec3Z_410d00 m_18;
    float m_24;
    float m_28;
    float m_2c;
    unsigned char m_pad30[8];
    unsigned char m_b0 : 1;
    unsigned char m_b1 : 1;
    unsigned char m_b2 : 1;
    EBoxState_410d00();
};
EBoxState_410d00::EBoxState_410d00() // 0x00410d00
{
    m_24 = 0.0f;
    m_28 = 0.0f;
    m_2c = 0.0f;
    m_b0 = 0;
    m_b1 = 0;
    m_b2 = 0;
}

// 0x0064ce90 (172 B): IsValidProfileChar_64ce90
extern char g_validChars1_64ce90[0x3f];
extern unsigned char g_validChars2_64ce90[0x37];
bool keyIsValid(unsigned char ch) // 0x0064ce90
{
    if (!ch) {
        return false;
    }
    int len = 0x3f;
    for (int i = 0; i < len; i++) {
        if ((int)ch == (int)g_validChars1_64ce90[i]) {
            return true;
        }
    }
    len = 0x37;
    for (int i = 0; i < len; i++) {
        if ((int)ch == (int)g_validChars2_64ce90[i]) {
            return true;
        }
    }
    if (ch == 0x0d || ch == 0x1b || ch == 0x08) {
        return true;
    }
    return false;
}

// =========================================================================
// Batch 38: Core Engine Helpers (12 functions, 65-305 B, +2.3 KB)
// =========================================================================

// 0x0053b750 (202 B): CanAttach_53b750
struct EAttObj_53b750 {
    int m_0;
    unsigned int m_flags;
    unsigned char m_pad8[0x50];
    int m_58;
    bool IsActive() { return (m_flags & 1) != 0; }
};
struct EPlrCtrl_53b750 {
    unsigned char m_pad0[0x80];
    EAttObj_53b750 *m_80;
};
struct ECtrlH_53b750 {
    EPlrCtrl_53b750 *GetPlayerControl();
};
extern bool CheckSub_53b750(ECtrlH_53b750 *h);
extern bool IsInAnyAction_53b750(ECtrlH_53b750 *h, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10);
extern int g_act1_53b750, g_act2_53b750, g_act3_53b750, g_act4_53b750, g_act5_53b750;
extern int g_act6_53b750, g_act7_53b750, g_act8_53b750, g_act9_53b750;
bool CanAttach_53b750(ECtrlH_53b750 *h, bool *outBlocked) // 0x0053b750
{
    EAttObj_53b750 *att;
    EPlrCtrl_53b750 *pc = h->GetPlayerControl();
    att = pc->m_80;
    if (att) {
        int v = att->m_58;
        if (v <= 0 || !att->IsActive()) {
            *outBlocked = true;
            return false;
        }
    }
    if (CheckSub_53b750(h)) {
        return true;
    }
    if (IsInAnyAction_53b750(h, g_act1_53b750, g_act2_53b750, g_act3_53b750, g_act4_53b750, g_act5_53b750,
                             g_act6_53b750, g_act7_53b750, g_act8_53b750, g_act9_53b750, 0)) {
        return true;
    }
    *outBlocked = false;
    return false;
}

// 0x00634d10 (220 B): EInGamePage_634d10::GoBack
struct EMenuMgr_634d10 {
    int m_0;
    bool HasActive() { return (m_0 != 0) ? true : false; }
};
struct EApp_634d10 {
    unsigned char m_pad0[0x100];
    float m_100;
    float m_104;
    unsigned char m_pad108[4];
    bool m_10c;
    unsigned char m_pad10d[0x8c64 - 0x10d];
    EMenuMgr_634d10 *m_8c64;
};
extern EApp_634d10 *g_pApp_634d10;
struct EInGamePage_634d10 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual EInGamePage_634d10 *V13_OnBack();
    virtual void V14();
    virtual void V15_OnClose();
    unsigned char m_pad4[0x100 - 4];
    EInGamePage_634d10 *m_cur;
    EInGamePage_634d10 *m_parent;
    unsigned char m_pad108[0x125 - 0x108];
    bool m_125;
    unsigned char m_pad126[0x15c - 0x126];
    EInGamePage_634d10 *m_15c;
    void BaseBack();
    EInGamePage_634d10 *GoBack();
};
EInGamePage_634d10 *EInGamePage_634d10::GoBack() // 0x00634d10
{
    if (m_cur != this) {
        EInGamePage_634d10 *special = m_15c;
        if (m_cur == special) {
            g_pApp_634d10->m_100 = g_pApp_634d10->m_104;
            g_pApp_634d10->m_10c = false;
        }
        if (!m_cur->m_125) {
            m_cur = m_cur->V13_OnBack();
        }
        return m_cur;
    }
    if (!g_pApp_634d10->m_8c64->HasActive()) {
        V15_OnClose();
    }
    BaseBack();
    return m_parent;
}

// 0x004e3d10 (65 B): ECamera_4e3d10::getMinRadius
static inline float MinF_4e3d10(float a, float b) { return (a < b) ? a : b; }
struct ECamera_4e3d10 {
    float GetIdealDistance();
    float getMinRadius();
};
float ECamera_4e3d10::getMinRadius() // 0x004e3d10
{
    float d = GetIdealDistance();
    float lim = 450.0f;
    return MinF_4e3d10(d, lim);
}

// 0x006ae8a0 (112 B): ETiming_6ae8a0::CreateSubTimer
extern char g_timerPool_6ae8a0;
extern void *AllocFromPool_6ae8a0(unsigned int sz, void *pool);
struct ETimer_6ae8a0 {
    unsigned char m_pad[0x38];
    ETimer_6ae8a0(const char *name, int flag);
    static void *operator new(unsigned int sz) { return AllocFromPool_6ae8a0(sz, &g_timerPool_6ae8a0); }
};
struct EList_6ae8a0 {
    void PushFront(ETimer_6ae8a0 *t);
};
struct ETiming_6ae8a0 {
    unsigned char m_pad0[0x10];
    EList_6ae8a0 m_list;
    ETimer_6ae8a0 *FindTimer(const char *name);
    ETimer_6ae8a0 *CreateSubTimer(const char *name, int flag);
};
ETimer_6ae8a0 *ETiming_6ae8a0::CreateSubTimer(const char *name, int flag) // 0x006ae8a0
{
    ETimer_6ae8a0 *t = FindTimer(name);
    if (!t) {
        t = new ETimer_6ae8a0(name, flag);
        m_list.PushFront(t);
    }
    return t;
}

// 0x004acdb0 (346 B): EBoxGrow_4acdb0::ExpandPoint
struct EVec3_4acdb0 { float x, y, z; };
struct EBox_4acdb0 {
    EVec3_4acdb0 min;
    EVec3_4acdb0 max;
    void SetPoint(const EVec3_4acdb0 &p) { min = p; max = p; }
};
struct EBoxGrow_4acdb0 {
    unsigned char m_pad0[0x120];
    unsigned int m_flags;
    unsigned char m_pad124[0x14];
    EBox_4acdb0 m_box;
    void ExpandPoint(const EVec3_4acdb0 &p, bool *inited);
};
void EBoxGrow_4acdb0::ExpandPoint(const EVec3_4acdb0 &p, bool *inited) // 0x004acdb0
{
    if (!(m_flags & 0x20000000)) {
        if (!*inited) {
            m_box.SetPoint(p);
            *inited = true;
        } else {
            if (p.x < m_box.min.x) m_box.min.x = p.x;
            if (p.y < m_box.min.y) m_box.min.y = p.y;
            if (p.z < m_box.min.z) m_box.min.z = p.z;
            if (p.x > m_box.max.x) m_box.max.x = p.x;
            if (p.y > m_box.max.y) m_box.max.y = p.y;
            if (p.z > m_box.max.z) m_box.max.z = p.z;
        }
    }
}

// 0x004bc9d0 (347 B): EBubbleControlHandler_4bc9d0::DeleteTextures
struct ERend_4bc9d0 { void ReleaseTexture(void *t, int f); };
struct EResMgr_4bc9d0 { void ReleaseTexture(void *t, int f); };
struct EApp_4bc9d0 {
    unsigned char m_pad0[0x194];
    ERend_4bc9d0 *m_194;
    void *m_198;
    EResMgr_4bc9d0 *m_19c;
};
extern EApp_4bc9d0 *g_pApp_4bc9d0;
struct ESlot74_4bc9d0 {
    void *m_tex;
    unsigned char m_pad[0x70];
};
struct EBubbleControlHandler_4bc9d0 {
    unsigned char m_pad0[0x2a0];
    void *m_2a0;
    void *m_2a4;
    void *m_2a8;
    void *m_2ac;
    void *m_2b0;
    void *m_2b4;
    void *m_2b8;
    void *m_2bc;
    void *m_2c0;
    void *m_2c4;
    void *m_2c8;
    unsigned char m_pad2cc[0x34c - 0x2cc];
    ESlot74_4bc9d0 m_slots[3];
    void DeleteTextures();
};
void EBubbleControlHandler_4bc9d0::DeleteTextures() // 0x004bc9d0
{
    for (unsigned int i = 0; i < 3; i++) {
        g_pApp_4bc9d0->m_194->ReleaseTexture(m_slots[i].m_tex, 1);
        m_slots[i].m_tex = 0;
    }
    g_pApp_4bc9d0->m_19c->ReleaseTexture(m_2a0, 1);
    g_pApp_4bc9d0->m_19c->ReleaseTexture(m_2a4, 1);
    g_pApp_4bc9d0->m_19c->ReleaseTexture(m_2a8, 1);
    g_pApp_4bc9d0->m_19c->ReleaseTexture(m_2ac, 1);
    g_pApp_4bc9d0->m_19c->ReleaseTexture(m_2b4, 1);
    g_pApp_4bc9d0->m_19c->ReleaseTexture(m_2bc, 1);
    g_pApp_4bc9d0->m_19c->ReleaseTexture(m_2c0, 1);
    g_pApp_4bc9d0->m_19c->ReleaseTexture(m_2c8, 1);
    g_pApp_4bc9d0->m_19c->ReleaseTexture(m_2b8, 1);
}

// 0x0043a8c0 (159 B): EEntity_43a8c0::CopyTransform
struct EVec3_43a8c0 { float x, y, z; };
struct EMat4_43a8c0 { int m[16]; };
struct EBox_43a8c0 { int m[6]; };
struct EState_43a8c0 {
    int m_0;
    int m_4;
    EVec3_43a8c0 m_8;
    unsigned char m_pad14[0xc];
    EMat4_43a8c0 m_20;
    EVec3_43a8c0 m_60;
    unsigned char m_pad6c[0x18];
    EBox_43a8c0 m_84;
};
struct EEntity_43a8c0 {
    unsigned char m_pad0[0x1c];
    EBox_43a8c0 m_1c;
    unsigned char m_pad34[0x9c - 0x34];
    EVec3_43a8c0 m_9c;
    unsigned char m_pada8[8];
    EMat4_43a8c0 m_b0;
    unsigned char m_padf0[0x1b0 - 0xf0];
    EVec3_43a8c0 m_1b0;
    EEntity_43a8c0 *CopyTransform(const EState_43a8c0 *st);
};
EEntity_43a8c0 *EEntity_43a8c0::CopyTransform(const EState_43a8c0 *st) // 0x0043a8c0
{
    m_9c = st->m_8;
    EMat4_43a8c0 *dst = &m_b0;
    *dst = st->m_20;
    m_1b0 = st->m_60;
    m_1c = st->m_84;
    return this;
}

// 0x0060eda0 (250 B): EThoughtBubbleEntity_60eda0::ProcessFrame_ParticleFX
struct EApp_60eda0 {
    int GetCurrentControlHandlerId();
};
extern EApp_60eda0 *g_pApp_60eda0;
extern int g_levAct_60eda0;
struct EFX_60eda0 {
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(); virtual void V9(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40();
    virtual void Stop();
    virtual bool IsActive();
};
struct EThoughtBubbleEntity_60eda0 {
    unsigned char m_pad0[0x114];
    EFX_60eda0 *m_114;
    EFX_60eda0 *m_118;
    EFX_60eda0 *m_11c;
    EFX_60eda0 *m_120;
    bool IsCurrentAction(int act);
    void UpdateActive();
    void ProcessFrame_ParticleFX();
};
void EThoughtBubbleEntity_60eda0::ProcessFrame_ParticleFX() // 0x0060eda0
{
    bool isDefault = (g_pApp_60eda0->GetCurrentControlHandlerId() == 1) ? true : false;
    if (!isDefault && m_114->IsActive()) {
        m_114->Stop();
    }
    if (IsCurrentAction(g_levAct_60eda0)) {
        UpdateActive();
    } else {
        m_114->Stop();
        m_118->Stop();
        m_11c->Stop();
        m_120->Stop();
    }
}

// 0x0041ed00 (270 B): EObjDesc_41ed00::Read
struct EStream_41ed00 {
    virtual void V0();
    virtual void V1();
    virtual void ReadBytes(void *dst, int len);
    char *ReadString(int tag);
};
extern void RemoveExtCall_41ed00(char *s);
extern float g_scale_41ed00;
struct EVec3S_41ed00 {
    float x, y, z;
    void Scale(float s);
};
struct EObjDesc_41ed00 {
    char *m_0;
    char *m_4;
    char *m_8;
    EVec3S_41ed00 m_c;
    EVec3S_41ed00 m_18;
    EVec3S_41ed00 m_24;
    int m_30;
    int m_34;
    int m_38;
    bool Read(EStream_41ed00 *s, unsigned int ver);
};
bool EObjDesc_41ed00::Read(EStream_41ed00 *s, unsigned int ver) // 0x0041ed00
{
    m_0 = s->ReadString(0x1a);
    m_4 = s->ReadString(0x1a);
    RemoveExtCall_41ed00(m_4);
    int hasExtra;
    s->ReadBytes(&hasExtra, 4);
    if (hasExtra) {
        m_8 = s->ReadString(0x1a);
    }
    s->ReadBytes(&m_c, 0xc);
    s->ReadBytes(&m_18, 0xc);
    s->ReadBytes(&m_24, 0xc);
    m_18.Scale(g_scale_41ed00);
    s->ReadBytes(&m_38, 4);
    if (ver < 0x12f) {
        return true;
    }
    s->ReadBytes(&m_30, 4);
    s->ReadBytes(&m_34, 4);
    return true;
}

// 0x0061faa0 (290 B): EUserInterfaceManager_61faa0::SaveProfile
struct EProfMenu_61faa0 {
    unsigned char m_pad0[0x238];
    bool m_238;
    void SendLevelMsg(const char *msg, int arg);
};
struct EDlgSys_61faa0 {
    int ShowMsg(const char *txt, int a, int b, int c);
};
struct ESaveMgr_61faa0 {
    void Create(int idx, const char *name);
};
struct EApp_61faa0 {
    unsigned char m_pad0[0x88c4];
    EProfMenu_61faa0 *m_88c4;
    unsigned char m_pad88c8[0x88d8 - 0x88c8];
    EDlgSys_61faa0 *m_88d8;
    unsigned char m_pad88dc[0x8c80 - 0x88dc];
    ESaveMgr_61faa0 *m_8c80;
    unsigned char m_pad8c84[0x989a - 0x8c84];
    char m_levelName[16];
    const char *GetText(const char *key);
};
extern EApp_61faa0 *g_pApp_61faa0;
struct EUserInterfaceManager_61faa0 {
    unsigned char m_pad0[0xc5];
    bool m_c5;
    unsigned char m_padc6[2];
    float m_c8;
    int m_cc;
    float m_d0;
    unsigned char m_padd4[0x1d4 - 0xd4];
    int m_1d4;
    bool m_1d8;
    char m_name[0x100];
    void SaveProfile(int idx, const char *name);
};
void EUserInterfaceManager_61faa0::SaveProfile(int idx, const char *name) // 0x0061faa0
{
    const char *lvl = g_pApp_61faa0->m_levelName;
    if (_stricmp(lvl, "cabu") != 0) {
        return;
    }
    m_1d4 = idx;
    strncpy(m_name, name, 0xff);
    m_name[0xfe] = 0;
    if (g_pApp_61faa0->m_88c4->m_238) {
        g_pApp_61faa0->m_8c80->Create(m_1d4, m_name);
        g_pApp_61faa0->m_88c4->SendLevelMsg("ProfileCreated", 0);
    } else {
        m_1d8 = true;
        m_c5 = true;
        m_cc = g_pApp_61faa0->m_88d8->ShowMsg(g_pApp_61faa0->GetText("/GLZD434TO/"), 8, 0, 0);
        m_d0 = 800.0f;
        m_c8 = 350.0f;
    }
}

// 0x0064c6e0 (305 B): EKeyboardUI_64c6e0::Activate
struct EVec2Z_64c6e0 {
    float x, y;
    void Zero() { x = 0.0f; y = 0.0f; }
};
struct ESndSys_64c6e0 {
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual int LoadSound(const char *name);
};
struct EApp_64c6e0 {
    unsigned char m_pad0[0x198];
    ESndSys_64c6e0 *m_198;
};
extern EApp_64c6e0 *g_pApp_64c6e0;
extern float g_blinkRate_64c6e0;
extern void KeyCallback_64c6e0();
extern void SetKeyBindCallback_64c6e0(void (*cb)(), void *ctx);
struct EKeyboardUI_64c6e0 {
    char m_text[0x104];
    int m_104;
    unsigned char m_pad108[0x10];
    EVec2Z_64c6e0 m_118;
    float m_120;
    int m_124;
    float m_128;
    bool m_12c;
    unsigned char m_pad12d[3];
    int m_130;
    char m_buf[0x100];
    int m_234;
    int m_238;
    float m_23c;
    float m_240;
    bool m_244;
    unsigned char m_pad245[0x261 - 0x245];
    bool m_261;
    bool m_262;
    void Activate();
};
void EKeyboardUI_64c6e0::Activate() // 0x0064c6e0
{
    m_text[0] = 0;
    m_104 = 0;
    m_118.Zero();
    m_124 = 0;
    m_128 = g_blinkRate_64c6e0;
    m_12c = false;
    m_120 = g_blinkRate_64c6e0;
    m_buf[0] = 0;
    *(char *)&m_234 = 0;
    m_130 = -1;
    m_234 = g_pApp_64c6e0->m_198->LoadSound("ChalkWrite");
    m_238 = g_pApp_64c6e0->m_198->LoadSound("ChalkErase");
    m_244 = true;
    m_23c = 0.0f;
    m_240 = 0.0f;
    m_261 = false;
    m_262 = false;
    SetKeyBindCallback_64c6e0(KeyCallback_64c6e0, this);
}

// =========================================================================
// Batch 39: Large frame=8 Engine Functions (7 functions, +2,584 B)
// =========================================================================

// 0x006530c0 (275 B): EUIMenu_6530c0::ResetMouseOverSelections
struct ESubSel_6530c0 {
    unsigned char m_pad0[0x114];
    int m_114;
};
struct ESubNote_6530c0 {
    unsigned char m_pad0[0x10];
    int m_10;
};
struct EJournal_6530c0 {
    unsigned char m_pad0[0x114];
    int m_114;
    unsigned char m_pad118[0x158 - 0x118];
    ESubSel_6530c0 *m_158;
    int m_15c;
    ESubSel_6530c0 *m_160;
    ESubSel_6530c0 *m_164;
    unsigned char m_pad168[0x188 - 0x168];
    ESubNote_6530c0 *m_188;
};
struct EProfPage_6530c0 {
    unsigned char m_pad0[0x234];
    int m_234;
    unsigned char m_pad238[0xc];
    int m_244;
};
struct EArr_6530c0 {
    unsigned char m_pad0[0x10];
    int m_count;
    bool HasItems() { return m_count > 0; }
};
struct EPool_6530c0 {
    int m_0;
    int m_4;
    EArr_6530c0 *m_8;
    void ClearAll();
};
struct EApp_6530c0 {
    unsigned char m_pad0[0x8238];
    void *m_activePage;
    unsigned char m_pad823c[0x88c4 - 0x823c];
    EProfPage_6530c0 *m_88c4;
    void *m_88c8;
    EProfPage_6530c0 *m_88cc;
    unsigned char m_pad88d0[0xc];
    EPool_6530c0 *m_88dc;
};
extern EApp_6530c0 *g_pApp_6530c0;
struct EUIMenu_6530c0 {
    unsigned char m_pad0[0x1d0];
    EJournal_6530c0 *m_1d0;
    void ResetMouseOverSelections();
};
void EUIMenu_6530c0::ResetMouseOverSelections() // 0x006530c0
{
    ESubNote_6530c0 *n = m_1d0->m_188;
    n->m_10 = -1;
    m_1d0->m_114 = -1;
    m_1d0->m_160->m_114 = -1;
    m_1d0->m_164->m_114 = -1;
    m_1d0->m_158->m_114 = -1;
    if (g_pApp_6530c0->m_88c4 == g_pApp_6530c0->m_activePage) {
        g_pApp_6530c0->m_88c4->m_234 = -1;
    }
    if (g_pApp_6530c0->m_88cc == g_pApp_6530c0->m_activePage) {
        g_pApp_6530c0->m_88cc->m_244 = -1;
    }
    if (g_pApp_6530c0->m_88dc->m_8->HasItems()) {
        g_pApp_6530c0->m_88dc->ClearAll();
    }
}

// 0x0043d5a0 (315 B): EMatProps_43d5a0::IsDefault
struct EMatProps_43d5a0 {
    float m_0, m_4, m_8, m_c;
    float m_10, m_14, m_18, m_1c;
    float m_20, m_24, m_28, m_2c, m_30;
    bool IsDefault();
};
bool EMatProps_43d5a0::IsDefault() // 0x0043d5a0
{
    return true
        && m_0 == 1.0 && m_4 == 1.0 && m_8 == 1.0 && m_c == 0.0
        && m_10 == 1.0 && m_14 == 1.0 && m_18 == 1.0 && m_1c == 1.0
        && m_20 == 0.0 && m_24 == 1.0 && m_28 == 0.0 && m_2c == 0.0 && m_30 == 0.0;
}

// 0x005e4d00 (342 B): WrapAnimTime_5e4d00
void WrapAnimTime_5e4d00(float *t, float *dir, int mode) // 0x005e4d00
{
    if (*t < 0.0) {
        switch (mode) {
        case 0:
            *t = 0.0f;
            break;
        case 1:
            while (*t < 0.0) {
                *t = (float)(*t + 1.0);
            }
            break;
        case 2:
            while (*t < 0.0) {
                *t = (float)(*t + 1.0);
            }
            *t = 1.0f - *t;
            *dir = -*dir;
            break;
        default:
            *t = 0.0f;
            break;
        }
    }
    if (*t > 1.0) {
        switch (mode) {
        case 0:
            *t = 1.0f;
            break;
        case 1:
            while (*t > 1.0) {
                *t = (float)(*t - 1.0);
            }
            break;
        case 2:
            while (*t > 1.0) {
                *t = (float)(*t - 1.0);
            }
            *t = 1.0f - *t;
            *dir = -*dir;
            break;
        default:
            *t = 1.0f;
            break;
        }
    }
}

// 0x00560d80 (377 B): ETKControlHandler_560d80::CleanupReferences
struct EEntDel_560d80 {
    unsigned char m_pad0[0x64];
    unsigned int m_flags;
    bool IsDeleted() { return (m_flags & 3) != 0; }
};
struct ETKControlHandler_560d80 {
    unsigned char m_pad0[0x230];
    EEntDel_560d80 *m_arr[3];
    EEntDel_560d80 *m_23c;
    void *m_240;
    EEntDel_560d80 *m_244;
    EEntDel_560d80 *m_248;
    unsigned char m_pad24c[0x268 - 0x24c];
    EEntDel_560d80 *m_268;
    void *m_26c;
    EEntDel_560d80 *m_270;
    void BasePrune();
    void CleanupReferences();
};
void ETKControlHandler_560d80::CleanupReferences() // 0x00560d80
{
    BasePrune();
    for (unsigned int i = 0; i < 3; i++) {
        if (m_arr[i] && m_arr[i]->IsDeleted()) {
            m_arr[i] = 0;
        }
    }
    if (m_23c && m_23c->IsDeleted()) {
        m_23c = 0;
    }
    if (m_244 && m_244->IsDeleted()) {
        m_244 = 0;
    }
    if (m_248 && m_248->IsDeleted()) {
        m_248 = 0;
    }
    if (m_268 && m_268->IsDeleted()) {
        m_268 = 0;
    }
    if (m_270 && m_270->IsDeleted()) {
        m_270 = 0;
    }
}

// 0x0048c8a0 (394 B): EBlendAnim_48c8a0::updateBlend
struct EAnimData_48c8a0 {
    int m_0;
    int m_4;
    float m_len;
    bool m_once;
};
struct EBlendAnim_48c8a0 {
    EAnimData_48c8a0 *m_anim;
    unsigned char m_pad4[0x100];
    float m_104;
    float m_108;
    bool m_10c;
    bool m_10d;
    bool m_10e;
    bool m_10f;
    int m_110;
    float m_114;
    float m_118;
    void updateBlend(float dt);
};
void EBlendAnim_48c8a0::updateBlend(float dt) // 0x0048c8a0
{
    if (m_108 < 0.0 || m_104 < m_108) {
        dt = m_104;
    }
    if (!m_10c) {
        if (m_114 > 0.0) {
            m_118 -= m_114 * dt;
        } else {
            m_118 -= dt * 10.0;
        }
        if (m_118 < 0.0) {
            m_118 = 0.0f;
        }
    } else if (m_10f && m_118 < 1.0) {
        m_118 += m_114 * dt;
        if (m_118 > 1.0) {
            m_10f = false;
            m_118 = 1.0f;
        }
    }
    bool once = m_anim->m_once;
    if (once && m_104 >= m_anim->m_len && !m_10d) {
        m_10e = true;
        m_10c = false;
    }
}

// 0x00559de0 (436 B): EScriptTextManager_559de0::AdjustLine2
struct EVec2_559de0 { float x, y; };
struct EVec3_559de0 { float x, y, z; };
struct EHUDText_559de0 {
    int m_id;
    char m_text[0x100];
    float m_104;
    float m_108;
    float m_10c;
    float m_110;
    unsigned char m_pad114[0x10];
    float m_124;
    float m_128;
    float m_12c;
    float m_130;
    float m_134;
    float m_138;
    float m_13c;
};
struct EHUDTextArr_559de0 {
    EHUDText_559de0 *ElementTryToGet(int id);
};
struct EApp_559de0 {
    const char *GetText(const char *key);
};
extern EApp_559de0 *g_pApp_559de0;
struct EScriptTextManager_559de0 {
    EHUDTextArr_559de0 *m_arr;
    int *m_ids;
    void AdjustLine2(int idx, const EVec2_559de0 &pos, const EVec2_559de0 &scale, const EVec3_559de0 &c1, const EVec3_559de0 &c2, const char *key);
};
void EScriptTextManager_559de0::AdjustLine2(int idx, const EVec2_559de0 &pos, const EVec2_559de0 &scale, const EVec3_559de0 &c1, const EVec3_559de0 &c2, const char *key) // 0x00559de0
{
    EHUDText_559de0 *t = m_arr->ElementTryToGet(m_ids[idx]);
    if (!t) {
        return;
    }
    if (pos.x >= 0.0) t->m_104 = pos.x;
    if (pos.y >= 0.0) t->m_108 = pos.y;
    if (scale.x >= 0.0) t->m_10c = scale.x;
    if (scale.y >= 0.0) t->m_110 = scale.y;
    if (c1.x >= 0.0) t->m_124 = c1.x;
    if (c1.y >= 0.0) t->m_128 = c1.y;
    if (c1.z >= 0.0) t->m_12c = c1.z;
    if (c2.x >= 0.0) t->m_134 = c2.x;
    if (c2.y >= 0.0) t->m_138 = c2.y;
    if (c2.x >= 0.0) t->m_13c = c2.z;
    if (key) {
        strncpy(t->m_text, g_pApp_559de0->GetText(key), 0xff);
        t->m_text[0xfe] = 0;
    }
}

// 0x00655620 (445 B): EUIMenu_655620::ItemSelected
struct EProfPage_655620 {
    unsigned char m_pad0[0x234];
    int m_234;
    void Cancel();
};
struct EApp_655620 {
    unsigned char m_pad0[0x8238];
    void *m_activePage;
    unsigned char m_pad823c[0x88c4 - 0x823c];
    EProfPage_655620 *m_88c4;
    unsigned char m_pad88c8[0x9579 - 0x88c8];
    bool m_9579;
};
extern EApp_655620 *g_pApp_655620;
struct EMenuBase_655620 {
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8();
    virtual void V9_Close();
    unsigned char m_pad4[0x130 - 4];
    bool m_130;
    unsigned char m_pad131[0x1dc - 0x131];
    bool m_1dc;
    unsigned char m_pad1dd[0x764 - 0x1dd];
    bool m_764;
    bool IsReady() { return m_764; }
    void Open();
};
struct EUIMenu_655620 {
    int m_mode;
    unsigned char m_pad4[0x1c8 - 4];
    EMenuBase_655620 *m_1c8;
    EMenuBase_655620 *m_1cc;
    EMenuBase_655620 *m_1d0;
    bool m_1d4;
    void ResetIdle();
    bool ItemSelected(bool isBack, bool allowClose);
};
bool EUIMenu_655620::ItemSelected(bool isBack, bool allowClose) // 0x00655620
{
    if (g_pApp_655620->m_88c4 == g_pApp_655620->m_activePage && g_pApp_655620->m_88c4->m_234 != -1) {
        g_pApp_655620->m_88c4->Cancel();
        return true;
    }
    if (isBack) {
        if (m_mode == 1) {
            bool locked = m_1d0->m_1dc;
            if (!locked) {
                m_1d0->V9_Close();
                return true;
            } else {
                return false;
            }
        } else if (m_mode == 2) {
            m_1c8->V9_Close();
            m_1d4 = true;
            return true;
        }
    } else {
        if (!g_pApp_655620->m_9579) {
            if (allowClose && !m_1cc->m_130 && m_1cc->IsReady()) {
                m_1cc->m_130 = true;
            } else if (m_1cc->m_130) {
                m_1cc->V9_Close();
            } else {
                m_1cc->Open();
            }
        } else if (m_1cc->m_130) {
            m_1cc->V9_Close();
        }
        return true;
    }
    ResetIdle();
    return false;
}

// =========================================================================
// Batch 40: Mega-function byte surge (~3.9 KB across 8 functions)
// =========================================================================

// --- 0x005dbdd0 (235 B): ESayLineDisplayManager_5dbdd0::ESayLineDisplayManager_5dbdd0 ---
struct EPathFollowerBase_5dbdd0 {
    unsigned char m_pad0[0xd];
    unsigned char m_d;
    unsigned char m_pad1[0x2];
    int m_10;
    unsigned char m_pad2[0x10];
    EPathFollowerBase_5dbdd0(int a, int b);
};

struct EPathSub_5e1ed0 {
    unsigned char m_pad[0xc];
    EPathSub_5e1ed0(int a, int b);
};

struct EPathArr_45a480 {
    unsigned char m_pad[0xc];
    EPathArr_45a480(int a, int b);
};

struct EPathObj_5dbdd0 {
    int m_0;
    EPathObj_5dbdd0();
};

struct ESayLineDisplayManager_5dbdd0 : EPathFollowerBase_5dbdd0 {
    EPathSub_5e1ed0 m_24;
    EPathArr_45a480 m_30;
    int m_3c;
    int m_40;
    unsigned char m_44[0x3c];
    int m_80;
    float m_84;
    float m_88;
    float m_8c;
    float m_90;
    int m_94;
    int m_98;
    int m_9c;
    unsigned char m_a0;
    unsigned char m_padA1[3];
    float m_a4;
    int m_a8;
    unsigned char m_ac;
    unsigned char m_padAd[0xf];
    EPathObj_5dbdd0 m_bc;

    void Init_5ddfb0();
    ESayLineDisplayManager_5dbdd0();
};

ESayLineDisplayManager_5dbdd0::ESayLineDisplayManager_5dbdd0()
    : EPathFollowerBase_5dbdd0(0, 0),
      m_24(0, 0),
      m_30(0, 0) {
    memset(m_44, 0, 0x3c);
    m_3c = 0;
    m_40 = 0;
    m_84 = 0.0f;
    m_8c = 0.0f;
    m_90 = 0.0f;
    m_94 = 0;
    m_88 = 0.0f;
    m_98 = 0;
    m_a0 = 0;
    m_a4 = 0.0f;
    m_ac = 0;
    m_10 = 0;
    Init_5ddfb0();
    m_d = 0;
}

// --- 0x004acbe0 (449 B): EPartBuf_4acbe0::PopParticle (#114) ---
struct EPartS64_4acbe0 { int d[16]; };
struct EPartS48_4acbe0 { int d[12]; };
struct EPartS32_4acbe0 { int d[8]; };
struct EPartS40_4acbe0 { int d[10]; };
struct EPartS20_4acbe0 { int d[5]; };
struct EPartS28_4acbe0 { int d[7]; };
struct EPartS12_4acbe0 { int d[3]; };

struct EPartBuf_4acbe0 {
    unsigned char m_pad0[0x6c];
    EPartS20_4acbe0 *m_6c;
    EPartS32_4acbe0 *m_70;
    EPartS64_4acbe0 *m_74;
    EPartS28_4acbe0 *m_78;
    EPartS40_4acbe0 *m_7c;
    EPartS48_4acbe0 *m_80;
    EPartS12_4acbe0 *m_84;
    unsigned char m_pad88[0x1c];
    int m_a4;
    int m_a8;
    int m_ac;
    int m_b0;
    unsigned char m_padB4[0x4c];
    float m_100;
    float m_104;
    unsigned char m_pad108[0x18];
    unsigned int m_120;

    void PopParticle(void *outA, void *outB, EPartS12_4acbe0 *outVel);
};

extern const float kEps_4acbe0;

void EPartBuf_4acbe0::PopParticle(void *outA, void *outB, EPartS12_4acbe0 *outVel) {
    if (m_104 - m_100 > kEps_4acbe0 || (m_120 & 0x20000)) {
        if (m_120 & 0x20) {
            *(EPartS64_4acbe0 *)outA = m_74[m_b0];
            *(EPartS48_4acbe0 *)outB = m_80[m_b0];
        } else if (m_120 & 0x800) {
            *(EPartS32_4acbe0 *)outA = m_70[m_b0];
            *(EPartS40_4acbe0 *)outB = m_7c[m_b0];
        } else {
            *(EPartS20_4acbe0 *)outA = m_6c[m_b0];
            *(EPartS28_4acbe0 *)outB = m_78[m_b0];
        }
        if (outVel) {
            *outVel = m_84[m_b0];
        }
    }
    m_a8--;
    m_b0++;
    if (m_b0 >= m_a4) {
        m_b0 -= m_a4;
    }
}

// --- 0x00465680 (350 B): Win32 Localization ---
extern "C" {
__declspec(dllimport) void *__stdcall GetModuleHandleA(const char *lpModuleName);
__declspec(dllimport) int __stdcall LoadStringA(void *hInstance, unsigned int uID, char *lpBuffer, int nBufferMax);
}

extern int g_lang_465680;
extern char g_locBuf0_465680[0x1000];
extern char g_locBuf1_465680[0x1000];
extern char g_locBuf2_465680[0x1000];
extern char *g_pLocStr0_465680;
extern char *g_pLocStr1_465680;
extern char *g_pLocStr2_465680;

void LoadLocalizedStrings_465680(int lang) {
    g_lang_465680 = lang;
    switch (g_lang_465680) {
    case 0:
        LoadStringA(GetModuleHandleA(0), 0x6f, g_locBuf0_465680, 0x1000);
        LoadStringA(GetModuleHandleA(0), 0x6d, g_locBuf1_465680, 0x1000);
        LoadStringA(GetModuleHandleA(0), 0x6e, g_locBuf2_465680, 0x1000);
        break;
    case 1:
        LoadStringA(GetModuleHandleA(0), 0xd3, g_locBuf0_465680, 0x1000);
        LoadStringA(GetModuleHandleA(0), 0xd1, g_locBuf1_465680, 0x1000);
        LoadStringA(GetModuleHandleA(0), 0xd2, g_locBuf2_465680, 0x1000);
        break;
    case 2:
        LoadStringA(GetModuleHandleA(0), 0x137, g_locBuf0_465680, 0x1000);
        LoadStringA(GetModuleHandleA(0), 0x135, g_locBuf1_465680, 0x1000);
        LoadStringA(GetModuleHandleA(0), 0x136, g_locBuf2_465680, 0x1000);
        break;
    }
    g_pLocStr0_465680 = g_locBuf0_465680;
    g_pLocStr1_465680 = g_locBuf1_465680;
    g_pLocStr2_465680 = g_locBuf2_465680;
}

// --- 0x0062b5e0 (423 B) & 0x0062b790 (420 B): EInGamePage_62b5e0::IncrementTabSelectionColumn / MoveLeft (#112) ---
struct ESoundMgr_62b5e0 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void PlaySound(int snd, int a, int b);
};

struct ESaveMgr_62b5e0 {
    void Refresh_5336b0();
};

struct EApp_62b5e0 {
    unsigned char m_pad0[0x198];
    ESoundMgr_62b5e0 *m_198;
    unsigned char m_pad1[0x811a];
    unsigned char m_82b6;
    unsigned char m_82b7;
    unsigned char m_pad2[0xce8];
    ESaveMgr_62b5e0 *m_8fa0;
};

extern EApp_62b5e0 *g_pApp_62b5e0;

struct EJournalPage_62b5e0 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3_Next();
    virtual void V4_Prev();
    virtual void V5_Right();
    virtual void V6_Left();
    virtual void V7();
    virtual void V8_Refresh();
};

struct EInGamePage_62b5e0 {
    unsigned char m_pad0[0xfa];
    unsigned char m_fa;
    unsigned char m_pad1[5];
    EJournalPage_62b5e0 *m_100;
    unsigned char m_pad2[0x34];
    int m_138;
    unsigned char m_pad3[0x4c];
    EJournalPage_62b5e0 *m_188;
    unsigned char m_pad4[4];
    EJournalPage_62b5e0 *m_190;
    unsigned char m_pad5[8];
    int m_19c;
    unsigned char m_1a0;
    unsigned char m_pad6[3];
    float m_1a4;
    unsigned char m_pad7[0x34];
    unsigned char m_1dc;
    unsigned char m_pad8[3];
    int m_1e0;

    void IncrementTabSelectionColumn();
    void DecrementTabSelectionColumn();
};

void EInGamePage_62b5e0::IncrementTabSelectionColumn() {
    if (m_1dc) {
        return;
    }
    bool switchTab = true;
    if (g_pApp_62b5e0->m_82b7) {
        switchTab = true;
    }
    if (m_100 == (EJournalPage_62b5e0 *)this) {
        if (!switchTab) {
            m_188->V3_Next();
            return;
        }
        int prevTab = m_19c;
        if (m_fa) {
            m_19c = (m_19c + 1) % m_1e0;
            g_pApp_62b5e0->m_198->PlaySound(m_138, 0, 0);
        } else if (m_19c < m_1e0 - 1) {
            m_19c = m_19c + 1;
            g_pApp_62b5e0->m_198->PlaySound(m_138, 0, 0);
        }
        m_1a4 = 0.0f;
        m_1a0 = 1;
        if (m_19c != prevTab && m_19c == 5) {
            g_pApp_62b5e0->m_8fa0->Refresh_5336b0();
            m_190->V8_Refresh();
        }
    } else {
        m_100->V5_Right();
    }
}

void EInGamePage_62b5e0::DecrementTabSelectionColumn() {
    if (m_1dc) {
        return;
    }
    bool switchTab = true;
    if (g_pApp_62b5e0->m_82b6) {
        switchTab = true;
    }
    if (m_100 == (EJournalPage_62b5e0 *)this) {
        if (!switchTab) {
            m_188->V4_Prev();
            return;
        }
        int prevTab = m_19c;
        if (m_fa) {
            m_19c = (m_19c + m_1e0 - 1) % m_1e0;
            g_pApp_62b5e0->m_198->PlaySound(m_138, 0, 0);
        } else if (m_19c > 0) {
            m_19c = m_19c - 1;
            g_pApp_62b5e0->m_198->PlaySound(m_138, 0, 0);
        }
        m_1a4 = 0.0f;
        m_1a0 = 0;
        if (m_19c != prevTab && m_19c == 5) {
            g_pApp_62b5e0->m_8fa0->Refresh_5336b0();
            m_190->V8_Refresh();
        }
    } else {
        m_100->V6_Left();
    }
}

// --- 0x006491f0 (930 B): EKidBrainPage_6491f0::StartUp (#112) ---
struct EKidBrainVec2_6491f0 {
    float x, y;
    void Set(float x_, float y_) {
        x = x_;
        y = y_;
    }
};

struct EKidBrainEntry_6491f0 {
    int d[0x82];
    EKidBrainEntry_6491f0(const char *name, const char *locId);
};

struct EKidBrainPage_6491f0 {
    unsigned char m_pad0[0xe4];
    int m_e4;
    EKidBrainVec2_6491f0 m_e8;
    unsigned char m_padF0[0x54];
    EKidBrainEntry_6491f0 m_entries[19];

    void SetNumItems(int n) { m_e4 = n - 1; }
    void SetTitle(const char *t);
    void SetName(const char *n);
    void SetOwner(void *owner);
    void StartUp(void *owner);
};

void EKidBrainPage_6491f0::StartUp(void *owner) {
    SetNumItems(0);
    m_e8.Set(0.0f, 0.0f);
    SetTitle("IngameMenu");
    SetName("KidBrainMenu");
    m_entries[0] = EKidBrainEntry_6491f0("bobby", "/GLZD530TO/");
    m_entries[1] = EKidBrainEntry_6491f0("dogen", "/GLZD531TO/");
    m_entries[2] = EKidBrainEntry_6491f0("benny", "/GLZD532TO/");
    m_entries[3] = EKidBrainEntry_6491f0("elka", "/GLZD533TO/");
    m_entries[4] = EKidBrainEntry_6491f0("kitty", "/GLZD534TO/");
    m_entries[5] = EKidBrainEntry_6491f0("chloe", "/GLZD535TO/");
    m_entries[6] = EKidBrainEntry_6491f0("franke", "/GLZD536TO/");
    m_entries[7] = EKidBrainEntry_6491f0("jt", "/GLZD537TO/");
    m_entries[8] = EKidBrainEntry_6491f0("quentin", "/GLZD538TO/");
    m_entries[9] = EKidBrainEntry_6491f0("vernon", "/GLZD539TO/");
    m_entries[10] = EKidBrainEntry_6491f0("milka", "/GLZD540TO/");
    m_entries[11] = EKidBrainEntry_6491f0("crystal", "/GLZD541TO/");
    m_entries[12] = EKidBrainEntry_6491f0("clem", "/GLZD542TO/");
    m_entries[13] = EKidBrainEntry_6491f0("nils", "/GLZD543TO/");
    m_entries[14] = EKidBrainEntry_6491f0("maloof", "/GLZD544TO/");
    m_entries[15] = EKidBrainEntry_6491f0("mikhail", "/GLZD545TO/");
    m_entries[16] = EKidBrainEntry_6491f0("phoebe", "/GLZD546TO/");
    m_entries[17] = EKidBrainEntry_6491f0("elton", "/GLZD547TO/");
    m_entries[18] = EKidBrainEntry_6491f0("chops", "/GLZD548TO/");
    SetOwner(owner);
}
#endif




















