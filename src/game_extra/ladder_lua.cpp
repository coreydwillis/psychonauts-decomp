// Script functions, file name made up.

#include <malloc.h>
#include "engine.h"
#include "entity_types.h"
#include "luafunc.h"

// control handler 15
class ELadderControlHandler : public EControlHandler {
public:
    EEntity *GetLadder() { return m_ladder; }

    EEntity *m_ladder;              // 0x230
    char pad234[0x290 - 0x234];
    float m_290;
    float m_294;
};


// Constants the original gets from shared headers. Every file that includes them
// has its own copy, set up by a dynamic initializer at startup.
static const float CONST_150 = 150.0f;
static const float CONST_50 = 50.0f;
static const float CONST_125 = CONST_150 - CONST_50 * 0.5f;

EClassInfo EPlayerEntity::s_class("EPlayerEntity", -2, &EPlayerEntity::Create, &EMeshEntity::s_class);

LUA_FUNCTION(PlayerGetLadderLSO)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EPlayerEntity *pEnt = (EPlayerEntity *)GetEntityArg(L, 1, false, &EPlayerEntity::s_class);
    if (!pEnt)
        return 0;
    ELadderControlHandler *pc = (ELadderControlHandler *)g_game->GetControlHandlerByType(15);
    PushEntity(L, pc->GetLadder(), false);
    float height = pc->m_294;
    float width = pc->m_290;
    lua_pushnumber(L, height);
    lua_pushnumber(L, width);
    return 3;
}

LUA_FUNCTION(PlayerSetLookTargetSearchDist)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EPlayerEntity *pEnt = (EPlayerEntity *)GetEntityArg(L, 1, false, &EPlayerEntity::s_class);
    float dist = GetNumberArg(L, 2, false);
    if (!pEnt)
        return 0;
    pEnt->m_lookTargetSearchDist = dist;
    return 0;
}

struct ESuckAnimState {
    char pad0[0xf];
    unsigned char m_0f_0 : 2;
    unsigned char m_suck : 2;
};

struct ESuckAnimHolder {
    char pad0[0x8];
    ESuckAnimState *m_state;
};

struct ESuckJoint {
    char pad0[0x38];
    ESuckAnimHolder *m_holder;
};

LUA_FUNCTION(PlayerGetSuckStatus_LLLL)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EPlayerEntity *i = (EPlayerEntity *)GetEntityArg(L, 1, false, &EPlayerEntity::s_class);
    EPhysics *u = i->GetPhysics();
    EMesh *f = i->GetMesh();
    EJoint **q = &f->m_joints[0];
    ESuckAnimHolder *g = ((ESuckJoint *)*q)->m_holder;
    ESuckAnimState *w = g->m_state;
    lua_pushint(L, u->GetStateFlag(0) != 0);
    lua_pushint(L, w->m_suck == 1);
    lua_pushint(L, w->m_suck == 2);
    return 3;
}

LUA_FUNCTION(Cutscene_DisableBackpackBounce)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool off = GetNumberArg(L, 1, false) != 0;
    g_game->GetPlayerControl()->GetBackpack()->m_bounceDisabled = off;
    return 0;
}
