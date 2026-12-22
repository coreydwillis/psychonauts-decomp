# Static recompilation

Translates your own `Psychonauts.exe` into C, so the game's program can be compiled for
processors it was never built for. The first goal is Apple Silicon
([plan](../docs/apple-silicon-plan.md)).

It is not playable yet. The translator works. The replacements for the Windows functions the
game calls are the next part.

The C it writes is the game's program in another form. Keep it private. Inside this repository
the tools only write under `build/` or `.local/`, which Git ignores.

## Use

You need Python 3.10+, `pip install -r requirements.txt` and the Windows executable from Steam
or GOG. They are the same file; anything else is refused.

```sh
python3 recomp/translate.py /path/to/Psychonauts.exe   # writes build/recomp/guest, about 40 s
```

## Files

| File | What it does |
| --- | --- |
| `image.py` | Reads the executable and finds its functions, starting from `engine/functions.csv` |
| `emit.py` | Turns each instruction into C |
| `translate.py` | Command line tool; writes the C files and the function and import tables |
| `runtime/cpu.h` | Registers, memory access, x87 and other helpers the C uses |
| `runtime/runtime.c` | The game's 4 GiB address space, heap, calls through pointers, threads, `setjmp` |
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
- `cpuid` reports a processor without SSE, so the game picks its x87 code.
- Only one of the game's threads runs at a time. That avoids depending on x86 memory ordering,
  which ARM doesn't have.
- `--override ADDRESS` leaves a function out so a decompiled one can take its place.

The runtime uses POSIX calls and a little-endian 64-bit host: macOS and Linux for now.
Compile with `-DRC_CHECK` to verify every return address and keep a list of recent functions
for crash messages.

## Checks

```sh
python3 recomp/tests/test_translate.py                       # no game files
python3 recomp/compare_original.py /path/to/Psychonauts.exe  # your copy, about 2 minutes
```

The first runs 1,500 random programs four times each and compares registers, memory and what
is left on the x87 stack with the emulator. The programs store and branch on flags as they go, so a wrong flag
shows up as a wrong value. `RECOMP_SEED` and `RECOMP_PROGRAMS` change the run.

The second does the same with the game's functions that need nothing from Windows. On x86-64
Linux on 2026-12-22, 4,159 qualified. 3,580 of them ran to the end on random input and none
differed. The other 579 always hit a bad pointer in the emulator, so they are untested, as are
the functions that don't qualify.
