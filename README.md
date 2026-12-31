# Bloody Code
**Status:** Phase 0 feasibility gates complete — **conditional pass** for Windows 11 x64 as the MVP target; Phase 1, the MVP, is [in progress](docs/phase-1/README.md): the editor works, and what is left is listed there.  
**Working name:** Bloody Code (`bloody-code`, with a drop-in CLI shim named `code`).  
**Baselines recorded on the development machine:** Blood `0.0.26`, VS Code `1.136.2`, Node `26.15.1`, Git `2.50.1`.  
**Gate 0 report:** [docs/phase-0/report.md](docs/phase-0/report.md)

## What this project is

A native IDE whose first-party code is written in **Blood**, starting as a deliberately small single-folder editor and growing, phase by phase, into a **drop-in replacement for VS Code** for everyday development: the same shortcuts, workspace files, command-line workflow, and — eventually — unmodified open-source VS Code extensions.

The plan is MVP-first. We do **not** try to rebuild all of VS Code before shipping something useful.

## The constraint that shapes every decision

Running unmodified VS Code extensions requires a JavaScript runtime: extensions are JavaScript/TypeScript programs that rely on Node.js APIs. Blood cannot execute them natively today, and building a Node-compatible runtime in Blood is not a realistic prerequisite.

The recommended architecture is therefore:

- **All first-party application code is Blood** — UI, editor engine, workbench, file/search index, LSP/DAP clients, terminal host, config, CLI.
- **External programs are collaborators, not implementation languages** — `blood lsp`, language servers, debug adapters, shells, and (where useful) `git` are driven over documented protocols or processes.
- **One planned runtime exception:** a bundled Node.js **extension-host sidecar** that runs unmodified JS/TS extensions and talks to the Blood workbench over a narrow RPC bridge. It is optional at runtime, disabled until the user installs an extension, and isolated in its own process.

This exception needs owner sign-off. Without it, "drop-in" can only mean workspace, shortcut, and CLI compatibility — not extension compatibility. See [ADR 0001](docs/adr/0001-blood-first-with-extension-sidecar.md).

A second honesty constraint: **100% VS Code parity is not achievable or claimable.** Microsoft's Marketplace and several popular extensions (Remote-SSH, Live Share, Copilot) are proprietary or service-bound; VS Code Settings Sync depends on Microsoft's service. "Drop-in" is defined as a measured contract against the open ecosystem in [compatibility.md](docs/compatibility.md), with thresholds that must be met before the label is used.

## Strategy in one paragraph

Build a small, fast, Blood-focused editor first (Phase 1). Make the editor engine itself strong enough for daily use (Phase 2). Match the VS Code workspace and CLI surfaces people depend on (Phase 3). Add declarative extensions such as themes, snippets, and grammars without running code (Phase 4). Only then add the procedural extension host, followed by debugging, source control, and the long compatibility burn-down to 1.0 (Phases 5–7).

## Build, test, run and package

For Windows 11 x64. Linux and macOS build the same way, but without file dialogs, the trash and a package.

1. **Get the tools.** Git, the Visual Studio Build Tools with the C++ desktop workload and a Windows SDK, LLVM (`clang.exe` and `lld-link.exe` on the `PATH`, for example with `winget install LLVM.LLVM`), and Blood `0.0.26`, the version that `workspace.blood` asks for:

   ```powershell
   Invoke-WebRequest -Uri 'https://blood-lang.org/install.ps1' -OutFile install-blood.ps1
   powershell -ExecutionPolicy Bypass -File install-blood.ps1 -Version 0.0.26
   ```

   Open a new terminal, and `blood --version` says `0.0.26`.
2. **Get the code and test it.** The first run also fetches Blood's own packages, and takes some minutes.

   ```powershell
   git clone https://github.com/youssuf-abdulaziz/bloody-code
   cd bloody-code
   blood check
   blood test
   blood lint
   ```

   One test by its name: `blood test apps/ide -k "part of the name"`. Tests that compare pictures of the window keep them in `fixtures/pictures`; when a change of the looks is meant, set `BLESS_PICTURES=1` for one run and look at what `git diff` says.
3. **Run it.**

   ```powershell
   blood build --release apps/ide -o dist\bloody-code.exe
   dist\bloody-code.exe fixtures\mvp-workspace
   ```

   What it can do, its settings and how to measure its speed are in [apps/ide/README.md](apps/ide/README.md).
4. **Package it.** This makes `dist\bloody-code-<version>-windows-x64.zip` and its SHA-256. Unpacked, `Install.cmd` installs it for one user, with "Open with" in the Explorer and an entry in Settings > Apps for removing it.

   ```powershell
   powershell -ExecutionPolicy Bypass -File tools\windows\package.ps1
   ```

Changes go in small pull requests with [Conventional Commits](https://www.conventionalcommits.org) and branches named after them, such as `feat/tab-colors`. [AGENTS.md](AGENTS.md) has the rules for the code, and [docs/phase-1](docs/phase-1/README.md) changes together with it.

## Phase 0 at a glance

Phase 0 ran six feasibility spikes on Windows 11 x64 with Blood `0.0.26`. Full results and caveats are in the [Gate 0 report](docs/phase-0/report.md).

| Spike | Result | Evidence / notes |
|---|---|---|
| S1 Window shell | Pass with caveat | Live native window with the full workbench layout and 5 headless interaction tests; live IME/clipboard/resize and live latency not yet exercised. [screenshot](docs/phase-0/evidence/s1_shell.png) |
| S2 Editor engine | Headless lower-bound pass; live paint not measured | Engine tests (`ide_text` 9, `ide_editor` 6) pass and every benchmark dataset meets its budget in headless `ui.Scene` frames; no GPU present, decorations off, no dropped/reordered-character run, cold-jump outliers. [log](docs/phase-0/evidence/s2_engine_bench.txt) |
| S3 Collaborators | Pass on the dev machine | Real `blood check` process, `walk`, `watch`, `blood lsp --stdio` initialize + diagnostics, and a `pty` ConPTY session. [log](docs/phase-0/evidence/s3_collab.txt) |
| S4 Extension boundary | Recommendation delivered | Trivial real extension ran through a Node sidecar; recommends MIT Code-OSS host on Electron-as-Node for Phase 5, gated by a Phase 4 boot test + license review + ADR. [doc](docs/phase-0/s4-extension-host.md) |
| S5 Build/test/package | Local pass; CI untested | 20 workspace tests pass; portable exe + zip built and launch-checked; CI workflow and license inventory exist; workflow has never run. [doc](docs/phase-0/s5-build-test-package.md) |
| S6 Design + threat model | Delivered | Wireframes, Blood Dark/Light tokens with contrast ratios, interaction/accessibility rules, and a one-page threat model. [design](docs/phase-0/design.md) · [threat model](docs/phase-0/threat-model.md) |

**Current workspace.** First-party code:

| Package | What it does today |
|---|---|
| `pkg/ide_text` | Line-based text buffer with edits, undo/redo and find |
| `pkg/ide_dialogs` | The system's dialogs for files and folders, on Windows only so far |
| `pkg/ide_editor` | Viewport geometry, incremental highlighting, bracket matching, and the document renderer with selection, find, bracket, current-line and diagnostic decorations |
| `pkg/ide_lsp` | Runs a language server and speaks its protocol: problems, hover help, definitions and symbols |
| `pkg/ide_search` | Finding and replacing text, plain or with regular expressions, in short steps |
| `pkg/ide_theme` | Blood Dark/Light tokens and the syntax color for each token kind |
| `pkg/ide_terminal` | Integrated terminal session: shell choice, process lifetime, theme colors |
| `apps/ide` | The app: a file tree, tabs, the editor and the terminal in one window. It opens and saves files, and brings unsaved text back after a crash. [How to run it](apps/ide/README.md) |

The feasibility probes under `spikes/` (`s1_shell`, `s2_editor`, `s3_collab`, `s4_ext_host`, `s5_live`) remain; `s2_editor` is also the CI performance gate. The portable Phase 0 exe/zip in the gitignored `dist/` directory is a spike artifact, not a product build.

**Gate 0 condition:** Windows 11 x64 stays the MVP target only if a real window measures event-to-GPU-present keystroke-to-paint at p95 ≤ 16 ms on a 10k-line Blood file with decorations on, plus zero dropped/reordered characters in a 10-second fast-typing run, and ≤ 33 ms p95 on 100k-line/1M-line files. Those are the first gating tasks of Phase 1; if Windows fails after reasonable `pkg/ui` primitive work, the MVP falls back to Linux x64 first.

## Roadmap at a glance

Timelines assume **4–6 engineers** plus part-time design; they are indicative, not commitments. Add roughly 15–20% integration buffer. A solo or two-person team should expect 2–3× longer.

| Phase | Outcome | Duration | Drop-in level |
|---|---|---|---|
| [0 — Feasibility gates](docs/roadmap.md#phase-0--feasibility-gates) | Achieved conditionally: shell, engine benchmarks (headless), PTY/LSP, packaging path; Windows selected pending live paint validation | 3–4 weeks | — |
| [1 — MVP: Blood editor](docs/mvp.md) | Single-folder native editor a Blood developer can use on small projects | 8–10 weeks | D0 Core |
| [2 — Daily-driver editor](docs/roadmap.md#phase-2--daily-driver-editor) | Multi-cursor, splits, project search, large files, polish, all target OSes | 10–12 weeks | D1 Daily driver |
| [3 — Workspace & CLI compatibility](docs/roadmap.md#phase-3--workspace--cli-compatibility) | VS Code settings/keybindings import, `.vscode` subset, `code` shim, trust, multi-window | 6–8 weeks | D2 Workspace |
| [4 — Declarative extensions](docs/roadmap.md#phase-4--declarative-extensions) | VSIX/Open VSX install; themes, snippets, keybindings, grammars, language configs | 8–10 weeks | D3 Declarative |
| [5 — Procedural extension host](docs/roadmap.md#phase-5--procedural-extension-host) | Node sidecar runs real extensions; core VS Code API slice; webviews | 14–18 weeks | D4 Extensions (alpha) |
| [6 — Ecosystem breadth](docs/roadmap.md#phase-6--ecosystem-breadth) | Debugging, SCM, tasks, tests, notebooks, profiles, API breadth | 12–16 weeks | D4 Extensions (beta) |
| [7 — Drop-in 1.0](docs/roadmap.md#phase-7--drop-in-10) | Hardening, packaging, accessibility, corpus thresholds, release | 10–12 weeks | D5 Drop-in 1.0 |

**Total:** roughly 71–90 engineering weeks, or **16–24 months** with the assumed team. The extension-host phase is the largest uncertainty.

## Documents

| Document | What it answers |
|---|---|
| [docs/phase-1/README.md](docs/phase-1/README.md) | Phase 1: what was built, what is left, and the check against the MVP, the roadmap and the architecture |
| [docs/phase-0/report.md](docs/phase-0/report.md) | Gate 0 decision, S1–S6 results, caveats, Phase 1 entry checklist |
| [docs/phase-0/design.md](docs/phase-0/design.md) | MVP wireframes, Blood Dark/Light tokens, typography, focus and accessibility rules |
| [docs/phase-0/threat-model.md](docs/phase-0/threat-model.md) | Assets, trust boundaries, threats/mitigations by phase, residual risks |
| [docs/phase-0/s4-extension-host.md](docs/phase-0/s4-extension-host.md) | Extension-host recommendation: Code-OSS reuse vs Theia vs shim; Electron-as-Node |
| [docs/phase-0/s5-build-test-package.md](docs/phase-0/s5-build-test-package.md) | Build, tests, portable artifact, CI workflow, gaps |
| [docs/phase-0/dependencies.md](docs/phase-0/dependencies.md) | Toolchain/package/license inventory and open licensing items |
| [docs/roadmap.md](docs/roadmap.md) | Phases, deliverables, exit gates, sequencing, risks, timeline |
| [docs/mvp.md](docs/mvp.md) | Exact Phase 1 scope, UX, shortcuts, acceptance script, performance budgets, non-goals |
| [docs/architecture.md](docs/architecture.md) | Modules, data flow, editor engine, concurrency, storage, extension bridge, security, testing |
| [docs/compatibility.md](docs/compatibility.md) | What "drop-in" means, the compatibility ladder, extension strategy, exclusions, 1.0 scorecard |
| [docs/research.md](docs/research.md) | What was learned from Blood, Code-OSS, Theia, Lapce, Zed, and the LSP/DAP ecosystem |
| [ADR 0001](docs/adr/0001-blood-first-with-extension-sidecar.md) | Blood-first code with a Node extension-host exception |
| [ADR 0002](docs/adr/0002-native-ui-and-editor-engine.md) | Native Blood UI and an in-repo code editor engine, not Electron/Monaco |
| [ADR 0003](docs/adr/0003-measured-drop-in-contract.md) | "Drop-in" is a measured contract, not a slogan |

## Decisions status

1. **Extension runtime exception.** Recommended: a Node-compatible sidecar (ADR 0001, still proposed — owner sign-off not explicitly recorded; planning proceeded on the documented default). S4 recommends reusing the MIT Code-OSS extension host on Electron-as-Node, but the binding choice is deferred to Phase 4 after a boot test, license review, and ADR; Phase 5 cannot begin without it.
2. **MVP platform.** Windows 11 x64 is conditionally selected at Gate 0 (development machine; Blood `ui` on Windows is experimental). The live-paint/input validation can still invoke the fallback: Linux x64 first, then macOS arm64.
3. **MVP scope.** Assumed: a Blood-first editor that also edits generic text and config files. If the MVP must be a general-purpose editor for any language, add roughly 4–6 weeks; no change has been requested.
4. **Repository license.** Not chosen yet. A `LICENSE` and third-party notices file must be added before any public distribution (see [dependencies.md](docs/phase-0/dependencies.md)).

## Next action

Finish [what is left of Phase 1](docs/phase-1/README.md#what-is-left). Three things need the owner: a license, agreement to the three ADRs, and people who use the app for two weeks.
