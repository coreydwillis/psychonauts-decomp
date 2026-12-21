# Multiplayer Hook Points Across Supported Builds (#44)

> Generated from `engine/multiplayer-hooks.json` by `contribute/tools/check_mp_hooks.py`.
> Re-run `python -B contribute/tools/check_mp_hooks.py --write` after updating hook addresses; CI validates function VAs against `engine/functions.csv` and checks this table for drift.

Machine-readable source for PsyCoopDX (`#18`, PsyCoopDX `#6`): [`engine/multiplayer-hooks.json`](../engine/multiplayer-hooks.json).

## Engine Globals & Offsets

| Hook | Purpose | Windows (Steam/GOG) | Linux (Steam/GOG) | macOS (Steam/GOG) | Recomp | Decomp |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `g_game` | Global GameApp singleton pointer | `0x0078bc20` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `g_game (src/game/engine.h)` (verified) |
| `GameApp::m_recorder` | Input recorder pointer on GameApp | `GameApp+0x8c6c` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `GameApp::m_recorder (src/game/engine.h)` (verified) |
| `GameApp::m_playerPhysics` | Raz physics state offset on GameApp | `GameApp+0x818c` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `GameApp+0x818c (provisional field)` (provisional) |

## Engine Entry Points

| Hook | Purpose | Windows (Steam/GOG) | Linux (Steam/GOG) | macOS (Steam/GOG) | Recomp | Decomp |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `GameApp::MainFrame` | Main per-frame engine tick (Init Frame / Run Scripts) | `0x004fbda0` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `unmatched (docs/large-ranges.md)` (pending) |
| `LoadNewLevel_impl` | Lua level-transition entry point (calls GameApp::ResetLevel) | `0x005bbaf0` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `LoadNewLevel_impl (src/game/script_lua.cpp)` (verified) |
| `SendMessage_impl` | Entity/domain script message dispatch (EDomain::SendMessage) | `0x005b87b0` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `SendMessage_impl (src/game/script_lua.cpp)` (verified) |
| `SendMessageToDomain_impl` | Domain-targeted script message dispatch | `0x005b8c40` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `SendMessageToDomain_impl (src/game/script_lua.cpp)` (verified) |

## DecompEngineHooks Lua 4.0 C API

| Hook | Purpose | Windows (Steam/GOG) | Linux (Steam/GOG) | macOS (Steam/GOG) | Recomp | Decomp |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `lua_dostring` | Execute Lua chunk string (DecompEngineHooks::lua_dostring) | `0x006b0ca0` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `lua_dostring (src/lua/ldo.c)` (verified) |
| `lua_getglobal` | Push Lua global onto stack (DecompEngineHooks::lua_getglobal) | `0x006af8c0` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `lua_getglobal (src/lua/lapi.c)` (verified) |
| `lua_gettop` | Read Lua stack top index (DecompEngineHooks::lua_gettop) | `0x006aef20` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `lua_gettop (src/lua/lapi.c)` (verified) |
| `lua_settop` | Adjust Lua stack top index (DecompEngineHooks::lua_settop) | `0x006aef40` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `lua_settop (src/lua/lapi.c)` (verified) |
| `lua_tonumber` | Read float from Lua stack (DecompEngineHooks::lua_tonumber) | `0x006af380` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `lua_tonumber (src/lua/lapi.c)` (verified) |
| `lua_tostring` | Read string from Lua stack (DecompEngineHooks::lua_tostring) | `0x006af410` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `lua_tostring (src/lua/lapi.c)` (verified) |
| `lua_type` | Query Lua stack slot type (DecompEngineHooks::lua_type) | `0x006af080` (verified) | `pending (#4/#41)` (pending) | `pending (#41)` (pending) | `pending (#43)` (pending) | `lua_type (src/lua/lapi.c)` (verified) |
