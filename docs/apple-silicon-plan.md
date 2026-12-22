# Native Apple Silicon (arm64) Plan (#42)

The existing macOS release of *Psychonauts* has not been updated in years and will no longer run on macOS 28. A native Apple Silicon (`arm64`) build is therefore the most time-sensitive platform milestone so macOS players can keep playing single-player and PsyCoopDX multiplayer.

## 1. Route Comparison

| Route | Time to Playable arm64 | Completeness | Dependencies |
| :--- | :--- | :--- | :--- |
| **1. Full Decomp Engine (`#16` -> `#17` -> `#26`)** | Longest (requires reconstructing and 64-bit porting all 10,930 functions; currently 36.42% by count / 13.82% by bytes) | Highest (native 64-bit C++ source) | Full engine match + 64-bit pointer/struct port |
| **2. Recomp-First with Incremental Decomp Swap (`#43` + `#26`)** | Shortest (can boot to main menu before full decomp completes) | High (runs full game natively on arm64 while swapping in matched C++ subsystems over time) | Static x86-32-to-C lifter + `SDL3`/`SDL_GPU` shims for 295 imports |
| **3. Symbol Acceleration (`#4`)** | Accelerator for both routes | Names unnamed Windows functions and validates struct/vtable layouts | Linux/macOS store binaries (`#41`) |

## 2. Chosen Route

**Primary route: Route 2 (Recomp-First on SDL3 + `SDL_GPU`), continuously converging into Route 1 (Native Decomp Engine), accelerated by Route 3 (`#4` symbols).**

- **Why:** Recomp-first is the only route realistic for reaching a playable native Apple Silicon build ahead of macOS 28, and every platform shim it builds (`SDL3`, `SDL_GPU`/Metal, `D3DX9` replacement, audio, Bink, Steam/GOG) is directly reused by the native decomp engine (`#17`, `#26`).
- **Multiplayer compatibility:** Both the recomp build and the native decomp build expose the canonical hook points tracked in [multiplayer-hooks.md](multiplayer-hooks.md) (`#44`) so PsyCoopDX works across Windows, Linux, and macOS arm64.

## 3. macOS arm64 Replacement Matrix

| Windows Dependency (in `Psychonauts.exe`) | macOS arm64 Native Replacement |
| :--- | :--- |
| `d3d9.dll` (1) + `d3dx9_40.dll` (15) | **SDL3 `SDL_GPU` (Metal backend)** behind a thin `IDirect3DDevice9` shim (`#26`); 9 D3DX9 math imports replaced by pure C++; 4 shader imports (`vs_1_1`/`vs_2_0`/`ps_1_1`/`ps_2_0`) translated to Metal Shading Language (MSL) by `recomp/runtime/shader.c` |
| `DINPUT8.dll` (1) + `XINPUT1_3.dll` (2) | **SDL3** keyboard, mouse, and `SDL_Gamepad` |
| `DSOUND.dll` (1) + `isactwin.dll` (1) + `AudioDrv.dll` (1) | **SDL3 Audio** (CoreAudio backend) + portable ISACT/AudioDrv bank decoder |
| `binkw32.dll` (11) | Portable Bink decoder (`libavcodec`) uploading frames to an `SDL_GPU` texture |
| `steam_api.dll` (9) / GOG Galaxy | Native macOS arm64 Steamworks SDK wrapper (or offline/GOG stub) |
| `KERNEL32` (68), `USER32` (36), `WINMM` (1), `SHELL32` (1), `ole32`/`OLEAUT32` (9), `MSVCR90` (138) | Thin POSIX + SDL3 compatibility layer + 32-bit guest memory arena for recomp |

## 4. Milestones

- **M0 (Complete):** Platform backend decided (`#26`: `SDL3` + `SDL_GPU`), static recomp feasibility verified (`#43`), unclassified queue triaged below 500 entries (`#24`), and native CI synthetic harness running (`#28`).
- **M1 (Boot to Main Menu on arm64, in progress):** The translator is done and checked against an emulator ([recomp](../recomp/README.md)). The replacements for Windows, Direct3D, shaders, keyboard and mouse work: on Linux the game reaches its menus and starts a new game. CI builds the same code on Apple Silicon and tests its drawing with Metal. Still to do: run the game on a real Mac, which has not been tried. Original scope: Static x86-32-to-C lifter generates private local C from the pinned Windows reference; minimal `SDL3` + `SDL_GPU` (Metal) + `MSVCR90`/`KERNEL32`/`USER32` shims boot the game through `EFileManager` and Lua 4.0 startup to a rendered main menu (audio/Bink stubbed).
- **M2 (Playable Single Scene on arm64):** Full shader translation (`vs_1_1`/`vs_2_0`/`ps_1_1`/`ps_2_0` -> MSL), `SDL3` input/gamepad, `SDL3` audio + ISACT playback, and save-game I/O; playable Whispering Rock / Boyd scene.
- **M3 (Multiplayer & Store Parity):** Wire PsyCoopDX hooks (`#18`, `#44`), Bink video playback, and Steam/GOG save/script compatibility (`#41`).
- **M4 (Decomp Convergence):** Incrementally replace translated functions with matched C/C++ from `src/game/` and `src/lua/` as `#16` and `#17` advance.
