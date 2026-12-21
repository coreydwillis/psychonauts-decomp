# Unclassified Engine Triage: Batch 7 (1,109 Entries, #24)

Batch 7 moves **1,109 unclassified entries (350,181 mapped bytes)** out of `#22` into existing subsystem queues in [`engine/triage.json`](../engine/triage.json).

Original denominators remain unchanged: **10,930 total mapped entries / 2,935,679 mapped bytes** (current matched: 3,981 / 405,854; original baseline at `340e67f`: 3,963 / 403,495).

## Evidence Rules (RTTI Vtables + 3 Propagation Rounds)

Every entry in `batch-07` was verified against `build/native-index/functions.json` and the executable's RTTI vtable layout (excluding generic helpers with > 50 callers and `NO_VOTE` queues `#5`, `#20`, `#21`, `#22`):

- **`vtable` (41 entries):** Unrouted RTTI vtable slots for `GameApp`, `PCGameApp`, and `CCallback<PCGameApp, UserStats*>` routed to Input and saves / app lifecycle `#15`.
- **`sole_caller` (374 entries: 209 r1, 120 r2, 45 r3):** Private helper with 1 direct caller in the executable, where that caller belongs to a classified subsystem.
- **`neighbors` (235 entries: 161 r1, 50 r2, 24 r3):** Single unclassified entry sandwiched between two immediately adjacent entries of the same classified subsystem.
- **`pair_neighbors` (162 entries: 82 r1, 42 r2, 38 r3):** Two-entry unclassified gap sandwiched between two entries of the same classified subsystem.
- **`sole_callee` (120 entries: 92 r1, 20 r2, 8 r3):** Entry with 1 direct non-generic callee, where that callee belongs to a classified subsystem.
- **`calls` (87 entries: 36 r1, 43 r2, 8 r3):** At least 2 voters and at least 2/3 agreement across classified non-generic callers and callees (same threshold as `tools/triage.py`).
- **`all_callers` (78 entries: 46 r1, 22 r2, 10 r3):** All classified callers (>= 2) unanimously agree on a single subsystem.
- **`all_callees` (12 entries: 10 r1, 2 r3):** All classified non-generic callees (>= 2) unanimously agree on a single subsystem.

## Queue Movement (Batch 7)

| Target Queue | Entries Moved |
| :--- | ---: |
| Input and saves `#15` | 257 |
| Rendering `#13` | 239 |
| UI `#23` | 136 |
| Entities `#11` | 132 |
| Scripts `#8` | 95 |
| Physics `#12` | 84 |
| Resources `#9` | 83 |
| Animation `#7` | 61 |
| Audio `#14` | 16 |
| Meshes `#10` | 6 |
| **Total moved** | **1,109 (350,181 B)** |

Unclassified `#22` drops from **1,885 entries (536,785 bytes)** to **776 entries (186,604 bytes)** (cumulative triaged: **5,914 entries**, an 88.4% reduction from the original 6,695 unclassified entries).
