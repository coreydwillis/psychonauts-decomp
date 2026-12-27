// Script functions that src/game/mover_lua.cpp doesn't have. File name made up.

#include <malloc.h>
#include "engine.h"
#include "entity_types.h"
#include "luafunc.h"

// rigid body affectors, RTTI names
class ERBAffector {
public:
    POOL_ELEMENT_DELETE
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    ERBAffector() {}
    virtual void Vf00();
};

ERigidBody::~ERigidBody() // 0x005f5780
{
    ClearAffectors();
}

int ERigidBody::AddAffector(ERBAffector *affector) // 0x005f57b0
{
    int index = m_affectors.AddNew();
    m_affectors[index] = affector;
    return index;
}

void ERigidBody::ClearAffectors() // 0x005f5830
{
    for (TArrayIterator<ERBAffector *> it(m_affectors); it.IsValid(); it.Next())
        delete it.Get();
    m_affectors.Clear();
}

void EMoverPhysics::ResetBody() // 0x005ed150
{
    m_rb.ClearAffectors();
    m_contactIndex = -1;
}

static inline EVec3 TransformByMatrix(const EMat4 &m, const EVec3 &v)
{
    return m.TransformPoint(v);
}

LUA_FUNCTION(RelativeRazPos)
{
    EPlayerEntity *raz = g_game->m_playerControl;
    EPhysics *phys = raz->GetPhysics();
    EPhysics *ground = phys->m_ground;
    if (!ground)
        return 0;
    EVec3 pos = phys->GetPosition();
    EVec3 rel = TransformByMatrix(ground->m_matrix.RigidInverse(), pos);
    EEntity *ent = ground->m_entity;
    return 0;
}
