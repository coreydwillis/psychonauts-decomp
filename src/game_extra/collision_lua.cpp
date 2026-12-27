// Script functions that src/game/collision_lua.cpp doesn't have. File name made up.

#include "engine.h"
#include "geometry.h"
#include "luafunc.h"

#include "classes.h"
#include "geometry.h"

void CubeGravityInBox(const EBox &box, float gravity); // 0x0046cf20, provisional name
float FindNearestToPoint(const EVec3 &pos, ELineCollision *spline, int *seg, float *t, int flags); // 0x00433620, provisional name

extern void EmptyTriCaches(); // 0x0040ef20
extern void InvalidateCollision_4d3590(); // 0x004d3590
extern float GetPhysicsConstant(unsigned int id); // 0x00466070

LUA_FUNCTION(SetSwitchableCollisionEnable)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    unsigned int v = (unsigned int)GetNumberArg(L, 1, false);
    bool n = GetNumberArg(L, 2, false) != 0.0;
    if (v < 1 || v > 3)
        return 0;
    EScene *u = g_game->GetLevel();
    unsigned int i = 1 << v;
    if (n)
        u->m_collideGroups |= i;
    else
        u->m_collideGroups &= ~i;
    EmptyTriCaches();
    InvalidateCollision_4d3590();
    return 0;
}

LUA_FUNCTION(GetEntityGround)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *v = GetEntityArg(L, 1, false, 0);
    if (!v)
        return 0;
    PushEntity(L, v->GetPhysics()->GetGroundEntity(), false);
    return 1;
}

static inline EPlayerEntity *GetPlayerEnt()
{
    return g_game->m_playerControl;
}

LUA_FUNCTION(SetEntityCollideCylinder)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    EEntity *u = GetEntityArg(L, 1, false, 0);
    if (!u)
        return 0;
    float q = (float)GetNumberArg(L, 2, false);
    float w = (float)GetNumberArg(L, 3, false);
    if (u == (EEntity *)GetPlayerEnt())
        return 0;
    int f = 1;
    ESphere i[2] = {
        ESphere(EVec3(0.0f, q, 0.0f), q),
        ESphere(EVec3(0.0f, 0.0f, 0.0f), q)
    };
    if (w > q * 2.5) {
        i[1].center.y = w - q;
        f = 2;
    }
    u->GetPhysics()->SetCollision((const ECollideSphere *)i, f);
    return 0;
}

LUA_FUNCTION(SetEntityCollideSphere)
{
    int i = lua_gettop(L);
    if (!CheckArgs(L, 2, 6))
        return 0;
    EEntity *g = GetEntityArg(L, 1, false, 0);
    if (!g)
        return 0;
    float w = (float)GetNumberArg(L, 2, false);
    EVec3 f = i >= 3 ? EVec3((float)GetNumberArg(L, 3, true), (float)GetNumberArg(L, 4, true), (float)GetNumberArg(L, 5, true)) : EVec3(0.0f, 0.0f, 0.0f);
    int v = i >= 6 ? (int)GetNumberArg(L, 6, true) : 0;
    if (v >= 3) {
        LuaCallSite(L);
        return 0;
    }
    ESphere q[5];
    EPhysics *k = g->GetPhysics();
    int u = 0;
    for (u = 0; u < k->GetNumCollideSpheres(); u++)
        q[u] = *(const ESphere *)&k->m_spheres[u];
    for (; (unsigned int)u < 5; u++)
        q[u] = ESphere(EVec3(0.0f, (float)(u * 40.0), 0.0f), 300.0f);
    q[v].radius = w;
    q[v].center = f;
    if (k->GetNumCollideSpheres() < v + 1)
        k->m_numSpheres = v + 1;
    g->GetPhysics()->SetCollision((const ECollideSphere *)q, k->GetNumCollideSpheres());
    return 0;
}

LUA_FUNCTION(SetPhysicsState)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    EEntity *v = GetEntityArg(L, 1, false, 0);
    if (!v)
        return 0;
    unsigned int i = (unsigned int)GetNumberArg(L, 2, false);
    if (lua_type(L, 2) == LUA_TNIL) {
        LuaCallSite(L);
        return 0;
    }
    bool u = w >= 3 ? GetNumberArg(L, 3, true) != 0.0 : true;
    if (u)
        ((EMeshEntity *)v)->SetPhysicsBit(i);
    else
        ((EMeshEntity *)v)->ClearPhysicsBit(i);
    return 0;
}

LUA_FUNCTION(GetPhysicsState)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EEntity *v = GetEntityArg(L, 1, false, 0);
    if (!v)
        return 0;
    unsigned int i = (unsigned int)GetNumberArg(L, 2, false);
    if (lua_type(L, 2) == LUA_TNIL) {
        LuaCallSite(L);
        return 0;
    }
    EPhysics *g = v->m_physics;
    int f = (int)i >> 5;
    unsigned int u = 1 << (i & 31);
    bool q = (g->GetFlagWords()[f] & u) != 0;
    lua_pushint(L, q != 0);
    return 1;
}

LUA_FUNCTION(CubeGravityForAll)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 5, 5))
        return 0;
    EVec3 i(GetNumberArg(L, 1, false), GetNumberArg(L, 2, false), GetNumberArg(L, 3, false));
    float u = GetNumberArg(L, 4, false);
    float w = GetNumberArg(L, 5, false);
    EBox f(i - EVec3(u, u, u), i + EVec3(u, u, u));
    CubeGravityInBox(f, w);
    return 0;
}

LUA_FUNCTION(GetPhysicsConstant)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    unsigned int v = (unsigned int)GetNumberArg(L, 1, false);
    if (lua_type(L, 1) == LUA_TNIL) {
        LuaCallSite(L);
        return 0;
    }
    lua_pushnumber(L, GetPhysicsConstant(v));
    return 1;
}

LUA_FUNCTION(SetMass)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EEntity *v = GetEntityArg(L, 1, false, 0);
    if (!v)
        return 0;
    float i = GetNumberArg(L, 2, false);
    if (i <= 0.0)
        return 0;
    v->GetPhysics()->SetMass(i);
    return 0;
}

LUA_FUNCTION(Rail_ShowClosestPoints)
{
    int n = lua_gettop(L);
    if (n < 3)
        return 0;
    EVec3 pos(lua_tonumber(L, 1), lua_tonumber(L, 2), lua_tonumber(L, 3));
    for (int i = 4; i <= n; i++) {
        EEntity *ent = GetEntityArg(L, i, false, 0);
        EPhysics *phys = ent->GetPhysics();
        if (!ent)
            continue;
        if (!ent->m_splineCollision)
            continue;
        EMat4 inv = phys->m_matrix.RigidInverse();
        EVec3 localPos = inv.TransformPoint(pos);
        int seg;
        float t;
        float dist = FindNearestToPoint(localPos, ent->m_splineCollision, &seg, &t, 0);
        float len = ent->m_splineCollision->GetT(seg, t);
    }
    return 0;
}
