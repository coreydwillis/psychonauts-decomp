// Lists of objects that wait for an update or to be deleted. Function names are
// provisional.
#include "engine.h"
#include "classes.h"
#include "scene.h"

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
void EPhysics::UpdateLater() // 0x00467ef0
{
    if (!IsPhysFlagSet(0x200000)) {
        SetMode(0x200000, true);
        g_updatedPhysics.Add(this);
    }
}

extern TArray<EEntity *> g_mode8Entities;   // 0x00786acc, provisional name

void EPhysics::SetModeOn(int mode) // 0x0046b9e0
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
        UpdateMode1();
        break;
    case 4:
        m_physFlags &= ~0x60000;
        break;
    case 0x80:
        m_scene->UpdateTriggers(this, true);
        break;
    }
}

void RemoveMeshCollision(EEntity *entity);                      // 0x0040edd0, provisional name
void AddMeshCollision(EEntity *entity, const EAABB *box);       // 0x0040edf0, provisional name

extern int g_physicsUpdatesBlocked;         // 0x00786ac0, provisional name

// Tells the collision space of the domain that the shape or the position is new.
void EPhysics::UpdateMode1() // 0x0046bb80
{
    if (!g_physicsUpdatesBlocked)
        GetEntity()->GetScene()->UpdateEntity(m_entity);
}

// Up to three spheres. One sphere at the origin has a simpler collision type.
void EPhysics::SetCollideSpheres(const ECollideSphere *spheres, int count) // 0x0046b6b0
{
    m_numSpheres = count < 3 ? count : 3;
    m_collideType = 3;
    for (int i = 0; i < m_numSpheres; i++)
        m_spheres[i] = spheres[i];
    if (m_numSpheres == 1 && m_spheres[0].m_center == Vector3(0.0f, 0.0f, 0.0f))
        m_collideType = 1;
    UpdateMode1();
}

void EPhysics::SetCollideMode(int type) // 0x0046b7d0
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
            AddMeshCollision(GetEntity(), GetBox(&box, 0));
        } else if (old == 4)
            RemoveMeshCollision(GetEntity());
    }
    UpdateMode1();
}

void EPhysics::SetSleeping(bool sleeping) // 0x00466cf0
{
    if (!sleeping)
        UpdateMode1();
}

void EPhysics::SetModeOff(int mode) // 0x0046b8d0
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
            m_firstOnGround->SetGround(0, 0);
        SetGround(0, 0);
        UpdateMode1();
        break;
    case 0x80:
        m_scene->UpdateTriggers(this, false);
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

void GameApp::DeleteLater(EEntity *entity) // 0x004fa190
{
    if (entity) {
        if (entity->IsDeleted())
            return;
        m_deletedEntities[m_deletedEntities.AddNew()] = entity;
        entity->OnDelete();
    }
}

void GameApp::DeleteLater(EScriptObject *so) // 0x004fa240
{
    EScriptObject *deleted;
    if (so->IsPendingKill())
        deleted = so;
    m_deletedObjects[m_deletedObjects.AddNew()] = so;
    so->ReleaseTable();
}

void EScriptObject::ReleaseTable() // 0x005caf30
{
    if (m_ref) {
        lua_unref(g_game->GetScriptManager()->GetState(), m_ref);
        m_ref = 0;
    }
    m_pendingKill = true;
}
