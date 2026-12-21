# Unclassified Engine Triage: Batch 6 (1,183 Entries, #24)

Batch 6 moves **1,183 unclassified entries (213,214 mapped bytes)** out of `#22` into existing subsystem queues in [`engine/triage.json`](../engine/triage.json).

Original denominators remain unchanged: **10,930 total mapped entries / 2,935,679 mapped bytes** (current matched: 3,981 / 405,854; original baseline at `340e67f`: 3,963 / 403,495).

## Evidence Rules (2 Non-Conflicting Rounds)

Every entry in `batch-06` was verified against `build/native-index/functions.json` with zero conflicting callee signals (excluding generic helpers with > 50 callers and `NO_VOTE` queues `#5`, `#20`, `#21`, `#22`):

- **`sole_caller` (990 entries: 823 r1, 167 r2):** Private helper with exactly 1 caller in the entire executable, where that sole caller belongs to a classified subsystem and no non-generic callee conflicts.
- **`all_callers` (45 entries: 10 r1, 35 r2):** Every caller in the binary belongs to the same classified subsystem and no non-generic callee conflicts.
- **`pair_neighbors` (148 entries: 94 r1, 54 r2):** Two-entry unclassified gap sandwiched between two entries of the same classified subsystem, with no conflicting caller or callee signals.

## Queue Movement (Batch 6)

| Target Queue | Entries Moved |
| :--- | ---: |
| UI `#23` | 289 |
| Rendering `#13` | 277 |
| Scripts `#8` | 168 |
| Entities `#11` | 120 |
| Input and saves `#15` | 96 |
| Resources `#9` | 65 |
| Physics `#12` | 64 |
| Audio `#14` | 55 |
| Animation `#7` | 31 |
| Meshes `#10` | 17 |
| Dispatcher `#6` | 1 |
| **Total moved** | **1,183 (213,214 B)** |

Unclassified `#22` drops from **3,068 entries (749,999 bytes)** to **1,885 entries (536,785 bytes)** (cumulative triaged: **4,805 entries**, a 71.8% reduction from the original 6,695 unclassified entries).
