// Native PsyCoopDX DecompEngineHooks bridge bound to reconstructed Lua 4.0 + GameApp.
#include "psycoop_hooks.h"
#include "../game/engine.h"   // relative, so the per-folder VC++ 2008 strict build finds it

static EScriptManager *g_script_manager_override = 0;

void PsyCoopBindScriptManager(EScriptManager *scripts)
{
    g_script_manager_override = scripts;
}

static void *hook_get_global_lua_state(void *user_data)
{
    (void)user_data;
    EScriptManager *scripts = g_script_manager_override ? g_script_manager_override
                                                        : (g_game ? &g_game->m_scripts : 0);
    return scripts ? scripts->m_L : 0;
}

static void hook_set_require_preload(void *user_data, bool required)
{
    (void)user_data;
    (void)required;
}

static int hook_lua_dostring(void *L, const char *str)
{
    if (!L || !str)
        return -1;
    return lua_dostring((lua_State *)L, str);
}

static void hook_lua_getglobal(void *L, const char *name)
{
    if (!L || !name)
        return;
    lua_getglobal((lua_State *)L, name);
}

static int hook_lua_gettop(void *L)
{
    return L ? lua_gettop((lua_State *)L) : 0;
}

static void hook_lua_settop(void *L, int idx)
{
    if (L)
        lua_settop((lua_State *)L, idx);
}

static float hook_lua_tonumber(void *L, int idx)
{
    return L ? (float)lua_tonumber((lua_State *)L, idx) : 0.0f;
}

static const char *hook_lua_tostring(void *L, int idx)
{
    return L ? lua_tostring((lua_State *)L, idx) : 0;
}

static int hook_lua_type(void *L, int idx)
{
    return L ? lua_type((lua_State *)L, idx) : LUA_TNONE;
}

void PsyCoopPopulateDecompHooks(PsyCoopEngineHooks *out,
                                PsyCoopEngineHooks::OnHudMessageFn on_hud_message,
                                void *user_data)
{
    if (!out)
        return;
    out->user_data = user_data;
    out->get_global_lua_state = hook_get_global_lua_state;
    out->set_require_preload = hook_set_require_preload;
    out->is_in_cutscene = 0;
    out->on_hud_message = on_hud_message;

    out->lua_dostring = hook_lua_dostring;
    out->lua_getglobal = hook_lua_getglobal;
    out->lua_gettop = hook_lua_gettop;
    out->lua_settop = hook_lua_settop;
    out->lua_tonumber = hook_lua_tonumber;
    out->lua_tostring = hook_lua_tostring;
    out->lua_type = hook_lua_type;
}
