# ADR 0001 — Blood-first code with a bundled Node extension-host sidecar

- **Status:** Proposed — owner sign-off requested
- **Date:** 2026-12-29
- **Deciders:** project owner; engineering lead; legal/licensing review before Phase 5
- **Related:** [Roadmap](../roadmap.md) · [Architecture §12](../architecture.md#12-extension-architecture) · [Compatibility §5–6](../compatibility.md#5-extension-compatibility-strategy)

## Context

The project constraint is **"use Blood lang"**: all first-party application code is written in Blood. The product goal is a **drop-in replacement for VS Code**, which includes running unmodified open-source VS Code extensions.

Unmodified VS Code extensions are JavaScript/TypeScript programs. The large majority rely on Node.js APIs (`fs`, `path`, `child_process`, `net`, `Buffer`, and others), on the `vscode` module, and sometimes on native `.node` modules. Blood cannot execute JavaScript today, and writing a Node-compatible JavaScript runtime in Blood is not a realistic prerequisite for an IDE — it would be a larger project than the IDE itself and would still lag Node's API surface, native modules, and security patches.

The tension is real: "use Blood" and "run unmodified VS Code extensions" cannot both hold without an exception.

## Decision

1. **All first-party code is Blood.** This includes the workbench, UI, editor engine, text/document model, workspace and file services, search, configuration, keybindings, LSP and DAP clients, Blood tooling adapters, terminal management, persistence, CLI, launcher/broker, and updater. First-party code never uses TypeScript, JavaScript, Rust, or C for application logic. Native C/Objective-C shims are allowed only as thin platform bindings behind Blood APIs, following the pattern already used by Blood's `pkg/ui` and `pkg/pty`.

2. **One bundled runtime exception:** a **Node-compatible extension-host sidecar** runs unmodified extension code in its own process and communicates with the Blood workbench over a typed, versioned RPC bridge (WB RPC). It is:
   - **optional at runtime** — never started until an installed extension needs code execution, and disabled entirely by a setting or build flag;
   - **isolated** — a separate process, with no direct access to Blood's UI thread, document buffers, or state files; all mutations go through validated WB RPC calls;
   - **not first-party application logic** — it is a runtime plus whichever extension-host implementation the host-strategy decision selects (Code-OSS extension host, Theia plugin host, or a compatibility shim). It is not a place to put Blood IDE features.

3. **Extension support is staged.** Declarative extensions (themes, snippets, keybindings, grammars, language configuration) work in Blood without executing code (Phase 4, D3). The sidecar arrives in Phase 5 (D4). If this decision is rejected, the plan stops at D2 for procedural extensions and D3 for declarative ones: the product can still be a VS Code-compatible native editor, but it must not be called an extension-compatible drop-in.

4. **Host implementation and runtime are deferred to a funded decision.** The Phase 0 S4 prototype and the Phase 4 design compare:
   - reusing the MIT-licensed Code-OSS extension host with a Blood main-thread adapter;
   - integrating Theia's EPL-2.0 plugin host;
   - a compatibility shim over a Node runtime;

   and compare a stock Node runtime against an Electron runtime launched as Node (`ELECTRON_RUN_AS_NODE`) for native-module ABI compatibility. The chosen combination gets its own ADR and license review before Phase 5 starts. The WB RPC boundary is designed to be independent of that choice.

5. **Registry policy:** extensions come from Open VSX or user-provided VSIX files. Microsoft Marketplace endpoints and Microsoft's proprietary extensions are out of scope ([compatibility §6](../compatibility.md#6-exclusions)).

## Consequences

**Positive**

- The workbench, editor, and all product behavior remain Blood, satisfying the constraint where it matters most.
- Unmodified open-source extensions are reachable, which is what makes the drop-in claim possible.
- The sidecar boundary keeps extension crashes, leaks, and Node-version churn out of the workbench.
- Declarative extensions deliver value before the sidecar exists and validate the contribution model early.

**Negative and risks**

- The product bundles a non-Blood runtime (tens of MB) and inherits its security update cadence.
- A separate process adds startup cost, IPC latency, and state-synchronization complexity (stale edits, document versioning, host restarts).
- Extension host licensing and notices (MIT for Code-OSS/Electron/Node, EPL-2.0 if Theia is used) become release blockers.
- "Use Blood lang" now has a documented exception; some stakeholders may consider that disqualifying — hence this ADR requires explicit sign-off.
- Extension compatibility is the largest and least certain part of the roadmap (Phases 5–7).

**Mitigations**

- Lazy sidecar start; on-demand host spawn per window; memory budgets in the compatibility scorecard.
- Canonical document state stays in Blood; the host holds mirrors and submits versioned edits; host restart resyncs from the workbench and never loses text.
- License inventory and SBOM from Phase 0; legal review before Phase 5; notices shipped in the app.
- A kill switch (`extensions.enabled = false` / `--disable-extensions`) yields a fully functional D3 editor.

## Alternatives considered

| Alternative | Why not chosen |
|---|---|
| **No extension runtime at all** (strict Blood-only; stop at D2/D3) | Honest and simpler, but abandons the user's "drop-in replacement for VS Code" requirement for the extensions most developers rely on. Viable only if the owner rejects this ADR |
| **Write a Node-compatible JS runtime in Blood** | Not feasible: far larger than the IDE, requires JS engine work, Node API parity, native-module support, and ongoing security maintenance |
| **Run extensions in-process in a Blood-hosted JS engine** | Weak isolation (an extension bug can crash or freeze the workbench), no Node APIs, no native modules; fails the compatibility goal |
| **Custom Blood/WASM plugin API** (as Lapce/Zed do) | Good sandbox model for a future first-party API, but gives zero unmodified VS Code extension compatibility |
| **Adopt Theia or Code-OSS for the whole workbench** | Would solve extensions by making the app a TypeScript/Rust project, violating the Blood-first constraint (see [ADR 0002](0002-native-ui-and-editor-engine.md)) |

## Sign-off requested

**Question for the owner:** Is bundling a Node-compatible extension-host sidecar, isolated in its own process and started only when needed, acceptable under "use Blood lang"?

- **Yes** → proceed with this ADR; Phases 5–7 are in scope, with the host/runtime decision deferred to the Phase 4 design.
- **No** → amend the roadmap: remove Phases 5–7's extension-host scope, redefine the goal as a Blood-native VS Code-compatible editor (workspace, shortcuts, CLI, declarative extensions), and stop using extension compatibility in the drop-in definition.

## Follow-up

- Phase 0 S4: time-boxed prototype and host comparison.
- Phase 4: funded host/runtime design, license review, and a separate ADR before Phase 5.
- Phase 5 onward: publish API coverage and scorecards; revisit the runtime baseline at each VS Code baseline update.
