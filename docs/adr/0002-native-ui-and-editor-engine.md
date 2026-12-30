# ADR 0002 — Native Blood UI and an in-repo code editor engine

- **Status:** Proposed — planning baseline, to be validated by Phase 0 spikes S1 and S2
- **Date:** 2026-12-29
- **Deciders:** project owner; engineering lead; UI/editor tech lead
- **Related:** [Roadmap](../roadmap.md) · [Architecture §7](../architecture.md#7-code-editor-engine) · [MVP](../mvp.md)

## Context

Two stacked choices define how the product looks, feels, and gets built:

1. **UI shell technology.** Electron + a web renderer is how VS Code (and Theia) work. Blood has a native immediate-mode UI package (`pkg/ui` + `ui.app`) with a native GPU window, `ui.terminal`, `ui.FakeShell` for headless testing, and platform integration through `ui.desktop`.
2. **Editor widget.** Blood's `pkg/ui` ships `ui.editor`, a multiline text widget. A VS Code-class code editor needs viewport-only rendering for million-line files, decoration layers (syntax, semantic tokens, diagnostics, selection, search), IME, grapheme/width-correct movement, folding, wrapping, multi-cursor, snippet sessions, find/replace, and completion integration. A code editor must also be able to meet hard latency budgets and survive external-change and undo semantics.

A web-based stack (Electron + Monaco) would deliver editor features sooner, but it would make the application a JavaScript/TypeScript project at its core, contradicting the Blood-first constraint. Reusing `ui.editor` as-is risks being unable to reach VS Code-grade behavior and latency without either rewriting it upstream or building a parallel editor anyway.

## Decision

1. **The workbench UI is native Blood**, built on `pkg/ui` immediate-mode primitives and `ui.app` windowing. No Electron, Chromium, or web renderer is used for the workbench, panels, or editor chrome. Web tech appears only inside sandboxed webview guest surfaces (Phase 5, via a native web-engine embedding package), never as the application shell.
2. **The code editor is an app-owned Blood engine, `ide_editor`,** built on `ide_text` (piece-tree buffer, UTF-16 positions, undo transactions, line index) and `pkg/ui` drawing/input primitives. `ui.editor` is treated as a reference and a source of reusable low-level primitives (IME input sink, text measurement, scroll behavior), not as the final editor.
3. **`ide_editor` is designed for the full feature set from the start, implemented incrementally.** Its view model supports multiple selections in its API even though the MVP exposes one; it renders only the viewport from layered, versioned decorations; layout is lazy and per visible line; all edits go through transactions on the canonical document.
4. **Both choices are release-gated by measurement.** Phase 0 S1/S2 must prove on the first target OS that a native window with keyboard, mouse, IME, and clipboard works, and that the editor reaches the Gate 0 latency and open-time budgets on 10k-line, 100k-line, and 10 MB files. If the editor spike fails, the response is to change or extend `pkg/ui` primitives and the Blood editor layer — not to adopt Electron or Monaco.
5. **Webviews are isolated guests, not a back door.** Phase 5 webview support embeds a native OS web engine (WebView2, WKWebView, WebKitGTK) in a reserved child surface with CSP, partitioning, and no Node integration, preceded by a Phase 4 embedding spike on every 1.0 OS.

## Consequences

**Positive**

- The whole workbench stays Blood; no JS build toolchain, no bundled browser for the shell, no TypeScript in the core.
- Native rendering gives direct control over input-to-paint latency, memory, file sizes, and platform accessibility surfaces.
- The editor's document, decoration, and input models are shaped exactly for the product, avoiding Monaco's web-centric API constraints.
- `pkg/ui` improvements (text measurement, IME, accessibility, windowing) can be contributed upstream, benefiting Blood generally.
- Testing can use `ui.FakeShell`/headless scene tests and golden frames without a browser harness.

**Negative and risks**

- **Editor feature gap.** VS Code's editor represents years of work: multi-cursor edge cases, wrapping/folding interactions, IME, bidi, grapheme clusters, snippets, diff/merge, large-file handling. Building it in Blood is a multi-phase effort and the single biggest schedule risk after the extension host.
- **Platform maturity.** `pkg/ui` on Windows is experimental; `ui.desktop` gaps exist on Windows/Linux. IME, font fallback, and accessibility may expose missing primitives that must be fixed upstream or in thin platform shims.
- **Ecosystem effects.** The team cannot lean on browser engines for layout/accessibility/HTML UI, so every widget (palette, tree, lists, dialogs, virtualized views) is in-repo Blood code.
- **Editor-owned UX surface.** Features like diff editors, notebooks, custom editors, and rich webviews need careful boundary design so extensions can render without compromising the native workbench.
- **Webviews require new native embedding work** on three operating systems, with security and input-focus complexity.

**Mitigations**

- Phase 0 measures the hard budgets before Phase 1 commits; failure triggers a documented fallback (extend `pkg/ui`, rewrite the layer) rather than scope drift to Electron.
- 15–20% of each phase is reserved for toolchain/upstream changes; `pkg/ui`, `pkg/syntax`, and FFI sit behind app-owned interfaces.
- Editor requirements are derived from VS Code behavior (fixtures and golden frames) rather than invented.
- The editor is built feature-slice by feature-slice with acceptance tests per slice; the MVP list is closed.
- Webview embedding is spiked in Phase 4 before webview-dependent corpus targets are treated as pass/fail.

## Alternatives considered

| Alternative | Why not chosen |
|---|---|
| **Electron + Monaco workbench** (VS Code/Theia approach) | Would be the fastest path to editor features and webview behavior, but makes the app a TypeScript/JS project and violates the Blood-first constraint |
| **`ui.editor` as the final code editor** | A plain multiline widget lacks the decoration model, viewport layout, multi-cursor, folding/wrapping, and input pipeline needed for VS Code-grade editing; extending it in place would couple the app's core to unstable upstream internals |
| **Use Monaco (web) embedded for the editor only** | Requires a browser engine inside the native window, adds a JS core to the most critical hot path, breaks the Blood-only first-party rule, and complicates accessibility, themes, and latency measurement |
| **Adopt a native Rust editor core via FFI** (as Lapce/Zed built) | Fast, but introduces a second implementation language in the first-party core; FFI boundary across text/edit state would be costly and contradicts "first-party code in Blood" |
| **Browser-based (WASM) Blood app** | Loses native windowing/integration, still needs a web engine, and does not solve the editor effort |

## Validation plan

| Check | Gate |
|---|---|
| Resizable native window with menu bar, activity bar, sidebar, tabs, editor, panel, status bar; keyboard, mouse, IME, clipboard, resize | Phase 0 S1 |
| Viewport render with line numbers, selection, syntax colors; typing, undo/redo, find on 10k-line and 100k-line and 10 MB files within Gate 0 budgets | Phase 0 S2, re-run every phase |
| Grapheme/width-aware movement, combining marks, emoji, CJK, IME composition commit/cancel | Phase 0/1; fixtures in CI |
| Native web-engine embedding (tracking, clipping, focus, input, CSP) on each 1.0 OS | Phase 4 spike, hard prerequisite for Phase 5 webview targets |
| Golden-frame and headless accessibility tests in CI | From Phase 1 |

## Follow-up

- Record Gate 0 measured numbers in the Phase 0 report and update this ADR's status accordingly.
- Decide which `pkg/ui` primitives are reused versus added upstream during S2; file upstream issues/PRs for gaps found.
- If Gate 0 fails on all OSes, write a follow-up ADR describing the revised editor approach before any Phase 1 feature work.
