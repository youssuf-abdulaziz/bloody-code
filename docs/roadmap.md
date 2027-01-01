# Roadmap

**Status:** Phase 0 complete — **conditional pass** for Windows 11 x64, 2026-12-30 ([report](phase-0/report.md)); [Phase 1](phase-1/README.md) in progress, with work left that needs people, not code; [Phase 2](phase-2/README.md) started 2027-01-01 with its languages; Phases 3–7 proposed, 2026-12-29.  
**Focus since 2027-01-01:** every language that VS Code supports, such as JavaScript, TypeScript, React, Vue and PHP. Blood is the language the app is written in, and one of those it supports.  
**Documents of the phases:** [Phase 0](phase-0/report.md) · [Phase 1](phase-1/README.md) · [Phase 2](phase-2/README.md). Each phase gets its own folder when it starts.  
**Companion docs:** [Phase 0 report](phase-0/report.md) · [MVP spec](mvp.md) · [Architecture](architecture.md) · [Compatibility contract](compatibility.md) · [Research notes](research.md)

## How to read this roadmap

- Phases are sequential by default. Each phase has an **exit gate**; the next phase does not start until the gate is met or the exception is written down.
- Each phase is documented in its own folder, `docs/phase-N`: what was built, what is left, and a check against the MVP (Phase 1), this roadmap and the [architecture](architecture.md). The phase ends only when that check passes; what differs on purpose is written down there.
- Dates are deliberately absent. Durations assume **4–6 engineers** plus part-time design/QA. A smaller team stretches the calendar roughly proportionally.
- Every phase after Phase 1 ships something usable. The MVP is not a throwaway prototype.
- **15–20% of every phase is reserved for Blood toolchain upgrades and upstream fixes.** Blood is pre-alpha and explicitly has no backward compatibility before 1.0. A plan that assumes a frozen compiler will fail.

## Planning assumptions

| Assumption | Value |
|---|---|
| Language baseline | Blood `0.0.26`; APIs are re-checked against the pinned toolchain each phase |
| First-party code | Blood only |
| External collaborators | `blood lsp`, language servers, debug adapters, shells/PTY, system `git` where needed |
| One runtime exception | Bundled Node.js extension-host sidecar (see [ADR 0001](adr/0001-blood-first-with-extension-sidecar.md)); host + runtime chosen in Phase 4 ADR — S4 recommends Code-OSS host on Electron-as-Node ([recommendation](phase-0/s4-extension-host.md)) |
| UI stack | Native Blood `pkg/ui` + `ui.app` + `ui.terminal`; no Electron, no Monaco |
| Extension registry | [Open VSX](https://open-vsx.org) and local VSIX files; Microsoft Marketplace is out of scope |
| Compatibility baseline | VS Code `1.136.x` behavior, as observed on the development machine; re-baselined at each extension milestone |
| First OS | **Windows 11 x64 — conditional Gate 0 pass, 2026-12-30** (the development machine); fallback: Linux x64, then macOS arm64. Live-paint/input validation in Phase 1 can still invoke the fallback ([report §2](phase-0/report.md#2-gate-0-decision)) |
| Team shape | 4–6 engineers: systems/UI (Blood), editor/text, language tooling, platform/release, later extension-host and compatibility engineering |

## Product principles

1. **An editor for all languages.** What the app can do for a language must not depend on which one it is. Features are built on language servers, grammars and tasks that any language can bring, and tried first with the most used ones: JavaScript, TypeScript, React, Vue and PHP. As in VS Code, a few languages are to work fully without installing anything (JavaScript, TypeScript, React, HTML, CSS and JSON), and the others get more from extensions.
2. **Written in Blood, not Blood-only at any cost.** All application code is Blood. Running unmodified JS extensions is the single deliberate exception, isolated in a separate process.
3. **The editor is the product.** File tree and terminal do not compensate for a laggy, fragile text editor. Editor correctness and latency budgets are release gates, not backlog items.
4. **Compatible where users feel it.** Command IDs, default shortcuts, workspace files, settings semantics, and CLI behavior follow VS Code. Internal architecture does not.
5. **Protocols over reimplementation.** Language intelligence comes from LSP, debugging from DAP, editing sessions from PTY, extension contributions from manifests. We implement clients and registries, not every language or debugger.
6. **Never lose user data.** Atomic saves, crash backups, external-change detection, and file-conflict prompts exist from the MVP onward. A data-loss bug blocks release.
7. **Drop-in is measured.** Each level of the compatibility ladder has tests and thresholds. No "drop-in" claim before [1.0 exit criteria](compatibility.md#10-scorecard) are met.
8. **Coexist with VS Code.** Read VS Code configuration for import; never write to VS Code's user directories. "Drop-in" does not mean "uninstall VS Code first."

## Compatibility ladder

The full definition is in [compatibility.md](compatibility.md). The short version:

| Level | Name | Reached in | Meaning |
|---|---|---|---|
| D0 | Core | Phase 1 | Single-folder editing, core shortcuts, Blood language support, terminal, no VS Code config or extensions |
| D1 | Daily driver | Phase 2 | Language servers and colors for the most used languages, multi-cursor, splits, project search, large files, all desktop OSes, auto-update |
| D2 | Workspace & CLI | Phase 3 | VS Code keys/settings/snippets import, `.vscode` subset, multi-root, `code` shim, workspace trust, multi-window |
| D3 | Declarative extensions | Phase 4 | VSIX/Open VSX install; themes, snippets, keybindings, grammars, language configs load without executing extension code |
| D4 | Procedural extensions | Phases 5–6 | Node sidecar runs real extensions; API + webview + debug/SCM/test breadth |
| D5 | Drop-in 1.0 | Phase 7 | Corpus thresholds, API conformance, OS integration, accessibility, and release gates all pass |

---

## Phase 0 — Feasibility gates

**Status:** complete, **conditional pass** for Windows 11 x64 (2026-12-30). Full results, evidence, caveats, and the Phase 1 entry checklist: [Phase 0 report](phase-0/report.md).  
**Duration:** 3–4 weeks. **Goal:** Buy down the three risks that can invalidate the entire plan — the native editor, the Blood platform on the target OS, and the extension-host boundary — before building features.

### Results (2026-12-30)

| # | Spike | Result | Evidence |
|---|---|---|---|
| S1 | Window shell | Pass with caveat: live native window with full workbench layout; 5 headless interaction tests; live IME/clipboard/resize and live latency not exercised | [report](phase-0/report.md#s1--window-shell) · [screenshot](phase-0/evidence/s1_shell.png) |
| S2 | Editor engine | Headless lower-bound pass; no GPU present, decorations off, no dropped/reordered-character run, cold-jump outliers | [report](phase-0/report.md#s2--editor-engine-benchmark-headless-lower-bounds) · [log](phase-0/evidence/s2_engine_bench.txt) |
| S3 | Collaborator processes | Pass on the development machine: process, `walk`, `watch`, `blood lsp --stdio` initialize + diagnostics, `pty` ConPTY session | [report](phase-0/report.md#s3--collaborator-processes) · [log](phase-0/evidence/s3_collab.txt) |
| S4 | Extension boundary | Recommendation delivered: Code-OSS host on Electron-as-Node, gated by Phase 4 boot test + license review + ADR | [recommendation](phase-0/s4-extension-host.md) · [log](phase-0/evidence/s4_ext_host.txt) |
| S5 | Build, test, package | Local pass: 20 tests, portable exe + zip, CI workflow written but untested, license inventory started | [summary](phase-0/s5-build-test-package.md) · [dependencies](phase-0/dependencies.md) |
| S6 | Design and threat model | Wireframes, Blood Dark/Light tokens with contrast ratios, interaction/accessibility rules, one-page threat model | [design](phase-0/design.md) · [threat model](phase-0/threat-model.md) |

### Spikes

| # | Spike | What "pass" looks like |
|---|---|---|
| S1 | **Window shell on the target OS** | A Blood `ui` app opens a resizable native window with a mock activity bar, sidebar, tab strip, editor area, panel, and status bar. Mouse, keyboard, IME in a text field, clipboard, and window resize work. A second build compiles (not necessarily runs) on the other two OSes. |
| S2 | **Editor engine** | Open 10k-line, 100k-line, and 10 MB text files. Render a viewport with line numbers, selection, and syntax-colored tokens for Blood. Type at sustained speed, undo/redo, find. Measure keystroke-to-paint and open time. Compare `ui.editor` against a custom Blood editor layer. |
| S3 | **Collaborator processes** | Start `blood lsp`, initialize it, receive diagnostics, and serve hover and go-to-definition on a sample Blood project. Open a real PowerShell/bash session in `ui.terminal` + `pty`, resize it, run a command, kill it. Watch a directory with `pkg/watch`, list it with `pkg/walk`, and spawn a capture-only `blood check` process. |
| S4 | **Extension boundary** | One engineer, time-boxed: run a trivial real VS Code extension in a Node sidecar, register a command, and invoke it through a mock Blood command registry. Deliver a 3–5 page recommendation comparing upstream Code-OSS extension-host reuse, Theia plugin-host integration, and a compatibility shim. No production bridge code. |
| S5 | **Build, test, package** | Monorepo skeleton with pinned Blood toolchain, lockfile, CI for the target OS plus compile checks for the others, `blood test` green, headless UI test example, benchmark harness, and an installable artifact. Dependency and license inventory started. |
| S6 | **Design and threat model** | Wireframes of the MVP workbench; default theme/tokens; one-page threat model covering workspaces, terminals, extensions, webviews, and updates. |

### Gate 0 decision rules

The editor spike must hit these on the reference machine (4-core, 16 GB RAM, SSD) for a 10k-line Blood file:

- keystroke-to-paint **p95 ≤ 16 ms** and no dropped/reordered characters during a 10-second fast-typing run;
- 10 MB file opens and shows a usable viewport in **≤ 800 ms**;
- 100k-line file remains navigable with **p95 ≤ 33 ms** keystroke latency.

The platform spike must produce a working shell and PTY on at least one OS. If **Windows** fails S1 or S2, the MVP ships on **Linux x64** (primary fallback) or **macOS arm64**, and Windows remains a Phase 2 deliverable. If no OS passes S2, Phase 1 is paused: either the editor layer is rewritten in Blood or missing primitives are added to `pkg/ui` upstream first.

S4 has no hard pass/fail, but Phase 5 cannot begin without a written host-strategy decision and license review.

### Gate 0 outcome (2026-12-30)

**Conditional pass — Windows 11 x64 remains the MVP target subject to live validation in Phase 1.** The platform spike produced a working native shell and PTY on Windows. Headless editor lower bounds pass the numeric budgets (10k type p95 0.59 ms; 100k type p95 0.54 ms; 10 MB open 243.41 ms; 1 MB find first 2.96 ms), **but** GPU-presented keystroke-to-paint ≤ 16 ms with decorations on and a zero-dropped/reordered-character fast-typing run have not yet been measured. Those live measurements, plus a decoration benchmark and live IME/clipboard/resize smoke, are **gating tasks of Phase 1** and must pass before feature-complete or dogfood; if Windows live p95 exceeds 16 ms after reasonable `pkg/ui` primitive work, the fallback above applies (Linux x64 first, then macOS arm64). See [report §2](phase-0/report.md#2-gate-0-decision) and the [Phase 1 entry checklist](phase-0/report.md#6-phase-1-entry-checklist).

**Explicitly not in Phase 0:** product features, settings import, extension install UI, polishing the spikes.

---

## Phase 1 — MVP: the editor, with Blood as its first language

**Status:** in progress. What is done and what is left: [docs/phase-1](phase-1/README.md).  
**Duration:** 8–10 weeks after Gate 0. **Outcome:** a native single-folder editor a developer can use for small-to-medium projects without VS Code. Full specification: [mvp.md](mvp.md). Entry criteria and open setup items: [Phase 1 entry checklist](phase-0/report.md#6-phase-1-entry-checklist).

**Gate 0 carry-over (gating tasks):** live event-to-GPU-present keystroke-to-paint with decorations on (10k-line p95 ≤ 16 ms, p99 ≤ 33 ms; 100k-line/1M-line p95 ≤ 33 ms), a zero-dropped/reordered-character 10-second fast-typing run, the decoration benchmark, and live IME/clipboard/resize smoke on the Windows window. If the live Windows budget fails, switch the first OS to Linux x64 per Gate 0.

### Scope

- **Workbench:** one window, activity bar (Explorer, Run, Settings), Explorer sidebar, single editor group with tabs, bottom panel (Problems, Output, Terminal), status bar, command palette, quick open, notifications, built-in dark/light theme following the OS.
- **Files:** open folder, file tree with lazy expansion and ignore rules, create file/folder, rename, delete to trash, reveal in OS, open via CLI argument and OS "Open with," recent workspaces.
- **Editing:** open/save/save as/save all, dirty state, atomic save, external-change conflict prompt, undo/redo, selection, tab/indent, auto-indent, bracket auto-closing/matching, toggle comment, find/replace in file, go to line, word-based completion, drag text, line endings (LF/CRLF), UTF-8 with BOM detection.
- **Blood language:** syntax highlighting from `pkg/syntax`, bracket/comment config, baseline snippets, live diagnostics + hover + go-to-definition + document symbols + folding from `blood lsp`, Problems panel, and **Blood: Check / Test / Run** commands that stream output and jump to diagnostics. Completion is word-based at MVP because `blood lsp` does not yet provide semantic completion.
- **Terminal:** bottom-panel PTY terminal using `ui.terminal`, cwd at workspace root, new/kill, resize, copy/paste, scrollback.
- **Persistence:** restore window size, open tabs, active file, cursors, and panel sizes. Autosave recovery backups for dirty editors so a crash or kill does not lose more than 2 seconds of typing.
- **Settings:** small built-in Settings page (font family/size, tab size, insert spaces, theme, autosave, terminal shell) persisted as JSON; opening the raw settings file is supported; workspace `.vscode/settings.json` is **read** for the same keys.
- **Packaging:** installable artifact on the Gate 0 OS, dev/CI builds, opt-in diagnostics logging.

### Exit gate

- [ ] Live Gate 0 carry-over measurements pass on the first OS (or the OS decision has switched per Gate 0): decorations-on keystroke-to-paint p95 ≤ 16 ms / p99 ≤ 33 ms at 10k lines, p95 ≤ 33 ms at 100k lines and 1M lines, zero dropped/reordered characters in a 10-second fast-typing run, and live IME/clipboard/resize.
- [ ] Every item in the [MVP acceptance script](mvp.md#acceptance-script) passes on a clean machine.
- [ ] [MVP performance budgets](mvp.md#performance-budgets) pass in CI benchmarks.
- [ ] Zero open data-loss bugs. Crash-recovery drill passes 20/20 forced-kill runs.
- [ ] 10 dogfooders use it as their primary editor for two weeks, for work in any language; ≥7 say they would continue and every P0 blocker is fixed.
- [ ] A new contributor can build, test, and package from a clean checkout using the README alone.
- [ ] Release as `0.1.0` (alpha, "MVP").

**Not in Phase 1:** extensions, debug UI, Git UI, split editors, multi-cursor, project-wide search, multi-root workspaces, custom themes, settings sync, remote development, AI features.

---

## Phase 2 — Languages and daily-driver editor

**Status:** started 2027-01-01. What works and what comes next: [docs/phase-2](phase-2/README.md).  
**Duration:** 16–20 weeks, 6–8 of them for the languages. **Outcome:** the editor understands the languages people use, and becomes a credible daily driver for general code.

### First part: languages

Comes before the rest of the phase, and goes out in releases as soon as each step is done.

- **Colors:** PHP, Vue, HTML, CSS, Markdown, Go, Java, C# and Ruby, beside those that `pkg/syntax` knows (JavaScript, TypeScript, JSX, Python, Rust, C, C++, Kotlin, Swift, SQL, shell, JSON, YAML, TOML).
- **Language servers:** one for each language and project folder, side by side. A list of known servers, starting with `typescript-language-server`, one for PHP, Vue's and Python's; settings for any other. A missing server is named once, with how to get it. The app asks once for each folder before a server starts that can run code of the project. What a server can't do is hidden.
- **From the servers:** errors, help, definition, references, outline, completion with imports, help for parameters, rename, formatting, quick fixes.
- **Tasks:** scripts of `package.json` and `composer.json` can be run from the app, as `blood` commands can.
- **Nothing to install for the basics:** errors, help and completion for JavaScript, TypeScript, React, HTML, CSS and JSON work after installing the app, with at most one question, as they do in VS Code. Most of their servers are JavaScript programs, and the one Node.js of this plan comes with the extension host in Phase 5, so how they run before that is an open decision of this phase. All other languages get theirs from extensions once those run (Phases 5 and 6), and from a language server on the computer until then.
- **Language settings:** comments, brackets, indentation and words for each language from one registry, and `[language]` sections in the settings.
- **TextMate grammars:** the engine planned for Phase 4 comes here, so that the grammars of VS Code can color many more languages. Each one that the app brings along gets a license check.

### Second part: daily driver

- **Editor depth:** multi-cursor (Alt+click, add-next-occurrence, select-all-occurrences), move/duplicate line, word wrap, whitespace rendering, indent guides, code folding, bracket-pair guides, selection expand/shrink, auto-closing and on-enter rules from language configuration, snippet engine (tabstops, placeholders, choices, variables; transformations later).
- **Layout:** split editor groups, drag-and-drop tabs, pinned and preview tabs, reopen closed editor, zen mode, panel maximize, full-screen, custom title bar layout.
- **Project search:** search and replace across files with include/exclude globs, regex, case/whole-word toggles, `.gitignore` and `search.exclude` respect, results tree, replace preview, history. Use the Blood search engine with a background index; first results must stream before indexing completes.
- **Large-repo behavior:** indexed quick open and search scale to 100k+ files; browsing stays responsive while indexing.
- **Encoding and files:** UTF-16 LE/BE and common single-byte encodings via an explicit "Reopen with Encoding / Save with Encoding" path; auto-save modes; hot-exit backup for all dirty editors; read-only files; binary-file guard; large-file mode.
- **Keybindings:** user `keybindings.json` (VS Code syntax subset: command, key, when, platform fields, chords, removal with `-`), keybinding editor UI, conflict warnings, and the default VS Code keymap on all OSes.
- **Settings:** full Settings editor for supported settings, JSON schema validation for our keys, `.editorconfig` core properties, workspace-level writes that preserve JSONC comments.
- **Themes and accessibility:** built-in dark, light, and high-contrast themes; custom workbench color theme JSON (no TextMate token colors yet); full keyboard navigation; screen-reader labels on core controls; zoom and reduced-motion support.
- **Platform:** ship signed/notarized builds on Windows x64, macOS arm64, and Linux x64; auto-update with staged rollout and rollback; single-instance behavior; basic crash reporting (opt-in).
- **Tests and tasks:** a test explorer (list/run/re-run, pass/fail tree, jump to failure) and a task runner with output channels, for any language that has a reader for its tools. `blood test` and `blood lint` are the first.
- **Git (read-only v1):** branch and dirty indicators in the status bar, file decorations in Explorer, and "Open Changes" in a simple side-by-side diff viewer. No staging or commits yet.

### Exit gate

- [ ] Performance budgets hold at 100 MB file size / 1M lines for navigation and at 100k files for quick open and search.
- [ ] Default shortcuts for the top 50 commands match VS Code on all three OSes.
- [ ] In a real project of each, JavaScript, TypeScript, React, Vue and PHP have colors, errors, help, definition and completion from their language servers, with a recorded acceptance script for each.
- [ ] On a computer without Node.js or language servers, JavaScript, TypeScript, HTML, CSS and JSON have errors, help and completion after at most one question.
- [ ] Two-week dogfood on repositories in at least four languages other than Blood, with no P0 editor bugs.
- [ ] All three platform artifacts install, update, and uninstall cleanly; no data-loss bugs.
- [ ] Release as `0.2.0` (public preview), reaching **D1 Daily driver**.

---

## Phase 3 — Workspace & CLI compatibility

**Duration:** 6–8 weeks. **Outcome:** a VS Code user can point Blood IDE at an existing project, keep their shortcuts and CLI habits, and work without modifying the project.

### Scope

- **VS Code configuration semantics:** JSONC parser with error recovery and comment-preserving edits; settings precedence (default < user < workspace < folder < language-specific); `files.exclude`, `files.associations`, `search.exclude`, `editor.*` core options, `terminal.integrated.*` core options, `workbench.colorTheme`, trusted-workspace keys. Unsupported keys are preserved and reported, never dropped.
- **Workspace formats:** `.vscode/settings.json`, `.code-snippets`, `.vscode/extensions.json` (recommendations and unwanted recommendations), `.vscode/tasks.json` basic tasks with problem matchers, and multi-root `.code-workspace` files.
- **Import wizard:** read-only scan of installed VS Code Stable/Insiders profiles; preview and copy settings, keybindings, snippets, themes/extensions list, and recent workspaces; never write to VS Code directories; re-import is idempotent and diffable.
- **CLI:** `blood-ide` binary plus optional `code` shim on PATH. Compatibility suite covers `--wait`, `--reuse-window`, `--new-window`, `-g/--goto file:line[:col]`, `--diff`, `--add`, `--remove`, `--folder-uri`, `--file-uri`, `--version`, `--help`, and single-instance IPC. Extension management flags arrive with Phases 4–5.
- **OS integration:** file associations for `.blood` and common text files, "Open with Blood IDE," recent documents/jump list, taskbar/dock progress, macOS open-file events, Linux desktop entries, and a `blood-ide://` URI handler. Do not hijack the `vscode://` scheme while VS Code is installed.
- **Workspace trust:** Restricted vs Trusted mode. In Restricted mode, tasks, workspace-defined executables, and (later) extensions are disabled or limited; trust is per-folder and stored locally; prompts explain exactly what becomes allowed.
- **Process model:** one process per window with a lightweight launcher/broker for single-instance routing; shared recent-workspaces store; clean shutdown of child processes.
- **SCM v1:** Git via the `git` CLI: stage/unstage/discard, commit, branch switch, diff editor with syntax coloring, merge-conflict markers and "Accept Current/Incoming/Both." Use `pkg/git` where read-only object access is sufficient.

### Exit gate

- [ ] The workspace compatibility fixture suite passes: for every supported setting and file, behavior matches a recorded VS Code `1.136.x` reference run.
- [ ] A user can import a real VS Code profile, open the same project, and use their existing shortcuts for the supported command set.
- [ ] `code --wait` works as `GIT_EDITOR`/`core.editor`, and the CLI compatibility suite passes on all three OSes.
- [ ] Workspace trust tests show zero automatic task/terminal execution in Restricted mode.
- [ ] Release as `0.3.0`, reaching **D2 Workspace & CLI**.

---

## Phase 4 — Declarative extensions

**Duration:** 8–10 weeks. **Outcome:** extension packages install from VSIX or Open VSX and their non-code contributions work. Extensions that need JavaScript are clearly marked as not yet runnable.

### Scope

- **Extension management:** VSIX (zip) reader with strict validation, manifest parser, install/uninstall/enable/disable, per-extension storage, install from file, search and download from Open VSX, update checks, extension recommendations from `.vscode/extensions.json` (prompt only, never silent install), extension details page with contribution list and blockers.
- **Registry transport:** Open VSX access must not depend on Blood's unaudited `std.crypto`/TLS. Use OS-native TLS/HTTP through a small Blood FFI package (WinHTTP, NSURLSession, system libcurl) until upstream TLS is audited; verify registry checksums; record provenance.
- **Contribution registries:** `languages`, `grammars`, `themes` (color themes), `iconThemes`, `productIconThemes`, `snippets`, `keybindings`, `configurationDefaults`, `problemMatchers`, `problemPatterns`, `jsonValidation`, `localizations` (data only for now).
- **TextMate compatibility:** extend the engine from Phase 2 (scope stack, `begin`/`end`, captures, injections, embedded languages) to grammars from extensions, plus theme resolution (`tokenColors`, `semanticTokenColors`, color theme `colors`). The corpus coverage spike runs in Phase 2; if full Oniguruma-compatible regex is the blocker, ship a documented subset and track it explicitly rather than silently mis-coloring.
- **Extension host strategy decision:** complete S4 into a funded design: chosen host approach (Code-OSS reuse, Theia plugin host, or shim), license review, security model, and Phase 5 API slices. Evaluate the host runtime for native-module ABI compatibility (stock Node versus Electron launched as Node) and record both choices in an ADR. **This decision is a hard gate for Phase 5.**
- **Native webview embedding spike:** build a throwaway `pkg/ui` child-surface proof that embeds WebView2 on Windows, WKWebView on macOS, and WebKitGTK on Linux in a reserved rectangle — tracking size, clipping, z-order, focus, input routing, and CSP — and report gaps per OS. Its result finalizes the `ide_webview` design; webview-dependent corpus targets in Phase 5 are committed only on OSes where this passes. Budget one engineer for this spike from the start of the phase.
- **Built-in language support:** move all built-in languages onto the same grammar/theme registry so built-ins and extensions use one pipeline. `pkg/tree-sitter` for structural features can follow once the alpha runtime and missing Blood scanner are ready; `pkg/syntax` remains the fast fallback.

### Exit gate

- [ ] Top 50 theme extensions by Open VSX installs: ≥90% render a representative file without missing-color errors in the compatibility harness.
- [ ] Top 30 grammar-only / declarative language extensions: ≥85% load and color their sample files correctly under the supported TextMate subset.
- [ ] A VSIX with only declarative contributions installs, activates its contributions, disables, and uninstalls cleanly; one with a `main` entry shows an explicit "requires extension runtime (Phase 5)" state and still applies its declarative parts.
- [ ] Open VSX install/update works on all three OSes with checksum verification; no use of unaudited Blood TLS.
- [ ] Written, approved extension-host design, runtime ABI choice, license review, and API slice list for Phase 5 (ADR recorded).
- [ ] Native webview embedding spike has a measured result on each 1.0 OS; each OS is marked supported or explicitly deferred, and the `ide_webview` design is finalized from the results.
- [ ] Release as `0.4.0`, reaching **D3 Declarative**.

---

## Phase 5 — Procedural extension host

**Duration:** 14–18 weeks. **Outcome:** unmodified open-source VS Code extensions run for real in a Node.js sidecar and work through the Blood workbench — the largest and riskiest phase.

### Scope

- **Sidecar host:** bundled Node.js runtime + extension host chosen in Phase 4; activation events, extension dependency graph, workspace-trust gating, per-extension storage, output/log channels, crash restart and quarantine of repeatedly failing extensions.
- **Workbench bridge:** typed RPC between Blood and the host covering commands, documents, editors, configuration, diagnostics, progress, status bar, quick pick/input box, messages, output channels, terminals, file system, and workspace edits. All mutations go through the Blood command/edit model; the sidecar never touches UI state directly.
- **API slice 1 (commands and window):** `commands`, `window` (messages, quick pick, input box, status bar, output, terminals), `env`, `extensions`, `Uri`, `Range`, `Position`, `Selection`, `EventEmitter`, `Disposable`, `CancellationToken`, configuration read/write, `workspace.fs`, `workspace.findFiles`, `workspace.applyEdit`.
- **API slice 2 (language features):** `languages` diagnostics, completion, hover, definition, references, document/workspace symbols, rename, formatting, code actions, semantic tokens, folding, inlay hints — with performance safeguards for providers running in another process.
- **API slice 3 (UI contributions):** TreeView, WebviewPanel and WebviewView, status bar entries, decorations, menus and `when` clauses, context keys, keybinding contributions.
- **Webviews:** new Blood package (`pkg/ui.webview` / `ide_webview`) implementing the embedding proven in the Phase 4 spike — WebView2 on Windows, WKWebView on macOS, WebKitGTK on Linux, as supported per the spike results — with CSP, sandboxing, no Node integration, message validation, local-resource roots, theming, and port mapping. Needed for Markdown preview and many popular extensions; webview-dependent exit-gate targets apply only on OSes where the spike passed.
- **Compatibility harness:** pinned corpus tiers (`T0`: single-command smoke; `T1`: declarative + basic API; `T2`: language/UI extension; `T3`: debug/SCM/custom UI), automated activation and log capture, per-extension scorecards, and an adapted `vscode-api-tests` runner.
- **First corpus target:** 25 open-source extensions from Open VSX across languages, linting, formatting, themes, Git, containers, and Markdown. Do not include marketplace-only or proprietary extensions.

### Exit gate (alpha)

- [ ] ≥80% of corpus tier T0+T1 (25 extensions, activation + primary command) pass; zero workbench crashes caused by extension errors.
- [ ] At least three real language extensions provide working completion, hover, diagnostics, and formatting through the bridge.
- [ ] A webview-based Markdown preview extension works with scripts enabled under CSP and cannot access Node or arbitrary files.
- [ ] Extension crash/restart and workspace-trust tests pass; killing the sidecar never loses editor state.
- [ ] API coverage report and published "not yet supported" list accompany the release.
- [ ] Release as `0.5.0` ("Extensions preview"), **D4 alpha**. Not yet a drop-in claim.

---

## Phase 6 — Ecosystem breadth

**Duration:** 12–16 weeks. **Outcome:** the extension and workbench features people expect from a full IDE are present, and the top extension corpus mostly works.

### Scope

- **Debugging:** DAP client; launch/attach; breakpoints (conditional, hit count, logpoints, function, exception), call stack, scopes, variables, watch, debug console, step controls, multi-session basics; `.vscode/launch.json` configurations and compounds subset; debug configuration providers from extensions; Blood debugging when/if a DAP adapter exists (the plan does not assume one).
- **SCM breadth:** SCM provider API, source control view, quick diff, gutter change decorations, commit input with validation, multiple repositories, incoming/outgoing, history view subset, Git extension compatibility; keep built-in Git functional without extensions.
- **Tasks and testing:** task providers, full problem matchers, `tasks.json` variables and dependsOn; Test Explorer API; test decorations and run profiles.
- **Editor features:** inlay hints, code lens, linked editing, document links, color decorators, sticky scroll, breadcrumbs, outline view, peek definition/references (inline peek), call hierarchy, semantic highlighting from providers, minimap.
- **Extension UI breadth:** custom editors, notebook API + notebook renderers, comments, timeline, inline completions, authentication providers with OS credential storage, secret storage, progress and notifications, settings schema contribution.
- **Profiles:** local profiles with independent settings/keybindings/snippets/extensions; import/export; default profile migration from VS Code.
- **Localization:** UI string externalization and extension `package.nls.json` support; ship English first, add locales after string freeze.
- **Compatibility cadence:** nightly corpus runs on all OSes; monthly VS Code API baseline review; a public compatibility scorecard.

### Exit gate (beta)

- [ ] Top 50 Open VSX extensions by installs across relevant categories: ≥90% install and activate; ≥75% pass their primary workflow smoke test.
- [ ] Adapted `vscode-api-tests` pass for the published supported API surface; every gap has an owner and a milestone.
- [ ] Debugging works end-to-end with at least three open-source debug adapters (for example a JS/TS debugger, a native debugger via DAP, and a language-specific adapter).
- [ ] A notebook extension and at least two webview-based extensions work in the corpus.
- [ ] Profiles import/export and OS credential storage pass security review.
- [ ] Release as `0.7.0` ("Beta"), **D4 beta**.

---

## Phase 7 — Drop-in 1.0

**Duration:** 10–12 weeks. **Outcome:** meet the [1.0 scorecard](compatibility.md#10-scorecard) and release a product that can honestly be called a drop-in replacement.

### Scope

- **Compatibility burn-down:** corpus thresholds, API gaps, issue triage with extension authors, a published supported/unsupported list, per-extension scorecards.
- **Migration:** polished first-run import from VS Code; "try it on this project" flow; easy coexistence; no writes to VS Code state.
- **Reliability and security:** crash recovery audit, fuzz/soak tests, extension sandbox and webview security review, threat-model sign-off, dependency/license audit, signed release artifacts and reproducible-build checks where feasible.
- **Accessibility:** keyboard-only audit of every workbench flow, screen-reader pass on Windows (UIA), macOS (AX), and Linux (AT-SPI where available), high-contrast theme validation, focus-order audit.
- **Performance:** re-run all budgets on minimum-spec hardware; publish methodology; fix regressions.
- **Release engineering:** stable/beta channels, staged auto-update and rollback, crash reporting, support bundle, docs and migration guide, LTS branch and backport policy.
- **Branding and claims:** no Microsoft/VS Code trademarks or icons; clear "compatible with VS Code extensions" language backed by the scorecard.

### Exit gate

- [ ] [Drop-in 1.0 scorecard](compatibility.md#10-scorecard) passes in full for two consecutive releases.
- [ ] Zero known data-loss or security-critical issues; all security reviews signed off.
- [ ] All three desktop OSes pass the core workflow checklist and accessibility audit.
- [ ] Release as `1.0.0`, reaching **D5 Drop-in 1.0**.

**After 1.0 (not part of the 1.0 claim):** remote development, settings sync, collaboration, and proprietary-service integrations. Each is its own project with its own roadmap.

---

## Sequencing and parallelization

```
Phase 0 ──▶ Phase 1 (MVP) ──▶ Phase 2 ──▶ Phase 3 ──▶ Phase 4 ──▶ Phase 5 ──▶ Phase 6 ──▶ Phase 7
                                                         │            ▲
                                                         └─ host ─────┘
                                                            strategy
                                                            decision

Compatibility corpus + fixtures: starts at 20% in Phase 2, full-time from Phase 4
```

- **Phases 0–2 are mostly serial** and use the whole team. Splitting the editor engine across too many people early causes churn.
- **One engineer starts the extension-host deep dive in Phase 4** while the rest finish declarative extensions. Its output is the Phase 5 design and, ideally, a walking skeleton of the bridge. A second engineer owns the native webview embedding spike from the start of Phase 4 so both Phase 5 prerequisites land inside the phase.
- **From Phase 5, run two tracks:** extension runtime/API (majority) and workbench features that extensions need (webviews, editors, debug/SCM surfaces). They meet at the corpus harness.
- **Every phase ends with a release and a retro.** Gate exceptions must be written into the next phase's plan with an owner and a date.

## Risk register

| Risk | Likelihood | Impact | Mitigation | Checked at |
|---|---|---|---|---|
| Blood is pre-alpha; compiler/API churn breaks builds | High | High | Pin toolchain; 15–20% upgrade budget; wrap `pkg/ui`, `pkg/syntax`, and FFI behind app-owned interfaces; contribute fixes upstream | Every phase gate |
| Native editor cannot reach VS Code-grade feel | Medium | Critical | Phase 0 spike with hard latency budgets; custom Blood editor layer from day one; rewrite/extend `pkg/ui` rather than settling for a slow editor | Gate 0, Phase 1, Phase 2 |
| Blood `ui` on Windows is experimental | High | High | Gate 0 conditionally selected Windows; live paint/input validation is a Phase 1 gate; fallback to Linux/macOS if it fails | Gate 0, Phase 1 |
| Extension host is much larger than estimated | High | High | Declarative-first; reuse MIT/EPL host via spike; corpus-driven API slices; alpha/beta labels; 1.0 gate cannot be waived | Phase 4, 5, 7 |
| `blood lsp` lacks completion/rename/references | High today | Medium | Generic LSP client; word completion in MVP; contribute or ship a companion Blood language server; do not promise semantic completion until a server provides it | Phase 1, 2 |
| TextMate grammar regex compatibility | Medium | Medium | Early coverage spike; publish supported subset; prefer tree-sitter where grammars exist; semantic tokens from LSP can compensate | Phase 2, 4 |
| Language servers differ in how they start, what they expect and how fast they are, above all on Windows (`.cmd` files of npm) | High | High | Generic client; contract tests with recorded messages; npm packages started with Node.js directly; each listed server tried on Windows and Linux with a real project | Phase 2 |
| Native webview embedding (WebView2, WKWebView, WebKitGTK) is unstable or incomplete behind `pkg/ui` | Medium | High | Phase 4 embedding spike on every 1.0 OS before Phase 5 commits to webview-dependent corpus targets; per-OS support flags; clipped child-window fallback; own package boundary keeps it replaceable | Phase 4, 5 |
| Open VSX/TLS and supply-chain exposure | Medium | High | OS-native TLS instead of unaudited Blood TLS; checksum verification; explicit install prompts; no silent workspace extension installs | Phase 4, 5 |
| "Drop-in" expectation outruns reality | High | High | Ladder labels; published scorecard; no 1.0 claim before thresholds; clear exclusions for marketplace/proprietary extensions | Continuous |
| Scope creep delays the MVP | High | Medium | MVP spec is a closed list; every addition displaces an existing item; non-goals are explicit | Phase 1 |
| License contamination from study repos | Low | High | Clean-room Blood rewrites; record sources; legal review before reusing any code; prefer MIT upstream; no GPL code copying | Phase 0, 2, 4, 5 |

## Release train

| Release | Phase | Label |
|---|---|---|
| `0.1.0` | Phase 1 | MVP alpha, dogfood |
| `0.1.x` | Phase 2, first part | Languages, step by step |
| `0.2.0` | Phase 2 | Public preview, daily driver (D1) |
| `0.3.0` | Phase 3 | Workspace & CLI compatibility (D2) |
| `0.4.0` | Phase 4 | Declarative extensions (D3) |
| `0.5.0` | Phase 5 | Extensions preview (D4 alpha) |
| `0.7.0` | Phase 6 | Beta (D4 beta) |
| `1.0.0` | Phase 7 | Drop-in 1.0 (D5) |

Nightly builds start in Phase 1. Every release candidate runs the full compatibility corpus, performance benchmarks, crash-recovery drill, and the platform smoke suite.
