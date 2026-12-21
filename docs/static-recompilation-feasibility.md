# Static Recompilation Feasibility Study (#43)

This study evaluates statically recompiling the pinned Windows x86 executable (`Psychonauts.exe`, SHA-256 `cec69da17e9a5a385f88b8667f9370bf25198a12604a4c251459f68ca077a7e3`) into portable C/C++ for native 64-bit execution on Windows, Linux, and Apple Silicon (`#42`), with incremental swap-in of matched decompiled functions.

Original binaries and generated C translation outputs remain strictly private and untracked (`contribute/docs/publication-safety.md`).

## 1. Empirical Binary Profile

Measured directly against the pinned PE32 executable:

- **Load layout:** Fixed `ImageBase = 0x00400000`, `EntryPoint = 0x006ed79f`, `Characteristics = 0x0103` (`RELOCS_STRIPPED = true`), no `.reloc` directory, and no TLS callbacks. All absolute addresses in `.rdata`, `.data`, and `.dflua` are static and fixed.
- **Sections:**
  - `.text` (`0x00401000`, `3,124,639` B virtual): engine and static runtime code
  - `.dfluatx` (`0x006fc000`, `15,694` B virtual): Double Fine Lua text/stubs
  - `.rdata` (`0x00700000`, `513,074` B virtual): IAT, RTTI, vtables, string literals, jump tables
  - `.data` (`0x0077e000`, `98,652` B virtual / `16,384` B raw): globals (`g_game` at `0x0078bc20`, etc.) and BSS
  - `.dflua` (`0x00797000`, `44,644` B virtual): Lua registration metadata
  - `.rsrc` (`0x007a2000`, `433,228` B virtual): Windows resources
- **Instruction profile across mapped functions (`816,904` decoded instructions):**
  - **x87 FPU:** `116,278` core instructions (standard 32-bit float / 80-bit stack model; easily lowered to `double` or soft-80-bit helpers).
  - **SSE/SSE2:** Only `286` core instructions, gated by `g_useSSE` (can be forced `false` during initial bring-up to avoid SIMD translation entirely).
  - **SEH / `fs:` segment access:** Only `21` instructions across `9` functions (exceptionally low because the binary was built with `/GS-` and minimal C++ exception handling).
  - **Indirect jumps:** `303` total, of which `258` are standard indexed switch tables (`jmp dword ptr [table + reg*4]`).
  - **Indirect calls:** `7,041` total (predominantly C++ virtual dispatch, COM calls, and `lua_CFunction` callbacks).

## 2. Existing Repo Assets That Feed the Translator

This repository already solves the hardest static-analysis prerequisites for x86-32 recompilation:

1. **Function boundary map (`engine/functions.csv`):** `10,930` mapped entries covering `2,935,679` bytes, eliminating most recursive-descent discovery ambiguity.
2. **RTTI vtable recovery (`tools/triage.py`):** Automatically recovers `157` RTTI classes, `1,056` unique virtual functions, and `2,453` vtable slots, seeding indirect-call dispatch tables.
3. **Call graph and Lua registrations (`tools/native_index.py`):** Indexes all direct edges and all `1,134` Lua C-function registrations (providing the remaining major source of indirect function pointers).
4. **Subsystem triage (`engine/triage.json`):** `6,207` entries routed to subsystem queues (`#24` complete), making it straightforward to isolate subsystems during bring-up.

## 3. Import Shim Surface (295 Imports Across 16 DLLs)

| Category | DLLs & Import Counts | Shim Strategy |
| :--- | :--- | :--- |
| **C Runtime** | `MSVCR90.dll` (138) | Map standard C / math / stdio / heap functions directly to host libc + 32-bit guest heap arena |
| **OS Core & Windowing** | `KERNEL32.dll` (68), `USER32.dll` (36), `WINMM.dll` (1), `SHELL32.dll` (1), `ole32.dll` (4), `OLEAUT32.dll` (5) | Thin POSIX/SDL3 compatibility layer (file I/O, threads, critical sections, window messages, `SDL_GetTicks`) |
| **Graphics** | `d3d9.dll` (1), `d3dx9_40.dll` (15) | Thin `IDirect3DDevice9` COM shim on top of **SDL3 `SDL_GPU`** (`#26`); 9 D3DX9 math imports replaced with pure C++; 4 shader imports translated to SPIR-V/MSL |
| **Input** | `DINPUT8.dll` (1), `XINPUT1_3.dll` (2) | SDL3 keyboard, mouse, and `SDL_Gamepad` |
| **Audio** | `DSOUND.dll` (1), `isactwin.dll` (1), `AudioDrv.dll` (1) | SDL3 Audio output + native ISACT/AudioDrv bank playback (or stubbed audio for Milestone 1) |
| **Video** | `binkw32.dll` (11) | Portable Bink decoder (`libavcodec`) uploading frames to an `SDL_GPU` texture (or skip-video stub for Milestone 1) |
| **Store** | `steam_api.dll` (9) | Thin native wrapper calling platform Steamworks SDK or offline/GOG stub |

## 4. Toolchain Evaluation and Recommendation

| Approach | Pros | Cons | Verdict |
| :--- | :--- | :--- | :--- |
| **A. Custom Python/Rust x86-32-to-C lifter (`capstone` / `iced-x86`)** | Directly ingests `engine/functions.csv`, RTTI vtables, and `build/native-index`; emits clean per-VA C functions with a 32-bit guest memory arena; trivial per-function decomp swap-in; proven pattern from N64/Xbox/Win32 static recomp projects | Must implement x86 flag & x87 lowering cleanly | **Recommended** |
| **B. Remill / McSema (LLVM IR lifting)** | Full x86 semantics via LLVM | Heavy build dependency, huge IR output, fragile on VC++ 2008 x87 + `thiscall` idioms, harder to debug per-function | Not recommended |
| **C. RetDec / Ghidra decompiler output** | High-level C output | Not bit-exact enough to compile and run unmodified at 10k-function scale | Useful for analysis, not recomp |

**Recommended toolchain:** A dedicated **x86-32-to-C static recompiler** (built in Rust with `iced-x86` or Python with `capstone`, consuming `engine/functions.csv` + `build/native-index`) that:
- Maps the original PE sections at their fixed 32-bit guest addresses inside a contiguous 4 GiB-indexed (or base-offset) guest memory arena (`uint8_t *g_mem`), preserving all 32-bit guest pointers unmodified on 64-bit arm64/x86_64 hosts.
- Emits one C function per mapped VA (`sub_00401000(CpuCtx *ctx)`) with a central indirect-call dispatch table (`va -> fn_ptr`) seeded from `engine/functions.csv`, RTTI vtables, and Lua registrations.
- Routes the `295` IAT thunks to native C++ shims backed by **SDL3 + `SDL_GPU`** (`#26`).

## 5. Linking Decompiled C++ in Place of Translated Code

Because every matched function in `src/game/` and `src/lua/` corresponds to a known 32-bit guest VA in `engine/functions.csv`:
- The indirect-call and direct-call dispatch layer can override any `guest_va` with a native bridge function that marshals arguments from the 32-bit guest stack (`ctx->esp`) / `ecx` (`this`) into the reconstructed C/C++ implementation (starting with pure-math modules like `src/game/vector3.cpp` and self-contained subsystems like `src/lua/*.c`).
- PsyCoopDX hooks (`docs/multiplayer-hooks.md`) attach at the same canonical guest VAs (`g_game` at `0x0078bc20`, frame tick `0x004fbda0`, level load, input recorder, physics), so multiplayer works identically on store builds, recomp builds, and the eventual native decomp build.

## 6. Verdict and First Milestone

**Feasibility: High.** The fixed `0x00400000` image base, stripped relocations, near-zero SEH (`9` functions), optional SSE (`286` instructions), compact `295`-import surface, and existing `10,930`-function map make `Psychonauts.exe` well suited for static recompilation.

**First milestone (M1: Main Menu Boot):**
1. Lift all `10,930` functions into private local C translation units (never committed) with `g_useSSE = false`.
2. Implement the minimal `MSVCR90` + `KERNEL32` + `USER32` + `WINMM` + `D3D9`/`D3DX9` (`SDL3` + `SDL_GPU`) shims, with stubbed audio/Bink/Steam.
3. Boot the recompiled binary on macOS arm64 (or Linux x86_64) through startup, `EFileManager` package loading, and Lua initialization to a rendered main menu.
