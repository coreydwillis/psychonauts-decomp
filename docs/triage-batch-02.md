# Unclassified engine triage, batch 2 (#24)

Progress on [#24](https://github.com/coreydwillis/psychonauts-decomp/issues/24), following
[batch 1](triage-batch-01.md). After batch 1 the first-pass queue (#22) held 6,441 entries.
`tools/triage.py` adds `batch-02` to [`engine/triage.json`](../engine/triage.json) with
2,656 more entries (1,294,691 bytes), each with its evidence. 3,785 entries (820,772 bytes)
remain unclassified.

```sh
python3 tools/native_index.py /path/to/Psychonauts.exe
python3 tools/triage.py /path/to/Psychonauts.exe          # rewrites batch-02 only
python3 contribute/tools/engine_backlog.py                 # reads the manifest; no executable needed
```

The tool accepts only the pinned reference. It keeps every other batch as it is and lets
those entries vote as known. `engine_backlog.py` applies the manifest after every other
route (names, documented leads, size), so a later name or match always wins.

## Evidence

| Basis | Entries | How |
| --- | ---: | --- |
| `vtable` | 919 | Slot in the vtable of a class the executable's RTTI names (157 classes), when every class sharing the slot maps to the same queue |
| `strings` | 294 | Referenced string literals match a queue's keywords (the manifest records the keyword, not the string) |
| `calls rN` | 1,097 | At least two, and at least two thirds, of the classified callers and callees share a queue |
| `neighbors rN` | 346 | Both adjacent map rows already share the queue; MSVC keeps an object file's functions together |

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

The 3,785 remaining entries reference no telling strings, are not virtual, and sit in
stretches of the map with no classified neighbours. The Linux build's symbols (#4) are the
most promising way to reach the issue's goal of fewer than 500.

## Queues after batch 2

| Queue | Entries | Bytes |
| --- | ---: | ---: |
| Unclassified, first pass #22 | 3,785 | 820,772 |
| UI #23 | 850 | 422,026 |
| Rendering #13 | 741 | 399,047 |
| Entities #11 | 470 | 289,623 |
| Input and saves #15 | 302 | 138,577 |
| Boundary review #20 | 7 | 135,921 |
| Physics #12 | 218 | 85,061 |
| Animation #7 | 99 | 82,974 |
| Scripts #8 | 127 | 75,791 |
| Resources #9 | 136 | 38,869 |
| Audio #14 | 129 | 30,616 |
| Meshes #10 | 28 | 7,346 |
| Imports and runtime #21 | 61 | 1,965 |
| Dispatcher #6 | 1 | 1,664 |
| Action helpers #5 | 1 | 734 |
