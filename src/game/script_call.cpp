// Calls from the engine into the scripts. The names are provisional.
#include <stdarg.h>
#include "engine.h"
#include "luafunc.h"

void SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...);

bool CallScriptFunction(EScriptObject *so, const char *name, const char *fmt, ...) // 0x005ceb20
{
    va_list args;
    va_start(args, fmt);
    bool ok = so->CallV(name, fmt, args);
    va_end(args);
    return ok;
}

bool EScriptObject::IsA(const char *className) // 0x005cb050
{
    bool result = false;
    if (CallScriptFunction(this, "IsA", "s/b", className, &result))
        return result;
    else
        return false;
}

bool EScriptObject::CallV(const char *name, const char *fmt, char *args) // 0x005ceb60
{
    lua_State *L = g_game->GetScriptManager()->GetState();
    int base = lua_gettop(L);
    lua_getref(L, m_ref);
    lua_pushstring(L, name);
    lua_gettable(L, -2);
    bool called = g_game->GetScriptManager()->Call(0, fmt, args, this);
    lua_settop(L, base);
    return called;
}

// Takes the object out of the list of objects and tells it that it is gone. Its memory is
// freed later.
void EScriptManager::DeleteObject(EScriptObject *so, bool deleteEntity) // 0x005cfb20
{
    if (!so->m_dead)
        KillScript(so);
    EScriptObject *pending;
    if (so->IsPendingKill())
        pending = so;
    ResourceListNode *it = m_objects.FindFromBack(so, 0);
    m_objects.RemoveNode(it);
    if (!(so->m_1d & 0x20)) {
        if (g_game->m_9035_3)
            SendScriptMessage(so, "Destroyed", 0, 1, "i", 1);
        else
            SendScriptMessage(so, "Destroyed", 0, 1, 0);
    }
    lua_getref(m_L, so->m_ref);
    lua_pushstring(m_L, "m_pScriptObject");
    lua_pushrawnumber(m_L, 1);
    lua_settable(m_L, -3);
    lua_settop(m_L, -2);
    if (so->m_entity) {
        EEntity *entity = so->m_entity;
        entity->DetachScript();
        if (deleteEntity)
            g_game->DeleteLater(entity);
    }
    if (so->m_threadIndex) {
        EScriptThread *thread = GetThread(so->m_threadIndex);
        so->m_threadIndex = 0;
        thread->Reset();
        ReleaseThread(thread);
    }
    g_game->DeleteLater(so);
}

// Calls a function that is on the stack, or the global with the given name. fmt has one
// letter for each argument, then a slash and one letter for each result.
bool EScriptManager::Call(const char *global, const char *fmt, char *args, EScriptObject *self) // 0x005cec50
{
    lua_State *L = m_L;
    int base = lua_gettop(L);
    int narg, results, error;
    if (global)
        lua_getglobal(L, global);
    if (lua_type(L, -1) != LUA_TFUNCTION) {
        goto failed;
    }
    narg = 0;
    if (self) {
        lua_getref(L, self->m_ref);
        narg++;
    }
    if (!fmt)
        fmt = "";
    while (*fmt && *fmt != '/') {
        switch (*fmt) {
        case 'd':
        case 'f': {
            double value = va_arg(args, double);
            lua_pushnumber(L, (float)value);
            break;
        }
        case 'i': {
            int value = va_arg(args, int);
            lua_pushnumber(L, value);
            break;
        }
        case 'b': {
            unsigned char value = (unsigned char)va_arg(args, int);     // a bool is passed as an int
            if (value)
                lua_pushnumber(L, 1.0f);
            else
                lua_pushnumber(L, 0.0f);
            break;
        }
        case 's': {
            const char *value = va_arg(args, const char *);
            lua_pushstring(L, value);
            break;
        }
        case 'n': {
            int unused = va_arg(args, int);
            lua_pushnil(L);
            break;
        }
        case 'e': {
            EEntity *entity = va_arg(args, EEntity *);
            if (!entity) {
                lua_pushnil(L);
                break;
            }
            EScriptObject *object = entity->m_scriptObject;
            if (!object) {
                lua_pushnil(L);
                break;
            }
            lua_getref(L, object->m_ref);
            break;
        }
        case 'o': {
            EScriptObject *object = va_arg(args, EScriptObject *);
            if (!object) {
                lua_pushnil(L);
                break;
            }
            lua_getref(L, object->m_ref);
            break;
        }
        case 'v': {
            const char *name = va_arg(args, const char *);
            lua_getglobal(L, name);
            break;
        }
        case 'I': {
            int bits = va_arg(args, int);
            lua_pushrawnumber(L, bits);
            break;
        }
        default:
            goto failed;
        }
        narg++;
        fmt++;
    }
    results = 0;
    if (*fmt == '/') {
        fmt++;
        const char *p = fmt;
        while (*p++)
            results++;
    }
    error = lua_call(L, narg, results);
    if (error) {
        goto failed;
    }
    for (int i = 0; i < results; i++) {
        switch (fmt[i]) {
        case 'd': {
            double *ptr = va_arg(args, double *);
            *ptr = lua_tonumber(L, i - results);
            break;
        }
        case 'f': {
            float *ptr = va_arg(args, float *);
            *ptr = lua_tonumber(L, i - results);
            break;
        }
        case 'i': {
            int *ptr = va_arg(args, int *);
            *ptr = (int)lua_tonumber(L, i - results);
            break;
        }
        case 'b': {
            bool *ptr = va_arg(args, bool *);
            double number = lua_tonumber(L, i - results);
            *ptr = number != 0.0;
            break;
        }
        case 'o': {
            EScriptObject **ptr = va_arg(args, EScriptObject **);
            *ptr = GetScriptObjectArg(L, i - results, true, true);
            break;
        }
        case 'e': {
            EEntity **ptr = va_arg(args, EEntity **);
            EScriptObject *object = GetScriptObjectArg(L, i - results, true, true);
            if (!object)
                *ptr = 0;
            else
                *ptr = object->m_entity;
            break;
        }
        case 'I': {
            void **ptr = va_arg(args, void **);
            *ptr = lua_torawvalue(L, i - results);
            break;
        }
        default:
            goto failed;
        }
    }
    lua_settop(L, base);
    return true;
failed:
    lua_settop(L, base);
    return false;
}

EMeshEntity *EScriptObject::GetMeshEntity() // 0x005cba40
{
    if (m_entity && m_entity->HasMesh())
        return (EMeshEntity *)m_entity;
    else
        return 0;
}
