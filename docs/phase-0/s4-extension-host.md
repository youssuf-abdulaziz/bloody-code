# S4 — Extension-host boundary: probe and recommendation

**Status:** Phase 0 recommendation, 2026-12-30. This is **not** the binding Phase 4 host ADR and selects no production bridge code.  
**Evidence:** [s4_ext_host.txt](evidence/s4_ext_host.txt) · throwaway probe in [`spikes/s4_ext_host/`](../../spikes/s4_ext_host/)  
**Related:** [ADR 0001](../adr/0001-blood-first-with-extension-sidecar.md) · [Roadmap Phases 4–5](../roadmap.md#phase-4--declarative-extensions) · [Research §2.2–2.4](../research.md)

## 1. Recommendation

1. **Primary path for Phase 5: reuse the upstream Code-OSS extension host (MIT)** behind the Blood workbench's WB RPC boundary, pinned to the Code-OSS release that matches our VS Code compatibility baseline (1.136.x today). Blood continues to own the workbench, editor, canonical documents, and all `MainThread*` behavior through an adapter package (`ide_ext_bridge`).
2. **Bundle the extension host on an Electron runtime launched as Node** (`ELECTRON_RUN_AS_NODE=1`), not stock Node, so native `.node` modules built for VS Code's Electron ABI can load. This is a runtime recommendation, not yet a proven boot.
3. **Do not adopt Theia's plugin host as the primary path.** Its `@theia/plugin-ext` is EPL-2.0 OR GPL-2.0-only WITH Classpath-exception-2.0, it pulls a large `@theia/*` + Monaco stack, and its workbench coupling makes it a poor fit inside a native Blood UI.
4. **Keep the compatibility shim only as a harness and fallback.** The Phase 0 probe proved the Blood-side WB RPC pattern with one real extension, not that an in-house shim can reach VS Code API breadth.

**What must happen before this becomes a commitment:** Phase 4 must (a) boot the Code-OSS extension host outside VS Code with Electron-as-Node, (b) load a small real-extension set including one native-module extension, (c) record license/notices review, and (d) record the final choice in an ADR. If the Code-OSS host cannot be booted and adapted within Phase 4's timebox, the fallback is the shim for a deliberately narrow T0/T1 corpus — not Theia without an approved license exception. **Phase 5 remains gated on that ADR** ([roadmap](../roadmap.md#phase-4--declarative-extensions)).

## 2. What the Phase 0 probe actually proved

The probe is deliberately small and disposable:

- `spikes/s4_ext_host/ext/` is a real CommonJS VS Code extension manifest (`package.json` with `engines.vscode`, `activationEvents`, `contributes.commands`, `main`) and `extension.js`. It registers `bloodIdeProbe.greet` through `vscode.commands.registerCommand`, calls `window.showInformationMessage`, and returns `{ greeting, extensionPath, node }`.
- `spikes/s4_ext_host/sidecar.mjs` is a minimal Node sidecar. It intercepts `require('vscode')` through `Module._load`, supplies a tiny `vscode` shim (`commands`, `window.showInformationMessage`, `window.createOutputChannel`, `workspace.workspaceFolders`, `Uri`, `EventEmitter`, `Disposable`, `ExtensionMode`), activates the extension, and speaks newline-delimited JSON with the Blood process over stdio.
- `spikes/s4_ext_host/main.blood` is a mock command registry: it spawns the sidecar, waits for the `ready` frame, invokes the extension command, invokes an unknown command, sends `deactivate`, and checks the replies.

Observed in [evidence/s4_ext_host.txt](evidence/s4_ext_host.txt) on Windows 11 x64 with Node `v26.15.1`:

| Check | Result |
|---|---|
| Sidecar started and extension activated | `ready=true`; `registered_real_command=true`; `activateResult={"activated":true}` |
| Blood mock registry invokes the extension command | `sent_invoke=true`, `got_result=true`; result contains `"greeting":"Hello, Blood!"`, the extension path, and `"node":"v26.15.1"` |
| UI call is captured | `uiCalls` contains `showInformationMessage` with `"Hello, Blood, from a VS Code extension"` |
| Unknown command fails cleanly | `error: "command not registered: bloodIdeProbe.missing"`; sidecar stayed alive to handle the next request |
| Deactivate disposes subscriptions | `deactivated: {"deactivated":true}`; `remainingCommands: []` |

**Limits of the evidence.** One trivial, pure-JavaScript extension; a hand-written subset of the `vscode` API; no Code-OSS host booted; no Theia host booted; no native module, webview, workspace trust, multi-extension activation graph, activation-event engine, configuration, document sync, or API conformance suite. Node was launched directly; Electron-as-Node was not tested. The probe validates the **shape** of the boundary (separate OS process, framed RPC, command invocation, clean failure and shutdown), not candidate compatibility or performance.

## 3. Candidate comparison

| Criterion | Code-OSS extension host reuse | Theia `plugin-ext` integration | Own compatibility shim |
|---|---|---|---|
| Verified license | MIT (`microsoft/vscode` `LICENSE.txt`; local `Code` package.json also MIT). Microsoft's shipped product customizations are not covered by this reuse. | `EPL-2.0 OR GPL-2.0-only WITH Classpath-exception-2.0` (`@theia/plugin-ext` package.json; repo has `LICENSE-EPL` and `LICENSE-GPL-2.0-ONLY-CLASSPATH-EXCEPTION`, plus MIT-licensed files). | MIT (Blood-owned code). |
| Compatibility ceiling | Highest: it is the upstream host extensions are tested against. API and activation semantics match the pinned VS Code baseline by construction. | Good but not identical: Theia tracks VS Code API versions on its own cadence; its plugin host has Theia-specific service contracts and documented differences. | Unbounded work; starts far below both and trails every VS Code release. |
| Fit with a native Blood workbench | Host is the extension-side `ExtHost*` implementation; Blood must implement the main-thread `MainThread*`/RPC counterpart for the supported API slices. Large surface, but it is the same API adapter any extension-compatible editor needs. | Plugin host is wired through Theia's DI/backend/frontend and Monaco-oriented workbench services; using it means importing or emulating a second workbench stack. | Fits Blood by definition, but every API and semantic detail is ours to build and keep compatible. |
| Runtime/native modules | Built for Electron's Node ABI; best paired with Electron-as-Node at the matching baseline. | Theia runs on Electron or browser backends with its own Node runtime assumptions; same ABI pinning problem. | Stock Node or Electron-as-Node; we choose per corpus. |
| Integration cost and risk | High: internal, non-public RPC protocol; bundled output is large and version-coupled; extracting/booting it without VS Code's full workbench is unproven. | High: license review plus a large TypeScript dependency graph (`@theia/plugin-ext` depends on 20+ `@theia/*` packages and `@theia/monaco-editor-core`, among others). | Very high long-term; deceptively cheap for one command, expensive for real compatibility. |
| Update cadence | Pin to our VS Code baseline; adopt security/API updates on our schedule. | Must track Theia and VS Code baselines independently; Theia version churn is an extra moving part. | Entirely ours, forever. |
| Phase 0 role | Recommended primary, subject to Phase 4 boot test. | Rejected for the primary path on license complexity and workbench coupling. | Prototyped boundary harness; fallback only. |

### 3.1 Code-OSS extension host reuse

The local VS Code 1.136.2 install contains the compiled host at `resources/app/out/vs/workbench/api/node/extensionHostProcess.js` (2,247,450 bytes). That confirms the host ships as a separable process entry point, but not that it can be booted without VS Code's surrounding services. Its protocol is an internal contract, not a public standalone API. Reusing it therefore means:

- pinning a Code-OSS source tag matching the 1.136.x compatibility baseline (do not track `main`, which was at a different version during this review);
- building or vendoring the host bundle plus the minimum Code-OSS modules it needs, with Microsoft's MIT notice preserved;
- implementing the Blood-side main-thread adapter (`MainThreadCommands`, `MainThreadWindow`, `MainThreadDocuments`, configuration, diagnostics, workspace edits, etc.) incrementally behind API-slice coverage tables;
- accepting that upgrading the host later requires re-testing the adapter against the new internal protocol.

This is the highest-fidelity and highest-integration-cost option. It is the only candidate whose compatibility ceiling is "same as VS Code" rather than "whatever someone reimplemented".

### 3.2 Theia plugin host

Theia demonstrates that a non-VS Code workbench can host VS Code extensions, and its host split is a useful design reference. It is not a drop-in library: `@theia/plugin-ext` 1.78.0 declares dependencies on Theia's core, debug, editor, filesystem, Monaco, notebook, preferences, SCM, task, terminal, test, workspace, and other packages. Adopting it would either pull Theia's architecture alongside the Blood workbench or require carving out Theia internals — while owing EPL-2.0/GPL-Classpath obligations on the Theia parts. That is disproportionate for a Blood-first, native-UI product, and the license posture is harder than the MIT options. If legal review later finds a specific Theia component compelling, it should be evaluated on its own as an optional, isolated process — not as the foundation.

### 3.3 Compatibility shim

The shim is the fastest way to prove the Blood-side boundary and is useful for deterministic contract tests. As a product host it would require re-implementing the VS Code extension API, activation events, document/editor synchronization, language-feature providers, webview messaging, secret storage, and the subtle semantics thousands of extensions rely on. That is a multi-year compatibility program with a permanently moving target. Keep it as the test harness for WB RPC and for an offline "tiny extension" mode; do not budget it as the road to D4/D5.

## 4. Runtime choice: Electron-as-Node vs stock Node

| Criterion | Electron launched as Node | Stock Node |
|---|---|---|
| Verified license | MIT (Electron contributors / GitHub Inc.; local VS Code `LICENSE`). Electron packages include Chromium/Node third-party notices. | MIT (Node.js contributors). |
| Native `.node` modules | Matches VS Code's runtime ABI when pinned to the baseline's Electron major. VS Code extensions with native modules are built for Electron's Node ABI. | Different ABI from VS Code's runtime; `.node` addons often fail to load or must be rebuilt, breaking "unmodified extension". |
| Node/JS behavior | Embedded Node version is whatever the pinned Electron ships; matches VS Code's own `process.versions` closely. | Latest standalone Node (the probe used 26.15.1); generally compatible for pure JS but not identical to VS Code. |
| Footprint and updates | Larger binary (includes Chromium code and resources even when only used as Node); security updates follow Electron releases. | Smaller; security updates follow Node releases. |
| Suitability | **Recommended primary** for Code-OSS host reuse and native-module compatibility. | Useful for the probe, CI tooling, and a pure-JS shim fallback; not sufficient for the full corpus. |

The probe ran on stock Node and proves only that pure-JS extensions can be hosted this way. Electron-as-Node was **not** tested in Phase 0. Phase 4 must boot the Code-OSS host under Electron-as-Node, verify `process.versions`/ABI against the baseline, and load at least one real extension with a native module before this choice is locked in the ADR. A kill switch that disables extension loading (`extensions.enabled = false`, `--disable-extensions`) must keep the rest of the IDE fully functional.

## 5. Security and license obligations

**Security.** Neither Node nor Electron is a security sandbox for extension code: an extension runs with the user's privileges, can read/write files, spawn processes, and use the network unless the OS restricts it. The process boundary protects availability and integrity of the workbench — crashes, hangs, and memory corruption in the host cannot directly corrupt Blood's UI or canonical documents — and WB RPC validates every mutation. It does not turn a malicious extension into a safe one. Required controls before Phase 5:

- explicit user install/consent only; no silent installs from workspace recommendations;
- workspace-trust gating: untrusted workspaces do not auto-activate workspace-dependent extensions;
- typed, bounded, versioned WB RPC with deadlines, schema validation, and no direct UI state access; canonical documents stay in Blood and edits apply as versioned workspace edits;
- per-extension crash containment, activation timeouts, quarantine after repeated failures, and restart that resends open documents without losing text;
- webviews remain a separate sandboxed surface (Phase 4/5 spike) with CSP, per-view storage partition, and no Node integration;
- pinned Code-OSS/Electron versions, SBOM, signed release artifacts, and a clear disclosure that extensions are third-party code.

**Licensing.** Code-OSS and Electron are MIT and compatible with shipping notices and source attribution; Node's MIT license applies to the runtime. Microsoft's distributed VS Code adds proprietary branding, Marketplace access, telemetry, and extensions that must not be copied; reuse comes from the MIT Code-OSS repository, not from the installed Microsoft product. Theia's EPL-2.0/GPL-Classpath terms are not equivalent and would need legal review if ever used. A complete dependency/license inventory starts in [dependencies.md](dependencies.md); legal review and an SBOM are Phase 4/5 gates. This document is engineering input, not legal advice.

## 6. Phase 4 validation checklist (hard gate for Phase 5)

- [ ] Choose and pin the Code-OSS tag matching the VS Code baseline; record commit and license/notice files.
- [ ] Build/vendor the extension host bundle and boot it **outside VS Code** under Electron-as-Node.
- [ ] Connect it to a minimal Blood WB RPC adapter and run commands, `window` messages, configuration read, document open/change, and one language provider end to end.
- [ ] Load a real extension with a native `.node` module; confirm ABI load and capture `process.versions`.
- [ ] Record startup time, idle and load memory, and RPC round-trip latency budgets for the host.
- [ ] Run the Phase 4 security review and license review; publish notices/SBOM plan.
- [ ] Record the host + runtime ADR. If boot testing fails inside the timebox, record the fallback explicitly (shim for T0/T1; Theia only with an approved exception).

## 7. Open questions

- How much of the Code-OSS host bundle must be built vs vendored, and what is its real dependency footprint at the 1.136.x tag?
- Which main-thread adapter services are mandatory to boot the host at all (versus only needed by some extensions)?
- Does Electron-as-Node at the baseline Electron major load `.node` modules built for VS Code without rebuilds on Windows, macOS, and Linux?
- What is the acceptable bundle-size and memory cost for an optional sidecar that most MVP users do not enable?
- Which Open VSX corpus extensions (T0–T3) become the Phase 5 acceptance set, and which need webviews or debugging before they can be targeted?
