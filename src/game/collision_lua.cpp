// Script functions, file name made up.

#include "engine.h"
#include "geometry.h"
#include "luafunc.h"

#include "classes.h"
#include "geometry.h"

void CubeGravityInBox(const EBox &box, float gravity); // 0x0046cf20, provisional name
float FindNearestToPoint(const Vector3 &pos, ESplineCollision *spline, int *seg, float *t, int flags); // 0x00433620, provisional name

// Constants the original gets from shared headers. Every file that includes them
// has its own copy, set up by a dynamic initializer at startup.
static const float CONST_150 = 150.0f;
static const float CONST_50 = 50.0f;
static const float CONST_125 = CONST_150 - CONST_50 * 0.5f;

extern bool g_disableOOWKludge;


LUA_FUNCTION_TODO(CheckForCollision)

LUA_FUNCTION_TODO(MultiCheckCollision)

extern void EmptyTriCaches(); // 0x0040ef20
extern void InvalidateCollision_4d3590(); // 0x004d3590
extern float GetPhysicsConstant_466070(unsigned int id); // 0x00466070

LUA_FUNCTION(SetSwitchableCollisionEnable)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    unsigned int v = (unsigned int)GetNumberArg(L, 1, false);
    bool n = GetNumberArg(L, 2, false) != 0.0;
    if (v < 1 || v > 3)
        return 0;
    ELevel *u = g_game->GetLevel();
    unsigned int i = 1 << v;
    if (n)
        u->m_collideGroups |= i;
    else
        u->m_collideGroups &= ~i;
    EmptyTriCaches();
    InvalidateCollision_4d3590();
    return 0;
}

LUA_FUNCTION_TODO(SnapEntityToGround)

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

LUA_FUNCTION(GetEntityTouching)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    EPhysics *phys = ent->m_physics;
    EEntity *myTouchingVal = phys->GetTouching(0);
    PushEntity(L, myTouchingVal, false);
    return 1;
}

LUA_FUNCTION(GetWallMaterial)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    EPlayerEntity *pc = g_game->m_playerControl;
    lua_pushnumber(L, pc->m_wallMaterial);
    return 1;
}

LUA_FUNCTION(IsSurfaceFlagSet)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    unsigned int theFlagVal = (unsigned int)GetNumberArg(L, 2, false);
    lua_pushuint(L, (ent->GetPhysics()->GetSurfaceFlags() & theFlagVal) != 0);
    return 1;
}

LUA_FUNCTION(GetGroundMaterial)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    EPhysics *phys = ent->m_physics;
    lua_pushuint(L, phys->GetSurface().m_material);
    return 1;
}

LUA_FUNCTION(GetTriggerSurfaceNormal)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 2))
        return 0;
    EMeshEntity *trig = GetTriggerArg(L, 1, false);
    if (!trig)
        return 0;
    bool smooth = n >= 2 ? GetNumberArg(L, 2, true) != 0 : false;
    EPhysics *pPhys = trig->m_physics;
    Vector3 *aNormalObj = smooth ? &pPhys->m_smoothSurfaceNormal : &pPhys->m_surfaceNormal;
    PushVector(L, *aNormalObj);
    return 3;
}

LUA_FUNCTION(GetTriggerSurfaceDistance)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EMeshEntity *trig = GetTriggerArg(L, 1, false);
    if (!trig)
        return 0;
    lua_pushnumber(L, trig->GetPhysics()->m_surfaceDistance);
    return 1;
}

LUA_FUNCTION(GetTriggerSurfaceNumber)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    ESurfaceInfo pSurface = ent->GetPhysics()->m_surface;
    lua_pushuint(L, pSurface.m_number);
    return 1;
}

LUA_FUNCTION(GetCollisionMaterialNumber)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    ESurfaceInfo pSurface = ent->GetPhysics()->m_surface;
    lua_pushuint(L, pSurface.m_material);
    return 0;
}

LUA_FUNCTION(SetEntityStepHeight)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EEntity *theEnt = GetEntityArg(L, 1, false, 0);
    if (!theEnt)
        return 0;
    float height = GetNumberArg(L, 2, false);
    theEnt->GetPhysics()->m_stepHeight = height;
    return 0;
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
        ESphere(Vector3(0.0f, q, 0.0f), q),
        ESphere(Vector3(0.0f, 0.0f, 0.0f), q)
    };
    if (w > q * 2.5) {
        i[1].center.y = w - q;
        f = 2;
    }
    u->GetPhysics()->SetCollideSpheres((const ECollideSphere *)i, f);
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
    Vector3 f = i >= 3 ? Vector3((float)GetNumberArg(L, 3, true), (float)GetNumberArg(L, 4, true), (float)GetNumberArg(L, 5, true)) : Vector3(0.0f, 0.0f, 0.0f);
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
        q[u] = ESphere(Vector3(0.0f, (float)(u * 40.0), 0.0f), 300.0f);
    q[v].radius = w;
    q[v].center = f;
    if (k->GetNumCollideSpheres() < v + 1)
        k->m_numSpheres = v + 1;
    g->GetPhysics()->SetCollideSpheres((const ECollideSphere *)q, k->GetNumCollideSpheres());
    return 0;
}

LUA_FUNCTION(GetEntityCollideSpheres)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    EPhysics *phys = ent->m_physics;
    int theCount = phys->m_numSpheres;
    for (int i = 0; i < theCount; i++) {
        ECollideSphere *sphere = &phys->m_spheres[i];
        lua_pushnumber(L, sphere->m_radius);
        PushVector(L, sphere->m_center);
    }
    return theCount * 4;
}

LUA_FUNCTION(SetEntityCollideGeometry)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EMeshEntity *trig = GetTriggerArg(L, 1, false);
    if (!trig)
        return 0;
    ETriggerA8 *pMesh = (ETriggerA8 *)GetTriggerA8Arg(L, 1, false);
    if (!pMesh)
        return 0;
    if (!pMesh->HasCollideGeometry()) {
        LuaCallSite(L);
        return 0;
    }
    trig->GetPhysics()->SetCollideMode(4);
    return 0;
}

LUA_FUNCTION(HasCollideGeometry)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    ETriggerA8 *pMesh = (ETriggerA8 *)GetTriggerA8Arg(L, 1, false);
    if (!pMesh)
        return 0;
    lua_pushint(L, pMesh->HasCollideGeometry() != 0);
    return 1;
}

LUA_FUNCTION(SetEntitySplineRadius)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    float fRadius = GetNumberArg(L, 2, false);
    if (ent->m_splineCollision)
        ent->m_splineCollision->setRadius(fRadius);
    return 0;
}

LUA_FUNCTION(GetEntityCollideType)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    lua_pushint(L, ent->GetPhysics()->m_collideType);
    return 1;
}

LUA_FUNCTION(SetEntityCollideIgnoreEntity)
{
    int nN = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    EEntity *other = GetEntityArg(L, 2, false, 0);
    if (!other)
        return 0;
    float newTimeVal = GetNumberArg(L, 3, false);
    EPhysics *phys = ent->m_physics;
    phys->m_ignoreEntity = other;
    phys->m_ignoreTime = newTimeVal;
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

LUA_FUNCTION(SetPhysicsFlag)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    unsigned int flag = (unsigned int)GetNumberArg(L, 2, false);
    if (lua_type(L, 2) == LUA_TNIL) {
        LuaCallSite(L);
        return 0;
    }
    bool on = GetNumberArg(L, 3, false) != 0;
    ent->GetPhysics()->SetMode(flag, on);
    return 0;
}

LUA_FUNCTION(GetPhysicsFlag)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    unsigned int flag = (unsigned int)GetNumberArg(L, 2, false);
    if (lua_type(L, 2) == LUA_TNIL) {
        LuaCallSite(L);
        return 0;
    }
    lua_pushint(L, ent->GetPhysics()->TestPhysFlag(flag) != 0);
    return 1;
}

LUA_FUNCTION(SetCollideLayer)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    int theLayer = (int)GetNumberArg(L, 2, false);
    bool bOnVal = GetNumberArg(L, 3, false) != 0;
    unsigned int mask = 1 << (theLayer + 0x1b);
    if (!(mask & 0xf0000000))
        LuaCallSite(L);
    else
        ent->GetPhysics()->SetMode(mask, bOnVal);
    return 0;
}

LUA_FUNCTION(IgnoreCollideLayer)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    int iLayer = (int)GetNumberArg(L, 2, false);
    bool bOnEnt = GetNumberArg(L, 3, false) != 0;
    unsigned int mask = 1 << (iLayer + 0x17);
    if (!(mask & 0xf000000))
        LuaCallSite(L);
    else
        ent->GetPhysics()->SetMode(mask, bOnEnt);
    return 0;
}

LUA_FUNCTION(MI_DisableFallOffBall)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool off = GetNumberArg(L, 1, false) != 0;
    EPlayerEntity *pc = g_game->m_playerControl;
    pc->m_noFallOffBall = off;
    return 0;
}

LUA_FUNCTION(MM_DisableOOWKludge)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool off = GetNumberArg(L, 1, false) != 0;
    EPhysics *phys = g_game->GetPlayerControl()->GetPhysics();
    g_disableOOWKludge = off;
    return 0;
}

LUA_FUNCTION(CubeGravityForAll)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 5, 5))
        return 0;
    Vector3 i(GetNumberArg(L, 1, false), GetNumberArg(L, 2, false), GetNumberArg(L, 3, false));
    float u = GetNumberArg(L, 4, false);
    float w = GetNumberArg(L, 5, false);
    EBox f(i - Vector3(u, u, u), i + Vector3(u, u, u));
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
    lua_pushnumber(L, GetPhysicsConstant_466070(v));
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

LUA_FUNCTION(SetPushParams)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    unsigned char priority = (unsigned char)GetNumberArg(L, 2, false);
    unsigned short speed = (unsigned short)GetNumberArg(L, 3, false);
    ent->GetPhysics()->m_pushPriority = priority;
    ent->GetPhysics()->m_pushSpeed = speed;
    return 0;
}

LUA_FUNCTION(GetPushParams)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    lua_pushnumber(L, ent->GetPhysics()->m_pushPriority);
    lua_pushnumber(L, ent->GetPhysics()->m_pushSpeed);
    return 2;
}

LUA_FUNCTION(Rail_ShowClosestPoints)
{
    int n = lua_gettop(L);
    if (n < 3)
        return 0;
    Vector3 pos(lua_tonumber(L, 1), lua_tonumber(L, 2), lua_tonumber(L, 3));
    for (int i = 4; i <= n; i++) {
        EEntity *ent = GetEntityArg(L, i, false, 0);
        EPhysics *phys = ent->GetPhysics();
        if (!ent)
            continue;
        if (!ent->m_splineCollision)
            continue;
        EMatrix inv = phys->m_matrix.RigidInverse();
        Vector3 localPos = inv.TransformPoint(pos);
        int seg;
        float t;
        float dist = FindNearestToPoint(localPos, ent->m_splineCollision, &seg, &t, 0);
        float len = ent->m_splineCollision->GetLengthAt(seg, t);
    }
    return 0;
}

LUA_FUNCTION_TODO(PrecomputeTrajectory)
