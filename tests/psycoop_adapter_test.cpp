// Exercise the public PsyCoopDX adapter with a real Lua VM and synthetic game services.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "adapter/decomp_engine_adapter.h"
#include "engine.h"
#include "psycoop_hooks.h"
extern "C" {
#include "lualib.h"
}

GameApp *g_game = nullptr;
static PsyCoopEngineHooks bridge;
static int initial_top;

static void require(bool ok, const char *operation)
{
    if (!ok) {
        std::fprintf(stderr, "Adapter test failed at %s\n", operation);
        std::exit(1);
    }
}

static int checked_script(void *state, const char *script)
{
    const int status = bridge.lua_dostring(state, script);
    if (status)
        std::fprintf(stderr, "Lua error %d in %.90s\n", status, script);
    require(status == 0, "Lua script execution");
    require(bridge.lua_gettop(state) == initial_top, "script stack balance");
    return status;
}

static void receive_hud(void *user, const char *message)
{
    *static_cast<std::string *>(user) = message;
}

int main()
{
    static_assert(LUA_TNUMBER == 2 && LUA_TSTRING == 3, "adapter type tags");
    std::string hud;
    PsyCoopPopulateDecompHooks(&bridge, receive_hud, &hud);
    require(bridge.is_complete(), "hook population");
    psycoop::DecompEngineHooks hooks{
        bridge.user_data, bridge.get_global_lua_state, bridge.set_require_preload,
        bridge.is_in_cutscene, bridge.on_hud_message, checked_script,
        bridge.lua_getglobal, bridge.lua_gettop, bridge.lua_settop,
        bridge.lua_tonumber, bridge.lua_tostring, bridge.lua_type
    };
    psycoop::DecompEngineAdapter adapter(hooks);
    require(adapter.initialize() && !adapter.is_lua_ready(), "unbound state");
    alignas(GameApp) static unsigned char storage[sizeof(GameApp)] = {};
    g_game = reinterpret_cast<GameApp *>(storage);
    lua_State *vm = lua_open(0);
    require(vm != nullptr, "VM creation");
    g_game->m_scripts.m_L = vm;
    lua_baselibopen(vm);
    lua_mathlibopen(vm);
    lua_strlibopen(vm);
    lua_pushnumber(vm, 42);
    initial_top = lua_gettop(vm);
    require(adapter.is_lua_ready(), "bound state");
    checked_script(vm, R"(
        Global = {player = {stats = {arrowheads = 2}}}
        function GetCurrentLevelName() return "TEST" end
        function GetPosition(player) return 3.5, 4, -2 end
        function SetPosition(player, x, y, z) player.x = x player.z = z end
    )");
    require(adapter.get_current_level_code() == "TEST", "level code");
    auto player = adapter.read_local_player_state();
    require(player.position.x == 3.5f && player.position.z == -2, "player coordinates");
    checked_script(vm, "__psycoop_puppets[1] = {}");
    require(adapter.ensure_remote_puppet(1, player.character), "existing remote puppet");
    player.position.x = 8;
    adapter.update_remote_puppet(1, player);
    checked_script(vm, "assert(__psycoop_puppets[1].x == 8 and __psycoop_puppets[1].z == -2)");
    psycoop::SavedProgression progress{};
    progress.arrowheads = 17;
    adapter.apply_saved_progression(progress);
    checked_script(vm, "assert(Global.player.stats.arrowheads == 17)");
    adapter.show_hud_message("Player's test");
    require(hud == "Player's test", "HUD callback");
    require(lua_gettop(vm) == initial_top && lua_tonumber(vm, -1) == 42, "stack sentinel");
    adapter.shutdown();
    require(!adapter.is_lua_ready(), "shutdown");
    g_game = nullptr;
    lua_close(vm);
}
