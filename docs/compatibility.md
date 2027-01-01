# Compatibility Contract

**Status:** proposed, 2026-12-29.  
**Companions:** [Roadmap](roadmap.md) · [MVP spec](mvp.md) · [Architecture](architecture.md) · [ADR 0001](adr/0001-blood-first-with-extension-sidecar.md) · [ADR 0003](adr/0003-measured-drop-in-contract.md)

This document defines what **"drop-in replacement for VS Code"** means for Blood IDE, how compatibility is measured, what is explicitly excluded, and what must be true before the label is used. It is a contract with users and with the team, not marketing copy.

## 1. Definition

A **drop-in replacement** means a developer can move an existing VS Code workflow to Blood IDE **without changing their project files, their shortcuts, their CLI scripts, or the extensions they depend on** — for the workflows covered by the supported surface and the audited corpus below.

It does **not** mean that every VS Code feature, API, extension, or Microsoft service is cloned. "Drop-in" is only claimed at [D5](#level-d5--drop-in-10) and only for the published scorecard. Before then, releases carry the ladder label they have actually earned.

Standing rules:

- **No silent divergence.** If Blood IDE does not support a setting, command, CLI flag, or API, it says so in a warning, a report, or an error. It never pretends to succeed.
- **Coexist, don't overwrite.** Blood IDE reads VS Code files for import and never writes to VS Code's user directories. It does not hijack `code` on PATH, the `vscode://` URI scheme while VS Code is installed, or VS Code's file associations without the user's explicit choice.
- **Evidence over assertion.** Every compatibility claim maps to a fixture, a corpus test, or a published scorecard row.
- **Baseline.** Behavior is compared against **VS Code `1.136.x`** (stable `1.136.2` on the development machine) and re-baselined at Phases 4, 5, and 7. Extension API work targets the `1.136.x` API surface unless the Phase 5 design ADR pins a different range.

## 2. Compatibility ladder

Each level is cumulative: a higher level includes everything required by lower levels.

### Level D0 — Core

**Reached in:** Phase 1 (MVP `0.1.0`). **Scope:** [mvp.md](mvp.md).

Single-folder editing of Blood and generic text/config files; VS Code default shortcuts for the MVP command set; Explorer, tabs, find/replace, word completion, `blood lsp` diagnostics/hover/definition/symbols/folding, Blood check/test/run, integrated terminal, crash recovery, and atomic saves. No VS Code configuration files are interpreted beyond reading the supported `files.exclude`, `search.exclude`, `files.associations`, and editor keys from `.vscode/settings.json`; no extensions; no `.code-workspace`.

### Level D1 — Daily driver

**Reached in:** Phase 2 (public preview `0.2.0`).

Colors and language servers for the most used languages, JavaScript, TypeScript, React, Vue and PHP first; multi-cursor, splits, project-wide search, large files (100 MB / 1M lines), encoding conversion, user `keybindings.json`, full settings editor with JSONC preservation, `.editorconfig` core properties, built-in high-contrast theme, custom workbench color themes, signed builds on Windows x64, macOS arm64, and Linux x64, auto-update, read-only Git indicators, and a test explorer, with `blood test` first. Default shortcuts for the top 50 commands match VS Code on all three OSes.

### Level D2 — Workspace & CLI

**Reached in:** Phase 3 (`0.3.0`).

VS Code settings semantics and precedence, JSONC error recovery, `.vscode/` files (`settings.json`, `extensions.json`, `tasks.json` basic tasks, `.code-snippets`), multi-root `.code-workspace`, multi-window, workspace trust, VS Code profile **import**, the documented `code` CLI flag set with working `--wait`, and read/write Git integration. Still no extension code execution.

### Level D3 — Declarative extensions

**Reached in:** Phase 4 (`0.4.0`).

VSIX install from file and Open VSX; install/enable/disable/uninstall; themes, icon themes, snippets, keybindings, grammars, language configurations, `configurationDefaults`, problem matchers, JSON validation, and localizations load **without executing extension code**. TextMate tokenization runs in Blood under a published supported regex/tokenization subset. Extensions with a `main` entry install and show their declarative contributions, but are marked as requiring the Phase 5 runtime.

### Level D4 — Procedural extensions

**Reached in:** Phases 5–6. Two sub-stages:

- **D4 alpha (`0.5.0`, end of Phase 5):** the Node sidecar runs unmodified open-source extensions. Alpha gate: ≥80% of the 25-extension T0+T1 corpus pass; at least three real language extensions provide completion, hover, diagnostics, and formatting; one webview-based Markdown preview works under CSP; crash/restart and workspace-trust tests pass. Not a drop-in claim.
- **D4 beta (`0.7.0`, end of Phase 6):** top 50 Open VSX extensions ≥90% install and activate and ≥75% pass primary-workflow smoke; debugging across at least three open-source DAP adapters; notebook, test, task, SCM, comments, and custom-editor breadth; local profiles; English UI with extension localization.

### Level D5 — Drop-in 1.0

**Reached in:** Phase 7 (`1.0.0`) only when the [1.0 scorecard](#10-scorecard) passes in full for two consecutive releases. This is the only point at which the phrase "drop-in replacement for VS Code" may be used without a level qualifier.

## 3. Ladder summary

| Level | Name | Release | Extension code runs? | Headline proof |
|---|---|---|---|---|
| D0 | Core | `0.1.0` | No | [MVP acceptance script](mvp.md#acceptance-script) + budgets |
| D1 | Daily driver | `0.2.0` | No | 100 MB/1M-line budgets; top 50 shortcuts match |
| D2 | Workspace & CLI | `0.3.0` | No | Workspace fixture suite; CLI suite; trust tests |
| D3 | Declarative | `0.4.0` | No | Theme/grammar corpus thresholds; host/runtime ADR |
| D4 | Procedural (alpha) | `0.5.0` | Yes | 25-extension T0+T1 ≥80% |
| D4 | Procedural (beta) | `0.7.0` | Yes | Top 50: ≥90% activate, ≥75% workflow |
| D5 | Drop-in 1.0 | `1.0.0` | Yes | [Scorecard](#10-scorecard) passes |

## 4. VS Code surface inventory

"Target" is the earliest level at which the surface must be complete. "Notes" calls out deliberate deviations or exclusions.

### 4.1 Workbench and UI

| Surface | Target | Notes |
|---|---|---|
| Activity bar, sidebar, editor tabs, panel, status bar, in-window menu bar | D0 | MVP has one editor group and a single panel |
| Command palette, quick open, go-to-line, go-to-symbol (`Mod+Shift+O`), workspace symbol search | D0 / D2 | D0 covers the palette, quick open, go-to-line, and document symbols via their own shortcuts; `>`, `:` and `@` switch modes in the same box, and `#` with workspace symbols arrives in Phase 2 |
| Split editor groups, tab drag-and-drop, pinned/preview tabs, reopen closed editor | D1 | |
| Zen mode, full screen, panel maximize, custom title bar layout | D1 | Window chrome starts as the OS title bar; a VS Code-style custom title bar is required by D2 |
| Quick pick (multi-select), input box, modal dialogs, notifications with actions, progress | D0 / D4 | Progress notifications used by extensions arrive with the host |
| Outline view (document symbols) | D0 / D4 | Document symbols in the MVP; full outline view with extension/LSP providers at D4 |
| Custom editors, webview views, tree views (drag-drop), comments, timeline | D4 | |
| Notebook UI and notebook renderers | D4 | Required at beta |
| Minimap, sticky scroll, breadcrumbs, code lens, inlay hints, color decorators, peek views | D4 | Phase 6 editor breadth |
| Profiles (local, import/export) | D4 | Settings sync is excluded (§6) |
| Custom layout/locale/UI-language switching beyond English | Post-1.0 | UI string externalization is done in Phase 6; additional built-in locales are not a 1.0 requirement (extension `package.nls.json` localization is) |
| Settings Sync, chat/AI UI, remote indicator | Excluded | §6 |

### 4.2 Editing and text

| Surface | Target | Notes |
|---|---|---|
| Core editing, selection, multi-cursor, column selection, word wrap, indent guides, folding, bracket guides, comment toggle, line operations | D1 | |
| Find/replace in file and across files; regex, case, whole word, selection, includes/excludes | D0 / D1 | |
| Snippets: built-in, user `.code-snippets`, extension snippets; tabstops, placeholders, choices, variables; transformations | D1 / D4 | Transformation support is tracked in Phase 4 language/grammar work; snippet UI behavior follows VS Code |
| Undo/redo, dirty state, autosave modes, hot exit, read-only files, binary guard, large-file mode | D0 / D1 | |
| Encodings: UTF-8, UTF-8 BOM, UTF-16 LE/BE, common single-byte sets; EOL switching; BOM preservation | D1 | |
| Diff editor, merge-conflict actions | D1 / D2 | Simple side-by-side diff viewer with read-only Git indicators in Phase 2; inline diff, full Git write support, and merge-conflict actions in Phase 3 |
| TextMate tokenization + token colors, semantic tokens, semantic highlighting | D1 / D3 | Declarative themes before full grammar coverage; semantic tokens from LSP |
| Multi-root workspaces, untitled editors for all schemes, hot exit after clean quit | D1 / D2 | |

### 4.3 Workspace, configuration, and persistence

| Surface | Target | Notes |
|---|---|---|
| `.vscode/settings.json` (workspace and folder), user `settings.json`, language-specific overrides | D0 / D2 | MVP reads the MVP keys from workspace settings |
| Settings precedence, `when`/`inspect`, restricted/managed settings | D2 | Machine-scoped and executable-path settings ignore workspace values unless trusted |
| `keybindings.json` (user and workspace), platform-specific keys, chords, `when`, `-command` removal | D1 / D2 | MVP has the fixed default keymap |
| `.code-workspace` multi-root files, folder order and names | D2 | |
| `.vscode/extensions.json` recommendations and unwanted recommendations | D2 | Recommendations prompt; never auto-install |
| `.vscode/tasks.json` tasks, problem matchers, dependsOn, variables | D2 / D4 | Basic tasks at D2; full matchers and providers with extension host |
| `.vscode/launch.json` configurations and compounds; debug configuration providers | D4 | Phase 6 |
| `.editorconfig` core properties | D1 | Subset documented in-repo |
| `settings.json` JSONC edits preserving comments and formatting | D1 / D2 | Comment-preserving writes are a D1 goal for our own files and required for VS Code files at D2 |
| VS Code profile import (read-only) | D2 | §7 |
| Extension global storage, workspace storage, secret storage, `env` | D4 | Secret storage in OS credential store |
| State files (`storage.json`, workspace state) layout | Not required | Only observable behavior is required; Blood IDE owns its own state formats |

### 4.4 Language features and tooling

| Surface | Target | Notes |
|---|---|---|
| LSP client lifecycle, diagnostics, hover, definition, symbols, folding | D0 | D0 against `blood lsp`; other servers at D1 |
| Completion, signature help, references, rename, formatting, code actions, code lens, document links, linked editing, call hierarchy, inlay hints, document/workspace symbols | D1 / D2 | Driven by server capability; what a server lacks is hidden, not faked |
| A language server for each language, side by side | D1 | A built-in list and settings; language extensions bring more in Phases 5 and 6 |
| Multiple language servers per document | D1 / D4 | First where a language needs it, such as Vue |
| Declarative language extensions: grammars, language configuration, snippets, `configurationDefaults`, JSON validation | D3 | |
| Diagnostic tags, related information, multi-source diagnostics, Problems filters | D1 | |
| Debug Adapter Protocol: launch/attach, breakpoints, stepping, stack, scopes, variables, watch, debug console, multi-session, debug console evaluation | D4 | Phase 6; requires at least three open-source DAP adapters passing |

### 4.5 Terminal, tasks, SCM, and source control

| Surface | Target | Notes |
|---|---|---|
| Integrated terminal: profiles, splits, tabs, shell integration, links, find, scrollback, copy/paste | D0 / D1 | MVP: one session; full profile breadth at D1 |
| Terminal API for extensions (`createTerminal`, `sendText`, dimensions, shell integration events subset) | D4 | |
| Built-in Git: indicators, diff, stage/unstage/discard, commit, branch switch, merge-conflict actions | D2 | Must work **without** the Git extension installed |
| SCM provider API, quick diff, gutter decorations, multi-repo, history subset, incoming/outgoing | D4 | Built-in Git exposes the same model to the UI |
| Tasks: task providers, full problem matchers, dependsOn, custom tasks, `tasks.json` variables | D4 | |
| Testing: `blood test` explorer at D1; Test Explorer API, test decorations, run profiles | D4 | |
| Source Control Graph / history UI breadth | D4 | Subset sufficient for common Git-extension workflows; timeline view included |

### 4.6 Extensions

| Surface | Target | Notes |
|---|---|---|
| VSIX install from file; uninstall; enable/disable; per-extension storage; extension details page | D3 | Strict archive validation |
| Open VSX search, download, update checks, checksum verification | D3 | Not Microsoft Marketplace (§6) |
| Declarative contributions: `languages`, `grammars`, `themes`, `iconThemes`, `productIconThemes`, `snippets`, `keybindings`, `configurationDefaults`, `problemMatchers`, `problemPatterns`, `jsonValidation`, `localizations` | D3 | |
| `main` entry activation, activation events, `activationEvents` auto-generation, extension dependencies, `extensionDependencies`/`extensionPack`, `extensionKind` local | D4 | Single local host; remote hosts excluded |
| `vscode` API surface: commands, window, workspace, languages, debug, tasks, scm, tests, notebooks, comments, webview, tree view, timeline, secrets, authentication, env, extensions, l10n | D4 | Coverage is published per API area; see §5 |
| Proposed APIs, private/proposed API flags | Excluded | An extension requiring a proposed API fails activation with a clear message unless an equivalent public API exists |
| Extension packs | D4 | Install/activation follows VS Code semantics; individual member compatibility is reported |
| Untrusted-workspace/restricted-mode behavior, extension `capabilities.untrustedWorkspaces` and `virtualWorkspaces` | D4 | Workspace trust from D2; extension gating at D4 |
| Platform-specific extensions (`targetPlatform` win32/darwin/linux, universal) | D4 | VSIX target validation at install |
| Pre-release extension versions | D4 | Optional; follows VS Code semantics if Open VSX exposes them |

### 4.7 Command line and OS integration

| Surface | Target | Notes |
|---|---|---|
| `blood-ide` native CLI; optional `code` shim on PATH (user opt-in, never overwrites VS Code's binary) | D2 | Shim is the same binary under another name or a thin launcher |
| Files/folders, `--wait`, `--reuse-window`, `--new-window`, `-g`/`--goto`, `--diff`, `--add`, `--remove`, `--folder-uri`, `--file-uri`, `--version`, `--help` | D2 | Must work as `GIT_EDITOR` / `core.editor` |
| `--install-extension`, `--uninstall-extension`, `--list-extensions`, `--show-versions`, `--extensions-dir` where documented, `--disable-extensions` | D4 | Extension flags arrive with D3/D4 |
| `--disable-gpu`, `--user-data-dir`, `--extensions-dir`, `--disable-extensions`, `--locale` (accepted; English UI only) | D2 / D4 | Unsupported flags fail with a specific message, never silently ignore |
| `--remote`, `--remote-wsl`, `--remote-containers`, `--remote-ssh`, `--tunnel`, `code tunnel` | Excluded | §6 |
| File associations, "Open with Blood IDE", recent documents/jump list, taskbar/dock progress, `blood-ide://` URI handler | D2 | `vscode://` not registered while VS Code is installed; opt-in handoff is a Phase 6 decision |
| OS credential storage (Keychain, Credential Manager, libsecret) | D4 | |
| Native menus on macOS, open-file events, dock menu | D2 | |
| `code --status`, `--prof-startup` and similar diagnostics | Post-1.0 | A Blood-specific diagnostics command is provided instead |

### 4.8 Themes, accessibility, and localization

| Surface | Target | Notes |
|---|---|---|
| Built-in dark, light, high-contrast themes following OS appearance | D0 / D1 | Two themes at MVP; high contrast at D1 |
| Workbench color themes (`.json` contributions), semantic token colors, token colors | D1 / D3 | Custom workbench color themes at D1; full token color themes with declarative extensions |
| File icon themes, product icon themes | D3 | Requires the icon registry from the declarative pipeline |
| Keyboard-only operation, visible focus, focus restoration, reduced motion, UI scaling | D0 / D1 | |
| Screen-reader labels; accessible roles; platform accessibility audit (UIA, AX, AT-SPI) | D1 / D4 | Full audit is a 1.0 gate; platform gaps in `pkg/ui` are treated as bugs |
| High-contrast theme validation across workbench and token colors | D4 | |
| English UI, extension `package.nls.json` localization | D4 | Additional built-in UI locales are post-1.0 (§6) |

## 5. Extension compatibility strategy

### 5.1 Three stages

1. **Declarative only (D3, Phase 4).** Parse `package.json` contributions from VSIX packages, register them in typed registries, and make them work without executing JavaScript. Themes, snippets, keybindings, grammars, and language configuration deliver visible value while the extension runtime is still unbuilt, and they exercise the same contribution model the host will use later.
2. **Procedural host (D4, Phases 5–6).** Run extension code in an isolated, bundled Node-compatible host process, map the `vscode` API onto Blood workbench services over a typed RPC bridge, and grow coverage corpus-first.
3. **Breadth and burn-down (D4 beta → D5).** Expand API areas (debug, SCM, tasks, tests, notebooks, custom editors, webviews, comments, timeline, auth/secrets), track extension scorecards continuously, and close gaps that block corpus extensions.

The workbench never executes extension code in-process. Everything an extension can do goes through the workbench's command, document, editor, workspace, and UI services — the same path first-party features use. The boundary is defined in [architecture.md §12](architecture.md#12-extension-architecture).

### 5.2 Host candidates

The Phase 0 S4 spike and the Phase 4 funded design compare three approaches. **No choice is made in this planning round**; the bridge boundary is designed so the choice can be made after a prototype and legal review.

| Candidate | Strengths | Costs and risks |
|---|---|---|
| **Reuse the Code-OSS extension host** (MIT) | Highest fidelity to extension behavior: loader, activation, RPC protocol, `vscode.d.ts` implementation, debug/task/SCM adapters already exist | Large TypeScript codebase built around VS Code's own main-thread protocol and services; requires a Blood adapter that implements the main-thread side; build/release/upgrade engineering; MIT notices and trademark care |
| **Integrate Theia's plugin host** (EPL-2.0) | Already separated from a specific workbench; Node-based extension host with a main-side plugin API | EPL-2.0 obligations and review; the main-side service layer is still large and shaped around Theia; version lag behind VS Code APIs; two runtimes to track |
| **Compatibility shim over a Node runtime** (own `vscode` implementation) | Full control, smallest licensed code footprint, tailored to Blood's bridge | Re-implementing the `vscode` API, extension loader, activation graph, and all provider behavior is the largest long-tail effort; highest risk of subtle incompatibility |

Whichever candidate is chosen, the extension host runs only in its own process, talks only WB RPC, and is optional at runtime.

### 5.3 Runtime and native modules

VS Code extensions may ship native `.node` modules compiled against the Node ABI used by VS Code's Electron runtime. Stock Node.js has a different ABI. The Phase 4/5 runtime spike evaluates:

- a **Node LTS/current runtime** (matches documented Node APIs; native modules need rebuilds or prebuilt binaries for that ABI), and
- an **Electron runtime launched as Node** (`ELECTRON_RUN_AS_NODE=1`, matching VS Code's ABI for native modules but pinning an Electron/Chromium version and its security update cadence).

The decision is recorded as an ADR before Phase 5 implementation and revisited at each VS Code baseline. Pure-JS extensions are unaffected. Native-module extensions are tracked as a separate corpus class and are not counted toward the D4 alpha gate.

### 5.4 Corpus tiers and smoke criteria

The compatibility corpus is a pinned list of open-source extensions from Open VSX, versioned per release.

| Tier | What it exercises | Pass criteria |
|---|---|---|
| **T0** | Single-command smoke | Installs; activates within the timeout; primary command runs with no unhandled exception in the extension-host log; an observable effect appears (notification, output, status bar, document change, or command result) |
| **T1** | Declarative + basic API | T0 plus declarative contributions load, configuration is read, workspace edits apply, and status/output/terminal basics work |
| **T2** | Language/UI extension | T1 plus the extension's primary language workflow passes end-to-end on fixture files (completion, hover, diagnostics, formatting, or tree view interaction) |
| **T3** | Debug/SCM/custom UI | T1 plus the extension's debug, source-control, task, test, notebook, or webview workflow passes its scripted scenario |

Outcomes are recorded as **pass**, **partial** (with the missing piece named), **fail**, **unsupported by Blood** (an excluded or proposed-API-only feature), or **blocked by excluded dependency** (for example a Microsoft-service-only extension). Only pass/partial/fail count in the thresholds; excluded cases are reported separately and must be fewer than 10% of the corpus or the exclusion is re-evaluated.

Failures are attributed to a category (activation, API gap, activation event, webview, native module, proposed API, service dependency, timeout, crash, test-harness error) so the scorecard drives engineering work rather than producing a single number.

### 5.5 API coverage and failure behavior

- The supported `vscode` API surface is published per release as a generated manifest from the API implementation, with tests per area (an adapted runner derived from the public `vscode-api-tests` suite plus Blood-specific fixtures).
- An unsupported API member throws a specific Error naming the API and the current compatibility level. It never silently no-ops, and it never takes down the extension host.
- API coverage is reported as two numbers: **member coverage** (implemented members ÷ API members referenced by the top-100 corpus) and **behavioral conformance** (adapted tests passing ÷ applicable tests).
- `vscode.env` reports honest values: `appName` is Blood IDE, `uriScheme` is `blood-ide` unless the user opts into `vscode://` handoff, `isTelemetryEnabled` reflects the user's choice (telemetry is off by default and opt-in in-app), and `remoteName` is undefined because remote extension hosts are excluded.

### 5.6 Compatibility harness

- `tools/compat` installs the pinned corpus into isolated user-data directories, runs scripted scenarios, captures extension-host stderr/stdout, workbench logs, and screen states, and writes JSON scorecards.
- **Reference runs:** for surfaces with directly observable behavior (CLI, settings precedence, keybindings, workspace files, command output), the harness records VS Code `1.136.x` behavior on the same fixtures and compares normalized results.
- **Sanitizers** strip timestamps, temporary paths, ANSI sequences, and known nondeterministic fields; diffs are reviewed so normalization never hides a real regression.
- Scorecards are stored per release and published. A release blocks if a previously passing corpus extension regresses, unless the regression is documented and waived by the owner.

## 6. Exclusions

These are **not** part of the drop-in claim and must never be implied in product copy or documentation. Each can become a separate project later.

| Exclusion | Why | What we do instead |
|---|---|---|
| **Microsoft Marketplace** as an extension source | Proprietary service with terms that restrict non-VS Code clients; requires Microsoft authentication and product configuration Blood IDE does not have | Use Open VSX and local VSIX install as the supported sources; document how to obtain a VSIX legally |
| **Proprietary Microsoft extensions** (Remote-SSH, Remote-WSL, Remote-Containers via Microsoft devcontainer service, Live Share, GitHub Copilot/Copilot Chat, C#/C++ proprietary extensions) | Closed source, Microsoft-service-bound, or tied to Microsoft auth/licensing | Not installed or run; report them as excluded; work with open alternatives from Open VSX |
| **Remote development and tunnels** (`code tunnel`, `--remote`, remote extension hosts) | Depends on proprietary extensions and/or major remote-host architecture | Post-1.0 project; `remoteName` undefined; CLI flags rejected with an explicit message |
| **Settings Sync** | Microsoft account service | Local profiles, import/export, and a documented manual sync path; third-party sync extensions from the corpus may work via their own services |
| **Copilot / chat / AI features built into VS Code** | Proprietary service and a fast-moving UI with no stable extension contract | Out of scope through 1.0; third-party AI extensions that use the supported public API may work and are measured by the corpus |
| **Microsoft telemetry / experiments / A/B services** | Service-bound and privacy-sensitive | No telemetry by default; opt-in crash reporting and diagnostics only |
| **VS Code logo, icons, Codicons, product name, and `product.json` branding** | Trademark and brand identity | Original Blood IDE name, icons, and theme; no Microsoft marks |
| **Other desktop editors' UI or extensions** (JetBrains, Sublime, etc.) | Out of scope | Not targeted |
| **Proposed extension APIs** | Unstable contract and used mostly by Microsoft-internal extensions | Rejected with a clear message unless an equivalent public API exists |
| **Additional built-in UI locales** | Translation effort with no effect on core workflows | English UI at 1.0; extension-provided localization supported; additional UI locales post-1.0 |
| **Web-based VS Code (`vscode.dev`), browser extension host** | Different product and runtime model | Not targeted |

What is **not** excluded and is required by 1.0: extensions from Open VSX that depend on public APIs — language servers, linters, formatters, themes and icon themes, Git/SCM extensions, debug adapters, task/test providers, notebooks, Markdown preview, container/devcontainer-style tooling to the extent it uses public APIs and local CLIs, and webview-based tools that run under our CSP model.

## 7. Import from VS Code

Import is a first-class, read-only path. It exists so that the supported part of a VS Code setup transfers in minutes without users hand-copying files, and so that Blood IDE never puts a user's VS Code configuration at risk.

### 7.1 Sources

| OS | VS Code stable user directory | Insiders variant |
|---|---|---|
| Windows | `%APPDATA%\Code\User` | `%APPDATA%\Code - Insiders\User` |
| macOS | `~/Library/Application Support/Code/User` | `~/Library/Application Support/Code - Insiders/User` |
| Linux | `$XDG_CONFIG_HOME/Code/User` (default `~/.config/Code/User`) | `$XDG_CONFIG_HOME/Code - Insiders/User` |

Inside `User/`: `settings.json`, `keybindings.json`, `snippets/`, and profile directories under `profiles/<id>/` (mapped by the profile's `storage.json` or directory name as discovered by the importer). The importer only reads these paths and the VS Code installation's extension list where available.

### 7.2 What the importer does

1. **Discover** available profiles and list them with counts of supported/unsupported entries.
2. **Preview** a per-item diff: settings keys to import (supported keys only; unknown or non-importable keys are listed with reasons and left untouched), keybindings to import (only bindings whose command exists in Blood IDE; the rest are listed), snippets, recent workspaces whose folders still exist, and installed extension IDs with an Open VSX availability check.
3. **Import on confirmation** into Blood IDE's own user settings/keybindings/snippets/recent lists. Extension IDs become a user-confirmed install queue resolved against Open VSX — never installed silently; missing ones are reported.
4. **Record an import manifest** in Blood IDE user data (source path, source file hashes, imported values, timestamp). Re-running import shows a three-way view — unchanged, changed in VS Code, changed in Blood IDE, changed in both — so re-import is idempotent and never clobbers local edits silently.
5. **Report** imported, skipped, unsupported (with reason), and failed items; the report can be saved.

### 7.3 Rules

- Never write, lock, or repair anything in VS Code's directories.
- Never delete or modify a VS Code installation, extension directory, or PATH entry.
- The `code` shim is opt-in and refuses to overwrite an existing `code` executable.
- Importing settings never grants workspace trust and never enables extension execution in untrusted folders.
- Secrets and tokens are never imported; extensions re-authenticate through the normal secret-storage flow.

## 8. Legal and trademark notes

These are engineering guardrails, not legal advice; the Phase 4 license review and any release review check them formally.

- **Name and marks.** Blood IDE is an independent product. It is not affiliated with, endorsed by, or sponsored by Microsoft. "VS Code" and "Visual Studio Code" are used only in factual statements of compatibility (for example, "compatible with VS Code extensions from Open VSX"). No Microsoft or VS Code logos, icons, product names, fonts, or `product.json` assets ship in the product or installers.
- **Code-OSS (MIT).** If the Code-OSS extension host is reused, its copyright and permission notice must be retained, and the files modified must be identified. Its TypeScript code is an exception to first-party Blood code only inside the bundled host, never in the workbench.
- **Theia (EPL-2.0).** If Theia's plugin host is integrated, EPL-2.0 source-availability obligations for Theia and its modifications must be met and reviewed before adoption; it must remain separable from Blood-licensed/workbench code.
- **Electron / Node.** MIT-licensed runtime; notices included; security updates tracked when used as the extension host runtime.
- **Open VSX.** Use the public API as published, respect rate limits and terms, cache metadata, do not claim Open VSX or Eclipse Foundation endorsement. Never ship or call Microsoft Marketplace endpoints.
- **Extensions.** Extensions are downloaded from Open VSX or installed from user-provided VSIX files at the user's action; Blood IDE does not redistribute extension code in its installers. Extension licenses are shown on the details page.
- **VSIX.** VSIX is a zip package with a manifest and is read as a format; no Visual Studio or VS Code tooling is required at runtime.
- **Trademark and copy review.** A compatibility-claims checklist is part of every release: every public "drop-in" statement names the earned level or scorecard, and no release uses Microsoft branding.

## 9. Measurement program

| When | What is measured | Feeds |
|---|---|---|
| Phase 0 | Spike feasibility; S4 host prototype and recommendation | Gate 0 and host decision |
| Phase 1 | [MVP acceptance script](mvp.md#acceptance-script), budgets, data-loss drill | Gate 1 |
| Phase 2 | Default shortcut parity (top 50), workspace/reference fixture runs for supported settings, budgets at 100 MB / 1M lines / 100k files | Gate 2 |
| Phase 3 | Workspace fixture suite vs recorded VS Code `1.136.x`; CLI suite on 3 OSes; trust tests | Gate 3 |
| Phase 4 | Theme and grammar corpus; declarative VSIX lifecycle; host/runtime design ADR; webview embedding spike | Gate 4 |
| Phase 5 | 25-extension T0+T1 corpus; Alpha gate; API manifest; webview security tests | Gate 5 |
| Phase 6 | Top-50 corpus; debug adapters; notebook/webview scenarios; accessibility audit; profile import/export | Gate 6 |
| Phase 7 | Full [1.0 scorecard](#10-scorecard) at two consecutive releases; security and license review | Gate 7 (D5) |

Every release publishes the current ladder level, the scorecards it is based on, and the supported/unsupported lists. A scorecard is regenerated from the pinned corpus and toolchain; numbers are never carried forward by hand.

## 10. Scorecard

The 1.0 claim requires **every applicable row** to pass on two consecutive releases, with all exclusions documented in §6 and the corpus manifest published.

### 10.1 Corpus and extension runtime

| # | Criterion | Threshold |
|---|---|---|
| 1 | Top 100 Open VSX extensions by installs (excluding proprietary/marketplace-only and extensions blocked by excluded dependencies) | ≥95% install and activate |
| 2 | Same corpus: primary workflow smoke test | ≥85% pass (T0–T3 scenarios per tier) |
| 3 | Workbench stability caused by extensions | 0 workbench crashes or data-loss events attributable to extension errors across the full corpus run |
| 4 | Corpus coverage of excluded dependencies | <10% of the top 100, each published with a reason |
| 5 | Adapted API conformance tests for the published supported surface | 100% of applicable tests pass |
| 6 | API member coverage for members referenced by the top-100 corpus | ≥95% implemented; every remaining member throws a specific unsupported error |
| 7 | Native-module extensions in the corpus | Tracked and published; not required at 1.0 unless adopted into the scorecard by amendment |
| 8 | Extension lifecycle: install, enable/disable, update, uninstall, per-extension storage, trusted vs restricted workspace | Pass on 3 OSes; zero cases of workspace-controlled activation without trust |
| 9 | Declarative contributions: top 50 theme extensions | ≥95% render representative files with no missing-color errors |
| 10 | Declarative contributions: top 30 grammar-only/declarative language extensions | ≥90% color their sample files correctly under the published TextMate subset |
| 11 | Webview extensions | ≥2 webview-based top-100 extensions work with scripts under CSP; security review signed off; no Node integration or arbitrary file access |

### 10.2 Workbench, workspace, and CLI

| # | Criterion | Threshold |
|---|---|---|
| 12 | Workspace/config fixture suite (settings precedence, JSONC round-trip, `.code-workspace`, `tasks.json`, `.code-snippets`, `.vscode/extensions.json`) | 100% pass against recorded VS Code `1.136.x` reference runs |
| 13 | Default keybindings for the top 50 commands | 100% match VS Code on Windows, macOS, and Linux |
| 14 | CLI compatibility suite (`--wait`, `--reuse-window`, `--new-window`, `-g`, `--diff`, `--add`, `--remove`, `--folder-uri`, `--file-uri`, extension flags, `--version`, `--help`) | 100% pass on 3 OSes; `code --wait` works as `GIT_EDITOR` |
| 15 | Default shortcuts for the top 50 commands and `keybindings.json` semantics | Pass; conflicts reported per VS Code behavior |
| 16 | VS Code profile import (settings, keybindings, snippets, recent workspaces, extension list) | Read-only, idempotent, diffable; never modifies VS Code data; passes fixture tests on 3 OSes |

### 10.3 Product quality gates

| # | Criterion | Threshold |
|---|---|---|
| 17 | Data loss and recovery | Zero open P0/P1 data-loss bugs; forced-kill recovery drill 20/20; external-change and conflict tests pass |
| 18 | Security | Threat-model sign-off; extension isolation, webview, IPC, archive-handling, and update reviews passed; no open critical/high findings |
| 19 | Performance | All [MVP budgets](mvp.md#performance-budgets), 100 MB / 1M-line editor budgets, 100k-file search/quick-open budgets, and extension-host overhead budgets hold on minimum-spec hardware |
| 20 | Platform release engineering | Signed/notarized builds, install/update/rollback/uninstall, and crash recovery pass on Windows x64, macOS arm64, and Linux x64 |
| 21 | Accessibility | Keyboard-only audit of every workbench flow; platform accessibility pass (UIA, AX, AT-SPI where available); high-contrast validation |
| 22 | Debugging | ≥3 open-source DAP adapters work end-to-end; core debug workflows pass with extensions from the corpus |
| 23 | SCM, tasks, tests, notebooks | Built-in Git works without extensions; corpus Git/SCM, task, test, and notebook scenarios pass their scripts |
| 24 | Licensing and claims | License inventory and SBOM current; no Microsoft marks or Marketplace endpoints; all public compatibility claims cite this scorecard |

## 11. Gap policy

1. A gap found by the harness gets a corpus entry, an owner, a category, and a target milestone.
2. Gaps that block the current level's exit gate are fixed before release; gaps that do not are published in the unsupported list with their impact.
3. A threshold is never lowered to make a release. Changing a threshold or exclusion is an ADR amendment to [ADR 0003](adr/0003-measured-drop-in-contract.md) approved by the owner, with the reason recorded.
4. Extensions that rely on excluded features remain usable only to the extent their public-API behavior works; they are never patched or special-cased by extension ID in the workbench.
