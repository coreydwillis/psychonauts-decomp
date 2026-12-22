// Calls from the engine into the scripts. The names are provisional.
#include <stdarg.h>
#include "engine.h"

void SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...);

bool CallScriptFunction(EScriptObject *so, const char *name, const char *fmt, ...) // 0x005ceb20
{
    va_list args;
    va_start(args, fmt);
    bool ok = so->CallV(name, fmt, args);
    va_end(args);
    return ok;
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
