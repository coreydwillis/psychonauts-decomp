# Unclassified Engine Triage: Batch 5 (.CRT$XCU Dynamic Initializers, #24)

Batch 5 moves **422 unclassified entries (12,858 mapped bytes)** in `0x006ee000..0x006fbfff` out of `#22` into existing queues in [`engine/triage.json`](../engine/triage.json).

Original denominators remain unchanged: **10,930 total mapped entries / 2,935,679 mapped bytes** (current matched: 3,981 / 405,854; original baseline at `340e67f`: 3,963 / 403,495).

## Evidence Rules

Every entry in `batch-05` satisfies all three criteria against the hash-verified reference executable (`SHA-1: 21e9b89c80347c8360a8ce4b17ce45e7cd1d4a07`) and `build/native-index/functions.json`:

1. Located in the compiler-generated dynamic initializer region (`0x006ee000..0x006fbfff`).
2. Referenced as a 4-byte function pointer in `.rdata` (the MSVC `.CRT$XCU` startup initializer table).
3. Has zero `.text` callers.

Entries whose sole non-CRT callee belongs to an already-classified subsystem are routed to that subsystem (`crt_xcu_subsystem`, 32 entries); pure float-constant / `atexit` initializers are routed to `#21` Imports and runtime (`crt_xcu_init`, 390 entries).

## Queue Movement (Batch 5)

| Target Queue | Entries Moved | Basis |
| :--- | ---: | :--- |
| Imports and runtime `#21` | 390 | `crt_xcu_init` |
| Rendering `#13` | 30 | `crt_xcu_subsystem` |
| UI `#23` | 1 | `crt_xcu_subsystem` |
| Input and saves `#15` | 1 | `crt_xcu_subsystem` |
| **Total moved** | **422** | **12,858 bytes** |

Unclassified `#22` drops from **3,490 entries (762,857 bytes)** to **3,068 entries (749,999 bytes)** (cumulative triaged: **3,622 entries**).
