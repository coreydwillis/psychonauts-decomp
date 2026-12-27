// Script functions, file name made up.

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

class ERBConstantForce : public ERBAffector {
public:
    ERBConstantForce() : m_force(g_zeroVector) {}
    virtual void Vf00();

    EVec3 m_force;                // 0x04
};

class ERBSpring : public ERBAffector {
public:
    char pad4[0x18 - 4];
    EVec3 m_worldPos;             // 0x18
};

class ERBTorqueSpring : public ERBAffector {
public:
    char pad4[0xc - 4];
    EQuat m_restRot;                // 0x0c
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

// Constants the original gets from shared headers. Every file that includes them
// has its own copy, set up by a dynamic initializer at startup.
static const double PI = 3.14159265358979323846;
static const double DEG_TO_RAD = PI / 180.0;
static const float DEG_TO_RAD_F = (float)DEG_TO_RAD;

EClassInfo EMoverEntity::s_class("EMoverEntity", -2, &EMoverEntity::Create, &EMeshEntity::s_class);

LUA_FUNCTION(MoverReset)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EMoverEntity *mover = (EMoverEntity *)GetEntityArg(L, 1, false, &EMoverEntity::s_class);
    if (!mover)
        return 0;
    mover->GetPhysics()->ResetBody();
    ERigidBody *pSys = &mover->GetPhysics()->m_rb;
    pSys->ClearAffectors();
    return 0;
}

LUA_FUNCTION(MoverSetMass)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EMoverEntity *mover = (EMoverEntity *)GetEntityArg(L, 1, false, &EMoverEntity::s_class);
    float m = GetNumberArg(L, 2, false);
    if (!mover)
        return 0;
    mover->GetPhysics()->SetMass(m);
    return 0;
}

LUA_FUNCTION(MoverCalculateMassDistribution)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EMoverEntity *mover = (EMoverEntity *)GetEntityArg(L, 1, false, &EMoverEntity::s_class);
    int k = (int)GetNumberArg(L, 2, false);
    if (!mover)
        return 0;
    mover->GetPhysics()->CalculateMassDistribution(k);
    return 0;
}

LUA_FUNCTION_TODO(MoverAddSpring)

LUA_FUNCTION(MoverSetSpringWorldPos)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 5, 5))
        return 0;
    EMoverEntity *mover = (EMoverEntity *)GetEntityArg(L, 1, false, &EMoverEntity::s_class);
    if (!mover)
        return 0;
    ERigidBody *pSys = &mover->GetPhysics()->m_rb;
    int k = (int)GetNumberArg(L, 2, false);
    EVec3 goalPos(GetNumberArg(L, 3, false), GetNumberArg(L, 4, false), GetNumberArg(L, 5, false));
    ERBSpring *pSpring = (ERBSpring *)pSys->m_affectors[k];
    pSpring->m_worldPos = goalPos;
    return 0;
}

LUA_FUNCTION_TODO(MoverAddTorqueSpring)

LUA_FUNCTION(MoverSetTorqueSpringRestOrientation)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 5, 5))
        return 0;
    EMoverEntity *mover = (EMoverEntity *)GetEntityArg(L, 1, false, &EMoverEntity::s_class);
    if (!mover)
        return 0;
    ERigidBody *pSys = &mover->GetPhysics()->m_rb;
    int k = (int)GetNumberArg(L, 2, false);
    EVec3 rotAngles(GetNumberArg(L, 3, false), GetNumberArg(L, 4, false), GetNumberArg(L, 5, false));
    ERBTorqueSpring *pSpring = (ERBTorqueSpring *)pSys->m_affectors[k];
    EQuat restRot(0.0f, 0.0f, 0.0f, 1.0f);
    restRot.FromEuler(rotAngles);
    pSpring->m_restRot = restRot;
    return 0;
}

LUA_FUNCTION(MoverAddForceAffector)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EMoverEntity *mover = (EMoverEntity *)GetEntityArg(L, 1, false, &EMoverEntity::s_class);
    if (!mover)
        return 0;
    ERigidBody *pSys = &mover->GetPhysics()->m_rb;
    int nId = pSys->AddAffector(new ERBConstantForce());
    lua_pushint(L, nId);
    return 1;
}

LUA_FUNCTION_TODO(MoverAddWaterSpring)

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

LUA_FUNCTION(MoverSetDebug)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EMoverEntity *mover = (EMoverEntity *)GetEntityArg(L, 1, false, &EMoverEntity::s_class);
    bool bDebug = GetNumberArg(L, 2, false) != 0;
    mover->GetPhysics()->m_debug = bDebug;
    return 0;
}
