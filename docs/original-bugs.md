# Original Game Bugs

This page lists bugs in the original game code, found while reconstructing it.

The decomp keeps these bugs. Its source has to compile to the same bytes as the original executable, so a fix here would break the match. Launchers, the multiplayer mod and other projects can use this page to apply the fixes themselves.

Addresses are for the executable in the [README](../README.md), at its default base address of `0x00400000`. Check the executable's hash before patching.

## Bug List

| ID | Bug | Effect | Found by | Fix tested |
|---|---|---|---|---|
| [OB-001](#ob-001-deleting-a-pool-element-loses-its-index) | Deleting a pool element loses its index | Extra work, no known visible effect | Reading the code | No |
| [OB-002](#ob-002-triangle-overlap-test-ignores-the-second-triangle) | Triangle overlap test ignores the second triangle | Triangles that are close but apart can count as touching. The game does not appear to use it | Reading the code | No |
| [OB-003](#ob-003-sphere-test-never-reports-one-triangle-edge) | Sphere test never reports one triangle edge | A contact on that edge is reported as a face contact. The game does not appear to use it | Reading the code | No |
| [OB-004](#ob-004-random-directions-cover-a-quarter-of-the-range) | Random directions cover a quarter of the range | `x` and `z` are never negative | Reading the code | No |
| [OB-005](#ob-005-a-failed-index-buffer-lock-returns-an-unset-pointer) | A failed index buffer lock returns an unset pointer | Possible crash if Direct3D refuses the lock. Not seen in the game | Reading the code | No |
| [OB-006](#ob-006-category-check-falls-back-to-every-instance) | Category check falls back to every instance | Once an instance is gone, the same category playing on anything else counts | Reading the code | No |
| [OB-007](#ob-007-indexed-draw-ignores-the-first-index) | Indexed draw ignores the first index | Any nonzero `firstIndex` still draws from index 0 | Reading the code | No |
| [OB-008](#ob-008-dynamic-vertex-buffer-reset-ignores-recreation-failure) | Dynamic vertex buffer reset ignores recreation failure | Leaves `m_buffer` null if `CreateVertexBuffer` fails after a lost device | Reading the code | No |
| [OB-009](#ob-009-unknown-sound-bank-names-read-past-the-table) | Unknown sound bank names read past the table | Loading a bank with a new file name should crash the game. Not tried | Reading the code | No |
| [OB-010](#ob-010-new-sound-instance-does-not-expect-to-find-none-to-replace) | New sound instance does not expect to find none to replace | Would crash if all 64 instances move with the listener. Not seen in the game | Reading the code | No |
| [OB-011](#ob-011-sound-categories-from-scripts-can-be-out-of-range) | Sound categories from scripts can be out of range | A script that passes a category from 12 to 255 reads or changes other data. Not tried | Reading the code | No |
| [OB-012](#ob-012-taking-out-a-particle-affector-can-leave-it-attached) | Taking out a particle affector can leave it attached | An affector right before an empty slot stays in the list. Not seen in the game | Reading the code | No |
| [OB-013](#ob-013-no-room-for-an-eleventh-invisible-entity) | No room for an eleventh invisible entity | Should crash if 11 entities have an invisibility time at once. Not tried | Reading the code | No |
| [OB-014](#ob-014-negative-affector-numbers-are-not-refused) | Negative affector numbers are not refused | A script that passes `-1` writes outside the list. Not tried | Copilot review, confirmed in the original code | No |
| [OB-015](#ob-015-replacing-the-physics-of-an-attached-entity-leaves-a-stale-pointer) | Replacing the physics of an attached entity leaves a stale pointer | The parent keeps a pointer to deleted memory. Not seen in the game | Copilot review, confirmed in the original code | No |
| [OB-016](#ob-016-replacing-the-physics-of-an-entity-that-something-stands-on-can-hang) | Replacing the physics of an entity that something stands on can hang | Endless loop. Not seen in the game | Copilot review, confirmed in the original code | No |
| [OB-017](#ob-017-the-player-does-not-release-the-lock-on-a-deleted-target) | The player does not release the lock on a deleted target | The code that ends the lock-on never runs there. Not checked in the game | Copilot review, confirmed in the original code | No |
| [OB-018](#ob-018-showing-a-widget-clears-its-other-flags) | Showing a widget clears its other flags | A shown widget loses every flag except visible. Not checked in the game | Found while matching | No |
| [OB-019](#ob-019-a-read-past-the-end-of-a-memory-block-copies-too-much) | A read past the end of a memory block copies too much | The game reads memory behind the block. Only happens with a damaged file | Found while matching | No |
| [OB-020](#ob-020-a-long-script-message-name-in-an-animation-event-overflows-a-buffer) | A long script message name in an animation event overflows a buffer | Overwrites the stack if the name has 256 letters or more. Not seen in the game | Copilot review, confirmed in the original code | No |
| [OB-021](#ob-021-the-hud-counter-swell-is-never-applied) | The HUD counter swell is never applied | The counters do not grow with each step. Not checked in the game | Copilot review, confirmed in the original code | No |
| [OB-022](#ob-022-a-line-code-of-256-letters-writes-past-its-buffer) | A line code of 256 letters writes past its buffer | One byte of the stack is set to zero. Not seen in the game | Found while matching | No |
| [OB-023](#ob-023-a-long-text-without-line-codes-writes-past-its-buffer) | A long text without line codes writes past its buffer | Overwrites members of `GameApp`. Not seen in the game | Copilot review, confirmed in the original instructions | No |
| [OB-024](#ob-024-the-script-stack-trace-has-an-open-quote) | The script stack trace has an open quote | A quote is missing in a debug message | Copilot review, confirmed in the original text | No |
| [OB-025](#ob-025-a-long-texture-name-has-no-end-mark) | A long texture name has no end mark | Reads past a buffer if the name has 260 letters or more. Not seen in the game | Copilot review, confirmed in the original instructions | No |
| [OB-026](#ob-026-a-line-query-never-skips-groups-of-its-own-entity) | A line query never skips groups of its own entity | A filter of the collision queries has no effect | Reconstruction, confirmed in the original instructions | No |
| [OB-027](#ob-027-more-than-2730-flat-images-overflow-a-vertex-buffer) | More than 2730 flat images overflow a vertex buffer | Writes past a vertex buffer if that many images are drawn at once. Not seen in the game | Copilot review, confirmed in the original instructions | No |
| [OB-028](#ob-028-a-box-does-not-grow-on-both-sides-for-a-sphere) | A box does not grow on both sides for a sphere | The box is too small if a sphere sticks out of it on both sides | Copilot review, confirmed in the original instructions | No |
| [OB-029](#ob-029-a-script-screenshot-reads-from-address-0) | A script screenshot reads from address 0 | `CaptureScreenShot` with a first argument of true reads memory that is not valid | Reading the reconstructed code, confirmed in the original instructions | No |
| [OB-030](#ob-030-saved-16-bit-textures-have-the-wrong-red-mask) | Saved 16-bit textures have the wrong red mask | DDS files with 4 bits per color say that red is where alpha is | Reading the reconstructed code, confirmed in the original data | No |
| [OB-031](#ob-031-tga-textures-are-copied-only-in-part) | TGA textures are copied only in part | Pictures with 24 bits per point lose their last quarter, and scaled pictures are freed twice | Reading the reconstructed code, confirmed in the original instructions | No |
| [OB-032](#ob-032-the-hundredth-screen-line-cannot-be-removed) | The hundredth screen line cannot be removed | A script gets `-1` for it, the value for "no room". Not tried | Reading the reconstructed code, confirmed in the original instructions | No |
| [OB-033](#ob-033-removed-screen-lines-are-never-deleted) | Removed screen lines are never deleted | They become invisible but keep their place, so new lines fail after 100. Not tried | Reading the reconstructed code, confirmed in the original instructions | No |
| [OB-034](#ob-034-draw2dline-returns-a-value-it-does-not-have) | `Draw2DLine` returns a value it does not have | A script that uses the result gets the last argument. Not tried | Copilot review, confirmed in the original instructions | No |
| [OB-035](#ob-035-long-text-can-write-past-buffers-of-the-font-code) | Long text can write past buffers of the font code | Two slashes 100 or more characters apart overwrite the stack. Not seen in the game | Reading the reconstructed code, confirmed in the original instructions | No |
| [OB-036](#ob-036-text-with-a-hard-space-is-measured-wrong) | Text with a hard space is measured wrong | The measured width differs from the drawn width. Not checked in the game | Reading the reconstructed code, confirmed in the original instructions | No |
| [OB-037](#ob-037-a-line-without-a-comma-in-the-icon-list-crashes) | A line without a comma in the icon list crashes | Reads from address 0. Only with a changed `IconPrefsPC.ini`. Not tried | Reading the reconstructed code, confirmed in the original instructions | No |
| [OB-038](#ob-038-wrapped-lines-with-icons-can-be-too-wide) | Wrapped lines with icons can be too wide | A line can be wider than the limit by the space next to its icons. Not checked in the game | Copilot review, confirmed in the original instructions | No |
| [OB-039](#ob-039-restoring-a-texture-channel-uses-the-wrong-size) | Restoring a texture channel uses the wrong size | The channel becomes 128 by 128 points, whatever the size of its texture. Not checked in the game | Copilot review, confirmed in the original instructions | No |
| [OB-040](#ob-040-invisibility-functions-accept-an-entity-without-a-mesh) | Invisibility functions accept an entity without a mesh | Read or write memory that does not belong to the entity. Not tried | Copilot review, confirmed in the original instructions | No |
| [OB-041](#ob-041-freeing-unused-geometry-skips-the-last-mesh-fragment) | Freeing unused geometry skips the last mesh fragment | That fragment can keep the address of freed memory. Not seen in the game | Copilot review, confirmed in the original instructions | No |
| [OB-042](#ob-042-a-mesh-fragment-that-failed-to-load-crashes-when-deleted) | A mesh fragment that failed to load crashes when deleted | Crash when the fragments are deleted, after a failed load. Not tried | Copilot review, confirmed in the original instructions | No |
| [OB-043](#ob-043-one-shader-setup-never-sends-the-detail-texture) | One shader setup never sends the detail texture | Surfaces drawn this way use the wrong or no detail texture. Not seen in the game | Reading the original instructions | No |
| [OB-044](#ob-044-lights-after-the-first-group-can-be-missing) | Lights after the first group can be missing | Surfaces with many lights lose some of them when they are lit in more than one step. Not seen in the game | Copilot review, confirmed in the original instructions | No |
| [OB-045](#ob-045-shader-files-over-16-kb-overrun-the-stack) | Shader files over 16 KB overrun the stack | Crash when such a file is loaded. Affects mods with large shaders. Not tried | Reading the original instructions | No |
| [OB-046](#ob-046-an-old-animation-with-a-single-packed-rotation-crashes) | An old animation with a single packed rotation crashes | Crash while the animation loads. No file of the game is known to have one. Not tried | Reading the original instructions | No |
| [OB-047](#ob-047-drawtext-mixes-pixel-and-640x480-coordinates) | `DrawText` mixes pixel and 640x480 coordinates | Text is placed too far right and too low on resolutions above 640x480. Seen on Windows at 1280x720 | Brain Tumbler, matched code | Yes (coreydwillis/brain-tumbler#312) |
| [OB-048](#ob-048-worldcoordstoscreen-reads-y-instead-of-its-fourth-argument) | `WorldCoordsToScreen` reads `y` instead of its fourth argument | Returns pixel coordinates only when `y == 0` and 640x480 coordinates otherwise | Brain Tumbler, matched code | Yes (coreydwillis/brain-tumbler#312) |
| [OB-049](#ob-049-attachknapsacktoplayer-does-not-check-for-a-missing-mesh) | `AttachKnapsackToPlayer` does not check for a missing mesh | Crashes if the entity, mesh, or `hatRoot_1` skeleton is missing. Not seen in the game | Reading the matched code | Yes (coreydwillis/brain-tumbler#331) |

## OB-001: Deleting a Pool Element Loses Its Index

**Where:** `EDataArray<T>::ElementDelete`, in [`src/game_extra/engine.h`](../src/game_extra/engine.h). The game has one copy per element type. All of the copies listed below have the bug.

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
| `EMeshFrag` | `0x74` | `0x004543f0` |
| Unknown | `0xac` | `0x0045a970` |
| `EGameTexture` | `0x28` | `0x00484ef0` |
| Unknown | `0x50` | `0x0048fd80` |
| `ECameraPath` | `0x28` | `0x00507370` |
| `ELine2D` | `0x38` | `0x005578a0` |
| `EHUDText` | `0x164` | `0x0055aa20` |
| `EText3D` | `0x1d4` | `0x0055aef0` |
| Unknown | `0xc` | `0x005d4dd0` |
| `EInvisible` | `0xc` | `0x005ea760` |
| `EPulsingHalo` | `0x10` | `0x00626d20` |
| Unknown | `0x34` | `0x00626db0` |
| Unknown | `0x154` | `0x006715d0` |
| Unknown | `0x18` | `0x006823e0` |
| Unknown | `0x4c` | `0x00682490` |
| Unknown | `0x14` | `0x00684040` |
| `EIndexBuffer` | `0x24` | `0x006842f0` |
| `EVertexBuffer` | `0x18` | `0x00684570` |
| `ETexture` | `0x2c` | `0x00688dd0` |
| Unknown | `0xc` | `0x00689a40` |
| `ELoopingSound` | `0x14` | `0x00690380` |
| `EWaveBank` | `0x10` | `0x00690810` |
| `ESoundBank` | `0x10` | `0x00690c60` |
| `ESoundCue` | `0x28` | `0x006910f0` |
| `ESoundSource` | `0x24` | `0x00691580` |
| Unknown | `0x1c` | `0x006919e0` |

## OB-002: Triangle Overlap Test Ignores the Second Triangle

**Where:** `DFMath::TestIntersection` (`TrianglesTouch` in the source) at `0x00695be0`, in [`src/game_extra/triangle.cpp`](../src/game_extra/triangle.cpp).

**What happens:** the function looks for a direction in which the two triangles do not overlap. For each direction it should measure the first triangle, then the second. In two of its loops it measures the first triangle twice. A triangle always overlaps itself, so these directions never separate the triangles.

The loop over pairs of edges:

```text
00695e2c  mov ecx, dword ptr [ebp + 8]   ; first triangle
00695e2f  call 0x695b20                  ; measure it
...
00695e43  mov ecx, dword ptr [ebp + 8]   ; first triangle again, should be [ebp + 0xc]
00695e46  call 0x695b20
```

The first loop for parallel triangles, at `0x00695e8b` to `0x00695f25`, does the same. The last loop, from `0x00695f33`, uses `[ebp + 0xc]` and is correct.

**Effect:** triangles that are close but apart can be reported as touching. No call to the function and no stored pointer to it was found in the executable, so the game does not appear to use it.

**Fix in source:** measure the second triangle in the second call of both loops.

**Fix for a mod or launcher:** at `0x00695e43` and at `0x00695ef5`, change `8b 4d 08` to `8b 4d 0c`. This has not been tried in the game.

## OB-003: Sphere Test Never Reports One Triangle Edge

**Where:** `DFMath::FindIntersection` (`SphereTouchesTriangle` in the source) at `0x00695400`, in [`src/game_extra/triangle.cpp`](../src/game_extra/triangle.cpp).

**What happens:** the function returns which part of the triangle the sphere touched: a vertex, an edge or the face. A point on the edge between the second and third vertices has `u + v` equal to 1. The function subtracts its tolerance from `u + v` before comparing with 1, so the result is always below 1. The code for that edge never runs.

```text
006954b4  fld  dword ptr [ebp - 4]       ; u
          fadd dword ptr [ebp - 0x10]    ; + v
          fsub dword ptr [0x71d63c]      ; - 0.00001
          fcomp qword ptr [0x7021e0]     ; below 1.0: face
```

**Effect:** a contact on this edge returns `0x3000` (face) instead of `0x2001` (edge). Whether the sphere touches at all, the distance, `u` and `v` are not affected. No call to the function and no stored pointer to it was found in the executable, so the game does not appear to use it.

**Fix in source:** add the tolerance instead of subtracting it.

**Fix for a mod or launcher:** at `0x006954ba`, change `d8 25` (`fsub`) to `d8 05` (`fadd`). The operand stays the same. This has not been tried in the game.

## OB-004: Random Directions Cover a Quarter of the Range

**Where:** `GetRandomVector` at `0x0069c5b0`, in [`src/game_extra/rotation.cpp`](../src/game_extra/rotation.cpp).

**What happens:** the function picks two random angles and builds a direction from their sines and cosines. It works out each cosine as the square root of `1 - sine * sine`. A square root is never negative, but the cosine should be negative for half of the angles.

```text
0069c652  fld   dword ptr [ebp - 0x10]   ; sine
0069c655  fmul  dword ptr [ebp - 0x10]
0069c658  fld1
0069c65a  fsubrp st(1)                   ; 1 - sine * sine
0069c662  fsqrt                          ; the cosine, never negative
```

The same steps follow for the second angle, up to `0x0069c696`.

**Effect:** `x` and `z` of the result are never negative. There are two direct callers:

- The Lua function `RandomVector`, at `0x005b4b29`. With its default arguments, which ask for every direction, the result covers a quarter of them.
- `0x00613ca4`, in a function that is not reconstructed yet. It asks for directions 20 to 30 degrees from the `x` axis, then swaps `x` and `y`. It gets half of that cone, with `z` never negative.

What this looks like in the game has not been checked.

**Fix in source:** use the cosine of each angle.

**Fix for a mod or launcher:** replace the function. The game was tuned with the original result, so compare the affected effects before and after. This has not been tried in the game.

## OB-005: A Failed Index Buffer Lock Returns an Unset Pointer

**Where:** `EIndexBuffer::Lock` at `0x006839f0`, in [`src/game_extra/gpu_buffers.cpp`](../src/game_extra/gpu_buffers.cpp). The name is provisional.

**What happens:** the function asks Direct3D for the memory of an index buffer. If Direct3D refuses, it reports the error, then continues as if it had worked. It counts the lock and returns a local variable that was never set.

```text
00683a6f  call 0x688e70                  ; report the error
00683a74  add esp, 4
00683a77  mov edx, dword ptr [ebp - 0x24]
00683a7a  mov eax, dword ptr [edx + 0xc]
00683a7d  add eax, 1                     ; count the lock anyway
...
00683a86  mov edx, dword ptr [ebp - 4]   ; never set if the lock failed
```

The same function for vertex buffers, at `0x00683b00`, is correct. After an error it returns 0 at `0x00683bd1`.

**Effect:** the caller would write indices to an unknown address. This needs a failed lock, which has not been seen in the game.

**Fix in source:** return 0 after the error is reported, before the lock is counted. Callers also have to check for 0.

**Fix for a mod or launcher:** replace the function. This has not been tried in the game.

## OB-006: Category Check Falls Back to Every Instance

**Where:** `EISACTSoundManager::IsSourcePlayingCategory` at `0x0068e590`, in [`src/game_extra/sound_manager.cpp`](../src/game_extra/sound_manager.cpp).

**What happens:** the function reports whether a sound of a category is playing on an instance. With 0 as the instance, it accepts any instance. It looks up the instance first, and then tests the result instead of the value it was given. An instance that no longer exists gives 0, so it is treated the same as asking for any instance.

```text
0068e5cb  call 0x691630                  ; look up the instance, 0 if it is gone
0068e5d0  mov dword ptr [ebp - 4], eax
...
0068e62b  cmp dword ptr [ebp - 4], 0     ; the result, not the argument at [ebp + 8]
0068e62f  je 0x68e642                    ; return true
```

**Effect:** for an instance that is gone, the answer is true if a sound of the category is playing anywhere. Whether the game asks about such instances has not been checked.

**Fix in source:** return false if the argument is not 0 and the instance was not found.

**Fix for a mod or launcher:** replace the function. This has not been tried in the game.

## OB-007: Indexed Draw Ignores the First Index

**Where:** `ERenderer::DrawVertexPools` at `0x00683680`, in [`src/game_extra/gpu_buffers.cpp`](../src/game_extra/gpu_buffers.cpp).

**What happens:** `DrawVertexPools` accepts `firstIndex` as its last parameter (forwarded by both indexed draw wrappers), but passes a literal `0` as the `StartIndex` argument to `IDirect3DDevice9::DrawIndexedPrimitive`.

**Effect:** any indexed draw call with a nonzero `firstIndex` reads indices starting at `0` instead of `firstIndex`. Whether any caller in the game passes a nonzero `firstIndex` has not been checked.

**Fix in source:** pass `firstIndex` as the `StartIndex` argument to `DrawIndexedPrimitive`.

**Fix for a mod or launcher:** replace the function. This has not been tried in the game.

## OB-008: Dynamic Vertex Buffer Reset Ignores Recreation Failure

**Where:** `EVertexBuffer::OnDeviceReset` at `0x00683de0`, in [`src/game_extra/gpu_buffers.cpp`](../src/game_extra/gpu_buffers.cpp). The name is provisional.

**What happens:** `EVertexBuffer::OnDeviceLost` releases `m_buffer` and clears it to `0`. On reset, `OnDeviceReset` calls `IDirect3DDevice9::CreateVertexBuffer` to recreate the dynamic buffer, stores the `HRESULT` in a local variable, and returns without checking or reporting failure.

**Effect:** if `CreateVertexBuffer` fails after a lost device, `m_buffer` remains null and later lock or draw calls dereference it. This needs a failed device-reset allocation, which has not been seen in the game.

**Fix in source:** check `hr < 0`, call `ReportDirect3DError(hr)`, and guard callers against a null `m_buffer` (or propagate the reset failure).

**Fix for a mod or launcher:** replace the function. This has not been tried in the game.

## OB-009: Unknown Sound Bank Names Read Past the Table

**Where:** `EISACTSoundManager::isactFindSampleBank` at `0x0068eb00`, in [`src/game_extra/sound_manager.cpp`](../src/game_extra/sound_manager.cpp).

**What happens:** the function looks up a sound bank file name in the table at `0x00781880`. The table has 102 entries of 8 bytes, but the loop runs 256 times.

```text
0068eb5c  cmp dword ptr [ebp - 8], 0x100 ; the table has 0x66 entries
0068eb63  jge 0x68eb8f
...
          mov eax, dword ptr [edx*8 + 0x781880] ; compared as a name
```

If the name is not in the table, the loop goes on into the data behind it. The next six entries are pairs of sound group names. Entry 109, at `0x00781be8`, starts with `0x56413f2e`, which is text and not an address.

**Effect:** none for the banks that come with the game. A bank with any other file name should crash the game when it is loaded, because the comparison reads from that address. This follows from the data in the executable and has not been tried in the game.

**Fix in source:** end the loop after 102 entries. The callers already handle a name that is not found.

**Fix for a mod or launcher:** give a new bank one of the names in the table, or replace the function. Neither has been tried in the game.

## OB-010: New Sound Instance Does Not Expect to Find None to Replace

**Where:** `EISACTSoundManager::RequestSoundSource` at `0x0068e2e0`, in [`src/game_extra/sound_manager.cpp`](../src/game_extra/sound_manager.cpp).

**What happens:** there is room for 64 sound instances. When all are taken, the function replaces the one that is farthest from the listener. The search leaves out instances that move with the listener, and returns 0 if there are no others. The result is used without a check.

```text
          call EISACTSoundManager::getFurthestSoundSource
          mov dword ptr [ebp - 0xc], eax
          ...
          mov eax, dword ptr [ebp - 0xc]       ; may be 0
          fld dword ptr [eax + 0x14]
```

**Effect:** a crash if all 64 instances move with the listener. The sound manager makes two of these itself. Whether the game can ever make the rest has not been checked.

**Fix in source:** return 0 if there is no instance to replace. The function already returns 0 when the new instance is too far away.

**Fix for a mod or launcher:** replace the function. This has not been tried in the game.

## OB-011: Sound Categories From Scripts Can Be Out of Range

**Where:** these script functions, in [`src/game/sound_lua.cpp`](../src/game/sound_lua.cpp):

| Function | Address of the check |
|---|---|
| `SoundStopCategory` | `0x005994ba` |
| `SoundVolumeCategory` | `0x005997d3` |
| `SoundMuteCategory` | `0x00599ca0` |
| `SoundUnmuteCategory` | `0x00599df0` |
| `SoundPauseCategory` | `0x0059a03a` |

**What happens:** each accepts a category from 0 to 255, but the tables in the sound manager have 12 entries. The sound manager does not check the number again. `SoundResumeCategory` has the right limit, 11.

```text
005997d3  cmp dword ptr [ebp - 0x10], 0x100    ; SoundVolumeCategory
0059a1ea  cmp dword ptr [ebp - 8], 0xb         ; SoundResumeCategory
```

**Effect:** depends on the function. `EISACTSoundManager::SetDesiredCategoryVolume` at `0x0068db60` writes to `0x00781cd8 + category * 4` and `0x00793354 + category * 4`, so a larger number changes other data. `GetGroup` at `0x0068ecc0` returns whatever is behind the table as a sound group. Whether a script in the game passes such a number has not been checked.

**Fix in source:** use the limit of `SoundResumeCategory` in the other five functions.

**Fix for a mod or launcher:** only pass categories from 0 to 11, or change the limit in the five checks. Neither has been tried in the game.

## OB-012: Taking Out a Particle Affector Can Leave It Attached

**Where:** `EParticleEmitter::SetAffector` at `0x00531920`, in [`src/firstpass/LevelManager.cpp`](../src/firstpass/LevelManager.cpp).

**What happens:** when the new affector is null, the function moves each later affector down one slot and then removes the last slot. It skips a move if the next slot is empty, so the affector before an empty slot is not overwritten.

```text
00531994  cmp dword ptr [edx + eax*4 + 4], 0   ; is the next slot empty?
00531999  je  0x5319c2                         ; yes: leave this slot as it is
```

**Effect:** the affector that should be taken out stays in the list. For example, taking the first one out of A, empty, C leaves A, C. Whether the game ever does this has not been checked.

**Fix in source:** move the next slot down even if it is empty.

**Fix for a mod or launcher:** replace the `je` at `0x00531999` with two `nop` instructions. This has not been tried in the game.

## OB-013: No Room for an Eleventh Invisible Entity

**Where:** `EInvisibilityEntity::AddEntity` at `0x005e99e0`, in [`src/game_extra/invisibility.cpp`](../src/game_extra/invisibility.cpp).

**What happens:** the list of invisible entities has room for 10 and is made without the flag that lets it grow. When it is full, `ElementNew` returns 0 and `ElementGet` returns null. The result is used without a check.

```text
005e9b46  call 0x5ea800                    ; ElementGet, may return 0
005e9b4b  mov dword ptr [ebp - 4], eax
005e9b4e  mov edx, dword ptr [ebp - 4]
005e9b51  mov eax, dword ptr [ebp + 8]
005e9b54  mov dword ptr [edx + 4], eax
```

**Effect:** a crash when an eleventh entity is given a time while the other ten are still in the list. Whether the game ever has that many has not been checked.

**Fix in source:** make the list with `CAN_GROW`, or return if there is no element.

**Fix for a mod or launcher:** set bit 0 of the flags of the list, at offset `0x2c`, after it is made. This has not been tried in the game.

## OB-014: Negative Affector Numbers Are Not Refused

**Where:** `EParticleEmitter::SetAffector` at `0x00531920`, in [`src/firstpass/LevelManager.cpp`](../src/firstpass/LevelManager.cpp). Scripts reach it through `PESetAffector` at `0x00581180`.

**What happens:** the function starts with a check for a number below 0, but it compares the number as unsigned. An unsigned number is never below 0, so the check always passes.

```text
00531929  cmp dword ptr [ebp + 8], 0
0053192d  jae 0x531934                         ; always taken
0053192f  jmp 0x531a35                         ; return, never reached
```

**Effect:** with `-1`, the list is resized to 0 entries and the affector is written to the 4 bytes before the list's data. Whether any script in the game passes a negative number has not been checked.

**Fix in source:** make the parameter a signed `int`.

**Fix for a mod or launcher:** change the byte at `0x0053192d` from `73` (`jae`) to `7D` (`jge`). This has not been tried in the game.

## OB-015: Replacing the Physics of an Attached Entity Leaves a Stale Pointer

**Where:** `EPhysics::InitFrom` at `0x00466590`, in [`src/firstpass/Physics.cpp`](../src/firstpass/Physics.cpp). Its only direct caller is `EEntity::SetPhysics` at `0x00421f40`.

**What happens:** when an entity gets a new physics object, `InitFrom` moves the state of the old one to it. That includes what the old object is attached to (`0xb8`). It does not include the link to the next child of the same parent (`0xbc`), and the parent's list of children (`0xc0`) still holds the old object. The old object's attachment is cleared, so it no longer looks attached:

```text
0046663c  mov dword ptr [eax + 0xb8], 0    ; the old object's attachment
```

`SetPhysics` then deletes the old object.

**Effect:** the parent's list of children points to deleted memory, and the new object is not in the list. Code that goes through the list later, such as `EPhysics::DetachFromParent` at `0x00466f10`, reads that memory. This only matters if the physics of an entity is replaced while the entity is attached to another one. Whether the game ever does that has not been checked.

**Fix in source:** in `TakeOver`, copy `m_nextSibling` from the old object and replace the old object with the new one in the parent's list.

**Fix for a mod or launcher:** detach the entity before its physics is replaced and attach it again afterwards. This has not been tried in the game.

## OB-016: Replacing the Physics of an Entity That Something Stands On Can Hang

**Where:** `EPhysics::InitFrom` at `0x00466590`, in [`src/firstpass/Physics.cpp`](../src/firstpass/Physics.cpp).

**What happens:** `InitFrom` moves everything that stands on the old physics object to the new one. It takes the first object in the list and calls `SetBase` on it until the list is empty:

```text
004666d7  mov ecx, dword ptr [ebp + 8]
004666da  cmp dword ptr [ecx + 0x64], 0    ; anything left on the old object?
          ...
          call EPhysics::SetBase           ; can return without doing anything
004666f1  jmp 0x4666d7
```

`SetBase` at `0x00466850` returns early when the entity of the new ground has flag 4 set, or has flag 8 set while bit 4 of the moving object's `0xa4` field is set. The object then stays at the front of the list and the loop never ends.

**Effect:** the game would hang. This needs an entity that gets one of these flags while something stands on it, and then has its physics replaced. Whether the game ever does that has not been checked.

**Fix in source:** in the loop, call `SetBase(0, false)` for an object that is still first in the list after `SetBase(this, false)`.

**Fix for a mod or launcher:** clear both flags before the physics is replaced and set them again afterwards. This has not been tried in the game.

## OB-017: The Player Does Not Release the Lock on a Deleted Target

**Where:** `EPlayerEntity::CleanupReferences` (`EPlayerEntity::Update` in the source) at `0x005eef00`, in [`src/game_extra/entity_types.cpp`](../src/game_extra/entity_types.cpp).

**What happens:** the function forgets every entity the player holds once that entity is deleted. The last check also clears the look-at target at `0x80` and ends the lock-on, but it tests the field at `0x118`, which an earlier check has just cleared:

```text
005eef3c  cmp dword ptr [eax + 0x118], 0
          ...                              ; if that entity is deleted
005eef67  mov dword ptr [edx + 0x118], 0
          ...
005ef013  cmp dword ptr [eax + 0x118], 0   ; the same field, now always 0 in that case
          ...
005ef03b  mov dword ptr [edx + 0x80], 0    ; never reached
          push 0
          call 0x5f0c70                    ; never reached
```

The last check was probably meant for `0x80`.

**Effect:** the lock-on is not ended here when its target is deleted. `EMeshEntity::Update` runs right after and clears `0x80` itself, so no pointer to the deleted entity is left there. The lock-on flag at `0x184` stays set until something else clears it. What this looks like in the game has not been checked.

**Fix in source:** test the field at `0x80` in the last check.

**Fix for a mod or launcher:** after the player's update, call the function at `0x005f0c70` with 0 when the flag at `0x184` is set and the field at `0x80` is null. The game may lock on without a target on purpose, so this needs a test in the game first. It has not been tried.

## OB-018: Showing a Widget Clears Its Other Flags

**Where:** `EWidget::SetVisible` at `0x006770b0`, in [`src/game_extra/widgets.cpp`](../src/game_extra/widgets.cpp).

**What the code does:** the flags of a widget are at `0x08`, and `0x10` means visible. To hide a widget, the function clears that bit with `and edx, 0xffffffef`. To show it, the function should set the bit with `or edx, 0x10`, but it uses `and edx, 0x10`.

**Effect:** showing a widget clears every other flag. It also does not show a hidden widget, because a bit that is clear stays clear. Whether the game ever shows a hidden widget this way is not known.

**Fix in source:** use `m_flags |= VISIBLE`.

**Fix for a mod or launcher:** at `0x006770c5`, the instruction `and edx, 0x10` (`83 E2 10`) can become `or edx, 0x10` (`83 CA 10`). It has not been tried.

## OB-019: A Read Past the End of a Memory Block Copies Too Much

**Where:** `EMemReader::ReadBytes` at `0x006a6070`, in [`src/game_extra/mem_stream.cpp`](../src/game_extra/mem_stream.cpp).

**What the code does:** the function works out how many bytes are left, and limits the size to that number. Only the position uses the limited number. The copy (`memcpy`) still uses the size that the caller asked for.

**Effect:** when a file asks for more bytes than its block has, the copy reads the memory behind the block. The game then gets data that is not from the file, or it crashes. This only happens with a damaged or badly made file. No file of the game that does this is known.

**Fix in source:** copy `count` bytes in place of `size`, and set the rest to zero.

**Fix for a mod or launcher:** replace the function with one that copies the limited number of bytes. It has not been tried.

## OB-020: A Long Script Message Name in an Animation Event Overflows a Buffer

**Where:** `EEntity::EventHandler` at `0x00421c20`, in [`src/game_extra/entity_base.cpp`](../src/game_extra/entity_base.cpp).

**What the code does:** an animation event can send a message to the script of an entity. The function reads the name of the message with `sscanf(text, "%s", name)` into a buffer of 256 bytes on the stack. The format has no width, so the length of the name is not limited. The result of `sscanf` is not checked either.

**Effect:** a name with 256 letters or more overwrites the stack behind the buffer. If the text of the event is empty, the function uses the buffer without setting it. The text comes from the animation files, so this needs a modified or damaged file. No file of the game that does this is known.

**Fix in source:** use `"%255s"`, and return when `sscanf` does not return 1.

**Fix for a mod or launcher:** make the `push 0x7039a0` before the `sscanf` call use the address of a `"%255s"` string. It has not been tried.

## OB-021: The HUD Counter Swell Is Never Applied

**Where:** `EUserItems::frameMove` at `0x00618520`, in [`src/game_extra/hud_items.cpp`](../src/game_extra/hud_items.cpp).

**What the code does:** when a counter goes down by one, the function works out how much the counter should swell: `sin(20 * time) * 0.3`. It stores that number in a local variable at `[ebp-4]` and compares it with zero. When it is below zero, the function sets the scale at `0x68` back to 1. It never adds the number to the scale.

**Effect:** the scale is 1 during the whole swell, so this function does not make the counter grow. That the counter was meant to grow is a conclusion from the code. It has not been checked in the game.

**Fix in source:** set `m_scale = 1.0f + swell` before the comparison.

**Fix for a mod or launcher:** replace the function with one that sets the scale. It has not been tried.

## OB-022: A Line Code of 256 Letters Writes Past Its Buffer

**Where:** `GameApp::LookupLocalizedString` at `0x00504bf0`, in [`src/firstpass/GameApp.cpp`](../src/firstpass/GameApp.cpp).

**What the code does:** the function copies the code of a line into a buffer of 256 bytes, and then writes a zero after the last letter. Before the copy it compares the length with 256 and accepts it when it is below or equal (`jbe`).

**Effect:** with exactly 256 letters, the zero goes one byte past the end of the buffer, into a local variable of the function. No text of the game with such a code is known.

**Fix in source:** refuse a length of 256 or more.

**Fix for a mod or launcher:** change the `jbe` after the comparison to `jb`. It has not been tried.

## OB-023: A Long Text Without Line Codes Writes Past Its Buffer

**Where:** `GameApp::LookupLocalizedString` at `0x00504bf0`, in [`src/firstpass/GameApp.cpp`](../src/firstpass/GameApp.cpp).

**What the code does:** the function builds its result in a buffer of 1,024 bytes at `0x9154` in `GameApp`. It checks the space that is left before it copies the text of a line code. It does not check it when it copies a single letter that is not part of a code: the loop at `0x00504e3e` only stops at the end of the input.

**Effect:** a text of 1,024 letters or more without a line code writes past the buffer, into the members of `GameApp` that follow it. No such text of the game is known.

**Fix in source:** before each single letter, return `id` when `d` has reached `stop`.

**Fix for a mod or launcher:** replace the function, or check the length of the text before the call. Neither has been tried.

## OB-024: The Script Stack Trace Has an Open Quote

**Where:** `Lua_DoCallStackDump` at `0x005caa10`, in [`src/firstpass/ScriptVM.cpp`](../src/firstpass/ScriptVM.cpp).

**What the code does:** the format text at `0x00711d38` is `%d: %-25s (line %4d, file '%s) (%s)`. The quote before the file name has no partner after it.

**Effect:** each line of the stack trace has a quote too few. The trace is only for debugging.

**Fix in source:** write `file '%s')`.

**Fix for a mod or launcher:** none needed.

## OB-025: A Long Texture Name Has No End Mark

**Where:** `EGameTextureManager::fixTextureFilename` at `0x00484220`, in [`src/game_extra/texture_loader.cpp`](../src/game_extra/texture_loader.cpp).

**What the code does:** it copies the name with `strncpy` and a limit of `0x104` letters (the call at `0x004842fd`). `strncpy` adds no end mark when the name has that many letters or more. The code then replaces letters and counts them up to the next zero byte.

**Effect:** a texture name of 260 letters or more is read, and possibly changed, past the end of the buffer of the caller. The first copy in the same function has no limit at all, so a longer name also writes past its own buffer of `0x108` bytes. No such name of the game is known.

**Fix in source:** set the last byte of `out` to zero after the copy, and limit the first copy.

**Fix for a mod or launcher:** replace the function, or refuse such long names before the call. Neither has been tried.

## OB-026: A Line Query Never Skips Groups of Its Own Entity

**Where:** `ECollide::QuickCullEntity` (`ELineQuery::ShouldSkip` in the source) at `0x00411ea0`, in [`src/game_extra/line_query.cpp`](../src/game_extra/line_query.cpp).

**What the code does:** an entity has the groups it belongs to in bits 24 to 27 of its physics flags. The groups that it skips seem to be in bits 28 to 31. The function moves those four bits to compare them: `and ecx, 0xf0000000` at `0x004121a9`, then `shl ecx, 4` at `0x004121af`. The shift goes left, so all four bits are lost and the result is always 0. The comparison at `0x004121b8` is never true.

**Effect:** a query for an entity does not skip the entities of the groups in those four bits. What the game shows because of this is not known.

**Fix in source:** shift to the right: `(flags & 0xf0000000) >> 4`.

**Fix for a mod or launcher:** change the shift at `0x004121af` from `shl` to `shr`. This has not been tried. Entities that collide today could then pass through each other, so test it with care.

## OB-027: More Than 2730 Flat Images Overflow a Vertex Buffer

**Where:** `ESpriteManager::PreprocessAll` at `0x0047d010`, in [`src/game_extra/sprites.cpp`](../src/game_extra/sprites.cpp).

**What the code does:** the constructor makes vertex buffers of `0x4000` vertices (the `push` at `0x0047c6da`). Each image takes six vertices, so 2730 images fit. The list of images starts with room for `0x80` and may grow (flag 1 at `0x0047c693`). The function writes the vertices of every image in the list and never compares their number with the size of the buffer.

**Effect:** with more than 2730 images in one frame, the function writes past the buffer. It is not known that the game ever draws that many.

**Fix in source:** stop at `MAX_VERTICES / VERTICES_PER_SPRITE` images, or draw the list in parts.

**Fix for a mod or launcher:** a mod that draws many images can limit their number. This has not been tried.

## OB-028: A Box Does Not Grow on Both Sides for a Sphere

**Where:** `EBox::Include` for a sphere at `0x00413d00`, in [`src/game_extra/geometry.h`](../src/game_extra/geometry.h).

**What the code does:** for each axis, it first checks if the sphere sticks out on the low side. If so, it moves that side and jumps over the check of the high side (the `jmp` at `0x00413d30`, for the x axis).

**Effect:** if a sphere sticks out on both sides, the high side stays where it was and the box is too small. Collision queries for a list of spheres (`0x00412440`) and code at `0x00467520` use this function. What the game shows because of this is not known.

**Fix in source:** replace each `else if` with `if`.

**Fix for a mod or launcher:** replace the function. This has not been tried.

## OB-029: A Script Screenshot Reads From Address 0

**Where:** `ERenderer::LockTexture` at `0x00684e50`, in [`src/game_extra/gpu_textures.cpp`](../src/game_extra/gpu_textures.cpp), and the function that takes the screenshot at `0x00513cb0`, which is not rebuilt yet.

**What the code does:** the script function `CaptureScreenShot` (`0x00593520`) starts a screenshot. If its first argument is true, `0x00513cb0` asks `LockTexture` for the picture on the screen (texture `-2`). For that texture, `LockTexture` always returns 0. The code that would copy the screen comes after the `return` and is never reached. `0x00513cb0` does not check the result (stored by the `mov` at `0x00514243`) and copies the picture from address 0.

**Also:** `ERenderer::CreateSurfaceAliasTexture` at `0x006850a0` uses the copy of the screen as a surface, but `CopyScreen` returns a texture. The call at `0x006850d1` is then a different function of the texture, one that takes another argument.

**Effect:** the game reads memory that is not valid, so a crash is expected. This has not been tried. It is not known if any script of the game uses the argument.

**Fix in source:** remove the early `return`, and get the surface from the texture with `GetSurfaceLevel` before it is locked and unlocked.

**Fix for a mod or launcher:** scripts can call `CaptureScreenShot` with a first argument of false, which uses other code (`0x0067aa10`). This has not been tried.

## OB-030: Saved 16-Bit Textures Have the Wrong Red Mask

**Where:** the table of point formats at `0x0071c8cc`, used by `ERenderer::SaveTextureAsDDS` at `0x00687990` (the `mov` at `0x00687c6b`), in [`src/game_extra/texture_files.cpp`](../src/game_extra/texture_files.cpp).

**What the code does:** a DDS file says which bits of a point hold each color. For textures with 4 bits per color, the table has `0xf000` for red and also for alpha. Red is in `0x0f00`.

**Effect:** programs that use the masks show such a file with wrong colors. The game itself only looks at the alpha mask (`0x006895a0`), so it can read the file again. The known callers save normal maps with 256 colors and cube maps that the game captures. It is not known if a texture in this format is ever saved.

**Fix in source:** change the red mask to `0xf00`.

**Fix for a mod or launcher:** change the four bytes at `0x0071c8dc` to `0x00000f00`. This has not been tried.

## OB-031: TGA Textures Are Copied Only in Part

**Where:** `EGameTextureManager::registerBitmap` at `0x00483b00`, in [`src/game_extra/resource.cpp`](../src/game_extra/resource.cpp). The code is readable but does not match yet.

**What the code does:** if there is no DDS file for a texture, the game looks for a TGA file and turns the picture into a texture.

- A picture with 24 bits per point is first changed to 32 bits. The copy into the texture (`0x00483db3` to `0x00483dc7`) still counts 3 bytes for each point, so the last quarter is not copied.
- A picture with 24 bits per point and sides that are not powers of two is refused (`0x00483d1e`), because the check also looks at the old size.
- A picture with 32 bits per point that has to be scaled is freed at `0x00483d82`. It still belongs to the caller, which frees it again. The scaled copy is never freed.

**Effect:** wrong or missing textures, and possibly a crash, when textures are loaded from TGA files. This has not been tried. The code that reads TGA files (`0x006abbd0`) is not rebuilt yet, so it is not known which kinds of pictures it makes. The game normally uses DDS files or packed textures.

**Fix in source:** use 4 bytes for each point after the change to 32 bits, and free only memory that the function made itself.

**Fix for a mod or launcher:** use DDS files for new textures. This has not been tried.

## OB-032: The Hundredth Screen Line Cannot Be Removed

**Where:** `E2DLinesManager::AddLine` at `0x005554d0`, in [`src/firstpass/ScreenLines.cpp`](../src/firstpass/ScreenLines.cpp). The script function `Add2DLine` (`0x005a77c0`) uses it.

**What the code does:** the function stores a line, adds 1 to the number of the next place, and returns that number minus 1. At 100 the number first goes back to 0 (`0x005555b3`). The function then returns `-1` (`0x005555be`), which is also its answer when there is no room.

**Effect:** the script gets `-1` for a line that exists. `Remove2DLine` with `-1` reads the 4 bytes before the list (`0x00555492`) and uses them as an id, so the line normally stays. This has not been tried. It is not known if any script of the game adds that many lines in one level.

**Fix in source:** keep the place in a variable before the number changes, and return it.

**Fix for a mod or launcher:** replace the function. This has not been tried.

## OB-033: Removed Screen Lines Are Never Deleted

**Where:** `E2DLinesManager::RequestRender` at `0x00556200`, in [`src/firstpass/ScreenLines.cpp`](../src/firstpass/ScreenLines.cpp).

**What the code does:** `Remove2DLine` sets the age of a line to 0 and marks it (`0x005554b1`), so that it fades away. `DrawAll` deletes a marked line only if its fade time is 0 or less (`0x005564a9` to `0x005564b7`). The fade time comes from the script and `DrawAll` does not change it. The age is not checked.

**Effect:** a line with a fade time becomes invisible, but it is still drawn and keeps its place among the 100. When all are used, `Add2DLine` returns `-1` and adds nothing. The game clears the list in a larger function (`0x005017b0`), but it is not known when. This has not been tried.

**Fix in source:** delete a marked line when its age has reached its fade time.

**Fix for a mod or launcher:** scripts can pass a fade time of 0. This has not been tried.

## OB-034: Draw2DLine Returns a Value It Does Not Have

**Where:** the script function `Draw2DLine` at `0x005a7ac0`, in [`src/game_extra/dialog_lua.cpp`](../src/game_extra/dialog_lua.cpp).

**What the code does:** a script function returns how many results it put on the Lua stack. This one returns 1 (`mov eax, 1` at `0x005a7c38`) but puts nothing there.

**Effect:** Lua takes the last value on the stack as the result, which is the last argument. A script that ignores the result sees no difference. This has not been tried.

**Fix in source:** return 0.

**Fix for a mod or launcher:** change the four bytes at `0x005a7c39` from `01 00 00 00` to `00 00 00 00`. This has not been tried.

## OB-035: Long Text Can Write Past Buffers of the Font Code

**Where:** [`src/game_extra/font.cpp`](../src/game_extra/font.cpp). The functions are `EFont::FindIconInString` (`0x00423df0`), `EFont::drawIcon` (`0x00424410`) and `EFont::WordWrap` (`0x00426580`).

**What the code does:** text can hold icons as `/name/`. The three functions copy everything between two slashes into a buffer of 100 bytes without a check of the length (`0x00423e84`, `0x0042450d` and `0x0042671a`). `WrapText` also copies each finished line into 256 bytes without a check (`0x00426c5e`).

**Effect:** text with two slashes that are 100 or more characters apart overwrites the stack, even if they are not meant as an icon. So does a line of 256 or more characters that fits the width. A crash is likely. This has not been seen in the game or tried. It matters for mods and translations with long text.

**Fix in source:** check the length first. A name that does not fit is not an icon.

**Fix for a mod or launcher:** do not use two slashes far apart in one text.

## OB-036: Text With a Hard Space Is Measured Wrong

**Where:** `EFont::TextLength` at `0x00423f00` and `EFont::WordWrap` at `0x00426580`, in [`src/game_extra/font.cpp`](../src/game_extra/font.cpp).

**What the code does:** both have special widths for characters below 0, one of them for the hard space (`0xa0`). The character is read without its sign (`movzx` at `0x00423f45` and `0x004268ec`), so it is never below 0 and that code never runs. `EFont::DisplayText2` (`0x00424d20`) reads it with the sign and moves on by 6 for a hard space.

**Effect:** the measured width uses the glyph of the hard space and not 6. Centered or wrapped text with hard spaces can be a little off. This has not been checked in the game.

**Fix in source:** compare with `0xa0` directly.

**Fix for a mod or launcher:** none known.

## OB-037: A Line Without a Comma in the Icon List Crashes

**Where:** `EFont::loadSpecialIcons` at `0x00423320`, in [`src/game_extra/font.cpp`](../src/game_extra/font.cpp). The code is readable but does not match yet.

**What the code does:** each line of `WorkResource\Textures\icons\UI_Icons\IconPrefsPC.ini` has a name, a comma and a texture. The function skips spaces before the texture (`0x00423485`) and only then checks if there is one (`0x00423498`).

**Effect:** a line without a comma makes the game read from address 0. This can only happen with a changed file. It has not been tried.

**Fix in source:** make the check first.

**Fix for a mod or launcher:** keep a comma and a texture on every line.

## OB-038: Wrapped Lines With Icons Can Be Too Wide

**Where:** `EFont::WordWrap` at `0x00426580`, in [`src/game_extra/font.cpp`](../src/game_extra/font.cpp).

**What the code does:** for an icon it computes the width together with the space of the language layout (`0x004267a3` to `0x00426879`), but never uses that value. It adds only the width of the icon to the line (`0x004268ab`). `EFont::TextLength` (`0x00423f00`) includes the space.

**Effect:** a wrapped line with icons can be wider than the limit by that space. This has not been checked in the game.

**Fix in source:** add the value that includes the space.

**Fix for a mod or launcher:** none known.

## OB-039: Restoring a Texture Channel Uses the Wrong Size

**Where:** `EMeshFrag::SetBaseTexture` at `0x00447b00`, in [`src/game_extra/mesh_fragments.cpp`](../src/game_extra/mesh_fragments.cpp).

**What the code does:** without a texture, the function goes back to the texture of the geometry and finds its channel. To set the size of the channel it passes the missing texture to `EGameTextureManager::GetTexture` (`0x00447c55` to `0x00447c65`), not the texture it found. That returns 0, and `GameApp::SetMonitorChannelDimensions` (`0x0050e750`) then uses 128 by 128.

**Effect:** after the script function `RestoreBaseTexture`, a channel with a texture of another size has the wrong size. This has not been checked in the game.

**Fix in source:** pass the texture of the geometry when none is given.

**Fix for a mod or launcher:** use `SetBaseTexture` with the original texture instead of `RestoreBaseTexture`. Not tested.

## OB-040: Invisibility Functions Accept an Entity Without a Mesh

**Where:** the script functions `SetEntityInvisibility` at `0x0058cbb0` and `GetEntityInvisibility` at `0x0058cec0`, in [`src/game/powers_lua.cpp`](../src/game/powers_lua.cpp).

**What the code does:** each gets any entity from the script object (`0x0058cc50`, `0x0058cefb`) and calls a function of `EMeshEntity` (`0x0058cc83`, `0x0058cf10`) without a check of its class. Those functions use the pointer at `0x108`, which only entities with a mesh have.

**Effect:** with an entity such as the knapsack, they read or write memory that does not belong to the entity, and may crash. No script is known to do this, and it has not been tried.

**Fix in source:** check that the entity has a mesh.

**Fix for a mod or launcher:** call them only for entities with a mesh.

## OB-041: Freeing Unused Geometry Skips the Last Mesh Fragment

**Where:** `EMeshFragManager::Shrink` at `0x00446180`, in [`src/game_extra/mesh_fragments.cpp`](../src/game_extra/mesh_fragments.cpp).

**What the code does:** it moves the geometry to a smaller block of memory, then gives each mesh fragment the new address of its geometry. The loop ends when the index reaches the last used one (`0x0044620d` to `0x00446210`), so it never handles that fragment.

**Effect:** if the memory moves, the last fragment still points at the freed block. This has not been seen in the game. It only runs while the flag at `0x9584` of the game object is set.

**Fix in source:** include the last used index.

**Fix for a mod or launcher:** change the `jge` at `0x00446210` to `jg`. Not tested.

## OB-042: A Mesh Fragment That Failed to Load Crashes When Deleted

**Where:** `EMeshFrag::~EMeshFrag` at `0x004476e0`, in [`src/game_extra/mesh_fragments.cpp`](../src/game_extra/mesh_fragments.cpp).

**What the code does:** if the fragment does not share its geometry (`0x004476f5`), it passes the geometry on to be deleted (`0x0044770e`) without testing it. The function that deletes it writes to that address at once (`0x0045a97c`).

**Effect:** `EMeshFrag::Read` (`0x00447a90`) returns before it sets the geometry when loading fails. The caller then stops (`0x00436c50`) and leaves the fragment in its list, so deleting it later writes to address 0. This needs a damaged or missing mesh, and has not been tried.

**Fix in source:** delete the geometry only if there is one.

**Fix for a mod or launcher:** return from `EModelFragManager::ModelFragDelete` (`0x004559d0`) when its argument is 0. Not tested.

## OB-043: One Shader Setup Never Sends the Detail Texture

**Where:** `GameApp::SetShaderColor2TexVL` at `0x005217d0`, in [`src/game_extra/shader_transform.cpp`](../src/game_extra/shader_transform.cpp).

**What the code does:** with a detail texture it picks shaders that use three textures, and puts the detail texture third in its list (`0x00521ab1`). It then always sends two textures (`push 2` at `0x00521ace`).

**Effect:** the shader reads whatever texture was last set in the third place. This has not been seen in the game, and it is not known whether a level reaches it.

**Fix in source:** send three textures when there is a detail texture.

**Fix for a mod or launcher:** change the `2` at `0x00521acf` to `3`. Without a detail texture, the third entry is empty. Not tested.

## OB-044: Lights After the First Group Can Be Missing

**Where:** `GameApp::SetVertexLightingConstants` at `0x0051d6a0`, in [`src/game_extra/shader_transform.cpp`](../src/game_extra/shader_transform.cpp).

**What the code does:** it sends up to 8 lights (or 5) of a list, starting at a given one. The loop starts there (`0x0051d84a`), but its end for existing lights is the smaller of the list's count and 8 or 5 (`0x0051d7f9`, compared at `0x0051d885`). It should be counted from the first light sent.

**Effect:** with a start other than 0, lights with an index of 8 (or 5) and higher are sent as black. The loop for light cones uses the same end (`0x0051dcf8`). This has not been seen in the game, and it is not known how often a surface has that many lights.

**Fix in source:** use the smaller of the list's count and the first light plus 8 or 5.

**Fix for a mod or launcher:** none yet. The correction needs an extra addition, so it does not fit in place.

## OB-045: Shader Files over 16 KB Overrun the Stack

**Where:** the functions that load a vertex shader (`0x00519f20`) and a pixel shader (`0x0051a0c0`), in [`src/game_extra/shader_files.cpp`](../src/game_extra/shader_files.cpp).

**What the code does:** both copy the whole file to a buffer of 16,384 bytes on the stack, without checking its size (`0x00519f95`, `0x00519ff1`, `0x0051a14b` and `0x0051a1a4`). A zero may follow the text, so the file has to be at least one byte smaller than that.

**Effect:** a larger file overwrites the local variables and the return address. This matters for mods that replace shaders.

**Fix in source:** compare the size with the buffer first, and fail to load the shader if it does not fit.

**Fix for a mod or launcher:** keep shader files below 16,000 bytes.

## OB-046: An Old Animation with a Single Packed Rotation Crashes

**Where:** a function at `0x00496e40`, provisionally `AddTimeToSingleKey`, in [`src/game_extra/animation_load.cpp`](../src/game_extra/animation_load.cpp).

**What the code does:** it updates animations of version 200. A track without keys has only one value, and gets a key for it. The function then lowers the counter for that kind of track. Packed rotations have no counter, so the pointer is null (`0x00496ec9`), but it is used all the same (`0x00496fe4`).

**Effect:** the game reads address 0. The game's own code for packing rotations leaves tracks with a single value unpacked (`0x00497d70`), so it would take a file made in another way.

**Fix in source:** lower the counter only if there is one.

**Fix for a mod or launcher:** save such a track with one key, or as version 201.

## OB-047: `DrawText` Mixes Pixel and 640x480 Coordinates

**Where:** `DrawText` at `0x00570870` in [`src/game_extra/debugmenu_lua.cpp`](../src/game_extra/debugmenu_lua.cpp), calling `EFont::Display3dText` at `0x004241c0` in [`src/game_extra/font.cpp`](../src/game_extra/font.cpp).

**What the code does:** `EFont::Display3dText` calls `g_game->GetCamera()->WorldToScreen(pos, false)`. Passing `false` asks for raw pixel coordinates rather than 640x480 screen coordinates. It then passes `at.x` and `at.y` directly to `DisplayText2`, which expects a 640x480 screen.

**Effect:** on resolutions larger than 640x480, text drawn through `DrawText` or `EFont::Display3dText` appears too far right and too low. Confirmed in the game on Windows at 1280x720. Confirmed in the matched code; original executable instructions still need to be cross-checked if exact instruction offsets are wanted.

**Fix in source:** pass `true` as the second argument to `WorldToScreen` in `EFont::Display3dText` so it uses 640x480 coordinates.

**Fix for a mod or launcher:** worked around in `coreydwillis/brain-tumbler#312`.

## OB-048: `WorldCoordsToScreen` Reads `y` Instead of Its Fourth Argument

**Where:** `WorldCoordsToScreen` at `0x0056bcd0` in [`src/game/camera_lua.cpp`](../src/game/camera_lua.cpp).

**What the code does:** the function accepts 3 or 4 arguments (`_lh_checkArgs(L, 3, 4)`), where the optional fourth argument chooses between pixel coordinates and 640x480 screen coordinates. It checks `n >= 2` and reads argument 2 (`Lua_ToNumberStrict(L, 2, true)`), which is the world `y` coordinate, instead of argument 4.

**Effect:** the function returns pixel coordinates when `y` is exactly `0` and 640x480 coordinates otherwise, ignoring whatever the script passed as its fourth argument. Confirmed in the game while fixing OB-047. Confirmed in the matched code; original executable instructions still need to be cross-checked if exact instruction offsets are wanted.

**Fix in source:** check `n >= 4` and read argument 4 (`Lua_ToNumberStrict(L, 4, true) != 0`).

**Fix for a mod or launcher:** worked around in `coreydwillis/brain-tumbler#312`.

## OB-049: `AttachKnapsackToPlayer` Does Not Check for a Missing Mesh

**Where:** `AttachKnapsackToPlayer` at `0x005b13b0` in [`src/game_extra/script_lua.cpp`](../src/game_extra/script_lua.cpp).

**What the code does:** the first half of the function uses `u->m_mesh->FindSkeleton("hatRoot_1")`, `u->GetMesh()->FindJoint("headJEnd_1")`, and `q->AttachToBone(f)` without checking that `u`, `u->m_mesh`, `u->GetMesh()`, or `q` are non-null. Immediately below, the second half checks `u`, `u->GetMesh()`, `i`, and `v` before attaching `PackRootJ_1`.

**Effect:** crashes if the player entity, its mesh, or the `hatRoot_1` skeleton failed to load. Not seen in the game; found from the matched code. Original executable instructions still need to be cross-checked if exact instruction offsets are wanted.

**Fix in source:** guard `u`, `u->m_mesh`, `u->GetMesh()`, `q`, and `f` before attaching `hatRoot_1` and playing the helmet animation.

**Fix for a mod or launcher:** worked around in `coreydwillis/brain-tumbler#331`.

## Adding a Bug

Add an entry when the original instructions show the bug, not only the reconstructed C++. A mistake in the reconstruction is not an original bug.

1. Use the next `OB-` number. Do not reuse or renumber entries.
2. Give the function name, every known address, and the instructions that show the bug.
3. Describe the effect. Say what is confirmed and what is not known.
4. Suggest a fix, and say whether it was tested in the game.
5. Add the bug to the list at the top, and put its ID in a comment at the function in the source.
