// EScriptManager value setters; names follow script callers and stay provisional.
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
bool EScriptManager::SetValue(EScriptObject *so, const char *path, EScriptObject *value) // 0x005d1fb0
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (PushPath(path, true)) {
        lua_getref(m_L, value->m_ref);
        lua_settable(m_L, -3);
        result = true;
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptManager::SetValue(EScriptObject *so, const char *path, const char *value) // 0x005d2050
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (PushPath(path, true)) {
        lua_pushstring(m_L, value);
        lua_settable(m_L, -3);
        result = true;
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptManager::SetValue(EScriptObject *so, const char *path, int value) // 0x005d20e0
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (PushPath(path, true)) {
        lua_pushint(m_L, value);
        lua_settable(m_L, -3);
        result = true;
    }
    lua_settop(m_L, top);
    return result;
}

// 0x005d2170: stores raw float bits; the parameter type is provisional.
bool EScriptManager::SetRawValue(EScriptObject *so, const char *path, int bits)
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (PushPath(path, true)) {
        lua_pushrawnumber(m_L, bits);
        lua_settable(m_L, -3);
        result = true;
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptManager::SetValue(EScriptObject *so, const char *path, float value) // 0x005d2200
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (PushPath(path, true)) {
        lua_pushnumber(m_L, value);
        lua_settable(m_L, -3);
        result = true;
    }
    lua_settop(m_L, top);
    return result;
}

// Getters: resolve the path, read the field and convert it when it has the
// expected Lua type (number 2, string 3, table 4); nil (1) leaves *out alone.
bool EScriptManager::GetObject(EScriptObject *so, const char *path, EScriptObject **out) // 0x005d22a0
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (PushPath(path, true)) {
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

bool EScriptManager::GetNumber(EScriptObject *so, const char *path, float *out) // 0x005d2390
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (PushPath(path, true)) {
        lua_gettable(m_L, -2);
        if (lua_type(m_L, -1) != 1 && lua_type(m_L, -1) == 2) {
            *out = lua_tonumber(m_L, -1);
            result = true;
        }
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptManager::GetValue(EScriptObject *so, const char *path, int *out) // 0x005d2450
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (PushPath(path, true)) {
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

bool EScriptManager::GetRawValue(EScriptObject *so, const char *path, void **out) // 0x005d2520
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (PushPath(path, true)) {
        lua_gettable(m_L, -2);
        if (lua_type(m_L, -1) != 1 && lua_type(m_L, -1) == 2) {
            *out = lua_torawvalue(m_L, -1);
            result = true;
        }
    }
    lua_settop(m_L, top);
    return result;
}

bool EScriptManager::GetString(EScriptObject *so, const char *path, const char **out) // 0x005d25e0
{
    bool result = false;
    int top = lua_gettop(m_L);
    lua_getref(m_L, so->m_ref);
    if (PushPath(path, true)) {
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
void EScriptManager::KillScript(EScriptObject *so)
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
bool EScriptManager::KillTimer(EScriptObject *so, unsigned short id, const char *name)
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

void EScriptManager::DumpBaseClassHash() // 0x005cf940
{
    ScriptError("Dumping BaseClass Hash");
    ScriptError("----------------------");
    for (TResourceCache<EScriptBaseClass>::Iterator it((TResourceCache<EScriptBaseClass> *)m_baseClasses); it.IsValid(); it.Next())
        NativeDiagnostic("%i %i %s", it.GetValue()->m_5, it.GetValue()->m_6, it.GetName());
    ScriptError("All Done :)");
}

EScriptObject *EScriptManager::FindByName(const char *name) // 0x005d05d0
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

EScriptObject *EScriptManager::GetLevelScript() // 0x005d4310
{
    return FindByName("LevelScript");
}

// Goes into the tables of a path such as "a.b.c". For a set, the last name stays
// on the stack as a key instead of its value.
bool EScriptManager::PushPath(const char *path, bool forSet) // 0x005d1520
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

// Runs script text. "self" is the given object, or nil, while it runs. With a size
// the text does not have to end with a zero.
bool EScriptManager::RunText(const char *code, EScriptObject *self, float *result, int size) // 0x005cf250
{
    void *old24 = m_L->unknown24;
    void *saved20 = m_L->unknown20;
    m_L->unknown24 = 0;
    m_L->unknown20 = self;
    lua_getglobal(m_L, "self");
    int base = lua_gettop(m_L);
    if (self) {
        lua_getref(m_L, self->m_ref);
        lua_setglobal(m_L, "self");
    } else {
        lua_pushnil(m_L);
        lua_setglobal(m_L, "self");
    }
    int status;
    if (size)
        status = lua_dobuffer(m_L, code, size, "buff");
    else
        status = lua_dostring(m_L, code);
    m_L->unknown24 = old24;
    m_L->unknown20 = saved20;
    if (result) {
        if (status == 0 && lua_gettop(m_L) != base && lua_isnumber(m_L, -1))
            *result = lua_tonumber(m_L, -1);
        else
            *result = 0.0f;
    }
    lua_settop(m_L, base);
    lua_setglobal(m_L, "self");
    return status ? false : true;
}
