# Unclassified engine triage, batch 4 (#24)

Progress on [#24](https://github.com/coreydwillis/psychonauts-decomp/issues/24), after
[batch 1](triage-batch-01.md) and [batches 2 and 3](triage-batches-02-03.md).
`tools/triage.py` writes `batch-04` into [`engine/triage.json`](../engine/triage.json):
2,450 entries (1,137,233 bytes), each with its evidence. 3,491 entries (762,949 bytes)
remain unclassified.

```sh
python3 tools/native_index.py /path/to/Psychonauts.exe
python3 tools/triage.py /path/to/Psychonauts.exe          # rewrites batch-04 only
python3 contribute/tools/engine_backlog.py                 # reads the manifest; no executable needed
```

The tool accepts only the pinned reference. It keeps every other batch as it is and lets
those entries vote as known. `engine_backlog.py` applies the manifest after every other
route (names, documented leads, size), so a later name or match always wins.

## Evidence

| Basis | Entries | How |
| --- | ---: | --- |
| `vtable` | 892 | Slot in the vtable of a class the executable's RTTI names (157 classes), when every class sharing the slot maps to the same queue |
| `strings` | 199 | Referenced string literals match a queue's keywords (the manifest records the keyword, not the string) |
| `calls rN` | 980 | At least two, and at least two thirds, of the classified callers and callees share a queue |
| `neighbors rN` | 379 | Both adjacent map rows already share the queue; MSVC keeps an object file's functions together |

The last two repeat for three rounds; `rN` is the round, and later rounds lean on earlier
guesses. Imports, runtime, boundary rows and helpers with more than 50 callers never vote,
so generic math and CRT calls cannot pull an entry into a queue.

Class names map to queues by keyword: menu pages, widgets, sheets and HUD counters to #23,
control handlers and settings to #15, particle classes and distributions to #13, sound
managers to #14, file and stream classes to #9, physics, rigid-body springs, triggers and
swing/rope props to #12, `EMesh`, `EMeshFrag` and blend shapes to #10, affectors to #7, and
`EEntity`, the player and the power entities to #11. Steam callbacks, `GameApp` and
`PCGameApp` are left unassigned.

## How far to trust it

During development the propagation rules were checked by leaving out each entry that the
vtable rule had assigned and predicting it from its neighbours and calls: the neighbour rule
agreed in about 99% of 696 cases and the call rule in about 94% of 194. Against the noisier
name-based routes in `engine_backlog.py`, the neighbour rule agreed about two thirds of the
time. Treat every row as routing for picking work, not as an identification.

## What is left

The 3,491 remaining entries reference no telling strings, are not virtual, and sit in
stretches of the map with no classified neighbours. The Linux build's symbols (#4) are the
most promising way to reach the issue's goal of fewer than 500.

## Queues after batch 4

| Queue | Entries | Bytes |
| --- | ---: | ---: |
| Unclassified, first pass #22 | 3,491 | 762,949 |
| UI #23 | 859 | 407,694 |
| Rendering #13 | 770 | 383,051 |
| Entities #11 | 460 | 273,886 |
| Scripts #8 | 312 | 164,459 |
| Boundary review #20 | 7 | 135,921 |
| Input and saves #15 | 264 | 114,343 |
| Animation #7 | 161 | 108,223 |
| Physics #12 | 221 | 78,010 |
| Resources #9 | 165 | 48,801 |
| Audio #14 | 136 | 35,909 |
| Meshes #10 | 46 | 13,377 |
| Imports and runtime #21 | 61 | 1,965 |
| Dispatcher #6 | 1 | 1,664 |
