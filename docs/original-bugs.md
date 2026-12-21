# Original Game Bugs

This page lists bugs in the original game code, found while reconstructing it.

The decomp keeps these bugs. Its source has to compile to the same bytes as the original executable, so a fix here would break the match. Launchers, the multiplayer mod and other projects can use this page to apply the fixes themselves.

Addresses are for the executable in the [README](../README.md), at its default base address of `0x00400000`. Check the executable's hash before patching.

## Bug List

| ID | Bug | Effect | Found by | Fix tested |
|---|---|---|---|---|
| [OB-001](#ob-001-deleting-a-pool-element-loses-its-index) | Deleting a pool element loses its index | Extra work, no known visible effect | Reading the code | No |

## OB-001: Deleting a Pool Element Loses Its Index

**Where:** `EDataArray<T>::ElementDelete`, in [`src/game/engine.h`](../src/game/engine.h). The game has one copy per element type. All of the copies listed below have the bug.

**What happens:** each pool element stores an id at the start (or at `0x08` or `0x0c` in two of the pools). The low 16 bits of the id are the element's index. The function sets the id to 0, then reads the index back from the id. The index is therefore always 0, whichever element was deleted.

In the copy at `0x0048fd80`:

```text
0048fd8c  mov dword ptr [eax], 0     ; id = 0
...
0048fdb4  mov ecx, dword ptr [eax]   ; reads the id again, now 0
0048fdb6  and ecx, 0xffff            ; index = 0
```

**Effect:**

- `m_lastIndex` (`0x14`), the highest index in use, does not go down when the last element is deleted. It stays too high until `ElementDeleteAll` or a capacity change resets it. Loops that run up to it visit free elements and skip them.
- `m_firstFree` (`0x20`), where the search for a free element starts, drops to 0 on every delete. The next `ElementNew` searches from the start of the pool. It still picks the lowest free element, so the result is the same.

In the pool code itself, this causes extra work but no wrong result or bad memory access. Code outside the pool that uses `m_lastIndex` has not been checked. No visible problem in the game has been linked to it.

**Fix in source:** read the index before clearing the id.

```cpp
int index = element->m_dataId & 0xffff;
element->m_dataId = 0;
element->~T();
```

**Fix for a mod or launcher:** hook the function. Save the index before calling the original. Afterwards, if the saved index equals `m_lastIndex`, lower `m_lastIndex` until it reaches an element whose id is not 0, or -1. The element size differs per copy. `m_firstFree` can be left as it is. This has not been tried in the game.

**Addresses:** these are the copies matched so far. Unmatched copies, such as the one for spline paths, are not listed.

| Element | Size | `ElementDelete` |
|---|---|---|
| `EDecal` | `0x6c` | `0x0041bc00` |
| Unknown | `0x44` | `0x00429bb0` |
| `ELight` | `0x170` | `0x0042df60` |
| Unknown | `0x74` | `0x004543f0` |
| Unknown | `0xac` | `0x0045a970` |
| `EResource` | `0x28` | `0x00484ef0` |
| Unknown | `0x50` | `0x0048fd80` |
| `ECameraPath` | `0x28` | `0x00507370` |
| `ELine2D` | `0x38` | `0x005578a0` |
| `EHUDText` | `0x164` | `0x0055aa20` |
| `EText3D` | `0x1d4` | `0x0055aef0` |
| Unknown | `0xc` | `0x005d4dd0` |
| Unknown | `0x10` | `0x00626d20` |
| Unknown | `0x34` | `0x00626db0` |
| Unknown | `0x154` | `0x006715d0` |
| Unknown | `0x18` | `0x006823e0` |
| Unknown | `0x4c` | `0x00682490` |
| Unknown | `0x14` | `0x00684040` |
| Unknown | `0x24` | `0x006842f0` |
| Unknown | `0x18` | `0x00684570` |
| Unknown | `0x2c` | `0x00688dd0` |
| Unknown | `0x14` | `0x00690380` |
| Unknown | `0x10` | `0x00690810` |
| Unknown | `0x10` | `0x00690c60` |
| Unknown | `0x28` | `0x006910f0` |
| Unknown | `0x24` | `0x00691580` |
| Unknown | `0x1c` | `0x006919e0` |

## Adding a Bug

Add an entry when the original instructions show the bug, not only the reconstructed C++. A mistake in the reconstruction is not an original bug.

1. Use the next `OB-` number. Do not reuse or renumber entries.
2. Give the function name, every known address, and the instructions that show the bug.
3. Describe the effect. Say what is confirmed and what is not known.
4. Suggest a fix, and say whether it was tested in the game.
5. Add the bug to the list at the top, and put its ID in a comment at the function in the source.
