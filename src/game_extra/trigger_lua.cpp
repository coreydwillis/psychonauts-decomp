// Script functions that src/game/trigger_lua.cpp doesn't have. File name made up.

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

ETriggerWithContents *LookupTriggerVolume(void *handle);
int CreateTriggerSphere(const ESphere &sphere, EEntity *owner);    // returns the handle
void DeleteTriggerSphere(ETriggerSphere *sphere);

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

class ETriggerMesh : public ETriggerWithContents {
public:
    ETriggerMesh(const char *name, EEntity *owner);         // 0x004881b0
    ETriggerMesh(const char *name, const EMat4 &mat);     // 0x00488140
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    void operator delete(void *p) { _aligned_free(p); }
    bool IsValid() { return m_mesh != 0; }

    void *m_mesh;                   // 0x34
};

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
