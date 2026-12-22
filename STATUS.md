# Decompilation progress

This breakdown tracks byte-for-byte matching on the [supported Windows build](docs/binary-versions.md).
The Lua game-script result covers 9,955 chunks from the upstream verification.
Native counts come from [the function map](engine/functions.csv).

| Part | Matched functions | Matched mapped bytes |
| --- | ---: | ---: |
| Lua game scripts (upstream round trip) | 106,607 / 106,607 (100%) | — |
| Native engine | 4,851 / 10,930 (44.38%) | 521,836 / 2,935,679 (17.78%) |
| ↳ Mapped Lua runtime | 510 / 510 (100.00%) | 79,905 / 79,905 (100.00%) |

## Provisional coverage by engine area

Each mapped entry contributes to one row below. The Lua runtime row uses assigned
source files. The other rows use the [roadmap inventory rules](docs/engine-backlog.md),
including provisional assignments based on names. The percentages use only the
entries currently assigned to each area. Future identification can change those
denominators. Mapped bytes exclude unmapped code and represent matching coverage.
Playable milestones are tracked in the [roadmap](https://github.com/coreydwillis/psychonauts-decomp/issues/1).

| Part | Matched functions | Matched mapped bytes |
| --- | ---: | ---: |
| Lua runtime (mapped) | 510 / 510 (100.00%) | 79,905 / 79,905 (100.00%) |
| Action helpers | 12 / 12 (100.00%) | 1,698 / 1,698 (100.00%) |
| Dispatcher | 1 / 3 (33.33%) | 234 / 2,145 (10.91%) |
| Animation | 178 / 436 (40.83%) | 17,356 / 153,349 (11.32%) |
| Scripts | 120 / 639 (18.78%) | 12,977 / 223,862 (5.80%) |
| Resources | 139 / 470 (29.57%) | 15,601 / 100,146 (15.58%) |
| Meshes | 60 / 124 (48.39%) | 7,101 / 28,099 (25.27%) |
| Entities | 800 / 1,464 (54.64%) | 88,407 / 442,084 (20.00%) |
| Physics | 278 / 638 (43.57%) | 25,638 / 143,642 (17.85%) |
| Rendering | 935 / 2,098 (44.57%) | 97,402 / 619,232 (15.73%) |
| Audio | 169 / 345 (48.99%) | 19,057 / 58,226 (32.73%) |
| Input and saves | 93 / 661 (14.07%) | 10,487 / 216,968 (4.83%) |
| UI | 344 / 1,433 (24.01%) | 32,484 / 513,446 (6.33%) |

## Entries awaiting classification or boundary review

| Part | Matched functions | Matched mapped bytes |
| --- | ---: | ---: |
| Boundary review | 0 / 7 (0.00%) | 0 / 135,921 (0.00%) |
| Imports and runtime | 1 / 468 (0.21%) | 48 / 15,680 (0.31%) |
| Unclassified | 1,211 / 1,622 (74.66%) | 113,441 / 201,276 (56.36%) |

Unclassified entries account for 87,835 / 2,413,843 (3.64%) unmatched mapped bytes.

## Refresh

After updating the function map or evidence, run:

```sh
python -B contribute/tools/check_doc_totals.py --update
```

CI checks that the report agrees with the committed metadata.
