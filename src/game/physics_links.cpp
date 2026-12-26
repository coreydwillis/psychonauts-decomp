// How the physics of entities are linked: parents and children, and what stands
// on what. Most names are provisional.
#include "engine.h"
#include "classes.h"
#include "scene.h"
#include "tri_cache.h"

extern EScene g_noDomainScene;              // 0x00782fb4, the scene without a domain

struct EPhysicsWatcher {
    char pad0[4];
    EPhysics *m_owner;              // 0x04
    EPhysicsWatcher *m_next;        // 0x08
};

EPhysics *NewPhysics(EEntity *entity) // 0x004660a0
{
    return new EPhysics(entity);
}

// Takes the place of other: the matrix, the parent, the children, the ground and
// everything that stands on it.
void EPhysics::TakeOver(EPhysics *other) // 0x00466590
{
    m_scene = other->m_scene;
    SetMatrix(other->m_matrix, 0xb);
    m_gravityDir = other->m_gravityDir;
    m_triCache = other->m_triCache;
    other->m_triCache = 0;
    m_surfaceDistance = other->m_surfaceDistance;
    *(unsigned int *)&m_surface = *(unsigned int *)&other->m_surface;
    if (other->m_localMatrix) {
        m_localMatrix = other->m_localMatrix;
        other->m_localMatrix = 0;
        if (m_localMatrix)
            SetMode(0x400000, true);
    }
    for (EPhysics *child = other->m_firstChild; child; child = child->m_nextSibling)
        child->m_localMatrix->m_parent = this;
    m_firstChild = other->m_firstChild;
    other->m_firstChild = 0;
    SetGround(other->m_ground, true);
    if (other->m_ground)
        other->SetGround(0, false);
    while (other->m_firstOnGround)
        other->m_firstOnGround->SetGround(this, false);
    m_pushPriority = other->m_pushPriority;
    m_pushSpeed = other->m_pushSpeed;
    m_navGroup = other->m_navGroup;
}

void EPhysics::DetachFromParent() // 0x00466f10
{
    if (!m_localMatrix)
        return;
    EPhysics *parent = GetParent();
    Vector3 inherited = Vector3(parent->m_velocity) + Vector3(parent->m_animVelocity);
    m_velocity = inherited;
    m_splineDelta.Set(0.0f, 0.0f, 0.0f);
    EPhysics **cursor;
    for (cursor = &GetParent()->m_firstChild; *cursor; cursor = &(*cursor)->m_nextSibling) {
        if (*cursor == this)
            break;
    }
    *cursor = m_nextSibling;
    m_nextSibling = 0;
    delete m_localMatrix;
    m_localMatrix = 0;
    SetMode(0x400000, false);
    GetEntity()->m_parent = 0;
}

// Changes what this stands on. Refuses a ground that stands on this.
void EPhysics::SetGround(EPhysics *ground, bool quiet) // 0x00466850
{
    if (ground == m_ground)
        return;
    if (ground && ground->GetEntity()) {
        EEntity *entity = ground->m_entity;
        if (entity->HasFlag(4) || m_a4_4 && entity->HasFlag(8))
            return;
    }
    for (EPhysics *it = ground; it; it = it->m_ground) {
        if (it == this) {
            GetEntity()->GetName();
            ground->GetEntity()->GetName();
            return;
        }
    }
    EEntity *from = 0;
    EEntity *to = 0;
    if (m_ground) {
        from = m_ground->m_entity;
        if (from != (EEntity *)g_game->GetGameScript()) {
            EPhysics **link;
            for (link = &m_ground->m_firstOnGround; *link; link = &(*link)->m_nextOnGround) {
                if (*link == this)
                    break;
            }
            *link = m_nextOnGround;
            m_nextOnGround = 0;
            from->OnSupportingExit(GetEntity());
        }
        m_ground = 0;
    }
    if (ground) {
        to = ground->m_entity;
        m_ground = ground;
        if (to != (EEntity *)g_game->GetGameScript()) {
            m_nextOnGround = m_ground->m_firstOnGround;
            m_ground->m_firstOnGround = this;
            to->OnSupporting(GetEntity());
        }
    }
    GetEntity()->OnGroundChange(from, to, quiet);
}

void EPhysics::DetachChildren() // 0x00466db0
{
    while (m_firstChild)
        m_firstChild->DetachFromParent();
}

void EPhysics::OnDelete() // 0x004667d0
{
    DetachChildren();
    DetachFromParent();
    while (m_firstOnGround)
        m_firstOnGround->SetGround(0, false);
    SetGround(0, false);
    for (EPhysicsWatcher *w = m_firstWatcher; w; w = w->m_next)
        w->m_owner = 0;
    m_firstWatcher = 0;
}

void EPhysics::OnDomainChange(EDomain *from, EDomain *to) // 0x00466c50
{
    if (from)
        from->m_scene->Remove(GetEntity());
    m_scene = &g_noDomainScene;
    if (to) {
        m_scene = GetEntity()->GetDomain()->m_scene;
        m_scene->Add(GetEntity());
    }
    if (m_triCache)
        m_triCache->OnDomainChange(from, to);
}

static const float kMinMass = 0.001f;

void EPhysics::SetMass(float mass) // 0x0046de30
{
    m_mass = kMinMass < mass ? kMinMass : mass;
}

void EPhysics::Simulate(float ms) // 0x004690f0
{
    End_ProcessTouch();
}

