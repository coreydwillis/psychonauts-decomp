# Static recompilation

Translates your own `Psychonauts.exe` into C, so the game's program can be compiled for
processors it was never built for. The first goal is Apple Silicon.

The game runs on Linux and on an M1 Mac, with sound, videos, keyboard, mouse and gamepad. CI builds the runtime on Apple Silicon and Intel Macs, and tests drawing, videos and the sound mixer there.
The whole game hasn't been tried on an Intel Mac.
Built for ARM Linux without drawing, it reaches the loading screen in an emulator.

The C it writes is the game's program in another form. Keep it private. Inside this repository
the tools only write under `build/` or `.local/`, which Git ignores.

## Use

You need Python 3.10+, `pip install -r requirements.txt` and the Windows executable from Steam
or GOG. They are the same file; anything else is refused.

For a one-command build on a Mac or Linux (accepting either an installed Windows
Steam/GOG folder or the GOG offline backup installer parts `setup_psychonauts_*.exe`, `-1.bin`,
`-2.bin` via `innoextract`):

```sh
./recomp/build_recomp.sh /path/to/game/folder [output_binary_path] [extracted_game_dir]
# or directly from GOG offline backup installers:
./recomp/build_recomp.sh /path/to/setup_psychonauts_2.2.0.13.exe [output_binary_path] [extracted_game_dir]
```

Or run the steps individually:

```sh
python3 recomp/translate.py /path/to/Psychonauts.exe   # writes build/recomp/guest, about 40 s
```

Then build it. You need CMake and Clang. On Linux you also need the shaderc and X11 development
packages listed in [the CI workflow](../.github/workflows/ci.yml). CMake downloads SDL and the Ogg Vorbis decoder.
Sound on Linux needs `pkg-config` and the headers for PulseAudio, PipeWire or ALSA when you build; CMake warns if it
finds none.

```sh
cmake -S recomp -B build/recomp/out -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build/recomp/out --parallel 4
build/recomp/out/psychonauts /path/to/game/folder /path/to/save/folder
```

The game folder is only read. Saves, settings and logs go to the save folder. Alt+Enter switches
to full screen.

Sound needs `isactwin.dll` and `AudioDrv.dll` next to the executable, where Steam and GOG put them. They are
translated with it. Without them the game still builds and runs, silently.

## Settings

The game's own settings menu works, brightness included. These add to it, and Brain Tumbler sets them for you:

| Variable | Effect |
| --- | --- |
| `PSY_RECOMP_FULLSCREEN=1` | Start in full screen |
| `PSY_RECOMP_VSYNC=0` | Don't wait for the screen |
| `PSY_CTRL_SWAP_ABXY=1` | Swap A with B and X with Y on controllers |
| `PSY_GFX_MSAA=4` | Anti-aliasing with that many samples per pixel: 2, 4 or 8, or the most your card has below that. Without it, the game's own setting decides |
| `PSY_GFX_ALPHA_TO_COV=1` | With anti-aliasing: smooth the edges of leaves, fences and hair as well |
| `PSY_GFX_AF=16` | Anisotropic filtering, for sharper ground in the distance |
| `PSY_GFX_TRILINEAR=1` | Blend between texture sizes |
| `PSY_GFX_MIP_BIAS=-0.5` | Below 0, sharper textures in the distance. Above 0, softer |
| `PSY_GFX_SHADOW_RES=4` | Shadows with 4 times the width and height, up to 2048 |
| `PSY_GFX_BLUR_QUALITY=2` | The same for the glow and blur behind menus, up to 8 |

What changes the game itself, such as the field of view, is up to a [plugin](#plugins).

## Files

| File | What it does |
| --- | --- |
| `image.py` | Reads the executable and the sound DLLs and finds its functions, starting from `engine/functions.csv` |
| `emit.py` | Turns each instruction into C |
| `translate.py` | Command line tool; writes the C files and the function and import tables |
| `runtime/cpu.h` | Registers, memory access, x87 and other helpers the C uses |
| `runtime/runtime.c` | The game's 4 GiB address space, heap, calls through pointers, threads, `setjmp` |
| `runtime/main.c`, `modules.c` | Load the data of your executable and sound DLLs and start the program |
| `runtime/crt.c`, `kernel.c`, `user.c`, `paths.c` | The C library, Windows functions and file names |
| `runtime/d3d9.c` | Direct3D 9 objects and state |
| `runtime/gpu_sdl.c` | Draws with SDL_GPU: Metal on macOS, Vulkan on Linux |
| `runtime/shader.c` | Turns the game's shader bytecode into Metal or GLSL source |
| `runtime/window_sdl.c`, `input.c` | Window, keyboard and mouse |
| `runtime/misc.c` | Gamepad, and stand-ins for DirectSound and Steam |
| `runtime/video.c`, `bink.c`, `bink_tables.h` | The Bink functions the game plays videos with, and a decoder adapted from FFmpeg (LGPL 2.1 or later) |
| `runtime/sound.c`, `sound_sdl.c` | The OpenAL functions the game's sound driver calls, a mixer, and SDL audio |
| `runtime/music.c` | Ogg Vorbis music through libvorbis |
| `runtime/plugin.h`, `plugin.c` | Load a library that adds to the game, see [Plugins](#plugins) |
| `runtime/gpu_none.c`, `window_none.c` | Replacements that show nothing, for debugging |
| `harness.py` | Runs a function as translated C and in the Unicorn emulator |
| `compare_original.py` | Compares the game's own functions both ways |
| `tests/` | The same comparison on made-up programs, for CI |

## How it works

- Each function becomes `void sub_00401000(Cpu *c)`. Registers live in `Cpu`. Memory is one
  reserved 4 GiB block, so the game's 32-bit pointers work unchanged as offsets into it.
- `call` pushes the return address on the game's stack and calls the C function. A jump to
  another function becomes a tail call.
- Calls through pointers look the address up in a table built from the function list.
  Code found only through pointers in data is translated too.
- Imports get made-up addresses from `0xF0000000`. Calling one without a replacement stops the
  program and prints its name.
- Flags are C variables inside each function. The translator stops at any call whose caller reads
  the flags it left behind. The game has none.
- x87 registers are 64-bit doubles. Windows runs the game with 53-bit precision, so ordinary
  results are the same. A 64-bit integer moved through `fild`/`fistp` loses bits past 2^53.
- The game's scripts each have a stack and switch between them with `setjmp` and `longjmp`. The
  runtime gives each one a C stack too. The one place where the game changes stacks is listed in
  `translate.py`.
- Shaders are translated when they are first used. They have no flow control, so each instruction
  becomes one line.
- macOS only allows windows on the main thread, so the game runs on a second one.
- `cpuid` reports a processor without SSE, so the game picks its x87 code.
- Compiling a shader can take longer than a frame. Threads compile the game's shaders in the background when
  it starts. The save folder's `effects.cache` lists every combination of shaders and drawing state used so far, so
  those are ready early the next time. An effect that is new to the list can still cause a short stutter.
  The file holds hashes and state, no shaders, and can be deleted.
- The game's own sound engine (`isactwin.dll`) and driver (`AudioDrv.dll`) are moved to addresses after the
  executable and translated like the rest. They have Microsoft's C library built in. Its math and `memcpy` pass
  flags between functions or jump through odd tables, so C's functions replace them.
- The driver plays through OpenAL. The runtime has the functions it uses, with distance, panning, cones and Doppler.
  Sound card effects (EAX) are reported as missing, so there is no reverb.
- While one thread waits for the screen, the game's loading thread may draw. Showing a picture therefore uses GPU
  commands of its own.
- Only one of the game's threads runs at a time. That avoids depending on x86 memory ordering,
  which ARM doesn't have. The mixer runs beside them and has a lock of its own.
- `--override ADDRESS` leaves a function out so a decompiled one can take its place.

The runtime uses POSIX calls and a little-endian 64-bit host: macOS and Linux for now.
Compile with `-DRC_CHECK` to verify every return address and keep a list of recent functions
for crash messages.

## Plugins

A plugin is a library that adds to the game while it runs, such as multiplayer. Set `RECOMP_PLUGIN` to its path when
starting the game. [`runtime/plugin.h`](runtime/plugin.h) is all it needs to include, and has its own MIT license.

- The game calls the plugin before it shows each picture, when it quits, and before it reads the keyboard, mouse and gamepads.
- The plugin can call any of the game's functions by its address in `Psychonauts.exe`, read and change the game's
  memory, and draw triangles over the picture.
- It can leave out the glow and the distortion effects, and change the HUD's sprites before they're drawn.
- The plugin can hide files from the game, and keep the game from changing a file, such as a save. It can also
  turn saving off.
- A few branches of the game can be switched while it runs, such as pausing the world behind the pause menu. They are
  listed as `CHOICES` in `translate.py`, instructions that can be turned off as `SKIPS`, and the functions that a plugin
  can answer for or leave out as `QUESTIONS`.
- `runtime/plugin.h` starts with a version number. A plugin and a game with different versions don't run together.
- A program built before plugins were added ignores `RECOMP_PLUGIN`. Translate and build it again. Newer ones contain the
  text `RECOMP_PLUGIN_VERSION=` and their number.

[`tests/example_plugin.c`](tests/example_plugin.c) is a small one.

## Checks

```sh
python3 recomp/tests/test_translate.py                       # no game files
ctest --test-dir build/recomp/out                            # no game files, needs a display
python3 recomp/compare_original.py /path/to/Psychonauts.exe  # your copy, about 2 minutes
```

The first runs 1,500 random programs four times each and compares registers, memory and what
is left on the x87 stack with the emulator. The programs store and branch on flags as they go, so a wrong flag
shows up as a wrong value. `RECOMP_SEED` and `RECOMP_PROGRAMS` change the run.

The second switches between script stacks, plays a small made-up video, plays sounds into memory, then draws small scenes through the game's Direct3D
calls and checks the pixels. It covers each arithmetic shader instruction. It also loads the example plugin and checks
what the plugin and the game see of each other. The third does the
same as the first with the game's functions that need nothing from Windows. On x86-64
Linux on 2026-12-22, 4,159 qualified. 3,580 of them ran to the end on random input and none
differed. The other 579 always hit a bad pointer in the emulator, so they are untested, as are
the functions that don't qualify.

To look into a problem, set any of these when starting the game:

| Variable | Effect |
| --- | --- |
| `RECOMP_PLUGIN=library` | Load a plugin |
| `RECOMP_SHOT=300,file.bmp` | Save frame 300 |
| `RECOMP_FRAMES=300` | Stop after 300 frames |
| `RECOMP_LOG_FRAMES`, `RECOMP_LOG_FILES`, `RECOMP_LOG_THREADS`, `RECOMP_LOG_DEBUG` | Print more |
| `RECOMP_LOG_EFFECTS` | Print how long the game waited for each effect it had not drawn before |
| `RECOMP_LIST_MISSING` | Name the imports without a replacement |
| `RECOMP_GPU_DEBUG` | Turn on the graphics driver's own checks |
