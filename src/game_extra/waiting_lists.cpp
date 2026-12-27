// Lists of objects that wait for an update or to be deleted. Function names are
// provisional.
#include "engine.h"
#include "classes.h"
#include "scene.h"
#include "tri_cache.h"

typedef TArray<EPhysics *> EPhysicsArray;
EPhysicsArray g_updatedPhysics(0, false);   // 0x00786ad8; 0x006ef210, 0x006fbc60

// Updates every waiting object, then empties the list.
void UpdateWaitingPhysics() // 0x00467e50
{
    float dt = g_game->m_frameSecs;
    for (TArrayIterator<EPhysics *> it(g_updatedPhysics); it.IsValid(); it.Next()) {
        it.Get()->SetMode(0x200000, false);
        it.Get()->Simulate(dt);
    }
    g_updatedPhysics.SetCount(0, false);
}

// Has the object updated at the end of the frame, once.
void EPhysics::RegisterPostprocess() // 0x00467ef0
{
    if (!IsPhysFlagSet(0x200000)) {
        SetMode(0x200000, true);
        g_updatedPhysics.Add(this);
    }
}

extern TArray<EEntity *> g_mode8Entities;   // 0x00786acc, provisional name

void EPhysics::_SetFlag(int mode) // 0x0046b9e0
{
    if (mode & m_physFlags)
        return;
    m_physFlags |= mode;
    switch (mode) {
    case 8: {
        EEntity *entity = m_entity;
        g_mode8Entities[g_mode8Entities.AddNew()] = entity;
        break;
    }
    case 1:
        if (!m_collideType)
            m_physFlags &= ~1;
        UpdateCollision();
        break;
    case 4:
        m_physFlags &= ~0x60000;
        break;
    case 0x80:
        m_scene->RefreshTriggersFor(this, true);
        break;
    }
}


extern int g_physicsUpdatesBlocked;         // 0x00786ac0, provisional name

// Tells the collision space of the domain that the shape or the position is new.
void EPhysics::UpdateCollision() // 0x0046bb80
{
    if (!g_physicsUpdatesBlocked)
        GetEntity()->GetScene()->Update(m_entity);
}

// Up to three spheres. One sphere at the origin has a simpler collision type.
void EPhysics::SetCollision(const ECollideSphere *spheres, int count) // 0x0046b6b0
{
    m_numSpheres = count < 3 ? count : 3;
    m_collideType = 3;
    for (int i = 0; i < m_numSpheres; i++)
        m_spheres[i] = spheres[i];
    if (m_numSpheres == 1 && m_spheres[0].m_center == EVec3(0.0f, 0.0f, 0.0f))
        m_collideType = 1;
    UpdateCollision();
}

void EPhysics::SetCollisionType(int type) // 0x0046b7d0
{
    if (m_collideType == 5)
        return;
    if (m_collideType == type)
        return;
    int old = m_collideType;
    m_collideType = type;
    if (m_physFlags & 1) {
        if (type == 4) {
            EAABB box;
            AddToTriCaches((EMeshEntity *)GetEntity(), GetBox(&box, 0));
        } else if (old == 4)
            EmptyTriCaches((EMeshEntity *)GetEntity());
    }
    UpdateCollision();
}

void EPhysics::onDomainSleep(bool sleeping) // 0x00466cf0
{
    if (!sleeping)
        UpdateCollision();
}

void EPhysics::_UnsetFlag(int mode) // 0x0046b8d0
{
    if (!(mode & m_physFlags))
        return;
    m_physFlags &= ~mode;
    switch (mode) {
    case 8: {
        bool found = false;
        for (TArrayIterator<EEntity *> it(g_mode8Entities); it.IsValid(); it.Next()) {
            if (it.Get() == GetEntity()) {
                it.RemoveLast();
                found = true;
                break;
            }
        }
        break;
    }
    case 1:
        while (m_firstOnGround)
            m_firstOnGround->SetBase(0, 0);
        SetBase(0, 0);
        UpdateCollision();
        break;
    case 0x80:
        m_scene->RefreshTriggersFor(this, false);
        break;
    }
}

// Takes deleted entities off the list.
void RemoveDeletedMode8Entities() // 0x0046d380, provisional name
{
    TArrayIterator<EEntity *> it(g_mode8Entities);
    while (it.IsValid()) {
        if (it.Get()->IsDeleted()) {
            it.Get()->GetPhysics()->m_physFlags &= ~8;
            it.Remove();
        } else
            it.Next();
    }
}

void GameApp::DelayedDelete(EEntity *entity) // 0x004fa190
{
    if (entity) {
        if (entity->IsDeleted())
            return;
        m_deletedEntities[m_deletedEntities.AddNew()] = entity;
        entity->InternalDelayedDelete();
    }
}

void GameApp::DelayedDelete(EScriptObject *so) // 0x004fa240
{
    EScriptObject *deleted;
    if (so->IsPendingKill())
        deleted = so;
    m_deletedObjects[m_deletedObjects.AddNew()] = so;
    so->DelayedDelete();
}

void EScriptObject::DelayedDelete() // 0x005caf30
{
    if (m_ref) {
        lua_unref(g_game->GetScriptManager()->GetState(), m_ref);
        m_ref = 0;
    }
    m_pendingKill = true;
}
