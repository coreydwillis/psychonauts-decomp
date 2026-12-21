// Script functions, file name made up.

#include "engine.h"
#include "luafunc.h"

enum {
    TRIGGER_OBB = 1,
    TRIGGER_SPHERE = 2,
    TRIGGER_MESH = 4
};

class ETriggerVolume {
public:
    virtual ~ETriggerVolume();                          // 0x00
    virtual bool AddListener(EScriptObject *listener);  // 0x04
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void GetAABB(EAABB *box);                   // 0x14
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual const char *GetName();                      // 0x30

    bool ContainsEntity(EEntity *ent);
    bool RemoveListener(EScriptObject *listener);
    int GetType() { return m_type; }
    int GetHandle() { return m_handle; }

    struct ETriggerSet *GetSet() { return m_set; }

    EEntity *m_owner;               // 0x04
    char pad8[0x10 - 8];
    TArray<EScriptObject *> m_listeners;    // 0x10
    int m_type;                     // 0x1c
    int m_handle;                   // 0x20
    struct ETriggerSet *m_set;      // 0x24, provisional
};

// whatever keeps the trigger volumes sorted for queries; name provisional
struct ETriggerSet {
    void Update(ETriggerVolume *volume);    // 0x0040c530, provisional name
};

struct ESphere {
    ESphere() {}
    ESphere(const Vector3 &c, float r) : center(c) { radius = r; }
    Vector3 center;
    float radius;
};

class ETriggerSphere : public ETriggerVolume {
public:
    ETriggerSphere(const ESphere &sphere, EEntity *owner);
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    void operator delete(void *p) { _aligned_free(p); }
    void SetSphere(const ESphere &sphere);
    float GetRadius() { return m_radius; }

    char pad28[0x34 - 0x28];
    Vector3 m_center;               // 0x34, relative to the owner
    Vector3 m_worldCenter;          // 0x40
    float m_radius;                 // 0x4c
};

struct EOBBShape {
    char pad0[4];
    EAABB box;                      // 0x04
};

class ETriggerOBB : public ETriggerVolume {
public:
    char pad28[0x38 - 0x28];
    EOBBShape *m_shape;             // 0x38
    char pad3c[0x80 - 0x3c];
    unsigned int m_pointCheck : 1;  // 0x80
};

class ETriggerA8 {
public:
    ETriggerOBB *FindOBB(const char *name);
};

class EOBBManager {
public:
    ETriggerOBB *FindOBB(const char *name);
};

ETriggerVolume *LookupTriggerVolume(void *handle);
int CreateTriggerSphere(const ESphere &sphere, EEntity *owner);    // returns the handle
void DeleteTriggerSphere(ETriggerSphere *sphere);
void DumpTriggerOBBList();

static ETriggerVolume *GetTriggerVolumeArg(lua_State *L, int idx, bool optional)
{
    void *handle = lua_torawvalue(L, idx);
    ETriggerVolume *t = LookupTriggerVolume(handle);
    ETriggerVolume *result = 0;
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
    lua_pushrawnumber(L, handle);
}

static ETriggerSphere *GetTriggerSphereArg(lua_State *L, int idx, bool optional)
{
    ETriggerVolume *t = GetTriggerVolumeArg(L, idx, optional);
    if (t && t->GetType() == TRIGGER_SPHERE) {
        return (ETriggerSphere *)t;
    } else {
        if (!optional)
            LuaCallSite(L);
        return 0;
    }
}

class ETriggerMesh : public ETriggerVolume {
};

static ETriggerMesh *GetTriggerMeshArg(lua_State *L, int idx, bool optional);

static void PushTriggerOBB(lua_State *L, ETriggerOBB *obb)
{
    lua_pushrawnumber(L, obb->GetHandle());
}

static ETriggerOBB *GetTriggerOBBArg(lua_State *L, int idx, bool optional)
{
    ETriggerVolume *t = GetTriggerVolumeArg(L, idx, optional);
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
    ETriggerVolume *t = GetTriggerVolumeArg(L, 1, false);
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
    ETriggerVolume *t = GetTriggerVolumeArg(L, 1, false);
    if (!t)
        return 0;
    EScriptObject *obj = GetScriptObjectArg(L, 2, false, false);
    if (!obj)
        return 0;
    bool quiet = n >= 3 ? GetNumberArg(L, 3, true) != 0 : false;
    if (!t->AddListener(obj)) {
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
    ETriggerVolume *t = GetTriggerVolumeArg(L, 1, false);
    if (!t)
        return 0;
    EScriptObject *obj = GetScriptObjectArg(L, 2, false, false);
    if (!obj)
        return 0;
    bool quiet = n >= 3 ? GetNumberArg(L, 3, true) != 0 : false;
    if (!t->RemoveListener(obj)) {
        if (!quiet) {
            LuaCallSite(L);
            obj->GetName();
        }
        return 0;
    }
    return 0;
}

LUA_FUNCTION_TODO(Trigger_GetListeners)

LUA_FUNCTION(TriggerSphere_New)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 5))
        return 0;
    Vector3 pCenter2(GetNumberArg(L, 1, false), GetNumberArg(L, 2, false), GetNumberArg(L, 3, false));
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
    Vector3 pCenter2(GetNumberArg(L, 2, false), GetNumberArg(L, 3, false), GetNumberArg(L, 4, false));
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
    Vector3 pCenter2(GetNumberArg(L, 2, false), GetNumberArg(L, 3, false), GetNumberArg(L, 4, false));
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
        ETriggerA8 *owner = (ETriggerA8 *)GetTriggerA8Arg(L, 1, false);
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
    EAABB box;
    pTrig->GetAABB(&box);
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
    Vector3 pExtent = pBox2->GetExtent();
    PushVector(L, pExtent);
    return 3;
}

LUA_FUNCTION_TODO(TriggerOBB_SetExtent)

LUA_FUNCTION_TODO(TriggerMesh_New)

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
    ETriggerVolume *t = GetTriggerVolumeArg(L, idx, optional);
    if (t && t->GetType() == TRIGGER_MESH) {
        return (ETriggerMesh *)t;
    } else {
        if (!optional)
            LuaCallSite(L);
        return 0;
    }
}

LUA_FUNCTION_TODO(GetTriggerVolumeBounds)

LUA_FUNCTION_TODO(RegisterTriggerVolume)

LUA_FUNCTION_TODO(UnregisterTriggerVolume)

LUA_FUNCTION(GetTriggerVolumeOrientation)
{
    LuaCallSite(L);
    Vector3 angles(0.0f, 0.0f, 0.0f);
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
        Vector3 world = m_owner->GetPhysics()->m_matrix.TransformPoint(m_center);
        m_worldCenter = world;
    } else {
        m_worldCenter = m_center;
    }
    m_radius = sphere.radius;
    GetSet()->Update(this);
}
