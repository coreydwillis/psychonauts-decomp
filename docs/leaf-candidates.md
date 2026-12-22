# The five busiest unnamed leaf candidates

Findings for [#22](https://github.com/coreydwillis/psychonauts-decomp/issues/22) against
the pinned executable (SHA-1 `21e9b89c80347c8360a8ce4b17ce45e7cd1d4a07`). The five
addresses are the ones `contribute/tools/engine_backlog.py --index` ranked first at map
`3833131`, before this change named four of them: unnamed pointer entries of 32–256
bytes with no observed calls, most distinct unmatched callers first, action helpers
(#5) excluded. Rerunning the command now ranks the next five (listed at the end).

## Boundaries

All five rows end exactly after their return instruction and are followed by `int3`
alignment, so the mapped sizes are right. None calls anything (true leaves).

| Address | Size | Ends with | Call sites | Unmatched callers |
| --- | ---: | --- | ---: | ---: |
| `0x004135c0` | 74 | `ret` | 463 | 160 |
| `0x004130b0` | 67 | `ret 4` | 249 | 123 |
| `0x00418a10` | 127 | `ret 8` | 166 | 85 |
| `0x004137f0` | 169 | `ret 8` | 111 | 67 |
| `0x00408d40` | 104 | `ret 4` | 75 | 64 |

## Identification

| Address | Proposed name | Subsystem | Confidence | Evidence |
| --- | --- | --- | --- | --- |
| `0x004130b0` | `Vector3::operator+=` (provisional) | math | high | Adds the three floats of its argument into the three floats at `this` and returns `this` (so `Vector3 &`, not `void`). Its one matched caller, `ApplyVelocity_impl` (`0x005be080`), applies it to `EPhysics+0x68`, which `engine.h` declares as `Vector3 m_velocity`; the checked-in source reaches it through a stand-in `EVelocity::operator+=` (`src/game/classes.h`). Reconcile the two declarations before defining it. |
| `0x00418a10` | `Vector3::Cross` | math | verified caller | Matched `CrossProduct_impl` (`0x005b3850`) calls it as `Vector3::Cross` for `pA.Cross(b)`. Hidden result pointer, `this` and one `const Vector3 &`; computes `(y·b.z − z·b.y, z·b.x − x·b.z, x·b.y − y·b.x)`. |
| `0x004135c0` | `operator*(float, const Vector3 &)` | math | high | Non-member (cdecl, plain `ret`): hidden result pointer, a float, then a vector reference; multiplies each component by the float. The member `Vector3::operator*(float)` already in `engine.h` has the opposite argument order and is a different function. |
| `0x004137f0` | `EMatrix::TransformVector` (provisional) | math | medium | `thiscall` on a 4×4 row-major matrix with a hidden result and one vector: `out[i] = m[0][i]·v.x + m[1][i]·v.y + m[2][i]·v.z`. Same as `EMatrix::TransformPoint` in `engine.h` without the translation row and without the SSE path, so it rotates a direction. The x87 code adds the z term first, which the C++ expression order will have to reproduce. |
| `0x00408d40` | scoped scratch-memory mark, constructor (provisional) | memory | medium | Stores an owner pointer, saves `owner+0x08` (current top), takes the next slot from the count at `owner+0x94` and writes `this` into the 32-entry array at `owner+0x14`. Its partner at `0x00408db0` (104 bytes) pops the slot, restores `owner+0x08` and calls `0x006a4b80`, which page-rounds the saved top and releases the pages above it with `VirtualFree(..., MEM_DECOMMIT)`. So the owner is a page-committed linear (stack) allocator and this object is a RAII mark that frees temporary allocations at scope end. Callers include `ForEachEntityInRadius` and `foreach_entity_unsafe`, which build temporary entity lists. |

The names in the last two rows are descriptive only; the original class names are not
known.

## Map changes

Names were added to the four math rows in `engine/functions.csv`. The scratch-mark rows
stay unnamed until the class is identified. No status, address or size changed.

## Matched

Five of these now match byte for byte from `src/game/vector3.cpp`, compiled with the
pinned VC++ 2008 RTM compiler under WineHQ Wine 11.0 on Linux, with all earlier matches
kept: `Vector3::operator+=` (`0x004130b0`, now declared as returning `Vector3 &`),
`Vector3::operator-=` (`0x00413100`), `Vector3::Cross` (`0x00418a10`), the non-member
`operator*(float, const Vector3 &)` (`0x004135c0`) and the squared distance at
`0x00401850` (provisional name `DistanceSq`). The scalar-first `operator*` only matches
with the scalar on the left of each product. `tools/test_vector3.py` runs the
original bodies and the rebuilt ones side by side on 884 input sets per
helper (signed zeros, huge, tiny, infinite, NaN and random components). Both agree bit for
bit and match an independent float32 model.

Three more `Vector3` members found by caller count also match from `src/game/vector3.cpp`:
`Vector3::Dot` (`0x00401900`, 399 call sites), `Vector3::operator*=` (`0x00413150`) and
`Vector3::LengthSq` (`0x00422a10`). The same 57-byte `LengthSq` body also sits at
`0x00413530`; the matcher assigns ours to `0x00422a10`, so the twin may belong to a
layout-identical type. `tools/test_vector3.py` covers all eight `Vector3` helpers. `Cross`
and the scalar-first `operator*` are now inline in `src/game/engine.h`, because the
original reserves their stack space in functions that call them. The test takes those two
from `build/game/matrix.obj`.

## Next steps

- Reconcile the `EVelocity` stand-in in `src/game/classes.h` with `Vector3` so
  `ApplyVelocity_impl` (`0x005be080`) resolves directly to the matched
  `Vector3::operator+=` (`0x004130b0`) without an intermediate stand-in declaration.
- Done: the three remaining leads below now match, each checked by
  `tools/test_math_helpers.py` against the rebuilt object: `EMatrix::TransformVector`
  (`0x004137f0`, the rotation rows only), `Color::operator/=` (`0x005061a0`, now declared
  as returning `Color &`, one reciprocal times four channels) and
  `ELookTrigger::IsCurrentAction` (`0x00441bf0`, provisional name) in `action_table.cpp`.
- The Linux symbol crosswalk in #4 could confirm the provisional names (`DistanceSq`,
  `EMatrix::TransformVector`, and the scratch-memory mark class at `0x00408d40`); it was
  not available for this pass.

## The next five

After these names, the ranking moved to five more rows. Four of them now match:
`Vector3::operator-=` (`0x00413100`) and `DistanceSq` (`0x00401850`) from `vector3.cpp`,
`Color::operator/=` (`0x005061a0`) and `ELookTrigger::IsCurrentAction` (`0x00441bf0`).
The one left is the scratch-memory mark at `0x00408d40` (104 bytes), which stays unnamed
until its class is identified.
