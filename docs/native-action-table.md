# Action-table helpers

This page covers the action-table lookups and the actor action-switch path that the [Boyd fixtures](native-boyd-actions.md) had already exercised in the original executable. Source: [action_table.cpp](../src/game/action_table.cpp). Tests: [test_action_table.py](../tools/test_action_table.py). Type, member and method names are provisional.

## Result

All sources were built fresh with VC++ 2008 RTM x86 15.00.21022.08 (`/Od /Oy /Ob1 /Oi /MD /GS-`) on Windows, and the full object set was matched against the supported Steam PE32 (SHA-256 `cec69da1…a7e3`). The work landed in two batches, each with zero regressions and with the full matcher selecting exactly the requested addresses.

| Batch | Functions | Mapped bytes | Differential cases |
| --- | ---: | ---: | --- |
| Base `3833131` | 3,963 | 403,495 | 15,697 across 37 suites |
| Lookups and wrappers (12 bodies) | 3,975 | 404,693 | 17,240 across 38 suites |
| Main switch `0x00440c70` | **3,976** | **405,427** | 20,440 across 38 suites, including 4,743 action-table cases |

Every run also passed all 110 required tooling tests and 44 separate original-only CYSP cases. The optional Rust tests were not requested.

| Address | Bytes | Provisional symbol | Role |
| --- | ---: | --- | --- |
| `0x00407b70` | 41 | `EActionCursor::EActionCursor` | Stores the instruction and clears the elapsed counter and active flag |
| `0x00407cf0` | 52 | `EActionTable::GetRow` | Bounds-checked eight-byte header row |
| `0x00407d30` | 52 | `EActionTable::GetName` | Bounds-checked row name |
| `0x00407d70` | 170 | `EActionTable::FindAction` | Case-sensitive `strcmp`. The first match wins and a miss returns `0xffff` |
| `0x00407e20` | 34 | `EActionTable::GetEntryTransition` | Transition from the entry action at `+0x1c` |
| `0x00407e50` | 34 | `EActionTable::GetExitTransition` | Transition from the exit action at `+0x1e` |
| `0x00407e80` | 197 | `EActionTable::GetTransition` | Row-major matrix lookup. `0xffff` means no transition |
| `0x00440ac0` | 79 | `ELookTrigger::GetActionState` | Action name, where `-1` means the current action |
| `0x00440b30` | 117 | `ELookTrigger::ChangeAction` | Repeat check, compiled-out debug trace, then forwards to the main switch |
| `0x00440bb0` | 80 | `ELookTrigger::SetNewActionState` | Looks up the name, then calls `ChangeAction` |
| `0x00440c00` | 108 | `ELookTrigger::SetNewAction` | Looks up the name and handles repeats and misses, then calls the main switch |
| `0x00440c70` | 734 | `ELookTrigger::SwitchAction` | Main switch: exit transition, commit, entry transition, notify |
| `0x00441b00` | 234 | `ELookTrigger::AdvanceStep` | Runs instructions until one waits. Opcode 8 ends the sequence |

The callers of `0x00440ac0`, `0x00440bb0` and `0x00440c00` are the existing matched `GetActionState_impl` and `SetNewAction_impl` Lua bindings. Their declarations in `classes.h` had parameter types that the bodies contradict, so they now use `bool` flags. The binding objects are unchanged.

## Switching rules (`0x00440c70`)

1. Return `false` if there is no table.
2. If debug channel 11 is enabled, compute whether the old and new actions are basic ones (`Stand`, `Movement`, `Idle General`, and `Jump` for the new action) and evaluate both names for a compiled-out trace.
3. If the current action is `-1`, look up `"Init"`. A miss becomes 0.
4. Repeating the current action returns `true`. An index of `-1` returns `false`.
5. A locked current row (the byte at `+4`) returns `false`. A missing transition evaluates both names for a trace and returns `false`.
6. Copy a fresh cursor for the transition into the persistent cursor at `+0xbc`.
7. Run the exit transition (exit action → current). If that changed the current action, return `true` without committing.
8. Commit: previous action ← current, current ← index, state pointer at `+0xb8` ← argument.
9. Run the entry transition (entry action → new action).
10. Call virtual slot `0x24`.
11. If the flag is set and the action is still the requested one, advance the persistent cursor once without the flag.

## Layout

- **Table:** the first DWORD packs 5 low flag bits and a 27-bit count. Then come rows at `+0x8`, a `count × count` `unsigned short` matrix at `+0xc`, 24-byte instructions at `+0x18`, and the entry and exit action words at `+0x1c` and `+0x1e`.
- **Row:** name pointer, then a locked byte at `+4`.
- **Instruction:** opcode at `+0x0`, and two flag bits at `+0x10`.
- **Cursor:** 12 bytes. Instruction pointer, elapsed counter, active byte.
- **Actor:** vtable at `+0x0`, table at `+0xac`, current action at `+0xb0`, previous action at `+0xb4`, state pointer at `+0xb8`, persistent cursor pointer at `+0xbc`.
- **Globals:** the action-index globals at `0x0077e958`, `0x0077e968`, `0x0077e99c` and `0x0077e9ec` are named after the strings they are looked up with. The debug channels are eight-byte entries at `0x007957b8`.

## Matching notes

- `GetTransition` only matched when the first index was computed through an inline helper (`from * m_count + to`), while the pointer recomputation is written inline. This reproduces the original register order.
- `IsValidPair` is an inline `bool` helper. It reproduces the materialized DWORD/byte temporary.
- `ChangeAction` uses the existing `DebugPrintf` macro. The original still evaluates both name lookups and the `state ? state : ""` fallback. The empty string is at `0x00703d3d`.
- `SwitchAction` takes an `int` index. An `unsigned short` parameter adds a `movzx` in `ChangeAction`.
- In `SwitchAction`:
  - Debug channel 11 is read through an inline accessor. This reproduces the run-time `11 << 3` index and the byte temporary.
  - The trace guard is a literal `if (1)`.
  - The missing-transition `to` name lives in a nested block, which reproduces the stack slot order.
  - The commit path is a separate block.
- `AdvanceStep` takes a cursor reference. That is why `SwitchAction` can pass constructed temporaries, which MSVC 2008 accepts.

## Behavioral checks

`tools/test_action_table.py` runs the original and rebuilt code together under Unicorn, against expectations computed independently in Python. It has 4,743 cases:

- Name lookups over duplicate, empty, prefix and case-variant tables.
- Row and name bounds, including high argument bits.
- All matrix pairs, including out-of-range and `0xffff` entries, for four table sizes with and without flag bits.
- Entry and exit transitions.
- Wrapper actor paths: null table, repeat action, missing action, high-bit indices, debug flags and override states.
- Step programs with scripted dispatcher results: wait, clear and elapsed.
- 3,200 main-switch cases, covering:
  - Tables with and without `"Init"`.
  - `-1` and other current actions.
  - Locked rows.
  - Three transition matrices.
  - Debug channel on and off.
  - Exit transitions that retarget the action.
  - The flag and state arguments.
- Constructor field writes.

Every case also checks call order and arguments, heap bytes, preserved non-volatile registers and stack cleanup.

These are mocks:

- `ExecuteStep` (`0x00441240`).
- Virtual slot `0x24`.
- `SwitchAction` in the wrapper cases only. The dedicated switch cases run it for real.

The persistent-cursor copy includes the padding of the stack temporary. The fixtures fill the stack with `0x5a`.

Not covered: ActionFile parsing, the dispatcher and virtual bodies, animation, Lua callbacks, timing and gameplay.

## Next

- `0x00441240` single-step dispatcher (1,664 bytes, #6). Its opcode 1 and 3 paths are covered by the original-only fixtures.
