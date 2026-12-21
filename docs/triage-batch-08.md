# Unclassified Engine Triage: Batch 8 (293 Entries, Closes #24)

Batch 8 moves **293 unclassified entries (88,342 mapped bytes)** out of `#22` into existing subsystem queues in [`engine/triage.json`](../engine/triage.json), bringing the unclassified queue below the 500-entry target for `#24`.

Original denominators remain unchanged: **10,930 total mapped entries / 2,935,679 mapped bytes** (current matched: 3,981 / 405,854; original baseline at `340e67f`: 3,963 / 403,495).

## Evidence Rules (Strings, Runtime #21, and 3 Propagation Rounds)

Every entry in `batch-08` was verified against `build/native-index/functions.json` and the executable's referenced string table (excluding generic helpers with > 50 callers and `NO_VOTE` queues `#5`, `#20`, `#21`, `#22` from subsystem voting):

- **`single_edge` (74 entries: 59 r1, 11 r2, 4 r3):** Entry with 1 classified non-generic caller or callee and no conflicting immediate `.text` neighbor.
- **`sole_caller` (63 entries: 29 r1, 24 r2, 10 r3):** Private helper with 1 direct caller in the executable, where that caller belongs to a classified subsystem.
- **`gap_neighbors` (43 entries: 32 r1, 8 r2, 3 r3):** Two- to four-entry unclassified gap sandwiched between two entries of the same classified subsystem with zero conflicting caller or callee votes.
- **`calls` (40 entries: 6 r1, 17 r2, 17 r3):** At least 2 voters and at least 2/3 agreement across classified non-generic callers and callees.
- **`sole_callee` (24 entries: 5 r1, 19 r2):** Entry with 1 direct non-generic callee belonging to a classified subsystem.
- **`crt_callers` / `crt_neighbors` (17 entries: 16 callers, 1 neighbor):** Runtime/CRT helpers whose known callers or immediate neighbors all belong to `#21`.
- **`strings` (14 entries):** Direct ASCII string literal matches (`Deleted entity`, `DomainSleep`, `PowerFailed`, `SupportingExit`, `Railslide`, `Blend Geometry`, `.pbx`, `Localization/`, `Performance Info`, `FPS:`, `Paused`, `Not Running`, `fov=`, `Procedural`).
- **`neighbors` (10 entries: 5 r1, 3 r2, 2 r3):** Single unclassified entry sandwiched between two immediately adjacent entries of the same classified subsystem.
- **`all_callers` / `all_callees` (8 entries: 6 callers, 2 callees):** All classified callers or non-generic callees (>= 2) unanimously agree on a single subsystem.

## Queue Movement (Batch 8)

| Target Queue | Entries Moved |
| :--- | ---: |
| Entities `#11` | 82 |
| Rendering `#13` | 53 |
| Resources `#9` | 51 |
| Scripts `#8` | 25 |
| Animation `#7` | 18 |
| Physics `#12` | 18 |
| Runtime/CRT `#21` | 17 |
| UI `#23` | 16 |
| Input and saves `#15` | 11 |
| Meshes `#10` | 1 |
| Audio `#14` | 1 |
| **Total moved** | **293 (88,342 B)** |

Unclassified `#22` drops from **776 entries (186,604 bytes)** to **483 entries (98,262 bytes)** (cumulative triaged across Batches 1 through 8: **6,207 entries**, a 92.8% reduction from the original 6,695 unclassified entries). This satisfies the `< 500` completion target for `#24`.
