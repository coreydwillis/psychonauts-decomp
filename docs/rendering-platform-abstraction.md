# Rendering and Platform Abstraction Decision (#26)

This document records the rendering and platform backend decision for the native decomp engine (`#13`, `#17`) and the Apple Silicon / static recompilation path (`#42`, `#43`).

All binary observations below come from the pinned Windows reference executable (`Psychonauts.exe`, SHA-256 `cec69da17e9a5a385f88b8667f9370bf25198a12604a4c251459f68ca077a7e3`).

## 1. Empirical Audit of D3D9 and Platform Call Sites

### Original Rendering Queue (`#13`: 36 named entries, 25,861 B)

None of the original 36 named entries in `#13` (`0x0056bf50` through `0x005c5850`) call Direct3D 9 or D3DX9 directly. All 36 are high-level Lua-facing camera, debug-draw, particle, lighting, fog, decal, and video bindings (`PointVisibleFromCamera_impl`, `DrawLine_impl`, `SetPCDisplayOptions_impl`, `PESetDistribution_impl`, `PlayVideo_impl`, `AttachDecal_impl`, etc.) that talk to the engine's internal renderer layer rather than `IDirect3DDevice9`.

### Direct3D 9 and D3DX9 Imports Across the Entire Binary

Every Direct3D 9 and D3DX9 import is isolated behind a single 6-byte IAT thunk in `0x006eccd0..0x006ecd2a`, with tightly localized callers:

| Import | Thunk VA | Callers | Role |
| :--- | :--- | :--- | :--- |
| `d3d9.dll!Direct3DCreate9` | `0x006eccd0` | `0x0067dc20` (1) | Renderer device creation |
| `d3dx9_40.dll!D3DXSaveSurfaceToFileA` | `0x006eccd6` | `0x0067aa10` (1) | Screenshot capture |
| `d3dx9_40.dll!D3DXAssembleShader` | `0x006eccdc` | `0x0067af60`, `0x0067b6b0` (2) | `vs_1_1`/`vs_2_0`/`ps_1_1`/`ps_2_0` assembly |
| `d3dx9_40.dll!D3DXCreateBuffer` | `0x006ecce2` | `0x0067af60`, `0x0067b6b0` (2) | Shader buffer allocation |
| `d3dx9_40.dll!D3DXCompileShader` | `0x006ecce8` | `0x0067b6b0` (1) | HLSL shader compilation |
| `d3dx9_40.dll!D3DXGetShaderConstantTable` | `0x006eccee` | `0x0067c570` (1) | Shader constant reflection |
| `d3dx9_40.dll!D3DXFilterTexture` | `0x006eccf4` | `0x00685d60` (1) | Mipmap generation |
| `d3dx9_40.dll!D3DXMatrixLookAtRH` | `0x006eccfa` | `0x00692480` (1) | Pure CPU matrix math |
| `d3dx9_40.dll!D3DXMatrixPerspectiveFovRH` | `0x006ecd00` | `0x006924d0` (1) | Pure CPU matrix math |
| `d3dx9_40.dll!D3DXMatrixOrthoRH` | `0x006ecd06` | `0x00692660` (1) | Pure CPU matrix math |
| `d3dx9_40.dll!D3DXMatrixReflect` | `0x006ecd0c` | `0x006926c0` (1) | Pure CPU matrix math |
| `d3dx9_40.dll!D3DXMatrixRotationQuaternion` | `0x006ecd12` | `0x00692700`, `0x00692720`, `0x0069f3b0` (3) | Pure CPU matrix math |
| `d3dx9_40.dll!D3DXMatrixInverse` | `0x006ecd18` | `0x00692760` (1) | Pure CPU matrix math |
| `d3dx9_40.dll!D3DXVec4Transform` | `0x006ecd1e` | `0x00693280` (1) | Pure CPU vector math |
| `d3dx9_40.dll!D3DXQuaternionMultiply` | `0x006ecd24` | `0x0069f320` (1) | Pure CPU quaternion math |
| `d3dx9_40.dll!D3DXQuaternionRotationMatrix` | `0x006ecd2a` | `0x0069f380` (1) | Pure CPU quaternion math |

### Companion Platform Imports

- **Input:** `DINPUT8.dll!DirectInput8Create` (`0x006eb98e`, 1 caller `0x00402810`), `XINPUT1_3.dll!ord_2` (`XInputGetState`, 3 callers: `0x00402a00`, `0x004062e0`, `0x004065f0`), `XINPUT1_3.dll!ord_3` (`XInputSetState`, 1 caller `0x00406740`).
- **Audio:** `DSOUND.dll!ord_1` (`0x006ecd36`, 1 caller `0x0068a680`), `isactwin.dll!ord_2` and `AudioDrv.dll!ord_3` (1 caller `0x0068b170`).
- **Video:** `binkw32.dll` (11 imports, 1 caller each except `_BinkOpen@8`, `_BinkClose@4`, `_BinkGetTrackID@8`, `_BinkSetSoundTrack@8`).
- **Timing / Windowing:** `WINMM.dll!timeGetTime` (4 sites), `USER32.dll` (36 imports), `KERNEL32.dll` (68 imports).

Because all D3D9 device creation and shader/texture calls live in `0x0067aa10..0x00685d60` and all 9 D3DX9 math imports are pure CPU wrappers in `0x00692480..0x0069f3b0`, the game already has a clean internal renderer boundary.

## 2. Option Comparison

| Option | Apple Silicon arm64 (macOS 28+) | Serves Static Recomp (#43) | Serves Native Decomp (#17) | Effort & Risk |
| :--- | :--- | :--- | :--- | :--- |
| **A. Keep D3D9 via Wine / DXVK** | Blocked on macOS 28 (32-bit x86 / Rosetta removal) | No native arm64 path | Poor (requires Wine/DXVK translation on macOS) | Low on Linux, unacceptable on Apple Silicon |
| **B. SDL2 + OpenGL 2.1 / 3.3** | Deprecated on macOS; no Metal; brittle on future macOS | Requires D3D9-to-GL translator | Medium, but dead-end on Apple Silicon | Medium effort, high long-term macOS risk |
| **C. SDL3 + `SDL_GPU` (Metal / Vulkan / D3D12) behind a thin D3D9/renderer shim** | Native Metal on Apple Silicon arm64 | Yes: a thin `IDirect3DDevice9` shim maps recomp COM calls onto `SDL_GPU` | Yes: decomp renderer calls the same `SDL_GPU` backend directly | Medium effort; single portable stack for Windows, Linux, and macOS arm64 |
| **D. Custom Vulkan + MoltenVK** | Works via MoltenVK translation layer | Requires full D3D9-to-Vulkan shim | High boilerplate (swapchains, descriptors, sync) | High effort vs `SDL_GPU` |

## 3. Decision

Adopt **Option C: SDL3 + `SDL_GPU`** for both the native decomp engine (`#13`, `#17`) and any static recompilation (`#43`) targeting Apple Silicon (`#42`):

1. **Windowing, Events, Input, and Timing:** Use **SDL3** (`SDL_Window`, `SDL_Gamepad`, keyboard/mouse events, `SDL_GetTicks`) to replace `USER32`, `WINMM`, `DirectInput8`, and `XInput1_3` across Windows, Linux, and macOS arm64.
2. **Rendering Backend:** Target **SDL3 `SDL_GPU`** (native Metal on macOS arm64, Vulkan on Linux, D3D12/Vulkan on Windows).
   - For the **decomp engine (`#13`, `#17`)**, implement the engine's internal renderer layer (`0x0067a000..0x00689fff`) directly on top of `SDL_GPU`.
   - For a **recomp-first Apple Silicon milestone (`#42`, `#43`)**, place a thin `IDirect3DDevice9` shim on top of the same `SDL_GPU` backend so translated D3D9 vtable calls reuse the exact same GPU layer and shaders.
3. **D3DX9 Replacement:**
   - Replace the **9 D3DX9 math imports** (`0x00692480..0x0069f3b0`) with standalone portable C++ math (zero external dependency).
   - Replace the **4 D3DX9 shader imports** (`vs_1_1`/`vs_2_0`/`ps_1_1`/`ps_2_0`) with a shader translation pipeline targeting SPIR-V (Vulkan), MSL (Metal), and DXIL (D3D12) via `SDL_shadercross` / `SPIRV-Cross`.
   - Replace `D3DXFilterTexture` and `D3DXSaveSurfaceToFileA` with `SDL_GPU` mipmap generation (`SDL_GenerateMipmapsForGPUTexture`) and PNG/BMP surface export.
4. **Audio and Video:** Route audio output through **SDL3 Audio** (replacing `DirectSound` output while keeping ISACT/AudioDrv bank decoding behind a clean interface) and decode Bink video frames via a portable Bink decoder (`libavcodec` or equivalent) uploaded to an `SDL_GPU` texture.

This decision keeps Windows x86 VC++ 2008 RTM byte-matching untouched while giving `#13`, `#17`, `#42`, and `#43` a single, native Apple Silicon-ready platform and rendering stack.
