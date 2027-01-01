# Architecture

**Status:** proposed. This document describes the target architecture; only the Phase 0 spikes implement parts of it.  
**Related:** [Roadmap](roadmap.md) · [MVP spec](mvp.md) · [Compatibility contract](compatibility.md) · [ADR 0001](adr/0001-blood-first-with-extension-sidecar.md) · [ADR 0002](adr/0002-native-ui-and-editor-engine.md)

## 1. Goals and constraints

| Goal | Architectural consequence |
|---|---|
| First-party code is Blood | One Blood workspace for all app packages; platform access through Blood packages and narrow FFI boundaries |
| Native, fast, no Electron workbench | `pkg/ui` native GPU window, immediate-mode views, custom Blood code-editor engine |
| Every language is equal | No feature may be built for one language when a language server, a grammar or a task can carry it; what is special about a language is data in the registry |
| VS Code-compatible where users feel it | Command IDs, default keybindings, settings/workspace file semantics, LSP/DAP, extension API mapping |
| Never block the UI thread | Single-threaded UI loop; file, search, protocol, and process work on workers or separate processes |
| Never lose user data | Canonical document state in the workbench; atomic saves; append/snapshot recovery journal; external-change detection |
| Extensions cannot corrupt the workbench | Extensions live in a separate runtime; the workbench owns all documents, UI, and state; RPC is validated |
| Blood is pre-alpha | Pin toolchains; isolate `pkg/ui`, `pkg/syntax`, and FFI behind app-owned interfaces; version all persisted and wire formats |

**Out of scope for this document:** user-facing scope (see [MVP](mvp.md) and [roadmap](roadmap.md)), detailed VS Code compatibility rules (see [compatibility.md](compatibility.md)).

## 2. System overview

```
┌──────────────────────────── Workbench process — one per window ─────────────────────────────┐
│                                                                                             │
│  apps/ide (composition root)                                                                │
│    │                                                                                        │
│    ├─ UI layer (immediate mode, packages/ui_shell, editor)                                  │
│    │     draw(WorkbenchView) ──▶ pkg/ui primitives                                           │
│    │     input ──▶ Msg ──▶ update ──▶ Commands ──▶ Services                                 │
│    │                                                                                        │
│    ├─ Workbench core                                                                        │
│    │     CommandService · ContextKeys/WhenClause · ConfigService · KeybindingService        │
│    │     MenuRegistry · ThemeService · NotificationService · FocusService                   │
│    │                                                                                        │
│    ├─ Domain services                                                                       │
│    │     DocumentStore (text, undo, markers)   WorkspaceService (folders, files, watcher)   │
│    │     SearchService / PathIndex             LanguageService (LSP clients)                 │
│    │     BloodTools (check/test/run)           TerminalService (sessions)                   │
│    │     Persistence (state, recovery)         ScmService / DebugService (later)            │
│    │                                                                                        │
│    └─ RPC hub                                                                               │
│          LSP clients ── stdio JSON-RPC ──▶ blood lsp, other language servers                │
│          WB bridge ──── framed RPC ─────▶ Node-compatible extension host + extensions      │
│          Terminal sessions ── PTY ──────▶ shell processes                                   │
│          Tool processes ── pipes ───────▶ blood check / test / run                          │
└─────────────────────────────────────────────────────────────────────────────────────────────┘
             ▲
             │ local IPC (Phase 3+)
┌────────────┴─────────────┐         ┌──────────────────────────────────────────────────────┐
│ Launcher / broker        │         │ Worker pool (in-process tasks, later helper processes)│
│ CLI parse · single       │         │ indexing · search · file hashing · recovery writes   │
│ instance · --wait routing│         └──────────────────────────────────────────────────────┘
└──────────────────────────┘
```

**Process-per-window.** Each window has its own workbench process. A crash or forced restart loses one window, not every window, and a hung language server or extension host never blocks another window. A small launcher/broker process (Phase 3) parses the CLI, enforces single-instance behavior, routes open requests, and implements `--wait`. The MVP is one window and has no broker.

**Why not one process with many windows?** `ui.app.Runner` makes multi-window possible in-process, and it may be revisited for startup cost. Crash isolation and simpler lifecycle management win for now. All state that must outlive a window is persisted before exit.

## 3. Concurrency model

### 3.1 Threads and responsibilities

| Executor | Owns | Rules |
|---|---|---|
| **UI thread** | UI state, Workbench services' in-memory state, document buffers, command dispatch, key handling | No blocking I/O, sleeping, process waits, or unbounded CPU work. Every handler returns quickly or starts a job. |
| **Worker tasks** (`std.tasks`, channels) | File reads/writes, directory scans, path indexing, file hashing, clipboard file lists, regex search, recovery snapshot writes, LSP framing/JSON decode where large | Communicate only by messages. Never touch UI state or document buffers. Cooperatively chunk large scans and check cancellation tokens. |
| **Separate processes** | Language servers, extension host, terminals/shells, Blood CLI tools, optional helper processes | Communicate over stdio/PTY/local IPC. The workbench treats all input as untrusted and re-validates it. |

Workers send typed events to the UI loop through a single event queue. High-frequency producers coalesce:

- diagnostics replace the previous set for that document/owner;
- file watcher bursts are debounced (roughly 50–100 ms) and merged per path;
- search and index progress report at most once per frame;
- recovery snapshots batch edits on a timer, not per keystroke.

### 3.2 Job protocol

Every asynchronous request is a job with a monotonically increasing `JobId`, a cancellation token, and a result message. Long-running services (LSP requests, search, completions, tool runs) keep a generation/revision check and **drop stale results** when the document revision, query, or focus changed. Cancellation is best-effort across processes (`$/cancelRequest` for LSP, kill for tools, token checks for workers); correctness never depends on cancellation arriving.

### 3.3 Backpressure

Job queues and worker channels are bounded. Policies:

- replace-latest for diagnostics, hover, completion, and search progress;
- drop-oldest for file watcher events, with a forced rescan if overflow is reported;
- block the sender, never the UI thread, for terminal input and tool output; output channels drop to a bounded ring buffer and mark truncation rather than growing without bound.

## 4. Repository and module boundaries

The repo is one Blood workspace with packages. Upstream Blood packages are consumed through lockfiles; app packages never call libc/OS APIs directly except inside dedicated FFI packages.

```
package.blood
workspace.blood
apps/
  ide/                 composition root, window entry, service wiring
  host/                Phase 5 JS extension host bundle (Node-compatible runtime; not Blood)
packages/
  ide_text/            TextBuffer, positions, edits, undo, EOL/encoding boundaries
  ide_editor/          Code editor view model, layout, render, input, decorations, completion, find, snippets
  ide_workbench/       layout, commands, context keys/when, keybindings, menus, palette, quick open, notifications, focus
  ide_config/          JSONC parser/CST, settings registry, layered configuration, schema validation
  ide_workspace/       workspace model, FileService, file tree model, watcher integration, atomic write, trash
  ide_search/          path index, quick-open ranking source, project search (Phase 2)
  ide_languages/       LSP client, diagnostics, tokenization (syntax/TextMate), language registry, snippets
  ide_blood_tools/     blood CLI adapters, output parsing, test list/results, task runner
  ide_terminal/        terminal profiles and session management over pty + ui.terminal
  ide_persistence/     user/workspace state, recovery snapshots, session restore, migrations
  ide_scm/             Git integration and diff models (Phase 2+)
  ide_debug/           DAP client and debug UI models (Phase 6)
  ide_ext_bridge/      WB RPC host side, contribution registries, extension host supervisor (Phase 4+)
  ide_platform/        app paths, single-instance transport, OS integration, updates, secrets, native dialogs
  ide_protocol/        WB RPC schema/types, framing helpers, LSP/DAP shared JSON-RPC helpers
  ide_webview/         Phase 5 native webview embedding; Blood API plus FFI shims
tools/
  compat/              corpus manifest, extension smoke runner, output sanitizers, scorecards
  bench/               workload generators and latency harnesses
  release/             packaging, signing, update feed generation
docs/
```

Rules:

- `ide_text` depends on no UI or platform package. `ide_editor` depends on `ide_text`, `ide_config`, and `pkg/ui` primitives. Workbench packages may depend on editor and domain packages, never the reverse.
- `apps/ide` is the only place that wires concrete implementations together. Tests instantiate packages directly with fakes.
- New OS-specific code belongs in an upstream Blood package (`pkg/ui`, `pkg/pty`, new `pkg/ui.webview`, etc.) or `ide_platform` FFI, in Blood where possible. Native C/Objective-C shims are allowed only as platform bindings behind Blood APIs, following the pattern used by `pkg/ui` and `pkg/pty`. No TypeScript, Rust, or C application logic.
- Reused upstream packages: `ui`, `ui.app`, `ui.terminal`, `ui.desktop` (where supported), `pty`, `watch`, `walk`, `fuzzy`, `jsonrpc`, `regex`, `syntax`, `diff`, `zip`, `bsqlite` (if needed), and `tree_sitter` once its alpha status and Blood external scanner are acceptable. `std.json` is strict JSON; JSONC is ours.

## 5. Workbench core

### 5.1 State and update loop

The UI is immediate-mode: `draw(view, state)` renders the current state; input becomes a message; `update(state, msg)` mutates state, runs commands, and invalidates affected regions. Domain services hold state that outlives a frame (documents, tabs, sessions); the view model stores only layout, focus, scroll, and transient interactions. Stable string keys identify nodes so the UI runtime keeps focus and scroll state across frames.

Workbench state includes:

- layout tree (activity bar, sidebar, editor group(s), panel, status bar), visibility, sizes, maximized state;
- open editors, active editor, preview editor, per-editor view state references;
- active overlays: command palette, quick open, go-to-line, dialogs, notifications;
- focus owner and focus-restore stack;
- configuration snapshot and context-key snapshot used for enablement.

Persistent view state (cursors, scroll, folds) lives with the document/editor session, not in the UI runtime, so it survives tab switches.

### 5.2 Commands

Commands are the only way user-visible behavior is invoked. Sources — menus, keybindings, command palette, quick open, editor actions, tests, CLI requests, and (later) extension API calls — all go through one `CommandService`.

A command registration contains:

- `id`: namespaced string. Use the **exact VS Code command ID** for every command that corresponds to one (tracked in `tools/compat/command_map.json`). Internal-only commands use a `bloodIde.` prefix and never reuse a VS Code ID.
- `title`, `category`, `enablement` (a `when` clause), `palette` visibility;
- a handler that receives validated arguments and a workbench context, returns `Result<CommandResult, CommandError>`, and may start async jobs;
- default keybindings and menu placements as separate registrations, so user keybindings can override them.

Handlers never touch widgets directly. Results that affect UI are posted as messages or applied through services. Errors become notifications and logs; unhandled traps are caught at the command boundary where the language allows and always leave documents in a consistent state.

### 5.3 Context keys and `when` clauses

A `ContextKeyService` holds the values that enablement and keybindings depend on, for example:

`editorFocus`, `textInputFocus`, `editorLangId`, `resourceExtname`, `resourceFilename`, `isDirty`, `readOnly`, `sideBarVisible`, `panelVisible`, `panelFocus`, `terminalFocus`, `inQuickOpen`, `inCommandPalette`, `workspaceTrusted`, `isInDiffEditor`, `suggestWidgetVisible`.

Values update synchronously with focus and editor state changes before the next key event is processed. The `when` expression parser supports `!`, `&&`, `||`, parentheses, comparisons (`==`, `!=`), regex match (`=~`), `in` / `not in` against arrays, and dotted keys. Missing keys evaluate falsy rather than erroring. Parsing is total and cached; evaluation never fails at dispatch time. Language ids, context-key names, and precedence rules are tested against VS Code fixtures.

### 5.4 Configuration

`ConfigService` is the single source of truth for settings. It layers VS Code-compatible sources and resolves the effective value with an `inspect(key)` API returning default, user, workspace, folder, language-specific values, and the winning source. Precedence and language overrides follow VS Code's documented rules and are verified by a fixture matrix against VS Code `1.136.x` outputs; the service does not re-derive precedence ad hoc in features.

- **JSONC layer:** `ide_config` implements a lossless-enough concrete syntax tree: byte spans, comments, trailing commas, duplicate keys (last wins, warning), and recoverable syntax errors. Valid top-level entries remain usable when one entry is malformed. Settings writes replace the smallest node that covers the changed value, preserving comments and formatting; if the document is too malformed to edit safely, the service falls back to a validated full rewrite **only after user confirmation**.
- **Registry:** each setting declares key, type, default, scope (application, machine, window, resource, language-overridable), enum/allowed values, description, and restart requirement. Built-in descriptors live in Blood data; extension-contributed configuration joins the same registry in Phase 4/5.
- **Scopes and security:** executable paths (`blood.lsp.path`, terminal profiles) are machine-scoped and ignored from workspace settings unless the workspace is trusted; in the MVP `blood.lsp.path` is user-scope only.
- **Change propagation:** on file change, reparse, diff effective values, and emit targeted change events. Only affected subsystems recompute. `files.exclude` changes refresh the tree; editor settings update open view models; theme changes trigger a palette rebuild.

### 5.5 Keybindings and input dispatch

Input flows through fixed stages, mirroring the behavior users expect from VS Code:

1. **Composition and raw control** — active IME composition, terminal, and text input consume keys they own (text, Backspace, arrows in an open completion list).
2. **Widget-local handlers** — completion popup, find widget, palette, tree type-ahead. `Escape` always bubbles to close the topmost overlay and restore focus.
3. **Editor command map** — unhandled editing keys (plain characters, Enter, Tab, arrows) become editor commands.
4. **KeybindingService** — matches the key event against resolved keybindings for the focused context. A binding has key/chord, platform (`win`/`mac`/`linux`), `when`, source, and optional arguments. Resolution order follows VS Code semantics: default < user < profile/workspace layers where applicable, later entries override earlier ones, platform-specific entries beat generic ones, and only bindings whose `when` is true participate. If several match, the highest-precedence rule is dispatched.
5. **Menu accelerators / OS defaults** — remaining keys go to the UI shell.

Key matching uses a normalized `KeyChord` (modifiers + logical key, with physical `code` fallback for layouts where logical key is unavailable or for bindings that specify `code`). `Mod` maps to Ctrl on Windows/Linux and Cmd on macOS; Ctrl and Cmd remain distinct. Chords are a small state machine: after a prefix matches, the status bar shows the pending chord and the next key must complete or cancel it.

The MVP ships only the built-in keymap. The parser for `keybindings.json` (Phase 2) produces the same resolution entries, including `-command` removals, platform fields, `when`, and arguments. Keybindings never execute arbitrary code; they invoke registered commands.

### 5.6 Menus, palette, and quick open

Menus and the command palette are generated from command metadata and placements, filtered by `when` clauses, so a command never appears in one surface but silently fails in another. The palette ranks recently used commands first on an empty query and fuzzy-matches title and category. Quick open uses `pkg/fuzzy` over the path index with recency boost and basename preference. Both are keyboard-driven overlays over the workbench, not native menus; native macOS menu integration (Phase 2) mirrors the same model.

### 5.7 Themes and token styling

A theme is a set of semantic UI colors plus a token-color resolver. Core widgets reference semantic slots (`editor.background`, `sideBar.background`, `list.hoverBackground`, `statusBar.foreground`, ...), never raw colors. Token styles are resolved from syntax scopes (TextMate names or built-in token kinds) and merged with diagnostic, semantic-token, and selection decorations in a fixed priority order. Theme changes rebuild the style table and repaint; they never rebuild documents.

## 6. Text and document model

`ide_text` is the foundation everything else trusts. It is independent of the editor widget and directly models the concepts exposed by VS Code's text document API.

### 6.1 Representation

- **Buffer:** a piece tree (or equivalent chunked rope) over immutable chunks: original file data plus inserted text. Nodes aggregate byte length, line count, and UTF-16 length so edits and position conversion are O(log n). The buffer stores UTF-8 with canonical `\n` line endings.
- **Document metadata:** URI, language id, encoding (UTF-8 / UTF-8 BOM now; more later), EOL mode (LF/CRLF), version/revision counter (`u64`), saved revision/content marker, dirty flag, read-only/flags. Loading converts CRLF/CR to canonical `\n` and records the detected EOL; saving converts back. Mixed-EOL and default-EOL detection are tested against VS Code fixtures.
- **Positions:** `Position { line: u32, character: u32 }` with zero-based line and **UTF-16 code-unit** column, matching VS Code and LSP's default. Internally offsets are byte offsets that always fall on UTF-8 scalar boundaries. Conversions live in one module with property tests over ASCII, CJK, emoji, combining marks, and invalid-position clamping. `Range` is ordered start/end; selection is `{ anchor, active }` so direction is preserved.
- **Edits:** `TextEdit { range, new_text }` plus source/transaction metadata. A transaction carries `base_rev`; applying it to a different revision is rejected or rebased explicitly by the caller. Multi-edits are validated for overlap and order, then applied atomically (no intermediate version is observable). Indentation, EOL changes, and replace-all use one transaction.
- **Invalid input:** offsets in the middle of a UTF-8 sequence are impossible to construct through the API; raw LSP positions are clamped to valid line boundaries before use. `Position.character` beyond a line's UTF-16 length clamps to line end, including when it lands inside a surrogate pair (round to a boundary). These rules have exhaustive tests.

### 6.2 Line index

A line index maps line numbers to byte start offsets and supports offset-to-line queries. It is updated incrementally on edit: only the affected span is re-scanned, and only the changed line count shifts the tail. It treats only `\n` as a line break because the buffer is canonical; lines never include the newline. Searching for a line ending, CRLF conversion, and final-newline enforcement belong to serialization, not the line index.

### 6.3 Undo and redo

Undo history stores transactions as inverse operations plus selection snapshots and a stop reason (`typing`, `command`, `save`, `external`). Typing bursts merge only when text is contiguous, of the same kind, and within a time window; commands and paste always create a stop. Undo/redo never crosses a document identity change (Save As keeps history; external full reload clears it after confirmation or keeps it only if edits were rebased safely). Undo after Replace All restores the entire replacement in one step. History is bounded by operation count and memory estimate, dropping oldest entries first.

### 6.4 Markers and decoration layers

`MarkerService` stores diagnostics per document keyed by owner (`blood-lsp:<server>`, `blood-check`, ...), each with range, severity, message, source, related information, and optional tags. Document content changes shift marker ranges through edits; stale markers from old versions are replaced, not merged.

Decorations are computed layers on top of the document:

| Layer | Source | Visual |
|---|---|---|
| Syntax tokens | `pkg/ide_syntax` with `pkg/syntax` now, TextMate and tree-sitter later | Foreground color and font style |
| Semantic tokens | LSP | Overrides syntax foreground/style |
| Diagnostics | LSP, Blood tools | Squiggles, gutter glyphs, overview markers (Phase 2) |
| Search matches | Find widget, selection | Background highlight, current match stronger |
| Editor state | Selection, current line, word occurrences, bracket pairs | Background and outline decorations |
| SCM / debug (later) | Git diff, breakpoints, stack frame | Gutter and line decorations |

Each layer is immutable per version, referenced by `(document, revision)`, and recomputed lazily. The renderer merges the few layers that intersect the visible viewport; it never builds a per-character scene graph for the whole file.

## 7. Code editor engine

The code editor is an app-owned Blood module (`ide_editor`) built directly on `pkg/ui` drawing primitives. `ui.editor` is a plain multiline text widget; Phase 0 verifies which lower-level pieces (IME input sink, text measurement, scroll container behavior) are reusable, but the editor's document, layout, decorations, and input model stay ours. [ADR 0002](adr/0002-native-ui-and-editor-engine.md) records why.

### 7.1 View model

An editor view binds `(Document, view state, decorations)` and owns:

- selection set (MVP: exactly one selection; the API is designed for many from the start);
- scroll position in pixels, viewport size, fold state;
- a `VisualLineMap` that maps visual lines to document lines, hiding folded regions and (Phase 2) expanding wrapped lines into segments;
- cached font metrics (line height, ascent, tab width, glyph advances for the active font);
- per-line layout cache keyed by `(revision, line, layout-affecting settings)` for the visible window plus overscan.

Opening a document does **not** lay out the whole file. The editor lays out only visible lines plus a small overscan; scrolling lays out newly visible lines on demand. Large-file mode disables expensive layers (LSP, semantic tokens, word completion, full-document tokenization) but keeps editing, viewport rendering, and current-line syntax coloring.

### 7.2 Rendering

Each frame renders only the viewport:

1. Compute visible visual lines from scroll, viewport height, and line height.
2. For each visible line, merge intersecting decoration layers into ordered runs (text, foreground/background, underline/squiggle, selection, cursor).
3. Lay out runs: expand tabs to tab stops, group grapheme clusters (combining marks, ZWJ sequences, flags, variation selectors), measure with cached font metrics, map UTF-16 columns to x positions. Wide glyphs occupy two cells; clusters are never split by cursor movement.
4. Emit clipped `pkg/ui` paint primitives: text runs, rectangles for backgrounds/selection/squiggles, cursor rectangles, and gutter decorations. No retained node per token or character. Content is clipped to the editor rectangle so horizontal overflow never paints over the sidebar.
5. Draw overlays (find widget, completion popup, hover, IME preedit) as ordinary views above the editor, each with stable IDs and accessible roles.

Caret blinking is time-driven only while the window is focused and the editor is active; blinking repaints the caret region, not a full workbench rebuild when the UI runtime allows partial invalidation. Long lines are clipped and laid out in chunks; soft wrap (Phase 2) operates on the same visual-line model rather than a parallel code path. A minimap (Phase 6) is a low-detail secondary renderer over the same layout cache and decoration layers; it reads the document and layout but never triggers full layout or blocks the main editor.

### 7.3 Input and IME

Text input goes through one editing pipeline:

```
key / pointer / IME event
  └─▶ editor input controller (completion, find, snippet sessions get first refusal)
        └─▶ command or direct edit intent
              └─▶ transaction on Document (validated, one revision)
                    └─▶ selection change, marker shift, layer invalidation, reveal caret
                          └─▶ repaint
```

- The editor uses a native IME-capable input sink (the mechanism `pkg/ui` fields use, verified in Phase 0). During composition, preedit text is drawn as an underlined overlay and no document edit occurs until commit/cancel. No shortcuts fire while composition owns the key.
- Selected text, auto-closing pairs, surrounding-pair deletion, indent/outdent, drag-move, and clipboard actions are editor commands producing transactions; each gets dedicated tests.
- Pointer handling: hit-test line and column from the layout of the clicked visual line; drag selects with scroll autoscroll; double/triple click select word/line; Ctrl/Cmd-click maps to go-to-definition.
- Key auto-repeat follows OS repeat events. Input events are timestamped so the benchmark harness can measure event-to-paint latency.

### 7.4 Folding and wrapping

Folds are ranges of hidden lines supplied by LSP folding ranges, syntax, or indentation (later). The `VisualLineMap` converts between visual and document lines; navigation commands skip hidden lines, selections may span folds, and edits that touch a fold recompute or drop only affected folds. Soft wrap splits a document line into multiple visual lines at word/character boundaries with continuation indent; all caret and selection math uses the visual line's segment offsets, not assumed one-line-per-row.

### 7.5 Completion and snippets

Completion is source-based:

```
CompletionSource: {
  trigger_characters, activation_chars,
  complete(document_snapshot, position, context, cancel) -> CompletionList
}
```

**As built (Phase 2):** there are two sources, the words of the file (`apps/ide/suggest.blood`) and the language servers (`complete.blood`), and both fill the same list. The servers are asked 60 ms after the first letter of a name, or after a character they named. The words only show when no server has something, or when none has answered after 600 ms. An answer counts as long as the caret is still in the same word; then what is typed in the meantime narrows the list, and a server that said its list is not whole is asked again. What else an entry changes, such as an import, is asked for when it is taken, and only carried out while the text around the entry is still the same. The description of the chosen entry (`about.blood`) is asked for once it has been chosen for 120 ms, and how a function is called (`calls.blood`) after a mark that the server named, and then again whenever the caret rests in another place, until the server says that there is no call.

The MVP registers only `WordCompletionSource` (identifier scan in the active document, 2-char minimum, fuzzy ranked, cached per revision). The popup, commit, cancellation, and ranking are source-independent so an LSP completion source and extension-provider source plug in later without rewriting the widget. Internal completion items carry insert range, label, kind, detail, sort/filter text, optional additional edits, and optional command. Accepting always edits against the revision the list was computed for; if the revision changed incompatibly, the list is re-requested instead of applying stale edits.

The snippet engine expands TextMate-style snippets: `$n`, `${n:placeholder}`, `$0`, `${n|a,b|}`, and built-in variables (`TM_FILENAME`, `TM_SELECTED_TEXT`, etc.). MVP expands simple snippets (tabstops and placeholders accepted in order). Snippets of language servers can also have choices, of which the first is put in, and places inside of places, which are plain text, because they are gone once the outer one is typed over; variables only give their default. Linked placeholder mirroring, a list for choices, and regex transformations arrive later in Phase 2. Snippet sessions are editor input modes, not document features.

### 7.6 Find and replace

Find runs over the in-memory buffer snapshot with a cancellation token and chunking so typing is never stalled. Literal and regex modes use `pkg/regex` through a thin wrapper; invalid patterns return an error without changing selection. Replacement expands capture references in regex mode, computes all edits against one revision, and applies them as one transaction. Match highlighting is a decoration layer.

## 8. Workspace, files, and search

### 8.1 File and URI model

`FileService` exposes read, write, directory listing, create, rename, delete-to-trash, stat, and watch over canonical URIs. Schemes in the MVP: `file` and `untitled`. Paths are normalized and canonicalized; Windows and macOS case behavior follows the volume (probe, do not assume), and symlinks are resolved at open time while the displayed path remains the user's spelling. Unicode paths are tested on all platforms. Network shares and virtual file systems are later; the URI abstraction keeps them possible.

Open documents have one canonical identity. Opening an already-open file focuses its tab regardless of path spelling, symlink, or Windows case. Rename updates the identity of open documents and their tabs atomically; a rename failure leaves everything unchanged.

### 8.2 Atomic writes and self-write suppression

Saving writes the encoded bytes to a temporary file in the **same directory**, flushes file data, preserves mode/ACL where practical, and replaces the destination using the platform's atomic replace primitive (`ReplaceFile`/`MoveFileEx` on Windows, `rename` on POSIX). If atomic replace is unavailable, the save fails visibly rather than truncating the original. The document becomes clean only after the write succeeds and the saved revision is recorded; edits made during the save keep it dirty.

The file watcher will report our own write. `FileService` records pending self-writes by canonical path and content hash/revision; watcher events matching a completed self-write are ignored. Everything else is treated as an external change: re-read, compare content hash, reload silently if clean, prompt if dirty. This prevents reload loops and false conflict prompts.

### 8.3 File tree and path index

The Explorer reads one directory at a time (lazy), caches listings by directory and watcher generation, and sorts with directories first. Exclusion uses a compiled glob matcher compatible with the supported `files.exclude` semantics. Huge directories are paged/virtualized; a directory with 100k children must not block the UI.

A background **path index** walks the workspace for quick open, respecting excludes, symlink-loop protection, and cancellation. First paint does not wait for it: quick open shows partial results while indexing and marks the live count. The index updates from watcher events and periodic reconciliation. Content search (Phase 2) does not start until the path index is warm, then scans files in chunks with a bounded queue and streams results; `*.min.js`-style binary/large heuristics and user excludes are configurable. An on-disk n-gram index is a later optimization only if benchmarks require it.

### 8.4 Workspace service and trust

`WorkspaceService` owns folders (one in the MVP; many from Phase 3), names, ordering, and trust state. Workspace trust is an explicit security boundary (Phase 3): a `TrustService` decides whether tasks, workspace-defined executables, and extensions may activate. Services that can execute workspace-controlled behavior ask it before starting and subscribe to trust changes; they must not each invent their own trust check. The trust state and prompt UI are per workspace, stored locally.

## 9. Language intelligence

### 9.1 Language registry and LSP clients

A `LanguageRegistry` maps language IDs to file associations, display names, language configuration (brackets, comments, auto-closing pairs, word pattern), and syntax/tokenization sources. Syntax highlighting is local: `pkg/syntax` for the languages it knows, small lexers of our own in `pkg/ide_syntax` for others such as PHP, Vue, HTML and CSS, and TextMate grammars for the rest (Phase 2); tree-sitter later. All of them give the same spans, so that the editor does not know which one colored a line. It keeps one `ide_syntax.Lexer` for the start of each line, which also says whether the line belongs to markup, a script, a style or PHP. Semantic intelligence comes from language servers.

Which server belongs to a language is data too: the names of its program, its arguments, the files that mark the root of a project (`package.json`, `tsconfig.json`, `composer.json`, `workspace.blood`), and how to install it. The app looks in the project first (`node_modules`, from the file up to the open folder), then in npm's global folder and on `PATH`. The list is `apps/ide/servers.blood`.

The servers for JavaScript, TypeScript, CSS, HTML and JSON also come with the app, in the folder `servers` beside the program. `tools/servers/build.mjs` makes that folder from fixed versions with known hashes: TypeScript 7, which is a program of its own, one script for each of the others, Node.js to run them, and the schemas for `package.json` and `tsconfig.json`. They run where the user was not asked, said no, or has no server of their own. After a yes the project's own comes first. They never run code of a project: TypeScript's starts a program that `tsconfig.json` names only when the client sends `runExternalCode`, which the app does not. The server for JSON may not open anything by itself. It asks the app for each schema, and gets only files of the open folder.

A server can run code of the project even when it is installed elsewhere: TypeScript's loads `node_modules/typescript`. So no server starts in a folder before the user agreed to it for that folder or one above it (kept in `folders.json` beside the session), unless it never runs project code, as `blood lsp` and those that come with the app. Workspace trust (8.4) takes this over in Phase 3.

On Windows the programs that npm installs are `.cmd` files, which Blood refuses to start, for good reasons. For those packages the list names the script, and the app starts Node.js with that file, by its full path. TypeScript from version 7 on is a program of its own and needs no Node.js. It never goes through `cmd.exe`.

Vue needs two servers that work together: its own, and TypeScript's with a plugin, with the app passing messages between them (`tsserver/request` and `tsserver/response`). A Vue file belongs to TypeScript's server, which gives errors in the code, help and definitions; Vue's runs beside it and gives the outline and errors in templates and styles. The plugin does not work with TypeScript 7 yet, so both use the nearest TypeScript of the Vue project, and that is then used for all JavaScript and TypeScript in the open folder, also in packages that bring TypeScript 7.

Settings will be able to change or add a server, from the user's own file only. Blood's server is an entry like the others.

`LanguageService` supervises one client per server instance and workspace scope. Several run side by side, and one that fails does not touch the others. Each client:

- spawns the server with stdio pipes, cwd at the workspace root, sanitized environment, and captured stderr to an output channel;
- performs `initialize` with client capabilities derived from what the workbench actually supports, sends `initialized`, and respects dynamic registrations and `workspace/configuration` pulls;
- negotiates position encoding (UTF-16 default, then any mutually supported encoding), document sync kind (incremental preferred, full fallback), and capabilities before enabling a feature;
- mirrors open documents with versioned `didOpen`/`didChange`/`didClose`, sends `didSave` only if requested, and relays watched-file changes when registered;
- tags every request with document revision/query generation, cancels obsolete requests, and discards responses for stale state;
- disables only the affected feature when a server lacks a capability, and restarts with capped backoff after crashes while preserving user-visible warnings and a manual Restart.

Provider interfaces (hover, definition, references, document/workspace symbols, folding, completion, signature help, formatting, code actions, semantic tokens, inlay hints, rename) are capability-gated so the registry can grow without changing UI code. Features that a server does not have stay hidden or fall back to local behavior (word completion) instead of showing empty UI.

### 9.2 Diagnostics

Diagnostics arrive per server owner via push (`publishDiagnostics`) or pull (`textDocument/diagnostic`). The client keeps one set per owner and document keyed by document version, replaces sets atomically, and drops sets older than the current version. `MarkerService` merges owners; the Problems panel reads from it. Rendering and list queries only touch visible items. Identical markers from the LSP and `blood check` may be de-duplicated for display while retaining both owners internally.

### 9.3 Tooling adapters

Commands of a language run through one process runner, with a reader for what each tool prints. Blood's came first; the scripts of `package.json` and `composer.json` follow in Phase 2. `ide_blood_tools` wraps `blood check`, `blood test`, and `blood run`:

- **Discovery:** resolve the `blood` executable from `blood.lsp.path`/PATH; report the detected version once. Toolchain mismatches with the pinned version warn, never silently block.
- **Output adapters:** structured JSON is preferred when the CLI provides it; otherwise a versioned text parser extracts path, line, column, severity, and message. Fixture tests run the adapters against recorded outputs from Blood `0.0.26`; every toolchain upgrade must pass or the adapter is updated before the compiler pin moves.
- **Process handling:** check/test run with captured output, cancellation, bounded buffers, and exit-code reporting. Run launches in a terminal so stdin works. Processes are placed in a kill-on-close job object/process group so exit never orphans children.
- **Tasks:** task definitions (built-in Blood tasks now; `.vscode/tasks.json` Phase 3) compile to the same process runner with cwd, env, problem matcher, and presentation metadata. Nothing runs automatically without explicit user action or a trusted workspace and enabled task setting.

## 10. Terminal

`ide_terminal` owns terminal profiles and sessions; `pkg/pty` and `ui.terminal` do the process and cell-grid work.

- Shell selection follows the platform: PowerShell (`pwsh`, then `powershell`, then `cmd`) on Windows; `$SHELL`, then `/bin/zsh` or `/bin/sh`, on Unix. Note that `pkg/pty` rejects `.bat`/`.cmd` as direct executables on Windows, so profiles resolve to executables and pass flags explicitly.
- The session is created lazily on first show. Resize events are debounced to the PTY size; focus changes route keys to the pane; the view is hidden, not destroyed, when the panel closes.
- Closing a session kills the process group/Job Object, waits boundedly, then force-kills; app shutdown runs the same path for every session. Session state (buffer, scrollback) lives in `ui.terminal`; workbench state only stores which sessions exist and the active one.
- Scrollback memory is bounded; idle buffers compress/detach if `ui.terminal` supports it. Large pastes are streamed with bracketed-paste handling and a size guard.
- Shell integration (OSC 133/7 cwd/command tracking), links, and find are Phase 2 features that consume the hooks `ui.terminal` already exposes.

## 11. Persistence, restoration, and recovery

### 11.1 Data locations

| Data | Location (Windows / macOS / Linux) | Notes |
|---|---|---|
| User settings, keybindings, snippets | `%APPDATA%\BloodIDE\User` / `~/Library/Application Support/BloodIDE/User` / `$XDG_CONFIG_HOME/blood-ide/User` | Plain JSON/JSONC files users can edit |
| Workspace state, caches | `%LOCALAPPDATA%\BloodIDE` / `~/Library/Caches/BloodIDE` / `$XDG_CACHE_HOME/blood-ide` | Rebuildable; may be pruned |
| Recovery snapshots, logs | `%LOCALAPPDATA%\Bloody Code\Backups` and `Logs` / `~/Library/Application Support/Bloody Code/{Backups,Logs}` / `$XDG_STATE_HOME/bloody-code/{backups,logs}` | Not in the workspace, not synced |
| Extension storage/secrets | Per extension under user data; secrets in OS credential store | Phase 5 |

### 11.2 State files

Global state (`storage.json`), per-window workspace state (`workspaceStorage/<workspace-id>/state.json`), and recovery metadata carry a schema version from day one. Writes are atomic (temp + replace). Migrations are pure functions tested against old fixtures; an unreadable or newer-version file is ignored with a warning and preserved as `.bak`, never overwritten silently. Window geometry is validated against current displays so a disconnected monitor cannot place the window off-screen. Workspace identity uses canonical folder URI plus a stable hash; two windows on one workspace use separate window-scoped state to avoid clobbering recovery data.

### 11.3 Recovery journal

After the first edit to a dirty document, the persistence worker writes a snapshot containing document identity, base saved revision/hash, full canonical text (or chunk delta for large files), cursor/selection, encoding/EOL, and a checksum. Snapshots are written every ~2 seconds of ongoing edits and on important boundaries. On launch:

- Each running app holds a lock on its own folder of snapshots and removes the folder on a clean exit. A folder whose lock is free belongs to an app that died, so its snapshots are offered.
- A snapshot restores only if it decodes, verifies its checksum, and its base revision/hash matches either the saved file or the snapshot chain recorded in the manifest. Files edited elsewhere while the app was down are shown in a recovery diff/conflict choice instead of being overwritten automatically.
- Restored documents are dirty buffers over the current disk file; the user saves or discards them. Snapshots are removed only after a successful save or explicit discard.

The snapshot format is appendable/versioned so large documents can write deltas; correctness is covered by truncation-at-every-byte fuzz tests. Recovery is not a substitute for save: it limits loss, it does not claim zero loss.

## 12. Extension architecture

This section defines boundaries that the MVP and Phase 2/3 must not violate, so later extension support is an adapter rather than a rewrite.

### 12.1 Declarative contributions (Phase 4)

A declarative extension is scanned from its VSIX manifest (`package.json` contributions) without executing code. `ide_ext_bridge` parses contributions into typed registries that existing services already consume:

- `languages`, `grammars`, `snippets`, `keybindings`, `configurationDefaults` → language/config/keybinding registries;
- `themes`, `iconThemes`, `productIconThemes` → theme service;
- `problemMatchers`, `problemPatterns` → task runner;
- `jsonValidation` → JSON schema registry;
- `localizations` → localization data.

TextMate grammars need a Blood tokenizer that models rule stacks, scope names, captures, injections, and embedded languages, plus a regex engine compatible with the grammar corpus. The engine for the built-in languages comes in Phase 2, grammars from extensions in Phase 4. A coverage spike in Phase 2 measures how much of the target grammar corpus the regex layer handles; unsupported regex features are reported per grammar, never papered over. Tokenization output feeds the same syntax decoration layer as built-in languages, and theme scope matching resolves token colors through the same style table.

### 12.2 Extension host boundary (Phase 5)

```
┌──────────────────────────── Blood workbench ────────────────────────────┐
│ Command/Config/Document/Editor/Diagnostics/Output/Terminal services      │
│                         │ WB RPC (typed, versioned)                      │
│                    ide_ext_bridge                                         │
└─────────────────────────┼─────────────────────────────────────────────────┘
                          │ framed JSON + binary blobs, local pipe/stdio
┌─────────────────────────▼─────────────────────────────────────────────────┐
│ JS extension host process (Node-compatible runtime)                       │
│  extension loader · activation graph · vscode API shim · extension code   │
└───────────────────────────────────────────────────────────────────────────┘
```

- **The workbench owns canonical state.** The extension host holds mirrors of documents, editors, and configuration. Extension edits become workspace-edit requests applied atomically by Blood; the host never mutates document storage directly. Events flow both ways with versions, so a stale host edit is rejected and the host resyncs.
- **WB RPC** is a typed, versioned protocol owned by `ide_protocol`, with request/response/notification envelopes, cancellation, progress, error codes, and capability negotiation. JSON handles structured data; buffers above a threshold travel as length-prefixed binary blobs referenced by ID to avoid base64 copies for large files. Every message is schema-validated on the Blood side; handler panics/errors map to RPC errors, not workbench crashes.
- **API mapping.** `ide_ext_bridge` implements the main-thread side of the VS Code API: commands, configuration, documents/editors, workspace edits, diagnostics, language features, window/quick-input/status/output/terminal, decorations, tree views, webviews, SCM, tasks, debug, tests, notebooks. Each area has an explicit coverage table and corpus tests. Unsupported API calls throw a well-formed "not supported by Blood IDE" error that the compatibility harness records; they never silently no-op.
- **Activation and lifecycle.** The supervisor resolves activation events (`onLanguage`, `onCommand`, `workspaceContains`, `onView`, ...), extension dependencies, and `extensionKind` for the single local host. Extensions activate lazily after workspace trust, with timeouts for activation and a quarantine state after repeated crashes. Restarting the sidecar re-sends open documents and registrations; the editor never loses text.
- **Native modules.** Many extensions ship native `.node` modules built for VS Code's Node ABI. The Phase 5 runtime choice therefore evaluates a Node-compatible runtime with matching ABI (for example Electron in `ELECTRON_RUN_AS_NODE` mode) against stock Node, and the corpus explicitly tracks native-module extensions. The choice is recorded as an ADR before implementation.
- **Host strategy.** The Phase 4/5 spike compares (a) reusing the MIT-licensed Code-OSS extension host with a Blood main-thread adapter, (b) integrating Theia's EPL-2.0 plugin host, and (c) a compatibility shim over a Node runtime. The boundary above is intentionally independent of that choice: whichever host runs extension code, it talks to the workbench only through WB RPC.

### 12.3 Webviews (Phase 5)

Webviews are the one place where HTML/CSS/JS from extensions must render inside the workbench. The core workbench does not use web tech; webviews are sandboxed guest surfaces embedded in a reserved rectangle.

- A new Blood package (`pkg/ui.webview` / `ide_webview`) embeds the platform web engine: WebView2 on Windows, WKWebView on macOS, WebKitGTK on Linux. `pkg/ui` gains a native child-surface slot that tracks rectangle, clipping, visibility, z-order, focus, and input routing, using composition where possible and a clipped child window as fallback. A Phase 4 spike must prove this embedding on each 1.0 OS before Phase 5 commits to webview-dependent corpus targets.
- Each webview has a unique ID, its own cookie/storage partition, CSP injected according to VS Code's webview rules, no Node integration, no access to arbitrary local files, validated `postMessage` payloads, and local resources served only from allowed roots (`asWebviewUri`). `enableScripts`, `retainContextWhenHidden`, find, and state persistence follow extension API semantics.
- Theme variables and high-contrast support are injected via the standard webview CSS variables. Webview failure (renderer crash, unresponsive page) is contained to its rectangle with a reload action; it cannot block the workbench.

### 12.4 Debug, SCM, tasks, and tests

These features are built as workbench services with their own models and UI, then exposed to extensions through the API bridge; they never depend on extension-provided UI to function. A DAP client (`ide_debug`) manages debug sessions over stdio/TCP with the same cancellation, versioning, and process hygiene as LSP. Source control (`ide_scm`) uses a provider abstraction: a built-in Git provider (using `git` plumbing where read-only `pkg/git` is insufficient) and later extension providers coexist. Tasks and tests reuse the process runner and problem matcher.

## 13. Platform, CLI, and updates

- **CLI.** `blood-ide` parses args, resolves paths, and either starts a window process or asks the broker to route the request. The optional `code` shim is the same binary under another name with VS Code-compatible flags (Phase 3). Flags that open files wait for the editor to resolve them before exit unless they need a running window; `--wait` holds the client connection until the target tab closes.
- **Single instance and IPC.** The broker listens on a per-user local endpoint (Unix domain socket in the runtime dir with user-only permissions; named pipe with a user-only ACL on Windows). Messages are length-prefixed, versioned, size-limited, and authenticated by peer credentials or a per-user secret stored in the user data directory. The endpoint is never a TCP port. Stale endpoints are detected and replaced safely.
- **OS integration.** File associations, "Open with", recent documents, taskbar/dock progress, and URI handling go through `ide_platform`. The `blood-ide://` scheme is registered from Phase 3; the `vscode://` scheme is not hijacked while VS Code is installed. macOS app-menu integration and open-file events are Phase 2/3.
- **Platform gaps in upstream packages.** `ui.desktop` currently returns Unsupported for some Linux integrations and Windows notifications/credential storage. `ide_platform` fills these behind Blood APIs (FFI shims where OS APIs are required) or uses in-app fallbacks (for example an in-app file picker) until the upstream package supports them. The MVP only needs file dialogs on the Gate 0 OS, which Phase 0 verifies.
- **Updates.** The updater downloads packages over OS-native TLS, checks the release channel/version, and verifies signatures before staging. Staged updates install on next launch or after an explicit restart with no unsaved work; a failed health check rolls back to the previous version. Blood's `std.crypto`/TLS are unaudited at baseline, so production update and registry traffic must use OS trust APIs (or wait for an audit). No update is installed silently while dirty editors exist without a save/discard decision.

## 14. Security and privacy

**Threat model.** Untrusted workspace contents (settings, tasks, files, repositories), untrusted extensions, webview content, compromised update/registry responses, other local users, and accidental data leakage through logs or crash reports.

| Area | Controls |
|---|---|
| Workspace execution | Workspace trust gate; no automatic task/extension activation from an untrusted folder; machine-scoped executable settings cannot be overridden by workspace files |
| Extensions | Separate process, RPC validation, explicit installs only, no silent recommendation installs, activation timeouts and crash quarantine; Node runtime is not an OS sandbox, so workspace trust and install consent are the primary boundaries |
| Webviews | Engine sandbox, CSP, per-view storage partition, no Node integration, restricted local resource roots, message validation, isolated failure |
| Registry and updates | OS-native TLS; checksum verify for registry artifacts; signed packages and platform signature checks for updates; staged rollout and rollback; no unaudited Blood crypto/TLS in production paths |
| File operations | Atomic writes, canonical path checks, no path traversal from archive entries or webview URIs, symlink-aware resource roots, delete-to-trash confirmation |
| Secrets | OS credential store (Keychain, Credential Manager/DPAPI, libsecret); never in settings JSON, logs, workspace state, or recovery files |
| Local IPC | Per-user endpoint, peer verification, bounded framed messages, schema validation |
| Privacy | No telemetry in the MVP; opt-in crash reporting later; logs exclude file contents and redact home paths and tokens in support bundles; LSP tracing is opt-in |
| Supply chain | Pinned Blood toolchain and packages, lockfiles, license inventory, pinned extension-host runtime with notices, SBOM per release |

Architectural rules that back the table: no service logs raw document text unless the user explicitly enables protocol tracing for that channel; diagnostics and error messages are treated as untrusted display strings (sanitized before terminal/HTML contexts); archive extraction (VSIX, updates) validates paths, sizes, entry counts, and compression ratios.

## 15. Errors, logging, and diagnostics

- Fallible operations return Blood `Result` types with structured error kinds; UI code converts them to specific user messages. Panics/traps are bugs and are investigated, not used for control flow.
- Each subsystem writes to a named output channel and a rotating log file with a level. Users can raise levels per subsystem for a session. Log lines are structured (timestamp, category, level, job/request id) so support bundles are searchable.
- Every RPC request has an ID and deadline where applicable; late responses are logged as protocol warnings and ignored.
- A self-diagnostics view (Phase 2) shows process IDs, memory, LSP server state, watcher counts, and recent UI-thread block warnings. Performance marks wrap command dispatch, frame draw, document open, and protocol round trips; the benchmark harness consumes the same marks.

## 16. Testing architecture

| Test type | Scope | How |
|---|---|---|
| Unit | `ide_text`, undo, JSONC, when clauses, keybinding resolution, path/URI, recovery codec, snippet parser, output adapters | `blood test`; property tests for buffers, positions, JSONC errors, when truth tables, and recovery truncation |
| Protocol conformance | LSP client lifecycle and features; WB RPC schema; later DAP | Scripted fixture servers with recorded sessions; version/cancellation/crash cases; fuzzed frames |
| Headless UI | Palette, quick open, tabs, find, prompts, tree, focus, accessibility labels | `ui.FakeShell` / scene tests with the real view and update functions; assert state and accessibility tree |
| Golden frames | Editor rendering, decorations, themes, layouts | Headless render to image and compare with tolerance; catches clipping, cursor misplacement, glyph width errors |
| Compatibility corpus | Settings/keybindings/CLI behaviors, declarative contributions, extension activation and smoke commands | `tools/compat` runner, per-OS nightly runs, JSON scorecards; compare against recorded VS Code reference runs where feasible |
| End-to-end | Packaged app: install, launch, edit, save, terminal, crash recovery, update | OS automation on the Gate 0 OS first; all OSes from Phase 2 |
| Performance | All budgets in [mvp.md](mvp.md) and roadmap gates | Bench harness with generated workloads on dedicated reference runners; blocks >10% regression |
| Security | Archive handling, webview isolation, CSP, IPC permissions, fuzz | Unit/negative tests plus review before Phase 5/7 gates |
| Soak | Multi-day edit/search/LSP churn, terminal output floods, repeated restarts | Nightly/periodic runs that assert bounded memory, no file descriptor leaks, no orphan processes |

CI builds and tests every package with the pinned Blood toolchain on the target OS first, then compile/tests on the other desktop OSes. Toolchain upgrades run in a dedicated branch that must pass unit, protocol fixture, golden-frame, and benchmark suites before the pin moves.

## 17. Evolution rules

- **Version everything that crosses a boundary or survives a restart:** WB RPC, LSP/DAP envelope metadata we add, state files, recovery snapshots, command/API coverage manifests, grammar/theme caches. Readers reject unknown newer versions safely.
- **Adapters at the edges.** Changes in `pkg/ui`, `pkg/syntax`, `blood lsp` output, or extension-host internals are absorbed in one wrapper package, not spread across features.
- **No speculative generality.** The architecture prepares seams for multiple cursors, split views, extension providers, and multi-root workspaces; it does not implement unused modes early.
- **Revisit points.** After Phase 2, re-evaluate in-process worker pool vs dedicated search/index process; after the Phase 4 webview and host spikes, finalize `ide_webview` and host runtime; after Phase 5, re-baseline the VS Code API version and CI corpus.
