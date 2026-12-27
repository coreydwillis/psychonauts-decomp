# What the game's code says about the model formats

Notes on how the game reads and uses models, skeletons and animations, taken from the
Windows executable in [binary versions](binary-versions.md). They are meant for people who
write tools for the `.plb` and `.jan` files. What a file holds and what the game keeps in
memory are two different things, and this page says which of the two it means.

## Reading a scene (CYSP)

`EScene::LoadSceneInto` at `0x0047b980` reads the file. It doesn't match yet, so this comes
from the instructions.

- The file starts with the four bytes `CYSP` (compared at `0x0047ba25`).
- The second number is the version. 317 to 319 are accepted, anything else is an error.
- Container flags and a number of dependencies follow. Each dependency is the length of its
  name in four bytes, the name, and two separate flag bytes. The length includes the zero at
  the end when the game writes it. The reader doesn't check that.

`EDomain::LoadSingleMesh` opens the file (`0x0041f1b0`) and calls that reader for a single
mesh (`0x0041f240`). Both match. It expects exactly one mesh in the file. `EMesh::Read`
(`0x00435f40`) and `EModelFrag::Read` (`0x004578e0`) read the mesh itself and don't match yet.

The stream remembers in one byte whether a read came up short, and keeps it. A read without
a destination skips the bytes and never sets it. So a tool that tests a reader should look at
both cases.

## Skeletons

`ESkeleton::Read` at `0x0049a040` matches, in
[`src/game/Skeleton.cpp`](../src/game/Skeleton.cpp). It reads the name, the number of joints
and a two-byte id of the root, makes both arrays and lets `EJoint::Read` (`0x00492010`) fill
them from the root down. That one doesn't match yet.

In memory:

- A joint (`EJoint`) is `0xb0` bytes. It holds its own index, its parent and its next sibling
  as bytes. `0xff` means that there is no next sibling.
- The first child of a joint is always the joint right behind it.
- The name and the bind pose are in a second array with `0x60` bytes per joint (`EModelJoint`).

A model can have several skeletons, each with its own name. `EMesh::FindSkeleton`
(`0x00438be0`) compares that name exactly. `EJoint::FindJoint` (`0x00492c10`) looks for a joint
and ignores upper and lower case. It takes the first match, children before siblings. An export
should keep the original spelling and ids, because the game's search being forgiving doesn't
mean that two names are the same joint.

## Joint ids

`EJoint::GetId` (`0x00492cc0`) calls `ESkeleton::GetJointIDFromAddress` (`0x0049a920`), and
both match. The id is the number of the skeleton in the mesh, shifted by 12 bits, combined with
the position of the joint in its array.

That is the same split as in the files: 4 bits for the skeleton and 12 for the joint. The game
doesn't check either limit. With more than 16 skeletons or 4,096 joints the parts would run
into each other. The code doesn't use the joint's own index byte for this.

## Animations (JAN)

The code that reads animations matches now, in
[`src/game/SkelAnimShared.cpp`](../src/game/SkelAnimShared.cpp) and
[`src/game_extra/animation_load.cpp`](../src/game_extra/animation_load.cpp).

- `ESkelAnimShared::ReadHeader` (`0x004962c0`) accepts version 200, with a header of `0x50`
  bytes, and version 201, with one of 18 bytes. Both sizes include the four bytes at the start
  and the version.
- `ESkelAnimShared::ReadData` (`0x004974c0`) and `ReadData_Joint` (`0x004975e0`) read the
  tracks of each joint.

`tests/animation_load_test.cpp` runs this code on made-up files of both versions.

## Attaching the hat and the backpack

When the player's mesh changes, the game attaches the skeleton `hatRoot_1` to the joint
`headJEnd_1`, and the skeleton `PackRootJ_1` to `spineJC_1` if there is one. Both go through
`ESkeleton::Constrain` (`0x0049a480`). An export in the bind pose alone doesn't show where they end up.

`EKnapsackEntity::InitAnims` at `0x005eb370` looks for `PackRootJ_1` and starts the two
animations of the backpack.
