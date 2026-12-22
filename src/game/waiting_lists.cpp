// Lists of objects that wait for an update or to be deleted. Function names are
// provisional.
#include "engine.h"
#include "classes.h"

// EPhysics has virtual functions, but engine.h does not declare them yet.
struct EPhysicsVirtuals {
    virtual void Unknown0();
    virtual void Unknown4();
    virtual void Unknown8();
    virtual void Unknownc();
    virtual void Unknown10();
    virtual void Unknown14();
    virtual void Unknown18();
    virtual void Unknown1c();
    virtual void Unknown20();
    virtual void Unknown24();
    virtual void Update(float dt);
};

typedef TArray<EPhysics *> EPhysicsArray;
EPhysicsArray g_updatedPhysics(0, false);   // 0x00786ad8; 0x006ef210, 0x006fbc60

// Updates every waiting object, then empties the list.
void UpdateWaitingPhysics() // 0x00467e50
{
    float dt = g_game->m_frameSecs;
    for (TArrayIterator<EPhysics *> it(g_updatedPhysics); it.IsValid(); it.Next()) {
        it.Get()->SetMode(0x200000, false);
        ((EPhysicsVirtuals *)it.Get())->Update(dt);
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
struct EPhysicsMode80 {
    void UpdateMode80(EPhysics *physics, bool on);  // 0x0040cd90, provisional name
};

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
        m_58->UpdateMode80(this, true);
        break;
    }
}

void GameApp::DeleteLater(EEntity *entity) // 0x004fa190
{
    if (entity) {
        if (entity->IsDeleted())
            return;
        m_deletedEntities[m_deletedEntities.AddNew()] = entity;
        ((EEntityVirtuals *)entity)->OnDelete();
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
