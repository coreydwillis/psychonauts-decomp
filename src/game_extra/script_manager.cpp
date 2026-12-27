// EScriptVM value setters; names follow script callers and stay provisional.
#include "engine.h"
#include "resource_cache.h"
#include "diagnostic.h"
#include "split_text.h"

EScriptObject *GetScriptObjectArg(lua_State *L, int idx, bool optional, bool quiet);
extern bool g_findScriptsInLua;             // 0x00780b28, provisional name

// Scheduled-timer queue owned by the script manager; 0x005d44e0 removes the
// entry at an index. Names provisional.
struct ETimerQueue {
    void RemoveAt(int index);
};

// Allocation view of ETimer: destroyed with 0x005ca980 and freed aligned.
struct ScriptTimer {
    ~ScriptTimer();
#ifdef _MSC_VER
    void operator delete(void *block) { _aligned_free(block); }
#else
    void operator delete(void *block) { free(block); }
#endif
};

// Each setter resolves the dotted path inside the object's script table
// (PushPath leaves the table and key on the stack), stores the value and
// restores the Lua stack. They return whether the path resolved.
bool EScriptVM::SetScriptTableValue(EScriptObject *so, const char *path, EScriptObject *value) // 0x005d1fb0
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (GetLuaTableFromName(path, true)) {
        lua_getref(m_L, value->m_ref);
        lua_settable(m_L, -3);
        result = true;
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptVM::SetScriptTableValue(EScriptObject *so, const char *path, const char *value) // 0x005d2050
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (GetLuaTableFromName(path, true)) {
        lua_pushstring(m_L, value);
        lua_settable(m_L, -3);
        result = true;
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptVM::SetScriptTableValueAsFloat(EScriptObject *so, const char *path, int value) // 0x005d20e0
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (GetLuaTableFromName(path, true)) {
        lua_pushint(m_L, value);
        lua_settable(m_L, -3);
        result = true;
    }
    lua_settop(m_L, top);
    return result;
}

// 0x005d2170: stores raw float bits; the parameter type is provisional.
bool EScriptVM::SetScriptTableValueAsId(EScriptObject *so, const char *path, int bits)
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (GetLuaTableFromName(path, true)) {
        lua_pushid(m_L, bits);
        lua_settable(m_L, -3);
        result = true;
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptVM::SetScriptTableValue(EScriptObject *so, const char *path, float value) // 0x005d2200
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (GetLuaTableFromName(path, true)) {
        lua_pushnumber(m_L, value);
        lua_settable(m_L, -3);
        result = true;
    }
    lua_settop(m_L, top);
    return result;
}

// Getters: resolve the path, read the field and convert it when it has the
// expected Lua type (number 2, string 3, table 4); nil (1) leaves *out alone.
bool EScriptVM::GetScriptTableValue(EScriptObject *so, const char *path, EScriptObject **out) // 0x005d22a0
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (GetLuaTableFromName(path, true)) {
        lua_gettable(m_L, -2);
        if (lua_type(m_L, -1) != 1 && lua_type(m_L, -1) == 4) {
            result = true;
            const void *table = lua_topointer(m_L, -1);
            if (table) {
                *out = FindById((int)(size_t)table);  // script ids are table addresses
                if (!*out)
                    result = false;
            } else {
                *out = 0;
            }
        }
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptVM::GetScriptTableValue(EScriptObject *so, const char *path, float *out) // 0x005d2390
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (GetLuaTableFromName(path, true)) {
        lua_gettable(m_L, -2);
        if (lua_type(m_L, -1) != 1 && lua_type(m_L, -1) == 2) {
            *out = lua_tonumber(m_L, -1);
            result = true;
        }
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptVM::GetScriptTableValueFromFloat(EScriptObject *so, const char *path, int *out) // 0x005d2450
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (GetLuaTableFromName(path, true)) {
        lua_gettable(m_L, -2);
        if (lua_type(m_L, -1) != 1 && lua_type(m_L, -1) == 2) {
            float value = lua_tonumber(m_L, -1);
            *out = (int)value;
            result = true;
        }
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptVM::GetScriptTableValueFromId(EScriptObject *so, const char *path, void **out) // 0x005d2520
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (GetLuaTableFromName(path, true)) {
        lua_gettable(m_L, -2);
        if (lua_type(m_L, -1) != 1 && lua_type(m_L, -1) == 2) {
            *out = lua_toid(m_L, -1);
            result = true;
        }
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptVM::GetScriptTableValue(EScriptObject *so, const char *path, const char **out) // 0x005d25e0
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (GetLuaTableFromName(path, true)) {
        lua_gettable(m_L, -2);
        if (lua_type(m_L, -1) != 1 && lua_type(m_L, -1) == 3) {
            *out = lua_tostring(m_L, -1);
            result = true;
        }
    }
    lua_settop(m_L, top);
    return result;
}

// 0x005cfa80. A dead object only has its name looked up (the report that used
// it is compiled out); otherwise its gLSO entry is cleared and it is marked dead.
void EScriptVM::DelayedRemoveScript(EScriptObject *so)
{
    if (so->m_dead) {
        so->GetName();
    } else {
        lua_getglobal(m_L, "gLSO");
        lua_pushstring(m_L, so->GetName());
        lua_pushnil(m_L);
        lua_rawset(m_L, -3);
        lua_settop(m_L, -2);
        so->m_dead = true;
    }
}

// 0x005ce670. Removes and frees one matching timer.
bool EScriptVM::KillTimer(EScriptObject *so, unsigned short id, const char *name)
{
    bool result = true;
    do {
        int index;
        ScriptTimer *timer = (ScriptTimer *)FindTimer(so, id, name, &index);
        if (!timer) {
            result = false;
            break;
        }
        m_timerQueue->RemoveAt(index);
        delete timer;
    } while (0);
    return result;
}

// 0x005cae50. Reads the script table's Name field. lua_isstring also accepts
// numbers, which lua_tostring converts in place; any other type gives null.
const char *EScriptObject::GetName()
{
    lua_State *L = GetScriptManager()->GetState();
    int top = lua_gettop(L);
    const char *name = 0;
    lua_getref(L, m_ref);
    lua_pushstring(L, "Name");
    lua_gettable(L, -2);
    if (lua_isstring(L, -1))
        name = lua_tostring(L, -1);
    lua_settop(L, top);
    return name;
}

struct EScriptBaseClass {
    char pad0[5];
    unsigned char m_5;              // 0x05
    unsigned short m_6;             // 0x06
};

void EScriptVM::DebugDumpBaseClassHash() // 0x005cf940
{
    ScriptError("Dumping BaseClass Hash");
    ScriptError("----------------------");
    for (TResourceCache<EScriptBaseClass>::Iterator it((TResourceCache<EScriptBaseClass> *)m_baseClasses); it.IsValid(); it.Next())
        NativeDiagnostic("%i %i %s", it.GetValue()->m_5, it.GetValue()->m_6, it.GetName());
    ScriptError("All Done :)");
}

EScriptObject *EScriptVM::FindScriptByName(const char *name) // 0x005d05d0
{
    if (g_findScriptsInLua) {
        lua_getglobal(m_L, "gLSO");
        lua_pushstring(m_L, name);
        lua_rawget(m_L, -2);
        EScriptObject *so = GetScriptObjectArg(m_L, -1, true, false);
        lua_settop(m_L, -3);
        return so;
    } else {
        EListNode *node = GetObjects();
        while (node) {
            EScriptObject *object = (EScriptObject *)ListNext(node);
            const char *objectName = object->GetName();
            if (objectName && strcmp(name, objectName) == 0)
                return object;
        }
    }
    return 0;
}

EScriptObject *EScriptVM::GetLevelScriptObject() // 0x005d4310
{
    return FindScriptByName("LevelScript");
}

// Goes into the tables of a path such as "a.b.c". For a set, the last name stays
// on the stack as a key instead of its value.
bool EScriptVM::GetLuaTableFromName(const char *path, bool forSet) // 0x005d1520
{
    ESplitText split(path, '.');
    int num = forSet ? split.m_count : split.m_count + 1;
    int i;
    for (i = 0; i < num; i++) {
        lua_pushstring(m_L, split.Get(i));
        lua_gettable(m_L, -2);
        if (lua_type(m_L, -1) == LUA_TNIL)
            return false;
    }
    if (forSet)
        lua_pushstring(m_L, split.Get(i));
    return true;
}

extern "C" {
    void lua_cleanup_6b1f70(void *L, void *stack, int a, int b); // 0x006b1f70
    void lua_unref(lua_State *L, int ref); // 0x006b0070
}
extern double GetScriptTime(); // 0x005ca8e0
extern char *CopyFileName(const char *s, int category); // 0x006a6e50
extern void *FindEntityClassById(int id); // 0x00420850
extern void *FindEntityClassByName(const char *name); // 0x004207c0
extern int g_defaultEntityClass; // 0x007834b4

struct EScriptThread_5ca670 {
    ~EScriptThread_5ca670();                 // 0x005ca5e0
    void *GetStackTop();                // 0x005ca650
    void InitThreadForRun(int state);       // 0x005ca670

    char pad0[0x40];
    struct LuaStateView {
        void *top;
        void *stack;
    } *m_L;                             // 0x40
    void *m_44;                         // 0x44
    char pad48[0x4c - 0x48];
    int m_status;                       // 0x4c
    char *m_stackBase;                  // 0x50
    int m_stackSize;                    // 0x54
    int m_waitState;                    // 0x58
};

EScriptThread_5ca670::~EScriptThread_5ca670() // 0x005ca5e0
{
    lua_cleanup_6b1f70(m_L, m_L->stack, 0, -1);
    void *a = m_L;
    _aligned_free(a);
    void *b = m_44;
    _aligned_free(b);
    void *c = m_stackBase;
    _aligned_free(c);
}

void *EScriptThread_5ca670::GetStackTop() // 0x005ca650
{
    return (void *)(m_stackSize + (int)m_stackBase - 4);
}

void EScriptThread_5ca670::InitThreadForRun(int state) // 0x005ca670
{
    m_waitState = state;
    m_status = 1;
}

#pragma pack(push, 4)
struct EScriptTimer {
    EScriptTimer(int id, EScriptObject *obj, float delay, unsigned short type, unsigned short flags, const char *msg); // 0x005ca900
    ~EScriptTimer();                    // 0x005ca980
    void CleanupReferences();              // 0x005ca9b0
    void ClearTarget();                 // 0x005ca9f0

    int m_id;                           // 0x00
    EScriptObject *m_obj;               // 0x04
    char *m_msg;                        // 0x08
    double m_fireTime;                  // 0x0c
    float m_interval;                   // 0x14
    unsigned short m_type;              // 0x18
};
#pragma pack(pop)

bool CompareScriptTimer(const EScriptTimer **a, const EScriptTimer **b) // 0x005ca8a0
{
    return (*a)->m_fireTime < (*b)->m_fireTime;
}

EScriptTimer::EScriptTimer(int id, EScriptObject *obj, float delay, unsigned short type, unsigned short flags, const char *msg) // 0x005ca900
{
    m_id = id;
    m_obj = obj;
    m_msg = 0;
    m_type = type;
    m_fireTime = GetScriptTime() + delay;
    m_interval = (flags & 1) ? 0.0f : delay;
    if (msg)
        m_msg = CopyFileName(msg, 4);
}

EScriptTimer::~EScriptTimer() // 0x005ca980
{
    char *p = m_msg;
    _aligned_free(p);
}

void EScriptTimer::CleanupReferences() // 0x005ca9b0
{
    if (m_obj && m_obj->IsPendingKill())
        ClearTarget();
}

void EScriptTimer::ClearTarget() // 0x005ca9f0
{
    m_obj = 0;
}

struct EScriptObjectSoftReference {
    EScriptObjectSoftReference();                       // 0x005cab50
    ~EScriptObjectSoftReference();                      // 0x005cab70
    void Release();                     // 0x005cab90

    int m_ref;                          // 0x00
};

EScriptObjectSoftReference::EScriptObjectSoftReference() // 0x005cab50
{
    m_ref = -1;
}

EScriptObjectSoftReference::~EScriptObjectSoftReference() // 0x005cab70
{
    Release();
}

void EScriptObjectSoftReference::Release() // 0x005cab90
{
    if (m_ref != -1) {
        EScriptVM *mgr = GetScriptManager();
        lua_State *L = mgr->m_L;
        lua_unref(L, m_ref);
        m_ref = -1;
    }
}

struct EScriptWatcher {
    ~EScriptWatcher();                  // 0x005c9900
    void operator delete(void *p) { _aligned_free(p); }
};

class EScriptObject_5cada0 {
public:
    ~EScriptObject_5cada0();            // 0x005cada0
    void SetName(int flag);           // 0x005caf20

    EEntity *m_entity;                  // 0x00
    ContextListBase m_watchers;         // 0x04
    bool m_dead : 1;                    // 0x1c
    bool m_1c_1 : 1;
    bool m_1c_2 : 1;
    bool m_1c_3 : 1;
    bool m_1c_4 : 1;
    bool m_paused : 1;
    unsigned char m_1d;                 // 0x1d
    unsigned char m_pendingKill;        // 0x1e
    unsigned char m_threadIndex;        // 0x1f
    short m_ref;                        // 0x20
};

EScriptObject_5cada0::~EScriptObject_5cada0() // 0x005cada0
{
    if (!m_pendingKill)
        ((EScriptObject *)this)->DelayedDelete();
    m_pendingKill = 2;
    SetName(0);
    m_entity = (EEntity *)0xdeadbeef;
    while (!((EListBase *)&m_watchers)->IsEmpty())
        delete (EScriptWatcher *)((EListBase *)&m_watchers)->RemoveHead();
}

const char *EScriptObject::DebugGetName() // 0x005caf00
{
    return GetName();
}

void *EScriptObject::GetEntityClass() // 0x005cb0a0
{
    void *a = 0;
    const char *b;
    int c;
    if (GetIntField("EntityType", &c)) {
        if (c == -1)
            return 0;
        a = FindEntityClassById(c);
        if (!a)
            GetName();
    } else if (GetStringField("EntityType", &b)) {
        a = FindEntityClassByName(b);
        if (!a)
            GetName();
    }
    if (!a)
        a = &g_defaultEntityClass;
    return a;
}

bool EScriptObject::AttachToEntity(EEntity *entity) // 0x005cb140
{
    EScriptObject *existing = entity->m_scriptObject;
    if (existing)
        return false;
    if (m_entity)
        return false;
    entity->m_scriptObject = this;
    m_entity = entity;
    m_1c_4 = false;
    return true;
}

bool EScriptObject::DetachFromEntity() // 0x005cb190
{
    if (!m_entity)
        return false;
    EEntity *ent = m_entity;
    ent->m_scriptObject = 0;
    m_entity = 0;
    m_1c_4 = true;
    return true;
}

