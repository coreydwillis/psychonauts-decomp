# Engine baseline and first targets

The [function map](../engine/functions.csv) at `340e67f` records **3,963 of 10,930 entries** (36.26%) and **403,495 of 2,935,679 mapped bytes** (13.74%) matched. The [historical checkpoint](native-reconstruction.md) at `135c50b` recorded 3,396 and 304,109. Comparing addresses and sizes retains every match and adds 567 entries covering 99,386 bytes. Compared with upstream `8674306`, the combined map adds eight matches covering 817 bytes.

## Verification on Windows

A GOG Galaxy installation supplied a 4,150,272-byte PE32 executable matching both [reference hashes](binary-versions.md). Check the installed executable itself. Other game builds and archives need independent checks.

Using Python 3.13.9 and the pinned development dependencies, the index resolved 10,930 entries and 1,134 Lua registrations. All 110 required synthetic tests passed. The original executable passed 44 synthetic CYSP cases and 3,072 Boyd cases using the local action file. Those cases use adapters for notifications and instruction dispatch. The full script archives and gameplay still need separate checks.

The native Windows run compiled all 67 sources with VC++ 2008 Express RTM x86 15.00.21022.08. It reproduced the [inherited totals](fork-development.md) with zero regressions and zero new matches. All 15,697 differential cases across 37 suites passed. The nine optional Rust tests were omitted locally. Keep [#2](https://github.com/coreydwillis/psychonauts-decomp/issues/2) open for a fresh Linux/Wine comparison.

## Reproduce the inventory

Use a full Git checkout and the environment in [the contribution guide](../contribute/README.md). From the repository root, run the following in PowerShell with `REFERENCE` pointing to the installed Windows executable.

```powershell
python -B contribute/tools/engine_backlog.py
python -B tools/native_index.py "$env:REFERENCE"
python -B contribute/tools/engine_backlog.py --index
python -B contribute/tools/run_tooling_tests.py --report build/windows-tests.json
python -B tools/test_cysp_header.py "$env:REFERENCE" --report build/windows-cysp.json
```

Use fresh report filenames. For the full comparison set `VC` to the pinned compiler directory containing `bin/cl.exe` and `include`. Use a separate checkout for each host because the full build replaces generated objects.

```powershell
python -B contribute/tools/native_verify.py full "$env:REFERENCE" "$env:VC" --out build/full-windows
```

The first command produces `build/backlog.csv` from repository metadata. The indexed variant adds distinct unmatched callers, unresolved direct targets and indirect call sites to `build/backlog-indexed.csv`. Both files stay local. The issue column routes work to a queue. The basis column distinguishes documented leads from name heuristics. The index records observed calls within mapped ranges. Indirect dispatch and inaccurate boundaries can hide dependencies.

## Remaining work at the baseline

6,967 entries cover 2,532,184 mapped bytes. Their discovery origins are 5,195 pointer entries, 1,695 gaps and 77 code entries. Each appears once. CI protects matched addresses and sizes against the starting map and the previous branch or pull request base. Review boundary changes explicitly.

| Queue | Entries | Bytes |
| --- | ---: | ---: |
| Unclassified, first pass #22 | 6,691 | 2,272,440 |
| Boundary review #20 | 7 | 135,921 |
| Entities #11 | 55 | 33,707 |
| Rendering #13 | 36 | 25,861 |
| UI #23 | 28 | 19,685 |
| Physics #12 | 26 | 14,516 |
| Audio #14 | 7 | 6,385 |
| Animation #7 | 13 | 5,681 |
| Resources #9 | 18 | 4,862 |
| Scripts #8 | 4 | 4,068 |
| Meshes #10 | 6 | 3,139 |
| Imports and runtime #21 | 61 | 1,965 |
| Dispatcher #6 | 2 | 1,898 |
| Action helpers #5 | 12 | 1,698 |
| Input and saves #15 | 1 | 358 |

## Progress since the baseline

The [action-table batch](native-action-table.md) matches twelve more bodies: 11 of the 12 action helpers in #5 and the step-advance wrapper from #6. The map now records **3,975 of 10,930 entries** (36.37%) and **404,693 of 2,935,679 mapped bytes** (13.79%), with zero regressions. That leaves 6,955 entries and 2,530,986 bytes (5,184 pointer entries, 1,694 gaps and 77 code entries). Only two queues changed:

| Queue | Entries | Bytes | Remaining |
| --- | ---: | ---: | --- |
| Dispatcher #6 | 1 | 1,664 | `0x00441240` single-step dispatcher |
| Action helpers #5 | 1 | 734 | `0x00440c70` main action switch |

The 45 named six-byte imports include 23 MSVCR90 entries. All 45 were verified against the import table, and 16 statically linked VC++ runtime helpers (1,695 bytes) were moved from #22 to #21; see [import thunks and static runtime code](runtime-imports.md). A local scan found no outstanding range consisting entirely of zero, NOP or INT3 bytes. Internal padding and statically linked library code remain possible. The seven ranges of at least 10,000 bytes were each confirmed as a single function body, and `0x006fc000` is the one function that fills `.dfluatx`; see [the seven largest unresolved ranges](large-ranges.md). The same audit found 112,683 bytes of DirectX library code after `0x006d0163` that the map does not cover.

## First batches

1. **#5, done**. `0x00407d70` and `0x00407e80` now match, along with the other table accessors. See [the action-table batch](native-action-table.md).
2. **#5, partly done**. The named switch at `0x00440c00` now matches, with `0x00440c70` mocked in tests. Next, reconstruct `0x00440c70` (734 bytes) itself.
3. **#7**. Trace the one unresolved direct target of `LoadAnim_impl` at `0x005c3520`, namely `0x0043cd20`. Then tackle **#6** at `0x00441240`, starting with opcodes 1 and 3. The dispatcher has 13 unresolved direct targets and one indirect site.
4. **#22**. In parallel with the action work, identify the five highest fan-in unnamed pointer candidates of 32–256 bytes with zero observed calls. At this checkpoint they are `0x004135c0` (160 unmatched callers), `0x004130b0` (123), `0x00418a10` (85), `0x004137f0` (67) and `0x00408d40` (64). Confirm boundaries and ownership before assigning names. Four are now named (vector and matrix math) and the fifth is a scratch-memory scope guard; see [the five busiest leaf candidates](leaf-candidates.md).
5. **#24**. [Batch 1](triage-batch-01.md) and [batch 2](triage-batch-02.md) move 2,906 first-pass entries into subsystem queues through `engine/triage.json`, leaving 3,785 (820,772 bytes) unclassified.
