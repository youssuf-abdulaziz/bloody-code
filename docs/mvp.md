# MVP Specification — Phase 1

**Working name:** Blood IDE `0.1.0`  
**Goal:** a native, single-folder code editor, good enough for small-to-medium projects without VS Code, with Blood as the first language it understands.  
**Reached compatibility level:** [D0 Core](compatibility.md#level-d0--core).

> **Since 2027-01-01** Bloody Code is for every language that VS Code supports, not mainly for Blood. This page stays as the record of what Phase 1 promised: the editor itself, with Blood as the first language it understands. The other languages come first in [Phase 2](phase-2/README.md). Nothing on this page limits them.

The MVP is a **closed list**. Anything not on this page is Phase 2 or later. New requests displace an existing MVP item or wait.

## Target user and jobs

**Primary user:** a Blood developer on Windows, macOS, or Linux who wants a fast native editor with excellent Blood support and a built-in terminal.

| Job | MVP outcome |
|---|---|
| "I want to open my Blood project and get oriented quickly." | Open folder, fast tree, quick open, restore last session |
| "I want to write Blood code comfortably." | Responsive editing, indentation, brackets, comments, highlighting, find/replace, undo/redo, word completion |
| "I want to know when my code is wrong without leaving the editor." | Live `blood lsp` diagnostics, hover, go-to-definition, Problems panel |
| "I want to run checks, tests, and my program." | Blood check/test/run commands, Output panel, integrated terminal |
| "I don't want to lose work." | Atomic save, dirty prompts, external-change handling, crash recovery |
| "I want it to feel like the editor I already know." | VS Code default shortcuts and command palette for the supported command set |

## Workbench layout

```
┌─────────────────────────────────────────────────────────────────────────┐
│ File  Edit  Selection  View  Go  Run  Terminal  Help                    │  menu bar (in-window)
├────┬──────────────────┬─────────────────────────────────────────────────┤
│ Ex │ EXPLORER         │  main.blood  ●   │  lib.blood  ×  │             │  tabs
│ pl │ ▾ src            ├─────────────────────────────────────────────────┤
│ or │     main.blood   │  1  fn main() {                                 │
│ er │     lib.blood    │  2      let x = 1 + 2                           │  code editor
│    │   README.md      │  3      x                                        │
│ Ru │                  │  4  }                                           │
│ n  │                  │                                                 │
├────┴──────────────────┴─────────────────────────────────────────────────┤
│ Problems  Output  Terminal                                             ×│  panel
│ src/main.blood:4:5  error: ...                                           │
├─────────────────────────────────────────────────────────────────────────┤
│ ⚠ 0  ⓧ 1 │ main.blood │ Ln 4, Col 5 │ Spaces: 4 │ UTF-8 │ LF │ Blood │ Check │
└─────────────────────────────────────────────────────────────────────────┘
```

| Region | MVP contents |
|---|---|
| Menu bar | In-window text menus: File, Edit, Selection, View, Go, Run, Terminal, Help. Every item dispatches a registered command. macOS native app-menu integration is Phase 2. |
| Activity bar | Explorer, Run (Blood actions), Settings at the bottom. Search and Source Control icons arrive in Phase 2/3. |
| Sidebar | Explorer view with workspace name, file tree, and four inline actions: New File, New Folder, Refresh, Collapse All. |
| Editor area | One editor group, tab strip with dirty dots and close buttons, overflow handling for many tabs, empty-state welcome view. |
| Panel | Problems, Output (one "Blood" channel + one per running check/test), Terminal. Panel can be resized, toggled, and maximized. |
| Status bar | Problems counts (click opens Problems), active language, cursor line/column, indentation, encoding, line ending, active Blood check status. |
| Overlays | Command palette / quick open, "Go to Line" input, save-changes dialog, conflict notification, crash-recovery banner, settings page. |

Window chrome uses the standard OS title bar. Custom title bars, zen mode, and split editor groups are Phase 2.

## Functional scope

### 1. Startup, workspace, and files

- Launch with no arguments shows **Welcome**: recent workspaces, Open Folder, Open File, keyboard shortcut hints.
- Launch with a file path opens that file in a lightweight window; launch with a folder path opens the workspace.
- Open Folder / Open File via native OS dialogs (`ui.desktop`) and menu/palette commands. `.code-workspace` files are not parsed in MVP.
- Single-folder workspace only. The Explorer header shows the folder name; `.vscode` is visible unless excluded.
- File tree: lazy directory loading, directories first then files, natural case-insensitive sort (case-sensitive tiebreak), symlinks shown but not followed for expansion, and VS Code-compatible default `files.exclude` plus the workspace's supported `files.exclude` keys.
- File operations: create file, create folder, rename (inline), delete to OS trash with confirmation, reveal in file manager, copy path, Copy Relative Path, Refresh.
- Explorer ignores `.git` by default. Performance with `node_modules`-sized directories depends on lazy loading, not on special-casing.
- Opening a binary file (NUL bytes in the first 8 KB) shows "The file is not displayed because it is binary" instead of a corrupted editor.
- Files larger than 20 MB prompt before opening and open in **large-file mode**: editing and highlighting enabled, word completion, Replace All, and LSP features disabled until reopened normally. Files up to 10 MB must open normally within budget.
- Invalid UTF-8 shows a clear error with a "Reopen as UTF-8 (replacement characters)" option; encoding conversion is Phase 2.

### 2. Tabs and editor model

- One editor group. Tabs for open documents, active-tab highlight, dirty indicator, middle-click close, `Mod+W` close, Ctrl+Tab / Ctrl+Shift+Tab cycles most-recently-used order.
- A tab shows a preview state when opened from single-click in the tree or quick open; it is replaced by the next preview and becomes permanent on edit or double-click. (This keeps tab counts manageable and matches VS Code.)
- The same file opened from two paths (for example through a symlink or different casing on Windows) resolves to one canonical document.
- Closing a dirty tab prompts Save / Don't Save / Cancel. Cancel keeps the tab open. Closing the window with multiple dirty tabs lists them and offers Save All / Don't Save / Cancel.
- If the active file is deleted on disk, the buffer stays open with a "deleted" indicator; Save recreates it.
- Line numbers are on by default; current-line highlight and occurrent-word highlight are on. Soft wrap is off until Phase 2.

### 3. Editing behavior

- Cursor movement: arrows, Home/End, Ctrl+Home/End, Page Up/Down, Ctrl+Left/Right by word, with Shift variants for selection. Pressing Home toggles between first non-whitespace and column 0. Double-click selects a word, triple-click selects a line, drag extends selection, Alt+drag is not multi-cursor in MVP.
- Grapheme- and width-aware movement for accents, emoji, and CJK text; positions remain correct with combining marks. IME composition works in the editor and is not committed until composition ends.
- Insert, overwrite-on-selection, delete/backspace (including by word/line), newline with auto-indent, and Tab/Shift+Tab indent/outdent. Tab inserts spaces according to the active document's `insertSpaces`/`tabSize`.
- Auto-indent on Enter for Blood: preserve indentation, add one level after `{`, `(`, `[`; close-brace outdent; inside line comments continue the comment; inside strings do not indent.
- Auto-closing pairs for Blood: `()`, `[]`, `{}`, `""`, `''`; typing a closing character over the auto-inserted one steps over it; typing over a selection wraps the selection; Backspace between an empty pair deletes both. `notIn` rules for strings/comments are minimal but tested.
- Bracket matching highlight for the bracket pair at the cursor. Unmatched brackets get a subtle warning decoration.
- Toggle line comment with `Mod+/` for Blood, JSON/JSONC, TOML, YAML, Shell, C-family, Python, SQL, and unknown-language fallback `//`.
- Undo/redo with selection restoration and time-based/command-based edit grouping. Replace-All is one undo transaction. Saving does not clear undo history. Undo history is per document and survives switching tabs, not process restart.
- Clipboard: cut/copy/paste plain text, copy with empty selection copies the whole line, paste preserves line endings normalized to the document's EOL, multi-line paste re-indents the first line when pasted at a cursor with leading indentation.
- Drag selected text within the editor to move it (copy with Ctrl/Alt held). Drop external file paths onto the editor opens those files; dropping text pastes it.
- Line endings: detect LF vs CRLF (dominant if mixed, status bar shows the choice). Saving writes the chosen EOL; status bar lets the user switch EOL and marks the document dirty. Final-newline and trailing-whitespace trimming follow `files.*` settings on save.
- Encoding: UTF-8 and UTF-8 with BOM detection; saving preserves BOM presence. Status bar shows `UTF-8` or `UTF-8 with BOM`.

### 4. Find and replace (in file)

- `Mod+F` opens an in-editor find widget (top right): search as you type, match count `n of m`, next/previous (`Enter`/`Shift+Enter`), match case, whole word, regex, close with `Escape`. All matches are highlighted; the current match is emphasized and scrolled into view.
- `Mod+H` opens replace mode with Replace and Replace All. Replacement supports `$1`-style capture groups when regex is enabled. Replace All is a single undo transaction and then reports the count.
- Search is over the in-memory document, **not** the saved file; wrapping is on; invalid regex shows an inline error without moving the selection.
- Seed selection with the current selection when it is single-line. Search history (last 10 terms per session) with Up/Down. Find-in-selection is Phase 2.
- Non-blocking: matching a 1 MB file must not freeze typing; long searches are chunked or worker-backed.

### 5. Go to line and navigation history

- `Mod+G` opens a line input; accepts `line`, `line:column`, and `line:column` with 1-based numbers; invalid input keeps the dialog open with an error.
- Go to Definition via `blood lsp` (F12, Ctrl+click, or palette) jumps to the target file/position and pushes the previous location. Alt+Left / Alt+Right navigate back/forward within a session. Back/forward survive closing and reopening a file but not restarting the app.
- External navigation from Problems entries jumps to the stored location.

### 6. Blood language support

**Guaranteed language:** Blood. Other languages supported by `pkg/syntax` receive best-effort highlighting; they get no semantic features in the MVP.

| Feature | Source | MVP behavior |
|---|---|---|
| Syntax highlighting | `pkg/syntax` (Blood lexer) + theme token mapping | Comments, strings, escapes, numbers, keywords, types, function names, operators, punctuation |
| Language configuration | In-repo `blood` language config | Brackets, auto-closing pairs, comment token `//`, word pattern, on-enter indent rules |
| Snippets | Small built-in set (`fn`, `struct`, `enum`, `match`, `test`, `for`, `while`, `if`) | Palette and prefix expansion via the simple snippet engine; no variable transformations |
| Live diagnostics | `blood lsp` over stdio | Squiggles, hover messages, Problems list, status bar error/warning counts |
| Hover | `blood lsp` | Markdown/plain text popup at the symbol |
| Go to definition | `blood lsp` | Single or multiple targets; file targets open in the same group |
| Document symbols | `blood lsp` | Outline in the sidebar's second section, filtered as you type, click to jump |
| Folding | Indentation, so it works in every language and while the text has mistakes. (`blood lsp` answers from the last text without mistakes, which would fold the wrong lines.) | Toggle fold at the gutter/chevron and with `Mod+Shift+[` / `Mod+Shift+]`, Fold All and Unfold All in the command palette; folded state survives tab switches and restarts |
| Completion | Built-in word completion | Words from the active document, 2-character minimum prefix, fuzzy ranked, auto-trigger after 150 ms or `Ctrl+Space`; Enter/Tab accepts, Esc closes; no semantic or snippet completion |
| Rename, references, formatting | Not available in `blood lsp` at baseline | Not in MVP; tracked for Phase 2+ |

LSP lifecycle:

- The client starts `blood lsp` for a trusted workspace when the first `.blood` file opens. The executable is `blood.lsp.path` (default `blood` resolved from `PATH`); arguments are `lsp`.
- Server crash shows a non-blocking notification ("Blood language server stopped") with Restart; the editor keeps working without diagnostics.
- If `blood lsp` is missing or fails to initialize, show one actionable warning per workspace and degrade gracefully. No repeated modal errors.
- Diagnostics from stale document versions are discarded. Positions follow LSP's UTF-16 default; the client negotiates position encoding during `initialize` and falls back to UTF-16.
- All LSP traffic is logged to a "Blood Language Server" output channel at a user-selectable trace level (`off`, `messages`, `verbose`; default `off` because logs can contain source text).

**Blood commands:**

| Command | What runs | Output |
|---|---|---|
| `Blood: Check Workspace` | `blood check` at the workspace root | Output channel "Blood"; exit code in status; parsed diagnostics jump to source |
| `Blood: Test` | `blood test` at the workspace root | Output channel "Blood Tests"; cancel button; failures listed in Problems; exit code |
| `Blood: Run Active File` | `blood run <namespace>.main` in the folder of its package, because Blood runs a file path without the rest of its package; the file path for a file outside a package | Dedicated terminal so programs can read stdin; terminal titled with the file name |
| `Restart Language Server` | Restarts the server of the shown file | Language Server output channel |

- Tool output adapters are pinned and contract-tested against Blood `0.0.26`. Prefer structured CLI output (`--format=json`) where it provides file/line/column/severity/message; otherwise parse the documented text form. An upstream format change must fail the toolchain-upgrade tests, not silently break diagnostics.
- Problem entries: file, line, column, severity, message, source (`blood`). Clicking jumps; F8/Shift+F8 moves to next/previous problem.
- Commands run with the workspace root as cwd and inherit the user's environment plus Blood-related `PATH` resolution. Long-running processes can be cancelled and are killed on app exit.

### 7. Integrated terminal

- Bottom-panel terminal backed by `pty` + `ui.terminal`; starts lazily on first reveal (or first Run command).
- Default shell: on Windows, `pwsh.exe` if found, else `powershell.exe`, else `cmd.exe`; on macOS/Linux, `$SHELL` if set, else `/bin/zsh` or `/bin/sh`. `terminal.integrated.defaultProfile.windows`, `.osx`, `.linux` may select a configured profile from the supported set.
- One terminal session in MVP: New Terminal replaces the exited/dead session, trash icon kills and closes it, process exit keeps the final screen visible with "[process exited with code N]".
- cwd starts at workspace root; `Split Terminal`, tabs, shell integration (cwd tracking, command decorations), links, and find are Phase 2.
- Handles colors, Unicode/wide glyphs, resizing (SIGWINCH/ConPTY resize), bracketed paste, copy/paste, scrollback with mouse wheel, and Ctrl+C/Ctrl+V behavior expected on each OS. Terminal selection copies with platform shortcut; right-click paste on Windows/Linux.
- Child processes are terminated on window close (kill the process group/job object, not just the shell). Killing the app must not leave orphaned shells holding the workspace.

### 8. Command palette and quick open

- **Quick Open** (`Mod+P`): fuzzy file search by path and basename, most-recently-used boost, preview on single click/Enter opens permanently; `Ctrl+Enter` opens to the side (Phase 2 no-op), `Escape` closes. Empty query lists recently opened files. Excludes follow search excludes. 50k-file workspaces must show first results within the latency budget.
- **Command Palette** (`Mod+Shift+P` or `F1`): fuzzy search over registered commands by title and category (`Blood: Check Workspace`, `View: Toggle Terminal`, ...), shows keybinding hints, recent commands first on empty query, disabled commands hidden unless in developer mode.
- Keyboard-first: both overlays are driven entirely by keyboard; mouse hover and click also work. They share one component.
- Go to Symbol in Editor (`Mod+Shift+O`) backed by `blood lsp` document symbols, with `@:` category prefix support deferred.
- `>` and `:` at the start of the same box switch to the commands and to a line. `@` searches the symbols of the open file, as `Mod+Shift+O` does. No `#` workspace symbols during MVP.

### 9. Settings, themes, and keybindings

**Settings sources:** built-in defaults < user `settings.json` in the app data directory < workspace `.vscode/settings.json` (for the MVP-supported keys). Workspace settings are read-only in the MVP except through the Settings UI; the raw JSON file can be edited in the editor. Unknown keys are preserved and ignored with a one-time log line. Invalid JSON/JSONC shows a non-blocking banner and keeps the last valid configuration.

| Setting | Type / default | Notes |
|---|---|---|
| `editor.fontFamily` | string, platform UI monospace default | Falls back per glyph through the UI host |
| `editor.fontSize` | number, `14` | 8–40 |
| `editor.lineHeight` | number, `0` (auto) | 0 = 1.5 × font size; otherwise pixels |
| `editor.tabSize` | number, `4` | 1–16 |
| `editor.insertSpaces` | boolean, `true` | |
| `editor.lineNumbers` | `"on" \| "off"`, `"on"` | Relative/minimap are later |
| `editor.wordWrap` | `"off" \| "on"`, `"off"` | Present in settings, behavior arrives early Phase 2 |
| `editor.cursorBlinking` | `"blink" \| "solid"`, `"blink"` | `smooth`, `phase` and `expand` count as `blink` |
| `editor.cursorStyle` | `"line" \| "line-thin" \| "block" \| "block-outline" \| "underline" \| "underline-thin"`, `"line"` | |
| `files.encoding` | `"utf8" \| "utf8bom"`, `"utf8"` | New files; existing files keep detected encoding |
| `files.eol` | `"auto" \| "\n" \| "\r\n"`, `"auto"` | `auto` uses the platform default for new files |
| `files.trimTrailingWhitespace` | boolean, `false` | On save |
| `files.insertFinalNewline` | boolean, `false` | On save |
| `files.autoSave` | `"off"`, `"off"` | Other values accepted but treated as `off` in MVP and reported as unsupported |
| `files.exclude` | object, VS Code defaults | Tree filtering; glob semantics subset documented in-repo |
| `search.exclude` | object, VS Code defaults | Used by quick open even though project search is Phase 2 |
| `files.associations` | object, `{}` | Extension/glob to language id for built-in languages |
| `workbench.colorTheme` | `"Blood Dark" \| "Blood Light"`, follows OS on first run | |
| `terminal.integrated.defaultProfile.windows` / `.osx` / `.linux` | string, `""` (auto-detect) | Supported profile names only |
| `blood.lsp.path` | string, `"blood"` | Executable used for `blood lsp` |
| `blood.trace.server` | `"off" \| "messages" \| "verbose"`, `"off"` | LSP logging |

- **Settings UI:** searchable page with one control per supported setting, grouped by category; edits validate before writing and show "requires restart" only where true (none in MVP ideally). "Open settings.json" opens the user file; "Open Workspace Settings" opens `.vscode/settings.json` if present.
- **Themes:** two built-in themes, "Blood Dark" and "Blood Light," share one semantic token palette. First launch follows the OS appearance. No custom theme loading until Phase 2.
- **Keybindings:** fixed default VS Code keymap for the supported commands, with `Mod` = Ctrl on Windows/Linux and Cmd on macOS. A read-only "Keyboard Shortcuts" reference is available from Help. User `keybindings.json` remapping is Phase 2.

### 10. Persistence, autosave recovery, and external changes

- State stored outside the workspace in the per-user app data directory:
  - global state: window geometry, recent workspaces/files, last-used settings, crash marker;
  - workspace state (keyed by canonical workspace path): open tabs, active tab, per-document cursor/selection/scroll, folded ranges, panel/sidebar sizes, terminal visibility.
- **Clean shutdown:** dirty documents prompt Save / Don't Save / Cancel. Cancel aborts the close. Saved state is flushed atomically before exit.
- **Crash recovery:** after the first edit in a dirty document, a recovery snapshot is written within 2 seconds and then at most every 2 seconds while edits continue. Snapshots are atomic, checksummed, and stored outside the workspace. After an unclean shutdown, next launch opens clean tabs and offers "Restore N unsaved editors"; restoring brings back text, cursors, and dirty state. Saving or discarding a document removes its snapshot. Snapshots are also cleaned when a file is known to be saved.
- **Restore after clean exit:** saved tabs, active file, cursors, and layout are restored. Dirty tabs that were discarded at exit are not restored.
- **External changes:**
  - clean buffer + file changed on disk → reload silently and refresh decorations;
  - dirty buffer + file changed on disk → keep the buffer, show a persistent notification: "Revert" (discard local edits) or "Keep My Version" (dismiss; next save overwrites) — Compare arrives with the diff viewer in Phase 2;
  - file deleted on disk → keep buffer, mark deleted; Save recreates;
  - file replaced with identical bytes → no-op.
- **Save failures** (permission denied, disk full, file locked) keep the document dirty and show the OS error. Saves are atomic: write to a temporary file in the same directory, flush, preserve permissions where practical, then replace; never truncate the original in place.

### 11. Responsiveness and background work

- The UI thread never performs blocking filesystem, process, regex-on-large-input, or LSP waits. File reads, directory listing, search, highlighting of large content, LSP transport, child-process capture, and recovery writes happen on background workers/processes.
- High-frequency events are coalesced: file-watcher bursts, diagnostics per document, and recovery snapshots. UI invalidation is batched per frame.
- Cancellation is explicit: stale completion lists, find queries, and in-flight LSP requests are cancelled when the document revision or query changes. Cancelled results are never applied.

### 12. Accessibility and platform baseline

- Every MVP command is reachable by keyboard; focus is always visible; focus cannot be trapped in overlays; `Escape` closes overlays and returns focus to the editor.
- Core controls (tabs, tree, palette, buttons) expose accessible names/roles through the `ui` accessibility layer where the host supports it. Phase 1 verifies labeling in the headless accessibility tree; OS screen-reader passes on macOS/Linux are Phase 2 targets, on Windows as supported by the experimental `ui` host.
- Respects OS reduced-motion setting (`ui` motion preference) and scales with `editor.fontSize`; full UI zoom is Phase 2.
- Clipboard and file dialogs work on the Gate 0 OS. IME is verified for at least one composed script (for example Japanese or Chinese input) in the editor.

## Commands and default shortcuts (MVP)

`Mod` is Ctrl on Windows/Linux and Cmd on macOS. Every row must match VS Code's default keybinding for the same command.

| Action | Shortcut | Notes |
|---|---|---|
| Show All Commands | `Mod+Shift+P`, `F1` | Command palette |
| Quick Open | `Mod+P` | |
| Open File | `Mod+O` | Native open dialog |
| Open Folder | `Mod+K Mod+O` | Chord |
| Save | `Mod+S` | |
| Save As | `Mod+Shift+S` | |
| Close Editor | `Mod+W` | |
| Exit | `Mod+Q` (macOS) / `Alt+F4` (Win/Linux) | OS-standard close |
| Undo / Redo | `Mod+Z` / `Mod+Shift+Z` (macOS, Linux), `Mod+Y` also on Windows | |
| Cut / Copy / Paste | `Mod+X` / `Mod+C` / `Mod+V` | Empty-selection copy copies line |
| Select All | `Mod+A` | |
| Find | `Mod+F` | |
| Replace | `Mod+H` | |
| Go to Line/Column | `Mod+G` | |
| Go to Definition | `F12`, `Ctrl+Click` | From `blood lsp` |
| Go Back / Go Forward | `Alt+Left` / `Alt+Right` | `Ctrl+-` / `Ctrl+Shift+-` history behavior follows VS Code defaults in Phase 2 |
| Toggle Line Comment | `Mod+/` | |
| Trigger Suggest | `Ctrl+Space` | Word completion; Ctrl on macOS too |
| Toggle Sidebar | `Mod+B` | |
| Toggle Panel | `Mod+J` | |
| Toggle Terminal | `Ctrl+\`` (macOS: `Ctrl+\``) | VS Code uses Ctrl, not Cmd, for terminal toggle |
| New Terminal | `Ctrl+Shift+\`` | |
| Show Problems | `Mod+Shift+M` | |
| Next / Previous Problem | `F8` / `Shift+F8` | |
| Toggle Fold | `Mod+Shift+[` / `Mod+Shift+]` | |
| Go to Symbol in Editor | `Mod+Shift+O` | Document symbols |
| Indent / Outdent | `Tab` / `Shift+Tab` | With selection or cursor in leading whitespace |
| Next / Previous Tab | `Ctrl+Tab` / `Ctrl+Shift+Tab` | MRU order |
| Cycle Tab | `Mod+PageDown` / `Mod+PageUp` | |

Copy, cut, paste, select-all, undo, and redo are handled inside editable controls (including overlays and terminal) before global dispatch, matching VS Code's focus behavior.

## Performance budgets

Reference machine: 4-core x64/arm64 CPU (2022 laptop class), 16 GB RAM, SSD, release build, power connected. Numbers are measured as input-event-to-presented-frame for typing and wall-clock for opens; each release publishes the benchmark report.

| Metric | Budget | Conditions |
|---|---|---|
| Cold start to interactive | **≤ 1.5 s** p90 | Fresh process, warm OS file cache, restoring a 10-tab workspace |
| Warm start to interactive | **≤ 0.8 s** p90 | Binary already in OS cache |
| Open folder to usable tree | **≤ 1.0 s** | 10k files; rest loads in background |
| Open file to first viewport | **≤ 200 ms / ≤ 800 ms** | 1 MB / 10 MB Blood file |
| Keystroke-to-paint | **≤ 16 ms p95, ≤ 33 ms p99** | 10k-line Blood file, ordinary typing, decorations on |
| Keystroke-to-paint, large file | **≤ 33 ms p95** | 1M-line / ~30 MB file in large-file mode with highlighting |
| Find first match / update | **≤ 100 ms / ≤ 50 ms p95** | 1 MB file, literal and regex |
| Quick open first results | **≤ 100 ms** | 50k files, warm index |
| Word completion popup | **≤ 50 ms p95** | 10k-line file, no LSP involvement |
| Idle memory (RSS) | **≤ 250 MB** | Three open files, no terminal/LSP; ≤ 500 MB with one terminal and `blood lsp` |
| Recovery data at risk on forced kill | **≤ 2 s of edits** | After first edit; 20/20 forced-kill drill |
| UI-thread block | **no single block > 50 ms** | Typing, scrolling, palette, tree expand, tab switch |

Regressions over 10% block the release unless explicitly waived with a written explanation.

## Acceptance script

A release candidate passes when this script passes on a clean install on the Gate 0 OS, and steps 1–9 pass using only the keyboard. Use the sample workspace in `fixtures/mvp-workspace` (created in Phase 1).

1. Launch with a clean user-data directory. Welcome shows Open Folder, Open File, and shortcut hints. Open the sample workspace through the native dialog.
2. Explorer populates lazily; `.git` is hidden; expanding `src` shows files; create `notes.md`, rename it to `NOTES.md`, then delete it to trash and confirm removal.
3. Quick Open (`Mod+P`) finds and opens `src/main.blood`; `Enter` opens it for good. Status bar shows `Blood`, `Ln 1, Col 1`, `Spaces: 4`, `UTF-8`, `LF`.
4. Type a new function with braces and comments: auto-indent, bracket closing/step-over, and comment toggle behave correctly. Type a partial symbol and accept a word-completion suggestion with `Tab`. Undo and redo restore the exact text and selections.
5. Introduce a type error and save. Within 2 seconds a squiggle appears, Problems count updates, and the Problems panel entry jumps to the error. Fix it; the diagnostic disappears.
6. On a valid symbol, hover shows its signature; `F12` jumps to its definition; `Alt+Left` returns; `Mod+Shift+O` lists document symbols and jumps to one.
7. `Mod+F` finds a literal; `Mod+H` replaces all matches; one Undo restores all replaced text. `Mod+G` jumps to `line:column`.
8. Toggle the terminal (`Ctrl+\``), run `blood test` in the sample project, and see passing output. Kill the terminal and confirm the process tree is gone.
9. Run `Blood: Check Workspace` from the palette. Output streams to the Blood channel; click a diagnostic to jump. Run `Blood: Run Active File`; the program runs in a terminal and accepts typed input.
10. With the file clean, modify it in another program: the editor reloads. Make it dirty, modify it again: the conflict notification offers Revert / Keep My Version and neither choice loses data unexpectedly. Delete the file on disk while dirty, then Save: the file is recreated.
11. Type without saving, then force-kill the process. Relaunch: clean tabs restore, a banner offers to restore unsaved editors, and accepting restores the exact text and dirty state. Save; confirm the bytes on disk and that the recovery snapshot is removed.
12. Close the app with one dirty document and choose Cancel: the app stays open and nothing is lost. Close again, discard, relaunch: tabs, active file, cursors, folds, and panel sizes are restored; the discarded document is not.

## Out of scope for the MVP

- Any extension loading, installation, marketplace, or VSIX handling.
- Debugging UI, Git UI, source control, diff viewer, task runner UI, test explorer.
- Split editor groups, multi-cursor, column selection, minimap, sticky scroll, breadcrumbs, peek views, outline drag-reorder.
- Project-wide search/replace (the `pkg/syntax`/regex engine work starts in Phase 2).
- Multi-root `.code-workspace`, user `keybindings.json`, custom themes, custom snippets files, `.editorconfig`.
- Encoding conversion (UTF-16, legacy encodings), auto-save to disk, hot exit after clean shutdown of dirty tabs.
- Settings sync, profiles, remote development, collaboration, AI/chat features, notebooks, webviews.
- Auto-update, crash reporting backend, telemetry. Logs are local and opt-in diagnostics bundles arrive in Phase 2.
- Native macOS app menu bar integration and custom title bars.

## Quality bar and test plan

| Layer | MVP coverage |
|---|---|
| Unit tests (`blood test`) | Text buffer edits, UTF-8/UTF-16 position conversion, undo grouping, EOL/BOM handling, find/replace with captures, `when`-free key dispatch, JSONC/settings parsing and precedence, path canonicalization, recovery journal encode/decode, snippet expansion |
| Property/fuzz tests | Random edit sequences against a simple reference string model; save/reload round-trip; recovery journal truncated at every byte boundary never restores corrupt text; regex find termination limits |
| Protocol fixtures | LSP initialize/capabilities, diagnostics push/pull, hover, definition, symbols, folding, cancellation, server crash/restart, stale-version discard; `blood check`/`blood test` output adapters pinned to `0.0.26` fixtures |
| Headless UI tests | Use `ui.FakeShell`/`Scene` and `OutlineText` to drive palette, quick open, tabs, find widget, prompts, tree keyboard navigation, and focus restoration; assert on state and accessibility labels |
| End-to-end smoke | Scripted OS-level run of the acceptance steps on the Gate 0 OS against the packaged binary; process-kill recovery drill 20/20 |
| Manual exploratory | 2-week dogfood; IME check; 10 MB file; 50k-file quick open; 100-tab session; low-disk save failure; read-only file; permission-denied folder |
| Benchmarks | The table above runs in CI; results stored per commit; >10% regression fails unless waived |

## MVP definition of done

The MVP ships as `0.1.0` when every MVP acceptance step and budget passes, there are zero open data-loss bugs, and a new contributor can build, test, run, and package the app from the repository README using Blood `0.0.26` pinned in the repo.
