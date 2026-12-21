# Action-table helpers

This batch reconstructs the action-table lookups and actor action-switch wrappers that the [Boyd fixtures](native-boyd-actions.md) had already exercised in the original executable. Source: [action_table.cpp](../src/game/action_table.cpp). Tests: [test_action_table.py](../tools/test_action_table.py). Type, member and method names are provisional.

## Result

Base commit `3833131`. All 68 sources were built fresh with VC++ 2008 RTM x86 15.00.21022.08 (`/Od /Oy /Ob1 /Oi /MD /GS-`) on Windows, and the full object set was matched against the supported Steam PE32 (SHA-256 `cec69da1…a7e3`).

- Before: 3,963 functions, 403,495 mapped bytes.
- After: **3,975 functions, 404,693 mapped bytes**. That is +12 functions and +1,198 bytes.
- No regressions. The full matcher selected exactly the twelve requested addresses.
- All 110 required tooling tests and 17,240 differential cases across 38 suites passed. This includes the 1,543 new action-table cases. The 44 original-only CYSP cases passed separately. The optional Rust tests were not requested.

| Address | Bytes | Provisional symbol | Role |
| --- | ---: | --- | --- |
| `0x00407b70` | 41 | `EActionCursor::EActionCursor` | Stores the table and clears the position and active flag |
| `0x00407cf0` | 52 | `EActionTable::GetRow` | Bounds-checked eight-byte header row |
| `0x00407d30` | 52 | `EActionTable::GetName` | Bounds-checked row name |
| `0x00407d70` | 170 | `EActionTable::FindAction` | Case-sensitive `strcmp`. The first match wins and a miss returns `0xffff` |
| `0x00407e20` | 34 | `EActionTable::GetEntryTransition` | Transition from the word at `+0x1c` |
| `0x00407e50` | 34 | `EActionTable::GetExitTransition` | Transition from the word at `+0x1e` |
| `0x00407e80` | 197 | `EActionTable::GetTransition` | Row-major matrix lookup. `0xffff` means no transition |
| `0x00440ac0` | 79 | `ELookTrigger::GetActionState` | Action name, where `-1` means the current action |
| `0x00440b30` | 117 | `ELookTrigger::ChangeAction` | Repeat check, compiled-out debug trace, then forwards to the main switch |
| `0x00440bb0` | 80 | `ELookTrigger::SetNewActionState` | Looks up the name, then calls `ChangeAction` |
| `0x00440c00` | 108 | `ELookTrigger::SetNewAction` | Looks up the name and handles repeats and misses, then calls the main switch |
| `0x00441b00` | 234 | `ELookTrigger::AdvanceStep` | Runs instructions until one waits. Opcode 8 ends the sequence |

The callers of `0x00440ac0`, `0x00440bb0` and `0x00440c00` are the existing matched `GetActionState_impl` and `SetNewAction_impl` Lua bindings. Their declarations in `classes.h` had parameter types that the bodies contradict, so they now use `bool` flags. The binding objects are unchanged.

## Layout

- **Table:** the first DWORD packs 5 low flag bits and a 27-bit count. Then come rows at `+0x8`, a `count × count` `unsigned short` matrix at `+0xc`, 24-byte instructions at `+0x18`, and the entry and exit action words at `+0x1c` and `+0x1e`.
- **Instruction:** opcode at `+0x0`, and two flag bits at `+0x10`.
- **Step:** instruction pointer, then an elapsed counter.
- **Actor:** table at `+0xac`, current action at `+0xb0`.

## Matching notes

- `GetTransition` only matched when the first index was computed through an inline helper (`from * m_count + to`), while the pointer recomputation is written inline. This reproduces the original register order.
- `IsValidPair` is an inline `bool` helper. It reproduces the materialized DWORD/byte temporary.
- `ChangeAction` uses the existing `DebugPrintf` macro. The original still evaluates both name lookups and the `state ? state : ""` fallback. The empty string is at `0x00703d3d`.
- `SwitchAction` takes an `int` index. An `unsigned short` parameter adds a `movzx` in `ChangeAction`.

## Behavioral checks

`tools/test_action_table.py` runs the original and rebuilt code together under Unicorn, against expectations computed independently in Python. It has 1,543 cases:

- Name lookups over duplicate, empty, prefix and case-variant tables.
- Row and name bounds, including high argument bits.
- All matrix pairs, including out-of-range and `0xffff` entries, for four table sizes with and without flag bits.
- Entry and exit transitions.
- Actor paths: null table, repeat action, missing action, high-bit indices, debug flags and override states.
- Step programs with scripted dispatcher results: wait, clear and elapsed.
- Constructor field writes.

Every case also checks call order and arguments, heap bytes, preserved non-volatile registers and stack cleanup.

`SwitchAction` (`0x00440c70`) and `ExecuteStep` (`0x00441240`) are mocks. Not covered: ActionFile parsing, those two bodies, animation, Lua callbacks, timing and gameplay.

## Next

- `0x00440c70` main switch (734 bytes, #5).
- `0x00441240` single-step dispatcher (1,664 bytes, #6). Its opcode 1 and 3 paths are covered by the original-only fixtures.
