# Import thunks and static runtime code

Audit for [#21](https://github.com/coreydwillis/psychonauts-decomp/issues/21) against the
pinned executable (SHA-1 `21e9b89c80347c8360a8ce4b17ce45e7cd1d4a07`) at map `3833131`.
Reproduce with:

```sh
python3 tools/import_audit.py /path/to/Psychonauts.exe engine/functions.csv --json build/imports.json
```

The tool refuses any executable whose two hashes don't match the pinned reference,
and prints addresses, sizes and import names only. A `ff 25 <IAT slot>` byte sequence
only counts as a thunk when it sits on an instruction boundary: it is called, is next to
another thunk, starts a 16-byte block, or follows a `ret` or `int3`. On the reference all
292 candidates pass and none falls inside the DirectInput tables below.

## Import thunks

The import table lists 295 imports. `.text` holds 292 six-byte `jmp dword ptr [IAT]`
thunks, one per import that is called through a thunk. The rest are only called
directly through the IAT.

- **45 thunks are map rows.** All 45 named `dll!symbol` rows were verified: each is
  exactly six bytes and jumps through the IAT slot of the import it is named after.
  23 are MSVCR90, 15 D3DX9_40, and one each from D3D9, DINPUT8, DSOUND (ordinal 1),
  ISACTWIN (ordinal 2), AUDIODRV (ordinal 3) and XINPUT1_3 (ordinals 2 and 3).
- **247 thunks are not map rows** and fall in unmapped gaps. Among them are all 11
  Bink, all 9 Steam API, WINMM `timeGetTime`, and 112 further MSVCR90 thunks.
  None lies inside another row, so they do not inflate any function's size.

These thunks are linker output, not compiled source. They can never "match" in the
objmatch sense and should be reported apart from code. The 45 rows stay in the map so
the original denominators (10,930 entries, 2,935,679 bytes) are unchanged. Their 270
bytes are now reported in the "Imports and runtime" queue.

By DLL, the 292 thunks are: MSVCR90 135, KERNEL32 68, USER32 36, D3DX9_40 15,
BINKW32 11, STEAM_API 9, OLEAUT32 5, OLE32 4, XINPUT1_3 2, and one each for
AUDIODRV, D3D9, DINPUT8, DSOUND, ISACTWIN, SHELL32 and WINMM.

## Statically linked VC++ 2008 runtime

The end of `.text`, from about `0x006ed080` to `0x006ede5e`, holds the parts of the
VC++ 2008 runtime that `/MD` still links statically into the executable (startup code,
64-bit integer helpers, SEH prolog/epilog, security cookie). These are Microsoft's
code, compiled separately from the game. They are named here so they leave the
first-pass queue (#22) and are not attempted as game reconstruction.

| Address | Size | Name | Evidence |
| --- | ---: | --- | --- |
| `0x006ed79f` | 10 | `WinMainCRTStartup` | PE entry point; calls `__security_init_cookie`, then jumps to `__tmainCRTStartup` |
| `0x006ed480` | 479 | `__tmainCRTStartup` | Calls GetStartupInfoA, InterlockedCompareExchange, Sleep, `_initterm_e`, `_initterm`, `_ismbblead`, `_XcptFilter`, `_cexit`/`_exit`/`exit`; calls the game's WinMain at `0x00465fc0` |
| `0x006ede5e` | 150 | `__security_init_cookie` | Calls GetSystemTimeAsFileTime, GetCurrentProcessId, GetCurrentThreadId, GetTickCount, QueryPerformanceCounter |
| `0x006ed1d6` | 156 | `_onexit` | Calls MSVCR90 `_onexit`, `_lock`, `__dllonexit` |
| `0x006ed272` | 9 | `_onexit$finally` | SEH finally block of `_onexit`; only calls `_unlock` |
| `0x006ed27b` | 23 | `atexit` | Only calls `_onexit` and tests the result |
| `0x006edb4c` | 69 | `__SEH_prolog4` | First call in `__tmainCRTStartup`, `_onexit` and three unmapped functions at `0x006ed99a`–`0x006edb0b` |
| `0x006edb91` | 20 | `__SEH_epilog4` | Matching last call in each of the same five functions |
| `0x006edd20` | 189 | `_IsNonwritableInCurrentImage` | Called from `__tmainCRTStartup` before the TLS callback; calls the next two |
| `0x006edc90` | 53 | `_ValidateImageBase` | Called only from `_IsNonwritableInCurrentImage` |
| `0x006edcd0` | 68 | `_FindPESection` | Called only from `_IsNonwritableInCurrentImage` |
| `0x006ed080` | 171 | `_ftol2_sse` | Tests the SSE2-available flag at `0x0079614c`, converts ST(0) with `cvttsd2si`; falls into the x87 `_ftol2` at `0x006ed0b6` |
| `0x006ed2f0` | 52 | `_allmul` | 64-bit multiply, `ret 0x10` |
| `0x006ed330` | 43 | `_chkstk` | Stack probe in 4 KiB pages using EAX as the size |
| `0x006ed7c0` | 33 | `_allshr` | 64-bit arithmetic right shift by CL |
| `0x006ed7f0` | 170 | `_alldiv` | 64-bit signed divide, `ret 0x10` |

16 rows, 1,695 bytes. Names are the runtime's own symbol names, chosen from behaviour
and call graph; they are provisional in the same sense as other unmatched names.
Remaining unmapped runtime pieces between these rows are left for #20 to split. The
604-byte gap after `_CIlog` (`0x006ed8d0`–`0x006edb2c`) holds at least three more
functions that use `__SEH_prolog4`.

## DirectInput data formats inside .text

Map row `0x006eb9a0` (73 bytes, pointer origin) is data, not a function. Three
`DIDATAFORMAT` structures in `.rdata` point into `0x006eb9a0`–`0x006eccd0`:

| `.rdata` struct | Object array | Objects | Data size | Matches |
| --- | --- | ---: | ---: | --- |
| `0x00778560` | `0x006eb9a0` | 7 | 16 | `c_dfDIMouse` |
| `0x00778768` | `0x006eba10` | 256 | 256 | `c_dfDIKeyboard` |
| `0x00778970` | `0x006eca10` | 44 | 80 | `c_dfDIJoystick` |

The arrays are 16-byte `DIOBJECTDATAFORMAT` records, 4,912 bytes in all, linked in
from `dinput8.lib`. Only the first 73 bytes are mapped. The row stays in the map so the
denominators do not change. The backlog tooling still lists it in #22 as an unnamed
entry; it should be excluded when progress is next reported.
This also matters for input work (#15): the game reads DirectInput devices with the
stock mouse, keyboard and joystick formats.

## Padding

No outstanding row consists only of zero, NOP or INT3 bytes (from the #3 scan).
