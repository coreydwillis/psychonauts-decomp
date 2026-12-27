// Script functions, file name made up.

#include "engine.h"
#include "luafunc.h"
#include "trigger_volume.h"

struct ETriggerBox : public EAABB {
    ETriggerBox(const EVec3 &a, const EVec3 &b)
    {
        min.Zero();
        max.Zero();
        min = a;
        max = b;
    }
};

static inline float FastAbs(float x)
{
    *(int *)&x &= 0x7fffffff;
    return x;
}

enum {
    TRIGGER_OBB = 1,
    TRIGGER_SPHERE = 2,
    TRIGGER_MESH = 4
};

struct ESphere {
    ESphere() {}
    ESphere(const EVec3 &c, float r) : center(c) { radius = r; }
    EVec3 center;
    float radius;
};

class ETriggerSphere : public ETriggerWithContents {
public:
    ETriggerSphere(const ESphere &sphere, EEntity *owner);
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    void operator delete(void *p) { _aligned_free(p); }
    void SetSphere(const ESphere &sphere);
    float GetRadius() { return m_radius; }

    EVec3 m_center;               // 0x34, relative to the owner
    EVec3 m_worldCenter;          // 0x40
    float m_radius;                 // 0x4c
};

struct EOBBShape {
    char pad0[4];
    EAABB box;                      // 0x04
};

class ETriggerOBB : public ETriggerWithContents {
public:
    void SetBox(const EAABB &box);  // 0x004879a0

    char pad34[0x38 - 0x34];
    EOBBShape *m_shape;             // 0x38
    char pad3c[0x80 - 0x3c];
    unsigned int m_pointCheck : 1;  // 0x80
};

class EMesh {
public:
    ETriggerOBB *FindOBB(const char *name);
};

class EOBBManager {
public:
    ETriggerOBB *FindOBB(const char *name);
};

ETriggerWithContents *LookupTriggerVolume(void *handle);
int CreateTriggerSphere(const ESphere &sphere, EEntity *owner);    // returns the handle
void DeleteTriggerSphere(ETriggerSphere *sphere);
void DumpTriggerOBBList();

static ETriggerWithContents *GetTriggerVolumeArg(lua_State *L, int idx, bool optional)
{
    void *handle = lua_toid(L, idx);
    ETriggerWithContents *t = LookupTriggerVolume(handle);
    ETriggerWithContents *result = 0;
    if (t) {
        int type = t->m_type;
        if (type == TRIGGER_OBB || type == TRIGGER_SPHERE || type == TRIGGER_MESH)
            result = t;
    }
    if (!result && !optional)
        LuaCallSite(L);
    return result;
}

static void PushTriggerSphere(lua_State *L, int handle)
{
    lua_pushid(L, handle);
}

static ETriggerSphere *GetTriggerSphereArg(lua_State *L, int idx, bool optional)
{
    ETriggerWithContents *t = GetTriggerVolumeArg(L, idx, optional);
    if (t && t->GetType() == TRIGGER_SPHERE) {
        return (ETriggerSphere *)t;
    } else {
        if (!optional)
            LuaCallSite(L);
        return 0;
    }
}

class ETriggerMesh : public ETriggerWithContents {
public:
    ETriggerMesh(const char *name, EEntity *owner);         // 0x004881b0
    ETriggerMesh(const char *name, const EMat4 &mat);     // 0x00488140
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    void operator delete(void *p) { _aligned_free(p); }
    bool IsValid() { return m_mesh != 0; }

    void *m_mesh;                   // 0x34
};

static ETriggerMesh *GetTriggerMeshArg(lua_State *L, int idx, bool optional);

static void PushTriggerOBB(lua_State *L, ETriggerOBB *obb)
{
    lua_pushid(L, obb->GetHandle());
}

static ETriggerOBB *GetTriggerOBBArg(lua_State *L, int idx, bool optional)
{
    ETriggerWithContents *t = GetTriggerVolumeArg(L, idx, optional);
    if (t && t->GetType() == TRIGGER_OBB) {
        return (ETriggerOBB *)t;
    } else {
        if (!optional)
            LuaCallSite(L);
        return 0;
    }
}


int CreateTriggerSphere(const ESphere &sphere, EEntity *owner) // 0x004880b0
{
    ETriggerSphere *trigger = new ETriggerSphere(sphere, owner);
    return trigger->GetHandle();
}

void DeleteTriggerSphere(ETriggerSphere *sphere) // 0x00488100
{
    delete sphere;
}

LUA_FUNCTION(Trigger_ContainsEntity)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    ETriggerWithContents *t = GetTriggerVolumeArg(L, 1, false);
    if (!t)
        return 0;
    EEntity *ent = GetEntityArg(L, 2, false, 0);
    if (!ent)
        return 0;
    bool inside = t->ContainsEntity(ent);
    lua_pushnumber(L, inside);
    return 1;
}

LUA_FUNCTION(Trigger_RegisterListener)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    ETriggerWithContents *t = GetTriggerVolumeArg(L, 1, false);
    if (!t)
        return 0;
    EScriptObject *obj = GetScriptObjectArg(L, 2, false, false);
    if (!obj)
        return 0;
    bool quiet = n >= 3 ? GetNumberArg(L, 3, true) != 0 : false;
    if (!t->HasInContents(obj)) {
        if (!quiet) {
            LuaCallSite(L);
            DebugPrintf("trigger %x: could not add %s", t ? t->GetHandle() : 0xdead00, obj ? obj->GetName() : "a NULL object");
        }
        return 0;
    }
    return 0;
}

LUA_FUNCTION(Trigger_UnregisterListener)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    ETriggerWithContents *t = GetTriggerVolumeArg(L, 1, false);
    if (!t)
        return 0;
    EScriptObject *obj = GetScriptObjectArg(L, 2, false, false);
    if (!obj)
        return 0;
    bool quiet = n >= 3 ? GetNumberArg(L, 3, true) != 0 : false;
    if (!t->UnregisterListener(obj)) {
        if (!quiet) {
            LuaCallSite(L);
            obj->GetName();
        }
        return 0;
    }
    return 0;
}

LUA_FUNCTION(Trigger_GetListeners)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    ETriggerWithContents *i = GetTriggerVolumeArg(L, 1, false);
    if (!i)
        return 0;
    TArray<EScriptObject *> *v = &i->m_listeners;
    for (TArrayIterator<EScriptObject *> u(*v); u.IsValid(); u.Next())
        PushScriptObject(L, u.Get());
    return v->m_count;
}

LUA_FUNCTION(TriggerSphere_New)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 5))
        return 0;
    EVec3 pCenter2(GetNumberArg(L, 1, false), GetNumberArg(L, 2, false), GetNumberArg(L, 3, false));
    float fRadius = GetNumberArg(L, 4, false);
    EEntity *owner = n >= 5 ? GetEntityArg(L, 5, true, 0) : 0;
    ESphere sphere(pCenter2, fRadius);
    int t = CreateTriggerSphere(sphere, owner);
    PushTriggerSphere(L, t);
    return 1;
}

LUA_FUNCTION(TriggerSphere_Delete)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    ETriggerSphere *t = GetTriggerSphereArg(L, 1, false);
    if (!t)
        return 0;
    DeleteTriggerSphere(t);
    return 0;
}

LUA_FUNCTION(TriggerSphere_SetSphere)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 5, 5))
        return 0;
    ETriggerSphere *t = GetTriggerSphereArg(L, 1, false);
    if (!t)
        return 0;
    EVec3 pCenter2(GetNumberArg(L, 2, false), GetNumberArg(L, 3, false), GetNumberArg(L, 4, false));
    float fRadius = GetNumberArg(L, 5, false);
    ESphere sphere(pCenter2, fRadius);
    t->SetSphere(sphere);
    return 0;
}

LUA_FUNCTION(TriggerSphere_SetPosition)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    ETriggerSphere *t = GetTriggerSphereArg(L, 1, false);
    if (!t)
        return 0;
    EVec3 pCenter2(GetNumberArg(L, 2, false), GetNumberArg(L, 3, false), GetNumberArg(L, 4, false));
    ESphere sphere(pCenter2, t->GetRadius());
    t->SetSphere(sphere);
    return 0;
}

LUA_FUNCTION(TriggerSphere_SetRadius)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    ETriggerSphere *t = GetTriggerSphereArg(L, 1, false);
    if (!t)
        return 0;
    float fRadius = GetNumberArg(L, 2, false);
    ESphere sphere(t->m_center, fRadius);
    t->SetSphere(sphere);
    return 0;
}

LUA_FUNCTION(TriggerSphere_GetSphere)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    ETriggerSphere *t = GetTriggerSphereArg(L, 1, false);
    if (!t)
        return 0;
    PushVector(L, t->m_center);
    lua_pushnumber(L, t->GetRadius());
    return 4;
}

LUA_FUNCTION(TriggerOBB_Lookup)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    const char *name = GetStringArg(L, 2, false);
    if (!name)
        return 0;
    ETriggerOBB *pObb1 = 0;
    if (lua_type(L, 1) == LUA_TNIL) {
        pObb1 = ((EOBBManager *)g_game->m_mainDomain)->FindOBB(name);
    } else {
        EMesh *owner = (EMesh *)GetTriggerA8Arg(L, 1, false);
        if (!owner)
            return 0;
        pObb1 = owner->FindOBB(name);
    }
    if (!pObb1)
        return 0;
    PushTriggerOBB(L, pObb1);
    return 1;
}

LUA_FUNCTION(TriggerOBB_GetName)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    ETriggerOBB *pObb = GetTriggerOBBArg(L, 1, false);
    if (!pObb)
        return 0;
    if (pObb) {
        lua_pushstring(L, pObb->GetName());
        return 1;
    } else {
        return 0;
    }
}

LUA_FUNCTION(TriggerOBB_SetPointCheck)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    ETriggerOBB *pObb = GetTriggerOBBArg(L, 1, false);
    if (!pObb)
        return 0;
    bool bCheck = GetNumberArg(L, 2, false) != 0;
    pObb->m_pointCheck = bCheck;
    return 0;
}

LUA_FUNCTION(TriggerOBB_GetAABB)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    ETriggerOBB *pTrig = GetTriggerOBBArg(L, 1, false);
    if (!pTrig)
        return 0;
    EAABB box = pTrig->GetCollisionBoundingBox();
    PushVector(L, box.GetCenter());
    PushVector(L, box.GetExtent());
    return 6;
}

LUA_FUNCTION(TriggerOBB_GetExtent)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    ETriggerOBB *pObb = GetTriggerOBBArg(L, 1, false);
    if (!pObb)
        return 0;
    EAABB *pBox2 = &pObb->m_shape->box;
    EVec3 pExtent = pBox2->GetExtent();
    PushVector(L, pExtent);
    return 3;
}

LUA_FUNCTION(TriggerOBB_SetExtent)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    ETriggerOBB *g = GetTriggerOBBArg(L, 1, false);
    if (!g)
        return 0;
    EVec3 q(GetNumberArg(L, 2, false), GetNumberArg(L, 3, false), GetNumberArg(L, 4, false));
    q.x = FastAbs(q.x);
    q.y = FastAbs(q.y);
    q.z = FastAbs(q.z);
    EAABB f = g->m_shape->box;
    EVec3 i = f.GetCenter();
    ETriggerBox w(i - q, i + q);
    g->SetBox(w);
    return 0;
}

LUA_FUNCTION(TriggerMesh_New)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 4))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    ETriggerMesh *mesh = 0;
    if (name && lua_type(L, 2) == LUA_TTABLE) {
        EEntity *owner = GetEntityArg(L, 2, false, 0);
        if (!owner)
            return 0;
        mesh = new ETriggerMesh(name, owner);
    } else if (name && n == 4) {
        EVec3 pos = n >= 2 ? EVec3(GetNumberArg(L, 2, true), GetNumberArg(L, 3, true), GetNumberArg(L, 4, true)) : g_zeroVector;
        mesh = new ETriggerMesh(name, TranslationMatrix(pos));
    } else {
        LuaCallSite(L);
        return 0;
    }
    if (mesh && !mesh->IsValid()) {
        delete mesh;
        mesh = 0;
    }
    if (!mesh) {
        LuaCallSite(L);
        return 0;
    }
    PushTriggerOBB(L, (ETriggerOBB *)mesh);
    return 1;
}

LUA_FUNCTION(TriggerMesh_Delete)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    ETriggerMesh *pMesh = GetTriggerMeshArg(L, 1, false);
    if (!pMesh)
        return 0;
    delete pMesh;
    return 0;
}

static ETriggerMesh *GetTriggerMeshArg(lua_State *L, int idx, bool optional)
{
    ETriggerWithContents *t = GetTriggerVolumeArg(L, idx, optional);
    if (t && t->GetType() == TRIGGER_MESH) {
        return (ETriggerMesh *)t;
    } else {
        if (!optional)
            LuaCallSite(L);
        return 0;
    }
}

LUA_FUNCTION(GetTriggerVolumeBounds)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    const char *f = GetStringArg(L, 1, false);
    EMesh *i = w >= 3 ? (EMesh *)GetTriggerA8Arg(L, 3, true) : 0;
    ETriggerWithContents *u = FindTriggerVolume(f, i, 0, false);
    if (!u)
        return 0;
    EAABB v = u->GetCollisionBoundingBox();
    PushVector(L, v.GetExtent() * 2.0f);
    PushVector(L, v.GetCenter());
    return 6;
}

LUA_FUNCTION(RegisterTriggerVolume)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 2, 4))
        return 0;
    EScriptObject *u = GetScriptObjectArg(L, 1, false, false);
    if (!u)
        return 0;
    const char *q = GetStringArg(L, 2, false);
    bool i = w >= 3 ? GetNumberArg(L, 3, true) != 0 : true;
    EMesh *v = w >= 4 ? (EMesh *)GetTriggerA8Arg(L, 4, true) : 0;
    if (!q)
        return 0;
    ETriggerOBB *f = (ETriggerOBB *)FindTriggerVolume(q, v, u, false);
    if (!f) {
        LuaCallSite(L);
        return 0;
    }
    f->HasInContents(u);
    f->m_pointCheck = i;
    return 0;
}

LUA_FUNCTION(UnregisterTriggerVolume)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    EScriptObject *obj = GetScriptObjectArg(L, 1, false, false);
    if (!obj)
        return 0;
    const char *str = GetStringArg(L, 2, false);
    bool quiet = n >= 3 ? GetNumberArg(L, 3, true) != 0 : false;
    if (!str)
        return 0;
    ETriggerWithContents *t = FindTriggerVolume(str, 0, obj, false);
    if (!t) {
        if (!quiet)
            obj->GetName();
        return 0;
    }
    if (!t->UnregisterListener(obj)) {
        if (!quiet)
            obj->GetName();
        return 0;
    }
    return 0;
}

LUA_FUNCTION(GetTriggerVolumeOrientation)
{
    LuaCallSite(L);
    EVec3 angles(0.0f, 0.0f, 0.0f);
    PushVector(L, angles);
    return 3;
}

LUA_FUNCTION(DumpTriggerOBBs)
{
    DumpTriggerOBBList();
    return 0;
}

// 0x00487cd0. The center is kept relative to the owner, with a world copy.
void ETriggerSphere::SetSphere(const ESphere &sphere)
{
    m_center = sphere.center;
    if (m_owner) {
        EVec3 world = m_owner->GetPhysics()->m_matrix.TransformPoint(m_center);
        m_worldCenter = world;
    } else {
        m_worldCenter = m_center;
    }
    m_radius = sphere.radius;
    GetSet()->Update(this);
}
