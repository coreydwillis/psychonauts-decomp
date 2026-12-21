# Psychonauts Decomp Documentation

Documentation is organized into four sections: **Fork Status & Baselines**, **Native Reconstruction Milestones**, **Engine & Format Research**, and **Contributor Guides**.

## Fork Status & Baselines

Start here for the current state of the fork, verified matching totals, and supported binaries.

- **[Fork Development Handoff](fork-development.md)**: current combined upstream + fork checkpoint, test counts, and next native targets.
- **[Native Reconstruction](native-reconstruction.md)**: strict build setup, read-only comparison, isolated differential tests, and current limitations.
- **[Engine Backlog](engine-backlog.md)**: baseline audit and prioritized matching backlog.
- **[Platform Roadmap](platform-roadmap.md)**: Steam/GOG builds on every platform, recomp and the native Apple Silicon plan.
- **[Baseline](baseline.md)**: reference executable baseline notes.
- **[Binary Versions](binary-versions.md)**: comparison of known *Psychonauts* PC executable builds.
- **[Upstream Sync](upstream-sync.md)**: notes on syncing and separating fork research from upstream source contributions.

## Native Reconstruction Milestones

Detailed verification logs and differential test summaries for native C++ subsystem work:

- **[Native History](native-history.md)**: chronological summary of native reconstruction work.
- **[Native Campaign (2026-10-23)](native-campaign-20261023.md)**: verified native campaign milestone.
- **[Clean Review](native-clean-review.md)**: clean reproduction of published matching totals and differential cases.
- **[Win32 File Continuation](native-win32-file.md)**: native file lifetime, I/O, and timestamp methods.
- **[File Manager](native-file-manager.md)** & **[File Streaming](native-file-streaming.md)**: native opener and streaming-file readers.
- **[Pack Loading](native-pack-loading.md)**: packfile loading reconstruction.
- **[Resource Stream](native-resource-stream.md)**, **[Resource Context](native-resource-context.md)**, **[Resource Parser](native-resource-parser.md)**, **[Resource List](native-resource-list.md)**, **[List Copy](native-list-copy.md)**, **[Cache Lookup](native-cache-lookup.md)**, and **[Context Name](native-context-name.md)**: resource management and CYSP header/dependency paths.
- **[Mesh Lookup](native-mesh-lookup.md)**, **[Mesh Replacement](native-mesh-replacement.md)**, **[Model Input](native-model-input.md)**, and **[Skeleton Helpers](native-skeleton-helpers.md)**: character mesh, model, and skeleton loading paths.
- **[Script State](native-script-state.md)** & **[Boyd Actions](native-boyd-actions.md)**: script-state matching and bounded action-system research.
- **[Native Diagnostics](native-diagnostics.md)** & **[Near-Match Diagnostics](near-match-diagnostics.md)**: compiler/codegen diagnostics for non-matching functions.
- **Session Logs (2026-10-17):** [Session](native-session-20261017.md), [Continuation](native-continuation-20261017.md), [Buffered Session](native-buffered-session-20261017.md), [File Session](native-file-session-20261017.md), [Package Session](native-package-session-20261017.md).

## Engine & Format Research

Research into the original executable, compiler behavior, Lua bindings, and asset formats:

- **[Original Game Bugs](original-bugs.md)**: bugs in the original code, with addresses and suggested fixes for launchers and mods.
- **[Function Database](function-database.md)**: structure and usage of the function map.
- **[Compiler Research](compiler-research.md)**: MSVC 2008 RTM code-generation notes.
- **[File Lifetime](file-lifetime.md)**: file-object lifecycle observations.
- **[Lua API Map](lua-api-map.md)**: mapping between Lua script bindings and engine C++ functions.
- **[Reference Formats](reference-formats.md)**: mesh, rig, animation, and collision format tools and synthetic tests.
- **[Geometry Research](geometry-research.md)**, **[Model Format Findings](model-format-findings.md)**, **[Model Loading Next](model-loading-next.md)**, and **[Model Export Correctness](model-export-correctness.md)**: 3D asset format documentation and portable GLB export verification.
- **[Asset Survey](asset-survey.md)**: asset portability survey and coverage notes.
- **[Research Leads](research-leads.md)**: bounded compatibility audit and external research leads.
- **[Scheduling Pilot](scheduling-pilot.md)**: workflow scheduling notes.

## Contributor Guides

Contributor setup, claiming rules, verification commands, and publication safety live under `contribute/`:

- **[Contributor Guide](../contribute/README.md)**: Linux/Steam Deck setup, compiler extraction, verification commands, and PR checklist.
- **[Agent Instructions](../contribute/agents.md)**: rules for AI-assisted contributions.
