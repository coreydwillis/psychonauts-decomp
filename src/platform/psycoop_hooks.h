// Hooks for Brain Tumbler, the multiplayer mod. It was called PsyCoopDX, so the names here still say PsyCoop.
//
// Exposes a binary-compatible callback table matching psycoop::DecompEngineHooks
// from Brain Tumbler's src/adapter/decomp_engine_adapter.h, bound directly to the
// reconstructed GameApp::m_scripts Lua 4.0 VM without runtime injection.

#ifndef PSY_PSYCOOP_HOOKS_H
#define PSY_PSYCOOP_HOOKS_H

struct PsyCoopEngineHooks {
    typedef void *(*GetLuaStateFn)(void *user_data);
    typedef void (*SetRequirePreloadFn)(void *user_data, bool required);
    typedef bool (*IsInCutsceneFn)(void *user_data);
    typedef void (*OnHudMessageFn)(void *user_data, const char *message);

    typedef int (*LuaDoStringFn)(void *L, const char *str);
    typedef void (*LuaGetGlobalFn)(void *L, const char *name);
    typedef int (*LuaGetTopFn)(void *L);
    typedef void (*LuaSetTopFn)(void *L, int idx);
    typedef float (*LuaToNumberFn)(void *L, int idx);
    typedef const char *(*LuaToStringFn)(void *L, int idx);
    typedef int (*LuaTypeFn)(void *L, int idx);

    void *user_data;
    GetLuaStateFn get_global_lua_state;
    SetRequirePreloadFn set_require_preload;
    IsInCutsceneFn is_in_cutscene;
    OnHudMessageFn on_hud_message;

    LuaDoStringFn lua_dostring;
    LuaGetGlobalFn lua_getglobal;
    LuaGetTopFn lua_gettop;
    LuaSetTopFn lua_settop;
    LuaToNumberFn lua_tonumber;
    LuaToStringFn lua_tostring;
    LuaTypeFn lua_type;

    bool is_complete() const
    {
        return get_global_lua_state != 0 &&
               lua_dostring != 0 &&
               lua_getglobal != 0 &&
               lua_gettop != 0 &&
               lua_settop != 0 &&
               lua_tonumber != 0 &&
               lua_tostring != 0 &&
               lua_type != 0;
    }
};

class EScriptVM;

// Override the EScriptVM source used by the hooks bridge (e.g. in tests).
// Passing null restores the default g_game->m_scripts lookup.
void PsyCoopBindScriptManager(EScriptVM *scripts);

// Populate a PsyCoopEngineHooks table bound to the live reconstructed engine
// (g_game->m_scripts.m_L) and embedded Lua 4.0 runtime (src/lua/*.c).
void PsyCoopPopulateDecompHooks(PsyCoopEngineHooks *out,
                                PsyCoopEngineHooks::OnHudMessageFn on_hud_message = 0,
                                void *user_data = 0);

#endif
