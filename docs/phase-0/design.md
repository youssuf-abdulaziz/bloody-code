# S6 — MVP design: wireframes, theme, and interaction

**Status:** Phase 0 design baseline, 2026-12-30. This is the visual and interaction contract for **Phase 1** ([mvp.md](../mvp.md)) and the input to its `ide_theme` package and golden-frame tests.  
**Related:** [MVP specification](../mvp.md) · [Threat model](threat-model.md) · [Gate 0 report](report.md) · [Architecture §5, §7](../architecture.md#5-workbench-core)

The Phase 0 S1 shell (`spikes/s1_shell`) proves the layout with a placeholder dark palette and sample data. It is **not** a pixel reference for this document; Phase 1 implements the tokens and states below.

## 1. Design principles

1. **Native, quiet, content-first.** The editor is the largest, highest-contrast surface. Chrome recedes: darker/cooler surfaces in light mode, near-black in dark mode, one accent, minimal borders.
2. **VS Code muscle memory.** Region placement, tabs, panel tabs, status-bar fields, palette/quick-open behavior, and shortcuts follow VS Code `1.136.x` defaults wherever [mvp.md](../mvp.md#commands-and-default-shortcuts-mvp) says so.
3. **Keyboard-first, pointer-complete.** Every command is reachable from the keyboard and visible in the menu, palette, or shortcut reference. The pointer never has a capability the keyboard lacks.
4. **Never hide state.** Dirty dots, deleted markers, conflict notifications, check status, and problem counts are persistent, textual, and high-contrast — never color alone.
5. **One semantic token set, two themes.** `Blood Dark` and `Blood Light` share token keys and differ only in values. First launch follows the OS appearance; switching theme does not restart.
6. **Dense but legible.** Base UI text is 13 px, editor text 14 px, spacing on a 4 px grid; hit targets stay usable on Windows at 125% scaling.
7. **Motion is functional.** No decorative animation. Hover/focus feedback is immediate; only overlays may fade (≤ 100 ms) and only when reduced motion is off.

## 2. Wireframes

All wireframes are logical pixels at 100% scale. Real sizes are defined in [§5](#5-spacing-and-sizing). Box-drawing widths are approximate; annotations beside each wireframe are authoritative.

### 2.1 Main workbench

```
┌────────────────────────────────────────────────────────────────────────────┐
│ File  Edit  Selection  View  Go  Run  Terminal  Help                       │
├────┬──────────────────────┬────────────────────────────────────────────────┤
│ ▣  │ EXPLORER     + ▢ ⟳ ⌄ │  main.blood ● × │ lib.blood × │ README.md × ‹ › │
│ ▷  │ BLOOD-IDE            ├────────────────────────────────────────────────┤
│    │ ▾ src                │ 1  // Blood IDE workbench sample               │
│    │   main.blood         │ 2  namespace demo                              │
│    │   lib.blood          │ 3                                              │
│    │ ▸ docs               │ 4  fn add(a: i64, b: i64) -> i64 {             │
│ ⚙  │   README.md          │ 5      a + b                                   │
│    │                      │ 6  }                                           │
│    │                      │ 7                                              │
│    │                      │ 8                                              │
│    │                      │                                                │
│    │                      ├────────────────────────────────────────────────┤
│    │                      │ Problems   Output ●   Terminal      ⤢  ×       │
│    │                      │ src/main.blood:4:5  error: expected `u8`, ...  │
├────┴──────────────────────┴────────────────────────────────────────────────┤
│ ⓧ 1 ⚠ 0 │ main.blood │ Ln 4, Col 5 │ Spaces: 4 │ UTF-8 │ LF │ Blood │ Check │
└────────────────────────────────────────────────────────────────────────────┘
```

| Region | Contents and states | Size |
|---|---|---|
| Menu bar | In-window text menus: File, Edit, Selection, View, Go, Run, Terminal, Help. Every item dispatches a registered command; disabled items are visibly dimmed with a reason tooltip. `Alt`/`F10` opens it by keyboard; arrows navigate; `Escape` closes. | 30 px high |
| Activity bar | Explorer (active: 2 px accent bar on the left edge, primary-text icon), Run (Blood actions: Check, Test, Run), Settings pinned at the bottom. Hover shows the label as a tooltip; each item exposes its label as the accessible name. | 48 px wide |
| Sidebar | Header `EXPLORER` with workspace name and four inline actions: New File, New Folder, Refresh, Collapse All (rendered as glyphs in this wireframe, real icons in Phase 1). Sections: Explorer tree, then Outline (document symbols from `blood lsp`, filter field, click-to-jump). A section header is a focusable disclosure. | 280 px default, 180–640 px |
| Tab strip | One editor group. Active tab uses canvas background and a 2 px accent top edge; inactive tabs use surface background and secondary text. Dirty state replaces the close `×` with `●` until hover/focus; `×` is always present for the keyboard. Preview tabs show italic title. Overflow uses `‹ ›` buttons plus a dropdown list. | 35 px high |
| Editor | Line-number gutter (right-aligned, muted; active line number uses primary text), current-line background, selection, syntax-colored Blood tokens, 2 px accent caret. No minimap, breadcrumbs, or sticky scroll in MVP. Empty and binary/large-file states replace the text area with a centered message. | fills remaining area |
| Panel | Header tabs: Problems (with count), Output (with channel selector when more than one channel; `●` = unread output), Terminal (process status dot). Header actions: maximize/restore (`⤢`) and close (`×`). The panel body shares `canvas`; the Problems list uses error/warning icons plus text, never color alone. | 240 px default, min 80 px, max 70% window |
| Status bar | Left to right: problem counts `ⓧ n` / `⚠ n` (click opens Problems), active language / check status, then right-aligned cursor position, indentation (`Spaces: 4` or `Tabs: 4`), encoding, line ending, and the Blood check status (`Check` idle; animated only if reduced motion is off, otherwise text `Checking…`). Items are buttons; non-interactive items are labelled text. | 24 px high |
| Native chrome | OS title bar with native controls. No custom title bar in MVP. | OS-defined |

Editor states not shown above:

- **Welcome / no tabs** — the editor area shows the Welcome card ([§2.2](#22-welcome)).
- **Deleted file** — tab title gains a struck-through style and a persistent `deleted` badge next to the name; status tooltip says "File deleted on disk — Save recreates it."
- **Large-file mode** — a dismissible banner at the top of the editor: "Large file: highlighting and word completion are limited." Editing stays enabled.
- **Invalid UTF-8 / binary** — centered message in place of the editor: binary files show "The file is not displayed because it is binary"; invalid UTF-8 offers "Reopen as UTF-8 (replacement characters)".
- **Conflict / crash recovery** — persistent banners at the top of the editor area, above the tab strip content, with their action buttons ([§7.4](#74-notifications-banners-and-dialogs)).

### 2.2 Welcome

With a folder open and no tab, the card is centered in the editor area (sidebar and panel remain as they were). With no folder open (launch with no arguments), the same card is centered in the full area below the menu bar; the activity bar, sidebar, panel, and status bar are hidden.

```
                 ┌──────────────────────────────────────────────┐
                 │                  Blood IDE                   │
                 │           Native editor for Blood            │
                 │                                              │
                 │  Start                                       │
                 │  ▶ Open Folder…                 Ctrl+K Ctrl+O│
                 │  ▤ Open File…                         Ctrl+O │
                 │  ↺ blood-ide                     recent      │
                 │  ↺ scratch                       recent      │
                 │                                              │
                 │  Shortcuts                                   │
                 │  Ctrl+P         Quick Open                   │
                 │  Ctrl+Shift+P   Show All Commands            │
                 │  Ctrl+`         Toggle Terminal              │
                 │  Ctrl+,         Settings                     │
                 └──────────────────────────────────────────────┘
```

The example card shows recent workspaces as recent rows; the raw list of recent workspaces is omitted from this compact sketch.

- `Open Folder…` and `Open File…` are primary buttons (first is accent-filled; the other secondary); their shortcut hints are dimmed trailing text.
- Recent workspaces show the folder name and full path (middle-elided); clicking opens them. Missing folders show an error state and a Remove action.
- The card uses `raised` on `canvas`, 1 px `border.subtle`, 8 px radius, max width 560 px. `Escape` does nothing here; `Ctrl+,` opens Settings.

### 2.3 Command palette and Quick Open overlay

Both modes share one component: **Quick Input**. It is anchored top-center, 72 px below the menu bar, width `min(600 px, window − 32 px)`, no scrim (the editor stays visible), `raised` surface, 1 px `border.strong`, 6 px radius, drop shadow. Results update as the user types; the list shows at most 10 rows and scrolls.

Command mode (`Mod+Shift+P` or `F1`, input prefixed with `>`):

```
              ┌───────────────────────────────────────────────────┐
              │ >  check                                     Esc  │
              ├───────────────────────────────────────────────────┤
              │ ▸ Blood: Check Workspace              Ctrl+Shift+B│  ← selected (accent.bg, white text)
              │   Blood: Restart Language Server                  │
              │   View: Toggle Terminal                     Ctrl+`│
              │   Problems: Focus on Problems View                │
              └───────────────────────────────────────────────────┘
                Type to filter · ↑↓ move · Enter run · Esc close
```

Quick Open mode (`Mod+P`, plain input):

```
              ┌───────────────────────────────────────────────────┐
              │ 🔍 main                                           │
              ├───────────────────────────────────────────────────┤
              │   main.blood                      src/          ↵  │  ← selected
              │   main.md                         docs/             │
              │   main.blood                      tests/            │
              └───────────────────────────────────────────────────┘
```

| Behavior | Command mode | Quick Open mode |
|---|---|---|
| Input prefix / placeholder | `>` — "Type the name of a command to run" | none — "Search files by name" |
| Results | Registered commands, fuzzy match on title and category; recent commands first on an empty query; disabled commands hidden; keybinding hint right-aligned | Workspace files, fuzzy match on path and basename; MRU boost; empty query lists recently opened files; excluded paths omitted |
| Empty / no results | Inline muted row "No matching commands" | Inline muted row "No matching files" |
| `↑`/`↓`, `PageUp`/`PageDown` | Move selection; selection wraps only when scrolling past the ends | Same |
| `Enter` | Runs the selected command; closes the overlay first; palette stays open for commands marked "keep open" (none in MVP) | Opens the file with preview semantics; `Enter` on an MRU entry opens permanently |
| Pointer | Hover highlights; click runs; click outside closes | Hover highlights; single click previews; double click opens permanently |
| `Escape` | Cancels IME composition first, otherwise closes and returns focus to the previous owner (editor by default) | Same |
| `Mod+Shift+P` while open in file mode | Switches to command mode in place, preserving the query text prefixed with `>` | — |

The same component renders **Go to Line** (`Mod+G`: single input with prefix `:` and a muted "Go to line/column" placeholder; invalid input sets the input border to `error` and shows an inline error below without closing), **Go to Symbol** (input prefixed with `@`, list from `blood lsp` document symbols), and the **sidebar Outline filter** (no overlay container).

### 2.4 Find / replace widget

Anchored top-right of the editor area, 8 px below the tab strip and 16 px from the right edge, overlaying the code (no layout shift). Width 420 px max (`window − 32 px`); `raised` surface, 1 px `border.strong`, 6 px radius, drop shadow. Collapsed (find only, `Mod+F`) shows one row; expanded (`Mod+H` or the chevron) shows a second row.

```
              ┌──────────────────────────────────────────────────────┐
              │ ⌄  find…                         1 of 3  ‹ › ab Aa .* ×│
              │     replace…                 [Replace] [Replace All] │
              └──────────────────────────────────────────────────────┘
```

| Control | State / behavior |
|---|---|
| Toggle replace (`⌄`/`⌃`) | Expands/collapses the replace row; keyboard-focusable button with accessible name "Toggle Replace" |
| Find input | Seeded with the single-line editor selection when present. Typing searches as you type in the in-memory buffer; matches highlight live. `Enter` = next, `Shift+Enter` = previous. `Up`/`Down` recall the last 10 search terms when the caret is at the boundary. |
| Match count | `n of m` in muted text; `0 of 0` when nothing is found; "No results" replaces the count in `error` text when the query is non-empty. |
| Previous / Next (`‹ ›`) | Move the active match and scroll it into view; wrapping is always on. |
| `ab` (match case), `Aa` (whole word), `.*` (regex) | Toggle buttons; active = accent color + `active` background + `aria-pressed`. Invalid regex turns the regex toggle to `error`, adds an inline error line below the input ("Invalid regular expression"), and does not move the selection. |
| Replace input + `Replace` / `Replace All` | Replacement supports `$1` capture groups when regex is on. `Replace All` is one undo transaction and then reports "Replaced N occurrences" in muted text. Disabled without a query. |
| Close (`×`) | Also `Escape`. Focus returns to the editor, selection unchanged. |
| Focus | Opening focuses the find input and selects its seeded text. `Tab` cycles the widget's controls; the widget never traps focus — focus can leave back to the editor and `Escape` still closes it from any of its controls. |
| Non-blocking | Matching never runs on the UI thread for large documents; match highlights are cleared when the widget closes. |

All matches use `editor.findMatch`; the current match uses `editor.findMatchCurrent`. Gutter decorations show up to 99 match markers.

### 2.5 Save-changes dialog (dirty close)

A modal centered in the window (480 px max width, `raised` surface, 1 px `border.strong`, 8 px radius, shadow). A translucent scrim over the workbench blocks pointer interaction. Focus is moved into the dialog, cycles within it while open, and **never traps**: `Escape` always equals `Cancel`.

Single dirty document (closing a tab with `Mod+W`, closing the window, or quitting):

```
        ┌──────────────────────────────────────────────────────┐
        │ Save changes to the following file?                   │
        │                                                      │
        │ main.blood                                           │
        │                                                      │
        │ If you don't save, your changes will be lost.        │
        │                          [Cancel] [Don't Save] [Save]│
        └──────────────────────────────────────────────────────┘
```

Multiple dirty documents (closing the window or quitting):

```
        ┌──────────────────────────────────────────────────────┐
        │ Save changes to the following 3 files?               │
        │                                                      │
        │ src/main.blood                                       │
        │ src/lib.blood                                        │
        │ README.md                                            │
        │                                                      │
        │ If you don't save, your changes will be lost.        │
        │                [Cancel] [Don't Save] [Save All]      │
        └──────────────────────────────────────────────────────┘
```

- **Default focus:** the save button (`Save` / `Save All`). `Enter` activates it. `Escape` = `Cancel`: the close is aborted, the dialog closes, and focus returns to where it was in the workbench.
- **Buttons:** right-aligned, primary (`accent.bg` + white) last. `Don't Save` is destructive but not accent-colored; it uses `error` text on `raised` so it cannot be mistaken for the default.
- **Long lists:** the file list scrolls after 6 rows; names are middle-elided with the full path as tooltip.
- **Save failure:** if saving fails, the document stays dirty, the dialog closes, and an error notification reports the OS error ([§7.4](#74-notifications-banners-and-dialogs)).
- **Tab close shortcut path:** clicking the dirty tab's close `×` uses the same dialog with the same labels.

### 2.6 Supporting surfaces (compact)

**Settings page** (opened by `Mod+,` or Settings activity item): an editor-area tab named `Settings` with a search field at the top, section headers (`Editor`, `Files`, `Workbench`, `Terminal`, `Blood`), and one labelled control per setting from [mvp.md](../mvp.md#9-settings-themes-and-keybindings). A footer row links "Open settings.json" and "Open Workspace Settings". Changes validate before writing; invalid input shows an inline `error` message and is not saved. Workspace settings edited from the page write to the workspace file only after an explicit action; built-in defaults are read-only.

```
┌ Settings ─────────────────────────────────────────────────────────── × ┐
│ 🔍 Search settings                                                      │
│                                                                         │
│ Editor                                                                  │
│   Font Size        [ 14 ]  8–40                                         │
│   Tab Size         [ 4  ]  1–16                                         │
│   Insert Spaces    [✓]                                                  │
│   Line Numbers     [ On ▾ ]                                             │
│ Workbench                                                               │
│   Color Theme      [ Blood Dark ▾ ]   follows OS on first run           │
│ ─────────────────────────────────────────────────────────────────────── │
│ Open settings.json     Open Workspace Settings                          │
└─────────────────────────────────────────────────────────────────────────┘
```

**Notifications** (bottom-right, stacked above the status bar, max width 380 px): `raised` surface, 1 px `border.strong`, 6 px radius, severity icon + message + optional action buttons + close `×`. Auto-dismiss: info/success after 8 s unless hovered/focused; warnings after 15 s; errors and conflict notifications persist until dismissed. Hovering or focusing pauses the timer. The accessible live region announces text on appear.

**Banners** (full width of the editor area, above the editor, `surface` with a 2 px left severity bar): used for persistent workspace-level conditions — crash recovery ("Restore N unsaved editors", "Discard"), external-change conflict ("Revert", "Keep My Version"), invalid workspace settings ("The workspace settings file has errors — using the last valid settings"), and large-file mode. Banners are never modal and can be reached by keyboard.

**Menus**: dropdown panels use `raised` surface, 6 px radius, 30 px row height, shortcut labels right-aligned in muted text, separators 1 px `border.subtle`; keyboard focus uses the same 2 px focus ring.

## 3. Theme tokens

Token names are semantic keys; themes supply values. The tables below are the **default themes** for MVP. Ratios use the WCAG 2.x relative-luminance formula and were computed for this document; body text must stay ≥ 4.5:1 and UI component boundaries/focus indicators ≥ 3:1.

### 3.1 Surfaces, text, and interactive colors

| Token | Blood Dark | Blood Light | Contrast notes (dark / light) |
|---|---|---|---|
| `canvas` (editor, panel body) | `#141215` | `#fbf9fb` | — |
| `surface` (sidebar, tab strip, panel header, menu bar) | `#1b181d` | `#f3eff4` | — |
| `raised` (overlays, dialogs, inputs, cards) | `#242027` | `#e9e3eb` | — |
| `hover` | `#2b2630` | `#e4dde8` | — |
| `active` (selected row, pressed control) | `#352d39` | `#dcd3e1` | — |
| `border.subtle` | `#2e2832` | `#d8d0dc` | Decorative dividers only (1.30 / 1.43 on canvas) |
| `border.strong` | `#443b48` | `#b9adbf` | Focused control borders can use `focus`; strong is used for overlay edges (1.74 / 2.05 on canvas) |
| `accent.bg` (primary button, status bar) | `#c93145` | `#b02437` | White text `text.onAccent` 5.24 / 6.66; 3.56 / 6.36 against canvas |
| `accent.fg` (links, active indicators, dirty dot) | `#ff6b7a` | `#b02437` | 6.78 / 6.36 on canvas |
| `focus` (focus ring) | `#ff8b96` | `#b02437` | 8.33 / 6.36 on canvas; 7.16 / 5.28 on raised |
| `text.primary` | `#ece7ee` | `#1e1a22` | 15.29 / 16.35 on canvas; 13.14 / 13.58 on raised |
| `text.secondary` | `#b7aebd` | `#544c5b` | 8.70 / 7.82 on canvas; 7.48 / 6.50 on raised |
| `text.muted` (hints, shortcuts, placeholder, gutter) | `#9a909f` | `#655d6c` | 6.09 / 6.01 on canvas; 5.24 / 4.99 on raised; 4.82 / 4.74 on hover (worst case) |
| `text.onAccent` | `#ffffff` | `#ffffff` | On `accent.bg`: 5.24 / 6.66 |
| `error` | `#ff6b7a` | `#b32634` | 6.78 / 6.18 on canvas |
| `warning` | `#e5b567` | `#8a5a00` | 9.88 / 5.66 on canvas |
| `info` | `#6cb6ff` | `#0b63a8` | 8.67 / 5.96 on canvas |
| `success` | `#6fcf97` | `#1b7040` | 9.80 / 5.10 on canvas; 8.43 / 4.84 on raised |

Usage rules:

- Accent is reserved for the primary action, the active tab's 2 px top edge, active activity-bar bar, dirty dot, links, and focus. It is never a background for body text except `accent.bg` with `text.onAccent`.
- `text.muted` is the lightest text tone and stays ≥ 4.74:1 on every surface it is used on, including hovered rows. Do not add a dimmer tier.
- `border.subtle` is never the only indicator of a boundary that carries meaning (input fields use `border.strong` at rest and `focus` when focused; selected rows use `active` background plus text weight/color change).

### 3.2 Syntax tokens

Syntax colors are applied only in the editor and code previews. All values meet ≥ 4.5:1 against `canvas` and `raised`.

| Token | Blood Dark | Blood Light | Dark on canvas / raised | Light on canvas / raised |
|---|---|---|---|---|
| `syntax.keyword` | `#ff7aa2` | `#b02462` | 7.59 / 6.53 | 6.12 / 5.08 |
| `syntax.type` | `#7cc4ff` | `#0b63a8` | 9.93 / 8.54 | 5.96 / 4.95 |
| `syntax.function` | `#ffd166` | `#7a5200` | 12.92 / 11.11 | 6.61 / 5.49 |
| `syntax.string` | `#a8d98a` | `#2a702d` | 11.50 / 9.88 | 5.80 / 4.82 |
| `syntax.number` | `#f2a65a` | `#a34b00` | 9.21 / 7.92 | 5.62 / 4.67 |
| `syntax.comment` | `#9a939f` | `#655f6d` | 6.25 / 5.38 | 5.88 / 4.88 |
| `syntax.operator` | `#d6cfe0` | `#3b3442` | 12.30 / 10.57 | 11.42 / 9.48 |
| `syntax.punctuation` | `#b7aebd` | `#544c5b` | 8.70 / 7.48 | 7.82 / 6.50 |
| `syntax.parameter` | `#e0aaff` | `#7a3e9d` | 10.08 / 8.67 | 6.67 / 5.54 |
| plain / identifiers | `text.primary` | `text.primary` | 15.29 / 13.14 | 16.35 / 13.58 |

- Comments are not italic by default (italic support depends on the host font style; Phase 1 may enable it only if the font provider reports it and it does not change metrics unpredictably).
- Plain and punctuation colors are shared with UI text tokens, so a theme change restyles UI and code together.
- Semantic highlighting (Phase 2/5 LSP) reuses the same token keys; it does not add a parallel palette.

### 3.3 Editor decorations and feedback

| Token | Blood Dark | Blood Light | Notes |
|---|---|---|---|
| `editor.selection` | `#4a2a35` | `#d7c3cd` | `text.primary` 10.30:1 / 10.26:1; `text.secondary` 5.86:1 / 4.91:1 |
| `editor.currentLine` | `#1f1b22` | `#f4eff6` | `text.primary` 13.92:1 / 15.11:1 |
| `editor.findMatch` | `#4a3818` | `#f3e2b3` | Other matches; `text.primary` 9.21:1 / 13.33:1 |
| `editor.findMatchCurrent` | `#6b4a1a` | `#ffd58a` | Active match; `text.primary` 6.58:1 / 12.35:1; also outlined with 1 px `accent.fg` |
| `editor.matchBracket` | `#3b2f45` | `#d9d0e6` | Matching pair fill; `text.primary` 10.27:1 / 11.51:1; plus 1 px `accent.fg` outline on each bracket |
| `editor.unmatchedBracket` | `warning` | `warning` | 2 px underline under the offending bracket |
| `editor.dropTarget` | `accent.fg` | `accent.fg` | 2 px line where dropped text/files will land |
| `diagnostic.error` squiggle | `error` | `error` | Wavy 1.5 px underline; Problem hover text in `text.primary` |
| `diagnostic.warning` squiggle | `warning` | `warning` | Same, warning color |
| `diagnostic.info` squiggle | `info` | `info` | Same, info color |
| `editor.wordHighlight` (occurrent word) | `#2b2630` | `#e4dde8` | Same as `hover`; matches current word under caret |
| dirty dot | `accent.fg` | `accent.fg` | Replaces `×` while the document is dirty; tooltip and accessible name state "unsaved changes" |
| deleted badge | `warning` | `warning` | Text label + strikethrough; never color alone |

- Selection background must remain distinguishable from `editor.wordHighlight` and `editor.currentLine`; they are different tokens so Phase 1 golden tests can assert them.
- Scrollbars: 10 px visual thumb using `border.strong`, 14 px pointer hit area, track transparent, hover `text.muted` at 40% alpha. Minimap is out of scope.
- Status bar uses `accent.bg` + `text.onAccent`; hover raises lightness by mixing 12% white, pressed 20% white.
- **Color independence:** every severity, dirty state, conflict, and problem count pairs its color with an icon, label, or shape. Syntax colors are the only color-only information, and token categories remain readable from syntax itself.

## 4. Typography

| Role | Default stack (platform) | Size / line-height | Notes |
|---|---|---|---|
| UI font | Windows: `Segoe UI Variable Text`, `Segoe UI`; macOS: `SF Pro Text`, `Helvetica Neue`; Linux: `Cantarell`, `Noto Sans` | 13 px / 18 px | Resolved by the system font provider; no bundled UI font files |
| Editor mono | Windows: `Cascadia Mono`, `Consolas`; macOS: `SF Mono`, `Menlo`; Linux: `JetBrains Mono`, `DejaVu Sans Mono` | 14 px / 21 px (1.5 × 14, auto) | `editor.fontFamily` overrides; host falls back per glyph |
| Editor gutter | editor mono | 12 px / 21 px | Right-aligned, `text.muted`; active line number `text.primary` |
| Small / label text (tabs, panel header tabs, section headers, status bar, shortcuts) | UI font | 12 px / 16 px | Section headers in 600 weight or uppercase 12 px with letter-spacing 0.04em |
| Dialog title | UI font | 14 px / 20 px | Semibold/medium; if the host cannot select a weight, use primary color and size hierarchy only — never synthesized faux-bold |
| Menu bar / menu items | UI font | 13 px / 18 px | Menu bar has 8 px horizontal padding per item |
| Palette input | UI font | 13 px / 20 px | Input row 28 px tall |
| Settings labels | UI font | 13 px / 18 px | Setting description in 12 px `text.muted` |

Rules:

- Editor font size follows `editor.fontSize` (8–40, default 14). `editor.lineHeight` 0 = 1.5 × font size; otherwise pixels. UI text scales with OS DPI; full UI zoom is Phase 2.
- Font weights: 400 regular, 500/600 for headers and dialog titles where the host supports them. Dynamic text never relies on weight alone.
- Ligatures are off in the editor. Tab width follows `editor.tabSize` and `editor.insertSpaces`.
- Truncation: tab titles middle-elide (keep basename readable) with full path tooltip; sidebar tree labels end-elide with tooltip; palette result basenames end-elide only after the match highlight; settings labels never wrap below 240 px and instead elide.
- Status bar priority when the window is narrow: problem counts → cursor position → language/check → encoding/EOL → indentation. Dropped items are available from the palette and Settings; they never truncate to ambiguous fragments.
- Placeholder text uses `text.muted`; it is never the only label for a control (inputs have accessible names).

## 5. Spacing and sizing

Spacing is a 4 px grid; 2 px and 1 px appear only for borders, focus rings, and optical centering.

| Element | Default | Min / max | Notes |
|---|---|---|---|
| Menu bar height | 30 px | — | 12 px horizontal padding; 8 px between items |
| Activity bar width | 48 px | — | 40 px item height, 48 px icon tiles |
| Sidebar width | 280 px | 180 / 640 px or 40% window | Drag 4 px handle (6 px pointer target); double-click resets; arrow keys resize by 16 px when the handle is focused |
| Sidebar header | 35 px | — | 12 px horizontal padding; 22 px inline icon buttons |
| Tree row | 22 px | — | 6 px left padding + 12 px per depth level; chevron 16 px; selected row `active` + 2 px accent bar only when focused |
| Tab strip height | 35 px | — | Tabs full height; 12 px horizontal padding; close/button hit 24 × 24 px; min tab 80 px, max 240 px |
| Editor content | — | — | Gutter width `max(48 px, digit count × 8 px + 16 px)`; 4 px gap between gutter and text; top/bottom content padding 4 px |
| Panel height | 240 px | 80 px / 70% window | Drag top handle 4 px (6 px target); double-click resets; maximize toggles 70% / previous |
| Panel tab header | 35 px | — | Tabs 36 px min width; 12 px horizontal padding; count badges 16 px tall |
| Status bar height | 24 px | — | 8 px horizontal padding per item; 1 px separator in `text.onAccent` at 40% |
| Quick Input overlay | width `min(600 px, window − 32 px)`; top 72 px | — | Input row 28 px; result rows 24 px; 10 rows max visible before scroll; 8 px horizontal text padding |
| Find widget | 420 px wide; top/right offsets 8/16 px | max `window − 32 px` | 28 px input row; 8 px gaps; toggles 22 × 22 px |
| Dialog | 480 px wide | max `window − 32 px` | 20 px padding; 16 px title-to-body gap; buttons 28 px tall, min-width 80 px, 8 px gaps |
| Notification | 380 px wide | max `window − 32 px` | 16 px padding; 8 px gaps; stacked 8 px apart, 40 px above status bar |
| Banner | full editor width | — | 36 px min height; 16 px horizontal padding; 2 px severity bar |
| Settings page | max content 760 px, centered | — | Label column 220 px, control column flexible, 8 px row gap, 24 px section gap |
| Scrollbar | 10 px visual | hit 14 px | Disappears from layout; overlays content edge |
| Radii | 3 px controls; 4 px inputs/buttons; 6 px overlays/notifications; 8 px dialogs/welcome card | — | No pill shapes except count badges |
| Elevation | overlay: `0 8px 24px rgba(0,0,0,0.45)` dark, `0 8px 24px rgba(30,20,40,0.18)` light; dialog adds `0 16px 48px` | — | Elevated surfaces always have a 1 px `border.strong` in addition to shadow |
| Focus ring | 2 px `focus` with 1 px offset (inside control bounds when clipping would hide it) | — | Visible on all interactive elements, including tree rows, tabs, buttons, and resizers |

Pointer targets in dense desktop controls are at least 22 × 22 px (tree chevron 16 px inside a 22 px row is the only exception and the row itself is the target); dialog and primary buttons are 28 px tall.

## 6. Interaction and focus model

### 6.1 Focus regions and traversal

Logical order: **menu bar → activity bar → sidebar → editor (tabs then text) → panel → status bar**. `F6` moves to the next region and `Shift+F6` to the previous one, selecting that region's last-focused control or a sensible default (active tree row, active tab, editor text, active panel tab). `Tab`/`Shift+Tab` move within the current region; at the end of a region they do not jump to the next region except inside overlays and dialogs (use `F6`).

- Focus is always visible through the 2 px `focus` ring; text inputs show a `focus` border and caret. Pointer clicks may hide the ring on buttons (visible focus-visible) but keyboard focus always shows it.
- The editor text area is focusable with an accessible name ("Editor: main.blood, line 4, column 5").
- Clicking inside the editor moves focus to the editor. Clicking a sidebar action keeps focus on that control; the editor does not steal it.
- Tabs are a single tab stop (roving tabindex): Left/Right move between tabs and switch the active tab; `Mod+W` closes; `Home`/`End` jump to first/last; the close `×` is reachable with `Delete` from the tab.

### 6.2 Region keyboard maps (MVP)

| Region | Keys |
|---|---|
| Menu bar | `Alt`/`F10` opens; Left/Right select top-level menus; Down opens; Up/Down move items; Right/Left open/close submenus; `Enter` runs; `Escape` closes and restores focus |
| Activity bar | Up/Down move; `Enter`/`Space` activates; Settings is last |
| Sidebar / tree | Up/Down move rows; Right expands or moves to first child; Left collapses or moves to parent; `Enter` opens (permanent); `Space` previews; `F2` renames inline; `Delete` moves to trash after confirmation; type-ahead jumps by name; `Home`/`End`; `Mod+Shift+E` focuses Explorer |
| Tabs / editor | All shortcuts in [mvp.md](../mvp.md#commands-and-default-shortcuts-mvp); `Escape` dismisses find/widgets before moving focus; `Ctrl+Tab`/`Ctrl+Shift+Tab` MRU cycling |
| Panel | `Mod+J` toggles; tabs are a roving tab stop; Up/Down in Problems moves rows; `Enter` jumps to the location; `F8`/`Shift+F8` next/previous problem from anywhere |
| Terminal | All keys go to the PTY except the global chords (`Ctrl+`` toggle, `Ctrl+Shift+`` new) and platform paste/copy shortcuts; `Escape` is sent to the shell, not used to change focus |
| Status bar | Items are buttons; arrow keys move among interactive items; `Enter`/`Space` invokes |
| Overlays | Arrow keys move selection; `Home`/`End` jump; `Enter` confirms; `Escape` cancels (cancels IME composition first); `Tab`/`Shift+Tab` cycle controls within the overlay without reaching the obscured background; closing always restores focus to the previous owner |

### 6.3 Editing and pointer details

- Caret: 2 px accent bar, blinks at the OS caret interval unless reduced motion is on (then steady). Selection is drawn before text; current line highlight sits under selection.
- Double-click selects a word, triple-click selects a line, drag extends selection. Copy with an empty selection copies the whole line; drag-and-drop moves selected text (Ctrl/Alt copies).
- Dropping external files on the editor opens them; dropping text pastes it. A 2 px `editor.dropTarget` line shows the insertion point while dragging.
- Mouse wheel scrolls the editor; the cursor stays within valid document bounds when the file shrinks from an external change.
- Hover over a tab shows the full path; hover over a diagnostic squiggle shows the message after 300 ms; hover over an Outline item or symbol uses the LSP hover popup (shown as a `raised` card, not a tooltip).
- IME: composition text is underlined with `text.primary` and is not committed to the document until composition ends. `Escape` during composition cancels the composition, not the overlay/editor command. All text inputs (palette, find, rename, terminal) use the same input sink behavior.
- Mouse hover is never required for any action; tooltips appear after 500 ms and dismiss on key press.

### 6.4 Quick Input behavior details

- Typing is debounced only where the backend requires it (file search, symbol fetch); command filtering is immediate.
- The query stays in place when switching command palette ↔ quick open via the mode prefix (`>` / no prefix) in the same component. In file mode, typing `>` at position 0 switches to command mode.
- Recent commands persist for the session only (MVP); empty-query ordering: recent commands, then MRU files for quick open.
- Clicking outside the overlay closes it and returns focus to the editor without changing the selection.
- Result rows are 24 px tall with 8 px text padding; the selected row is `accent.bg` with `text.onAccent`; hovered non-selected rows use `hover`.

## 7. Accessibility and platform behavior

### 7.1 Target and verification

- Target: **WCAG 2.1 AA** for text and UI contrast, keyboard operability, focus visibility, and status announcements. Full screen-reader certification on macOS/Linux is a Phase 2/7 goal; Phase 1 verifies the headless accessibility tree and labels for every MVP control.
- Every MVP command is reachable from the keyboard via the menu, palette, or shortcut. Every pointer action has a keyboard equivalent.
- Focus cannot get stuck: `Escape` closes every overlay/dialog and returns focus to the previous owner (editor by default); modal dialogs cycle focus only while open.
- Controls expose role, name, state, and relationships through the `ui` accessibility layer: menus (`menu`/`menuitem` with expanded state), tabs (`tab` with selected + dirty description), tree (`tree`/`treeitem` with expanded, level, selected), editor (`textbox` multiline + value/description), palette (`combobox` + `listbox` with active option), dialogs (`dialog` with title), buttons (`button`), toggles (`button` with pressed state), settings controls (`spinbutton`, `checkbox`, `combobox`).
- Status changes are announced: Problem counts, save success, "Checking…" completion, file conflicts, and LSP crashes. LSP crash notifications are polite; data-loss risks (conflict, failed save) are assertive and persistent.

### 7.2 Color, motion, and scaling

- Contrast is guaranteed by the token values in [§3](#3-theme-tokens); the Phase 1 test suite includes a token-contrast check so future edits cannot regress below 4.5:1 for text or 3:1 for non-text UI.
- Never color-only (see [§3.3](#33-editor-decorations-and-feedback)).
- Reduced motion (`ui` motion preference): disables overlay fade, caret blink, and spinner rotation (replaced by a static "Checking…" state). Functional transitions (cursor movement) are never animated.
- DPI: per-monitor DPI awareness; layout in logical pixels, rendering snapped to physical pixels; Phase 1 tests at 100%, 125% (development machine), 150%, and 200% with screenshots captured at physical resolution.
- High-contrast themes and full UI zoom are Phase 2; the MVP must remain usable under OS-level high contrast where the host forwards colors.

### 7.3 Terminal-specific interaction

- Terminal output colors come from the terminal palette (separate from UI tokens), with the default foreground mapped to `text.primary` and background `canvas`; bold/bright variants are derived by the terminal renderer.
- `Ctrl+C` copies when there is a selection and sends interrupt otherwise (platform conventions); paste is `Ctrl+V`/`Cmd+V`; right-click pastes on Windows/Linux. Multi-line paste into the terminal shows a one-time confirmation when the pasted text contains more than 5 lines; bracketed paste is used when the shell enables it.
- Terminal scrollback uses `ui.terminal`'s rows; selection highlights use `editor.selection`. Links open only with an explicit modifier click and never auto-execute.

### 7.4 Notifications, banners, and dialogs

- Toasts appear bottom-right above the status bar, stack vertically (max 3 visible, then "+N more" overflow), and never cover the status bar or the active editor line.
- Persistent conditions use banners, not toasts: recovery, conflicts, invalid workspace settings, large-file mode.
- Tab close uses the Save-changes dialog ([§2.5](#25-save-changes-dialog-dirty-close)). Window close with any dirty tab uses the multi-file variant; `Cancel` aborts the close.
- Destructive actions (delete to trash, discard recovery, revert) state exactly what will be lost and require explicit button activation; `Escape` cancels.

## 8. Responsive and window behavior

- Minimum window: **720 × 480 logical px**; smaller requests are clamped. Default first window: 1280 × 800 logical px, centered, clamped to the current display's work area (disconnected monitors are corrected on restore).
- Width rules:
  - ≥ 1100 px: sidebar default 280 px, panel default 240 px.
  - 900–1099 px: sidebar clamps to 240 px default; both sidebar and panel remain side-by-side with the editor.
  - < 900 px: sidebar max 40% of window, panel max 60% of window; the editor always keeps at least 320 px of width — if a drag would violate this, the drag clamps instead of collapsing the editor.
- Height rules: panel max 70% of the area between tab strip and status bar; editor always keeps at least 3 text rows.
- Sidebar and panel can each be collapsed to 0 via command or drag; their toggle shortcuts restore the last expanded size.
- Status bar items drop by priority as space runs out (see [§4](#4-typography)); palette, find widget, dialogs, and notifications clamp their widths to `window − 32 px`.
- Resizing the window while an overlay is open keeps the overlay anchored and visible; a dialog stays centered and re-clamps.
- Windows OS title bar is native; snap layouts and maximize work unchanged. macOS native menu integration is Phase 2.

## 9. Component states

| Component | Required states |
|---|---|
| Button (primary / secondary / ghost / destructive) | rest, hover, pressed, focus-visible, disabled with tooltip/reason. Primary: `accent.bg` + `text.onAccent`; secondary: `raised` + `border.strong`; ghost: transparent until hover; destructive: `error` text on `raised` |
| Text input / search field | rest (`raised`, `border.strong`), hover, focus (`focus` border + ring), error (border + inline message), disabled; placeholder in `text.muted` |
| Icon button | rest, hover (`hover` bg), pressed (`active` bg), focus-visible, active/selected (accent color + indicator), disabled; 22–24 px hit target |
| Tree row | rest, hover, selected (`active` bg + focus bar when focused), focus-visible, editing (inline input), deleted/missing, cut dimming (Phase 2) |
| Tab | active (canvas + accent top edge + primary text), inactive (`surface` + secondary text), hover, focus-visible, dirty (dot replacing `×`), preview (italic), deleted (strikethrough + badge), dragging (Phase 2) |
| Panel tab | active (primary text + accent underline), inactive (muted), hover, focus-visible, unread dot, close affordance |
| Status item | rest, hover (12% white overlay), pressed (20%), focus-visible; non-interactive plain label variant |
| Palette result row | rest, hover, selected (accent bg + onAccent), disabled (muted + no handler) |
| Toggle button (find options) | off, on (`accent.fg` + `active` bg + pressed state), hover, focus-visible, disabled (no query) |
| Settings control | rest, hover, focus, changed from default (accent dot + tooltip), invalid (error border + message), read-only (workspace default view) |
| Notification / banner | info, success, warning, error; action buttons; dismiss; timer paused on hover/focus |
| Resizer | rest (transparent), hover/active (`focus` 2 px line), dragging, focus-visible (arrow-key resize) |
| Scrollbar | rest (thumb `border.strong` 60% alpha), hover (full), dragging (full `text.muted`), focus-visible |

## 10. Phase 1 handoff

1. Create `pkg/ide_theme` (or equivalent) holding the token keys and both theme tables exactly as [§3](#3-theme-tokens); expose a typed `Theme` consumed by workbench views; write a unit test asserting every text token meets 4.5:1 on its allowed surfaces.
2. Replace the S1 placeholder palette with these tokens and real vector icons; capture golden frames for the main workbench, Welcome, palette, quick open, find/replace, dirty-close dialog, and Settings at 100% and 125% scaling.
3. Implement focus/traversal/accessibility behavior from [§6](#6-interaction-and-focus-model) and assert names/roles in the headless accessibility tree; verify `Escape` focus restoration in every overlay test.
4. Detect OS appearance on first run for the initial theme; persist explicit user choice in user settings.
5. Resolve open host questions during the first Phase 1 week: available `ui` font-weight support, platform font resolution used by S1, native appearance-change notifications, and DPI-change relayout. Record any deviation from this document in the Phase 1 design notes rather than silently diverging.
