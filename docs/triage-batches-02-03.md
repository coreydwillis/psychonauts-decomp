# Unclassified Engine Triage — Batches 2 & 3 (#24)

Batches 2 and 3 move **500 additional unclassified entries (215,281 mapped bytes)** out of `#22` into existing subsystem queues in [`engine/triage.json`](../engine/triage.json), bringing cumulative triaged coverage to **750 entries (372,258 mapped bytes)**.

Original denominators remain unchanged: **10,930 total mapped entries / 2,935,679 mapped bytes** (current matched: 3,975 / 404,693; original baseline at `340e67f`: 3,963 / 403,495).

## Evidence Rules

Entries were scored against the local hash-validated `build/native-index/functions.json` and the reference executable (`SHA-1: 21e9b89c80347c8360a8ce4b17ce45e7cd1d4a07`) using three independent signals (`string`, `caller`, `callee`). Any entry whose signals pointed to different subsystems was skipped.

### Batch 2 (250 entries, 183,025 bytes)
- Evidence basis: 2 `callee+caller+string`, 23 `callee+caller`, 19 `callee+string`, 6 `caller+string`, 128 `string`, 72 `caller`.
- Queue movement: Rendering `#13` (66 / 61,149 B), UI `#23` (51 / 25,820 B), Scripts `#8` (38 / 30,455 B), Animation `#7` (28 / 24,235 B), Entities `#11` (19 / 15,580 B), Resources `#9` (16 / 9,635 B), Meshes `#10` (12 / 4,240 B), Audio `#14` (11 / 9,372 B), Physics `#12` (7 / 2,013 B), Input & saves `#15` (2 / 526 B).

### Batch 3 (250 entries, 32,256 bytes)
- Evidence basis: 250 `caller` (2nd-hop single-subsystem caller clusters after Batch 1).
- Queue movement: UI `#23` (58 / 6,771 B), Scripts `#8` (53 / 7,292 B), Rendering `#13` (48 / 5,097 B), Animation `#7` (35 / 5,115 B), Entities `#11` (25 / 3,925 B), Physics `#12` (15 / 1,981 B), Resources `#9` (10 / 1,106 B), Meshes `#10` (3 / 494 B), Audio `#14` (3 / 475 B).

## Handoff for Batch 4+

The same non-conflicting multi-signal pass already identifies **737 additional clean candidates (~574 KB)** (predominantly `callee`-only single-subsystem clusters and 3rd-hop caller clusters) ready for Batches 4–6 once Batches 2–3 land. Unclassified `#22` is now **5,941 entries (1,900,182 bytes)**.
