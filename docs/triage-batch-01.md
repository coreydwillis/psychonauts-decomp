# Unclassified Engine Triage — Batch 1 (#24)

Batch 1 moves **250 unclassified entries (156,977 mapped bytes)** out of the `#22` unclassified queue into existing subsystem queues via [`engine/triage.json`](../engine/triage.json), validated and loaded automatically by `contribute/tools/engine_backlog.py`.

Original denominators remain unchanged: **10,930 total mapped entries / 2,935,679 mapped bytes** (current matched: 3,975 entries / 404,693 bytes; original baseline at `340e67f`: 3,963 entries / 403,495 bytes).

## Methodology

Every entry in `batch-01` was verified against the local hash-validated `build/native-index/functions.json` and the reference executable (`SHA-1: 21e9b89c80347c8360a8ce4b17ce45e7cd1d4a07`) using two independent, non-conflicting signals:

- **`caller+string` (3 entries):** Called exclusively by named functions in a single subsystem AND references `.rdata` strings belonging to that same subsystem.
- **`caller_cluster` (230 entries):** Called exclusively by already-classified named functions belonging to a single subsystem (ignoring CRT/DLL imports `#21`).
- **`string_evidence` (17 entries):** References `.rdata` strings matching a single subsystem with no conflicting subsystem signal.

Any candidate where caller evidence and string evidence pointed to different subsystems was excluded from Batch 1.

## Queue Movement (Batch 1)

| Target Queue | Entries Moved | Bytes Moved |
| :--- | ---: | ---: |
| Entities `#11` | 73 | 26,454 |
| Rendering `#13` | 65 | 27,282 |
| UI `#23` | 36 | 33,998 |
| Physics `#12` | 27 | 7,830 |
| Scripts `#8` | 21 | 24,521 |
| Animation `#7` | 10 | 33,282 |
| Meshes `#10` | 7 | 1,452 |
| Audio `#14` | 7 | 948 |
| Resources `#9` | 4 | 1,210 |
| **Total moved** | **250** | **156,977** |

Unclassified `#22` drops from **6,691 entries (2,272,440 bytes)** to **6,441 entries (2,115,463 bytes)**.
