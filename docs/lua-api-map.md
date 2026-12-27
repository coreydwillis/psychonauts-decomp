# Lua to native registration map

How the script functions are registered in the executable, and how to find them there.
The addresses are for the Windows executable in [binary versions](binary-versions.md).
In the source, the macros in [`src/game/ScriptAPI.h`](../src/game/ScriptAPI.h) make the
registrations and the stack wrappers.

Each registration is an initializer of 25 bytes with the same shape: frame setup, push
the name, push the registered function, `ECX` = registration object, call to
`0x005af520`, frame exit. Searching the executable for it finds all 1,134. The objects
are in the `.dflua` section.

1,118 functions have a stack wrapper, which is what gets registered. It calls the real
function, called `<name>_impl` in `engine/functions.csv`. The other 16 are registered
directly and have no `_impl`.

`ELuaHelper::ELuaHelper` at `0x005af520` stores function/name/next at +0/+4/+8, updates
the list head at `0x0078caa4` and increments the count at `0x0078caa0`.
`RegisterScriptAPIFunctions` at `0x005af7c0` sorts the list without regard to case and
calls `lua_pushcclosure` (`0x006af810`) and `lua_setglobal` (`0x006afbf0`). All four match.

Four of the functions show what the sound manager's virtual functions do. All four match in
[`src/game/sound_lua.cpp`](../src/game/sound_lua.cpp).

| Lua name | Registered wrapper | Implementation | Virtual function of `ESoundManager` |
| --- | --- | --- | --- |
| StopAllSounds | 0x00599330 | 0x00599390 | +0x58 `StopAll` |
| SoundSetTriggerVariable | 0x0059a2b0 | 0x0059a310 | +0xc0 `SetTriggerVariable`, number, value and zero |
| SoundGetTriggerVariable | 0x0059a3d0 | 0x0059a430 | +0xc4 `GetTriggerVariable`, number, returns the value |
| SoundSetParameterControl | 0x0059a4f0 | 0x0059a550 | +0xc8 `SetParameterControl`, name, value and two handles |

What the functions do for a script is described in the
[Psychonauts Lua API documentation](https://psycholuaapi.readthedocs.io/). This page only
covers their names and addresses in this executable.
