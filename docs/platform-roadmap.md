# Platform roadmap

Multiplayer (PsyCoopDX) has to work on every build of Psychonauts that players use, and on
the builds this project produces:

| Build | Platforms | Status in this repo |
| --- | --- | --- |
| Steam | Windows, macOS, Linux | Windows executable is the matching reference; macOS and Linux to inventory (#41, [store and OS matrix](binary-versions.md)) |
| GOG | Windows, macOS, Linux | Windows executable is byte-identical to Steam's; macOS and Linux to inventory (#41) |
| Static recompilation of the Windows executable | Windows, Linux, macOS (arm64) | Feasible (#43, [static-recompilation-feasibility.md](static-recompilation-feasibility.md)); chosen primary route for Apple Silicon (#42, [apple-silicon-plan.md](apple-silicon-plan.md)) |
| Linked decomp engine | Windows, Linux, macOS (arm64) | Needs #16 and #17; backend decided in #26 ([SDL3 + `SDL_GPU`](rendering-platform-abstraction.md)) |

## Why Apple Silicon comes first

The current macOS release has not been updated in years and, as Corey notes, will no longer
be supported on macOS 28. A native arm64 build is therefore needed next year for Mac players
to keep playing at all. #42 compares two routes:

1. **Recomp first.** Translate the pinned Windows executable to portable C, build it for
   arm64 with native replacements for its Windows imports, and swap in decompiled functions
   as they match. This can reach a playable build long before the decomp is complete.
2. **Decomp engine.** Link the reconstructed engine (#16), port it to 64-bit (#17) and pick a
   portable renderer (#26). This is the long-term goal and reuses everything the recomp
   needs to replace.

#43 confirmed that the pinned Windows executable is well suited for static recompilation (fixed `0x00400000` image base, stripped relocations, 9 SEH functions, 286 optional SSE instructions, and 295 total imports). #42 therefore selects **Recomp first on SDL3 + `SDL_GPU` (Metal)** ([apple-silicon-plan.md](apple-silicon-plan.md)), continuously swapping in matched decomp functions as #16 and #17 advance.

Both routes run on a platform without Windows, so the imports listed in
[import thunks and static runtime code](runtime-imports.md) need a substitute on macOS and
Linux. The multimedia and store ones need real replacements: Direct3D 9 and D3DX9,
DirectInput 8, XInput 1.3, DirectSound with the ISACT audio driver, Bink video and the Steam
API (or GOG Galaxy). The rest (KERNEL32, USER32, WINMM, OLE32/OLEAUT32, SHELL32 and the
MSVCR90 runtime) need a thin compatibility layer. The recomp needs these substitutes for the
translated code's calls; the decomp engine needs them behind its own platform layer (#26).
The DirectInput data formats the game uses are the stock mouse, keyboard and joystick ones.

## Version differences that matter

- **Addresses.** Hook points differ per build. #44 keeps one table of them in
  [multiplayer hooks](multiplayer-hooks.md) (starting with `g_game` at `0x0078bc20`, the main
  frame function at `0x004fbda0`, level loading, the input recorder and Raz's physics), with
  the address in each build.
- **Symbols.** The Linux and macOS ports may carry symbol names the Windows build lacks;
  #4 uses them to name Windows functions, and they speed up every route above.
- **Store integration.** The Windows executable imports the Steam API by name. A GOG build
  of the same bytes still carries those imports, so store-specific behaviour has to be
  checked per build, not assumed.
- **Saves and scripts.** Players on different builds will share sessions, so save-game and
  script-archive compatibility across builds is part of #41.

## Order of work

1. Keep matching and triaging the Windows reference; every match helps both routes.
2. Inventory the other store builds (#41) and fill the hook table (#44).
3. Renderer/platform backend (#26: `SDL3` + `SDL_GPU`), static recomp feasibility (#43), and Apple Silicon route (#42: recomp-first with incremental decomp swap) are decided; see [rendering-platform-abstraction.md](rendering-platform-abstraction.md), [static-recompilation-feasibility.md](static-recompilation-feasibility.md), and [apple-silicon-plan.md](apple-silicon-plan.md).
4. First arm64 milestone: a build that reaches the main menu.
