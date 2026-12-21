# The seven largest unresolved ranges

Audit for [#20](https://github.com/coreydwillis/psychonauts-decomp/issues/20) against the
pinned executable (SHA-1 `21e9b89c80347c8360a8ce4b17ce45e7cd1d4a07`) at map `3833131`.
Reproduce with:

```sh
python3 tools/range_audit.py /path/to/Psychonauts.exe
```

The tool accepts only the pinned reference. It follows control flow from the start of
every row of at least 10,000 bytes, without leaving the row, and counts reachable code
bytes, returns, prologues (which must sit at the row's start) and direct callers. It
prints only addresses and counts.

## Result: every range is one function body

| Address | Size | Section | Reachable code | Returns | Callers | Verdict |
| --- | ---: | --- | ---: | ---: | ---: | --- |
| `0x006c4a43` | 46,880 | `.text` | 100.0% | 1 | 1 | one body, DirectX SDK library code |
| `0x004db540` | 30,120 | `.text` | 99.9% | 1 | 1 | one body |
| `0x006fc000` | 15,694 | `.dfluatx` | 100.0% | 1 | 1 | one body, the whole section |
| `0x006449f0` | 11,644 | `.text` | 100.0% | 1 | 1 | one body |
| `0x004fbda0` | 10,780 | `.text` | 99.9% | 1 | 1 | one body |
| `0x005e2370` | 10,634 | `.text` | 100.0% | 1 | 1 | one body |
| `0x004caef0` | 10,169 | `.text` | 100.0% | 1 | 12 | one body |

Each range has exactly one return, a single prologue at its start and no second
function entry. Callers are near calls decoded from a map row; `0x006c4a43` has a second
caller in unmapped code (below), which is not counted. The few unreached bytes (at most 36) are most likely dead code after
calls that do not return. None of the ranges is data or padding, and none needs splitting, so the
original denominators stay as they are.

## What each one is

These identifications come from the strings each body references, its callers and its
callees. Names stay out of `engine/functions.csv` until the code is better understood.

- **`0x006c4a43`, DirectX error-name lookup (library code).** It starts with the
  `mov edi, edi` hot-patch prologue that Microsoft's libraries use and the game's own
  code never does, and the address is not 16-byte aligned like every game function.
  The body is one huge switch over HRESULT values that references 3,531 error-name
  strings (`E_ABORT`, `E_POINTER`, `E_NOINTERFACE`, ...). It is the DirectX SDK's
  `dxerr` library (`DXGetErrorString`-style lookup), linked statically. Not game code:
  it should be reported with the runtime in #21, not reconstructed.
- **`0x006fc000`, Lua constant registration.** Fills the whole `.dfluatx` section. It
  pushes 418 numbers with `lua_pushnumber` (`0x006af600`) and names each with
  `lua_setglobal` (`0x006afbf0`): `kfRAZ_HEIGHT`, the `LUA_T*` type tags,
  `PHYSICSSTATE_*`, `kPOWER_*`, `kCONTROL_*`, `JOY_*`, `kSOUNDCAT_*` and more. Its only
  caller (`0x005cbd30`) sets up the script VM base classes. Belongs with #8.
- **`0x004fbda0`, the main game frame.** References profiler labels `Init Frame`,
  `Main`, `Run Scripts`, `Preprocess Mesh Fragments` and `Preprocess Particles`, and
  updates `stats.fTimePlayed`. Its only caller is a 33-byte wrapper at `0x00535120`.
  This is the per-frame tick that #16 (playable build) and #18 (PsyCoopDX frame hooks)
  need.
- **`0x004db540`, camera update.** References `FirstPersonCamera`, called only from
  `0x004caef0`. Belongs with #13.
- **`0x004caef0`, camera or view driver.** No strings; 12 callers; calls the busy
  #22 leaf `0x004130b0`, sine/cosine and `0x004db540`. Belongs with #13 pending a
  closer look.
- **`0x005e2370`, actor movement along splines.** References `rootJ_1` and
  `SplinePointArrive`; called from `0x00421930`. Belongs with #11.
- **`0x006449f0`, journal level table.** References 104 strings pairing level codes
  (`CABV`, `CASR`, `CALP`, ...) with localization keys; called while the journal's
  memory-reel screen loads its icons (`0x00637e70`). Belongs with #23.

## Unmapped DirectX library code after `0x006c4a43`

The map has no row at all between `0x006d0163` (the end of `0x006c4a43`) and the
DirectInput import thunk at `0x006eb98e`: **112,683 bytes** of `.text` that are not in
the 10,930-entry inventory. They hold the error-lookup switch's jump tables, then 11
more hot-patched library functions: a second 70,232-byte lookup, an 8,564-byte body
that references 472 error descriptions (`Catastrophic failure`, `Invalid pointer`,
...), small string helpers, and a trace formatter using `%s(%s): `, `%s (0x%0.8x)` and
`hr=%s` that calls `0x006c4a43`. This is the rest of `dxerr`. Library helpers it calls
also sit in the 2,055-byte gap at `0x006c423c`.

`.text` is 3,124,639 bytes and the map covers 2,919,985 of them (the rest of the
2,935,679 mapped bytes is `.dfluatx`), so about 204,654 bytes of `.text` sit outside the
map. This library block, with the 2,055-byte gap, is 114,738 of them: more than half.
None of it is game source.

## Suggested routing

| Range | Queue |
| --- | --- |
| `0x006c4a43` and the unmapped `dxerr` code | #21 (library, not reconstructed) |
| `0x006fc000` | #8 |
| `0x004fbda0` | #16 / #18 |
| `0x004db540`, `0x004caef0` | #13 |
| `0x005e2370` | #11 |
| `0x006449f0` | #23 |
