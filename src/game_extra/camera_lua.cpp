// Script functions that src/game/camera_lua.cpp doesn't have. File name made up.

#include "engine.h"
#include "luafunc.h"

#include "classes.h"
#include "angles.h"
#include "geometry.h"

LUA_FUNCTION(PointVisibleFromCamera)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    float f = GetNumberArg(L, 1, false);
    float u = GetNumberArg(L, 2, false);
    float b = GetNumberArg(L, 3, false);
    ECamera *q = g_game->GetCamera();
    EVec3 g(f, u, b);
    EBox i(g, g);
    unsigned int w = q->BoxVisible(i, 0, false);
    lua_pushuint(L, w);
    return 1;
}

LUA_FUNCTION(EntityVisibleFromCamera)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    ECamera *u = g_game->GetCamera();
    if (lua_type(L, 1) == LUA_TNIL) {
        lua_pushnumber(L, 0.0f);
        return 1;
    }
    EEntity *f = GetEntityArg(L, 1, false, 0);
    if (!f) {
        lua_pushnumber(L, 0.0f);
        return 1;
    }
    if (!f->IsMeshEntity()) {
        lua_pushnumber(L, 0.0f);
        return 1;
    }
    EMeshEntity *i = (EMeshEntity *)f;
    unsigned int w = u->BoxVisible(i->GetMesh()->GetBox(), (char *)i->GetMesh() + 0x1f4, false);
    lua_pushuint(L, w);
    return 1;
}

// src/game has this function too. It stays here because its call identifies a
// function of game_extra for objmatch.py.
LUA_FUNCTION(SetChaseCameraPhysicsRadius)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    if (!g_game->CamerasEnabled())
        return 0;
    ECamera *cam = g_game->GetCamera();
    unsigned int nIndex = (unsigned int)lua_tonumber(L, 1);
    float fRadius = lua_tonumber(L, 2);
    ECamera::SetPhysicsRadius(nIndex, fRadius);
    return 0;
}

// src/game has this function too. It stays here because its call identifies a
// function of game_extra for objmatch.py.
LUA_FUNCTION(SetChaseCameraPhysicsAltitude)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    ECamera *cam = g_game->GetCamera();
    unsigned int nIndex = (unsigned int)lua_tonumber(L, 1);
    float myAltitude = lua_tonumber(L, 2);
    ECamera::SetPhysicsAltitude(nIndex, myAltitude);
    return 0;
}
