// Script functions that src/game/ladder_lua.cpp doesn't have. File name made up.

#include <malloc.h>
#include "engine.h"
#include "entity_types.h"
#include "luafunc.h"

EClassInfo EPlayerEntity::s_class("EPlayerEntity", -2, &EPlayerEntity::Create, &EMeshEntity::s_class);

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
