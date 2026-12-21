// EScriptManager value setters; names follow script callers and stay provisional.
#include "engine.h"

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
                *out = FindByTable(table);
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
