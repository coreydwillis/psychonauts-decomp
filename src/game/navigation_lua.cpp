// Script functions, file name made up.

#include "engine.h"
#include "luafunc.h"
#include "classes.h"

class ENavMesh {
public:
    void DumpInfo();
};

bool FindNavMeshPoint(const Vector3 &pos, int *zone, int *cell, const Vector3 &up); // 0x00584210, provisional name
void FindEntityNavInfo(EMeshAnimManager *anims, EEntity *ent, Vector3 *pos, int a, void **b, EMeshNode80 **nav, int *zone, int *cell, int c); // 0x005831c0, provisional name

extern bool g_groundNav;
extern bool g_straightNav;
extern bool g_navMeshSelected;
extern int g_selectedNavMesh;
extern int g_selectedNavGroup;
extern bool g_navDebugFlag;


LUA_FUNCTION(SetGroundNav)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool on = GetNumberArg(L, 1, false) != 0;
    g_groundNav = on;
    return 0;
}

LUA_FUNCTION_TODO(FindPathToEntity)

LUA_FUNCTION_TODO(FindPathToPosition)

LUA_FUNCTION(IsPositionOnPath)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 3, 6))
        return 0;
    Vector3 u(GetNumberArg(L, 1, false), GetNumberArg(L, 2, false), GetNumberArg(L, 3, false));
    Vector3 w = v >= 4 ? Vector3(GetNumberArg(L, 4, true), GetNumberArg(L, 5, true), GetNumberArg(L, 6, true)) : Vector3(0.0f, 1.0f, 0.0f);
    int i = 0xff;
    int q;
    bool f = FindNavMeshPoint(u, &i, &q, w);
    lua_pushnumber(L, f);
    return 1;
}

LUA_FUNCTION(IsEntityOnPath)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 1, 2))
        return 0;
    EEntity *g = GetEntityArg(L, 1, false, 0);
    if (!g)
        return 0;
    bool u = v >= 2 ? (GetNumberArg(L, 2, true) != 0) : 0;
    EMeshNode80 *e;
    bool t = false;
    EMeshNode80 *m;
    int o = 0;
    ELevel *q = g_game->GetLevelManager()->m_level;
    EMeshAnimManager *c = q->m_meshAnims;
    EMeshNode80 *r = q->GetNavigation();
    m = r;
    e = r;
    void *l = 0;
    int i = 0;
    int k = 0xff;
    Vector3 f;
    f.z = 0.0f;
    f.y = 0.0f;
    f.x = 0.0f;
    int w;
    FindEntityNavInfo(c, g, &f, 0, &l, &m, &k, &w, u);
    if (k != 0xff)
        lua_pushnumber(L, 1.0f);
    else
        lua_pushnumber(L, 0.0f);
    return 1;
}

LUA_FUNCTION_TODO(IsPathToEntitySolid)

LUA_FUNCTION_TODO(IsPathToPositionSolid)

LUA_FUNCTION_TODO(GetPathInfo)

LUA_FUNCTION(SlerpVectors)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 7, 7))
        return 0;
    Vector3 i((float)GetNumberArg(L, 1, false), (float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false));
    Vector3 u((float)GetNumberArg(L, 4, false), (float)GetNumberArg(L, 5, false), (float)GetNumberArg(L, 6, false));
    float l = (float)GetNumberArg(L, 7, false);
    EQuat k(i.ToEuler());
    EQuat f(u.ToEuler());
    EQuat v = k.Slerp(f, l, true);
    Vector3 q;
    q.Set(v.ToEuler());
    Vector3 g = q.EulerToVector();
    PushVector(L, g);
    return 3;
}

LUA_FUNCTION_TODO(RegisterNavLink)

LUA_FUNCTION(ConnectNavLinks)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 4, 5))
        return 0;
    ETriggerA8 *b = (ETriggerA8 *)GetTriggerA8Arg(L, 1, true);
    const char *l = GetStringArg(L, 2, false);
    ETriggerA8 *v = (ETriggerA8 *)GetTriggerA8Arg(L, 3, true);
    const char *u = GetStringArg(L, 4, false);
    bool k = w >= 5 ? GetNumberArg(L, 5, true) != 0 : true;
    ELevel *f = g_game->GetLevelManager()->m_level;
    EMeshAnimManager *g = f->m_meshAnims;
    EMeshNode80 *q = f->GetNavigation();
    EMeshNode80 *c = q;
    EMeshNode80 *d = q;
    if (b) {
        c = b->m_34;
        if (!c)
            return 0;
    }
    if (v) {
        d = v->m_34;
        if (!d)
            return 0;
    }
    if (!c || !d)
        return 0;
    void *i = c->FindNavLink(l);
    void *r = d->FindNavLink(u);
    if (i && r)
        c->ConnectNavLinks(i, r, k);
    return 0;
}

LUA_FUNCTION(DisconnectNavLink)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 2, 4))
        return 0;
    ETriggerA8 *g = (ETriggerA8 *)GetTriggerA8Arg(L, 1, true);
    const char *k = GetStringArg(L, 2, false);
    ETriggerA8 *v = w >= 3 ? (ETriggerA8 *)GetTriggerA8Arg(L, 3, true) : 0;
    const char *i = w >= 4 ? GetStringArg(L, 4, true) : 0;
    ELevel *u = g_game->GetLevelManager()->m_level;
    EMeshAnimManager *q = u->m_meshAnims;
    EMeshNode80 *f = u->GetNavigation();
    EMeshNode80 *r = f;
    EMeshNode80 *l = f;
    if (g)
        r = g->m_34;
    if (r) {
        void *d = r->FindNavLink(k);
        if (d)
            r->DisconnectNavLink(d);
    }
    if (v)
        l = v->m_34;
    if (i && l) {
        void *c = l->FindNavLink(i);
        if (c)
            l->DisconnectNavLink(c);
    }
    return 0;
}

LUA_FUNCTION(SetNavGroup)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    unsigned int group = GetNumberArg(L, 2, false);
    if (group > 7)
        group = 7;
    ent->GetPhysics()->SetNavGroup(group);
    return 0;
}

LUA_FUNCTION(SelectNavMesh)
{
    int mesh;
    if (lua_gettop(L) < 1) {
        g_navMeshSelected = false;
        g_selectedNavMesh = 0xff;
        return 0;
    }
    mesh = (int)lua_tonumber(L, 1);
    if (mesh < 0) {
        g_navMeshSelected = false;
        g_selectedNavMesh = 0xff;
        return 0;
    }
    g_navMeshSelected = true;
    g_selectedNavMesh = mesh;
    return 0;
}

LUA_FUNCTION(SelectNavGroup)
{
    int group;
    if (lua_gettop(L) < 1) {
        g_selectedNavGroup = 0;
        return 0;
    }
    group = (int)lua_tonumber(L, 1);
    if (group < 0)
        group = 0;
    g_selectedNavGroup = group;
    return 0;
}

LUA_FUNCTION_TODO(RegisterNavObstacle)

LUA_FUNCTION(DeregisterNavObstacle)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *i = GetEntityArg(L, 1, false, 0);
    if (!i)
        return 0;
    unsigned int u, v;
    i->GetPhysics()->GetNavInfo(u, v);
    if (u != 0xff) {
        ELevel *f = g_game->GetLevelManager()->m_level;
        Vector3 g;
        g.z = 0.0f;
        g.y = 0.0f;
        g.x = 0.0f;
        EMeshNode80 *q = f->GetNavigation();
        if (!i->GetPhysics()->GetGround() ||
            i->GetPhysics()->GetGround()->GetEntity() == (EEntity *)g_game->GetGameScript()) {
            EMeshNode80 *k = f->GetNavigation();
            k->OnEntityLeaveZone(i, u, v);
        } else if (i->GetPhysics()->GetGround()->GetOwnerME() &&
                   i->GetPhysics()->GetGround()->GetOwnerME()->GetMesh()) {
            EMeshNode80 *l = i->GetPhysics()->GetGround()->GetOwnerME()->GetMesh()->m_34;
            if (l)
                l->OnEntityLeaveZone(i, u, v);
        }
    }
    return 0;
}

LUA_FUNCTION(ListNavObstacles)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *f = GetEntityArg(L, 1, false, 0);
    if (!f)
        return 0;
    ELevel *g = g_game->GetLevelManager()->m_level;
    EMeshAnimManager *c = g->m_meshAnims;
    EMeshNode80 *d = g->GetNavigation();
    EMeshNode80 *o = d;
    EMeshNode80 *e = d;
    void *r = 0;
    int u = 0;
    bool l = false;
    bool i = false;
    void *t = 0;
    int k = 0xff;
    int w;
    EZeroVector3 q;
    FindEntityNavInfo(c, f, &q, 0, &r, &o, &k, &w, 0);
    if (o && k != 0xff)
        o->ListObstacles(k);
    return 0;
}

static inline ELevel *GetCurrentLevel(ELevelManager *lm)
{
    return lm->m_level;
}

static inline void ReadNavInfo(EPhysics *p, int &zone, unsigned int &cell)
{
    zone = p->m_navInfo.m_zone;
    cell = p->m_navInfo.m_cell;
}

LUA_FUNCTION(RenderReachable)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *u = GetEntityArg(L, 1, false, 0);
    if (!u)
        return 0;
    EMeshAnimManager *k = GetCurrentLevel(g_game->GetLevelManager())->m_meshAnims;
    bool g = false;
    bool i = false;
    void *l = 0;
    int q = 0xff;
    unsigned int w;
    EZeroVector3 f;
    ReadNavInfo(u->GetPhysics(), q, w);
    if (q != 0xff && g_navDebugFlag) {
        ELevel *c = g_game->GetLevelManager()->m_level;
        EMeshNode80 *t = c->GetNavigation();
        if (t)
            t->RenderReachable(q, w);
    }
    return 0;
}

LUA_FUNCTION(DumpNavMeshInfo)
{
    ELevel *level = g_game->GetLevelManager()->m_level;
    ENavMesh *mesh = level->GetNavMesh();
    if (mesh)
        mesh->DumpInfo();
    return 0;
}

LUA_FUNCTION(StraightNav)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool bOn2 = GetNumberArg(L, 1, false) != 0;
    g_straightNav = bOn2;
    return 0;
}
