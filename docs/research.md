# Research Notes

**Status:** findings as of 2026-12-29. All sources below were accessed on that date.  
**Purpose:** record what the plan is based on, what it implies, and what remains unverified. This is a planning input, not a benchmark report — no Blood IDE code exists yet.

## 1. Baseline on the development machine

| Tool | Version / state |
|---|---|
| Blood | `0.0.26` installed via the official toolchain |
| VS Code | `1.136.2` (stable) |
| Node.js | `v26.15.1` |
| Git | `2.50.1` |
| OS | Windows 11 x64 |

The VS Code build present on the machine is the Microsoft-distributed product (proprietary Marketplace, product customizations) built from the MIT-licensed Code-OSS source. Compatibility fixtures compare against this installed build's observable behavior, not against its proprietary components.

## 2. Findings

### 2.1 Blood

**Sources:** [anomalyco/blood](https://github.com/anomalyco/blood) (README, repository layout, `skills/blood/SKILL.md`, `editors/README.md`, package READMEs and source for `pkg/ui`, `pkg/ui/terminal`, `pkg/ui/app`, `pkg/pty`, `pkg/watch`, `pkg/git`, `pkg/syntax`, `pkg/tree_sitter`, `pkg/fuzzy`, `pkg/jsonrpc`, `pkg/diff`, `pkg/regex`, `pkg/zip`, and target/platform documentation); local `blood 0.0.26` CLI help.

| Finding | Evidence | Implication for Blood IDE |
|---|---|---|
| Blood is early pre-alpha and explicitly makes no backward-compatibility promise before 1.0 | Project docs and README; version `0.0.26` | Pin the toolchain and packages; budget 15–20% of every phase for upgrades; wrap unstable APIs behind app-owned interfaces |
| A native immediate-mode UI package exists (`ui` + `ui.app`) | `pkg/ui` README and examples; `ui.app.Runner`; headless `ui.FakeShell`/scene testing | A native Blood window with custom widgets is viable on paper; no Electron needed for the workbench |
| `ui` includes text input with IME support, text measurement, basic multiline editor (`ui.editor`), and a terminal view (`ui.terminal`) | `pkg/ui` and `pkg/ui/terminal` READMEs/API | Text measurement and the IME input sink are reusable primitives; `ui.editor` is a plain multiline widget, not a code editor (no decorations, multi-cursor, folding, or large-file layout) |
| Support quality differs by platform; the `ui` backend on Windows is experimental, and `ui.desktop` has gaps on Linux and Windows (for example notifications and credential storage) | `pkg/ui` and target docs; README notes | Gate 0 must prove the shell, IME, dialogs, and editor on the chosen first OS; `ide_platform` must own OS-integration gaps rather than scattering workarounds |
| PTY support exists (`pkg/pty`) and integrates with `ui.terminal`; `.bat`/`.cmd` files cannot be spawned directly on Windows | `pkg/pty` and `ui.terminal` docs | Terminal is feasible; profiles must resolve to real executables (`pwsh.exe`, `powershell.exe`, `cmd.exe`) and pass flags explicitly |
| `blood lsp` currently covers initialization, diagnostics, hover, go-to-definition, document symbols, and folding, but not completion, rename, or find-references | Blood editor/LSP documentation at baseline | MVP relies on `blood lsp` for the covered features and uses in-document word completion; semantic completion/rename/references are Phase 2+ and depend on a server that provides them |
| `pkg/syntax` provides Blood syntax highlighting; `pkg/tree_sitter` is alpha and needs a Blood external scanner for full grammar support | Package READMEs | Use `pkg/syntax` in the MVP; build a Blood TextMate engine for declarative grammars in Phase 4; treat tree-sitter as a later structural layer |
| `pkg/git` is read-only; process and file utilities (`pkg/pty`, `pkg/watch`, `pkg/walk`, `pkg/fuzzy`, `pkg/jsonrpc`, `pkg/regex`, `pkg/diff`, `pkg/zip`, `pkg/bsqlite`) exist | Package READMEs | Read-only status/changes can use `pkg/git`; staging, commits, and history need the `git` CLI or additional plumbing. `pkg/jsonrpc` helps with LSP/DAP framing; VSIX handling can build on `pkg/zip` with strict validation |
| `std.json` is strict JSON, not JSONC | Standard library docs | Settings/keybindings files need an in-repo JSONC parser with comment-preserving edits (`ide_config`) |
| The standard library's crypto/TLS is unaudited | Project docs/README warnings | Open VSX and update downloads must go through OS-native TLS (WinHTTP, NSURLSession, system libcurl) behind a small Blood FFI package |
| The toolchain is LLVM-based and multi-target; FFI to C is supported, and native shims are an accepted pattern for platform bindings | Repository docs and existing `pkg/ui`/`pkg/pty` implementations | Native C/Objective-C/Win32 shims are acceptable **as platform bindings behind Blood APIs**, matching upstream practice; they are not a license to write app logic in C |
| Upstream has its own skill/agent documentation and editor notes | `skills/blood/SKILL.md`, `editors/README.md` | The team should follow upstream idioms and contribute UI/terminal/language fixes upstream; editor experiments described there informed the MVP scope |

**Not verified yet (belongs in Phase 0):** real typing latency of `ui` on Windows, IME behavior under composition, clipboard formats, font fallback and glyph shaping quality, Windows dialog/notification coverage, and how much of `ui`'s text-measurement API is exposed for a custom editor. These are exactly the risks S1 and S2 exist to measure.

### 2.2 VS Code and Code-OSS

**Sources:** [microsoft/vscode](https://github.com/microsoft/vscode) (README, LICENSE, `src/vs/workbench/api` layout, extension host and API-related files), [VS Code API docs — Extension host](https://code.visualstudio.com/api/advanced-topics/extension-host), [VS Code API extension guides](https://code.visualstudio.com/api), and the [Microsoft Marketplace terms](https://marketplace.visualstudio.com/) as they apply to third-party clients.

| Finding | Evidence | Implication |
|---|---|---|
| Code-OSS is MIT-licensed, but Microsoft's distributed VS Code adds proprietary product customizations (Marketplace access, Microsoft telemetry/experiments, branded assets, some proprietary extensions) | Repository `LICENSE.txt`, `product.json` handling, README and distribution docs | Code-OSS source may be reused with notices; Microsoft's Marketplace, branding, and services may not be taken. Our compatibility baseline is behavior, not Microsoft's product configuration |
| Extensions run in a dedicated **extension host**, separate from the UI/renderer process | Extension host documentation | Confirms the architectural boundary: extensions never run in the workbench process. Blood IDE can mirror the boundary while using its own workbench |
| The extension host runs JS/TS extension code on a Node.js-based runtime; web extensions run on a worker runtime without Node | Extension host documentation | Unmodified local extensions need Node-compatible APIs, not just an event loop. A browser-only or pure-Blood interpreter would not run them |
| The extension API (`vscode` module) is very large: the API implementation and the main-thread↔host protocol files are thousands of lines each and span commands, window, workspace, languages, debug, tasks, SCM, tests, notebooks, webviews, comments, timeline, and more | `extHost.api.impl.ts`, `extHost.protocol.ts` and related `extHost.*` / `mainThread.*` files in `src/vs/workbench/api` | Achievable extension compatibility is gated by API surface breadth, not by the transport. This is why the roadmap isolates declarative extensions (Phase 4) and makes procedural compatibility a multi-phase burn-down (Phases 5–7) |
| Extensions commonly ship as VSIX packages with a `package.json` manifest and optional native `.node` modules built for the Electron Node ABI | VS Code extension packaging docs; extension host docs on native modules | VSIX parsing is needed at D3; the runtime decision must consider Electron-as-Node versus stock Node for ABI compatibility |
| Many popular extensions are proprietary or service-bound (Remote-SSH, Live Share, Copilot, Settings Sync) | Extension marketplace listings and docs | Cannot be part of an honest drop-in claim; must be explicit exclusions |
| VS Code's "proposed API" is gated, unstable, and mostly used by built-in/Microsoft extensions | VS Code API docs; `enabledApiProposals` | Public-API extensions are the target corpus; proposed-API-only extensions are excluded |
| The UI is Electron/web technology; Monaco is the editor component | Repository layout, VS Code docs | Monaco's feature set is a useful requirements reference, but using Electron+Monaco would violate the Blood-first constraint and is rejected (ADR 0002) |
| VS Code's workspace behavior is file-based (`.vscode/*`, `.code-workspace`, user `settings.json`/`keybindings.json`, JSONC) and the CLI is `code` with well-documented flags including `--wait` | VS Code docs: settings, keybindings, workspaces, command line | These file formats and flags are the compatibility contract for D2. A fixture suite comparing behavior against VS Code `1.136.2` is feasible |

### 2.3 Eclipse Theia

**Sources:** [eclipse-theia/theia](https://github.com/eclipse-theia/theia), [theia `packages/plugin-ext`](https://github.com/eclipse-theia/theia/tree/master/packages/plugin-ext) README and layout, [Theia documentation](https://theia-ide.org/docs/).

| Finding | Evidence | Implication |
|---|---|---|
| Theia is a modular TypeScript workbench that runs as a browser app or Electron app and supports VS Code extensions through its `plugin-ext` package | Repository README and `plugin-ext` docs | Demonstrates that a non-VS Code workbench can host VS Code extensions by implementing the plugin API and RPC, without reusing VS Code's renderer |
| Theia is licensed EPL-2.0 (with GPL-2.0 with Classpath exception dual licensing) | Repository license | Reusing it requires license review and compliance (source availability for Theia modifications). It is a host-strategy candidate, not an automatic dependency |
| Theia keeps the plugin host behind a main-side plugin API and includes Node-side and web-worker-side hosts | `plugin-ext` structure | Useful reference for the service interfaces a main-side adapter must provide; also shows how large that adapter is |
| Theia's extension compatibility is close to, but not identical with, VS Code's, and it tracks VS Code API versions on its own cadence | Theia release notes and plugin API docs | Any host reuse still needs a compatibility scorecard against the target VS Code baseline; "uses Theia" is not itself proof of compatibility |

### 2.4 Lapce

**Sources:** [lapce/lapce](https://github.com/lapce/lapce) README and docs.

| Finding | Evidence | Implication |
|---|---|---|
| Lapce is a native Rust editor with a GPU-rendered UI, built-in LSP support, and a WASM-based plugin model | Repository README/docs | Confirms that a non-Electron native editor can be fast and usable, and that native editors tend to choose a plugin model unlike VS Code's Node extension host. Speed alone did not give Lapce VS Code extension compatibility |
| Lapce's plugin ecosystem is small relative to VS Code's | Plugin docs and listings | Our extension strategy (Open VSX + Node host) is the distinguishing choice; a Blood-native plugin API would start from zero ecosystem, which is why it is not the compatibility plan |

### 2.5 Zed

**Sources:** [zed-industries/zed](https://github.com/zed-industries/zed), [Zed extensions documentation](https://zed.dev/docs/extensions).

| Finding | Evidence | Implication |
|---|---|---|
| Zed is a native GPU editor (Rust) with extensions compiled to WebAssembly and run sandboxed, rather than VS Code's Node extension host | Zed docs and repository | Validates the performance and sandbox-safety goals of a native editor; confirms that running JS extension code needs a separate runtime. Sandboxed WASM is a strong model for a future first-party plugin API, not a path to unmodified VS Code extensions |
| Zed's extension surface is narrower and task-specific (languages, themes, snippets, etc.) | Zed extensions docs | Declarative-first extensions (Phase 4) follow the same pragmatic starting point, without making the final compatibility claim depend on it |

### 2.6 LSP, DAP, and Open VSX

**Sources:** [LSP 3.17 specification](https://microsoft.github.io/language-server-protocol/specifications/lsp/3.17/specification/), [Debug Adapter Protocol](https://microsoft.github.io/debug-adapter-protocol/), [Open VSX](https://open-vsx.org), [eclipse/openvsx](https://github.com/eclipse/openvsx).

| Finding | Evidence | Implication |
|---|---|---|
| LSP is a JSON-RPC 2.0 protocol over stdio/pipes with capability negotiation; positions default to UTF-16 code units unless another position encoding is negotiated; requests support cancellation; diagnostics can be pushed or pulled | LSP 3.17 spec | `ide_text` must use UTF-16 columns in API positions, negotiate encoding, version and cancel requests, and track capabilities rather than assuming server features. `pkg/jsonrpc` is a natural transport helper |
| DAP is a related JSON-RPC-style protocol for debug adapters, covering launch/attach, breakpoints, stepping, stack/scopes/variables, evaluation, and multiple sessions | DAP specification | Debugging is built as a DAP client with its own UI (Phase 6); no debugger needs to be written in Blood |
| Open VSX is an open-source, Eclipse Foundation registry that serves VSIX packages and metadata | Open VSX site and repository | It is the extension registry for Blood IDE. Metadata, versions, target platforms, and checksums must be fetched over OS-native TLS and cached; licensing and API terms apply |
| Open VSX is not a mirror of the Microsoft Marketplace; some extensions are missing or lag | Open VSX site and published comparisons | The corpus is defined against Open VSX, exclusions are explicit, and "install from file" covers legally obtained VSIXs |
| VS Code extensions that do language work usually bundle or download an LSP server; many others rely on Node APIs or webviews | Extension docs and common extension structure | The host must provide Node-ish APIs (`fs`, `path`, `child_process`, `net`, etc., as offered by the extension host), webviews, and language-provider registration — not just `vscode` API stubs |

## 3. Implications distilled

1. **Blood can plausibly build the workbench and editor**, but the critical uncertainty is measured latency and polish of the native `ui` stack, especially on Windows. Gate 0 exists for that reason.
2. **A native editor plus LSP/DAP/PTY is a well-trodden architecture** (Lapce and Zed both validate the shape). The differentiator Blood IDE wants — running unmodified VS Code extensions — depends on a separate Node-compatible host and a large API adapter, not on the editor stack.
3. **Reuse for the extension host is a live option but not free.** Code-OSS (MIT) offers the highest fidelity and Theia (EPL-2.0) offers a decoupled host; both are large TypeScript systems with license and integration work. The Phase 0 S4 prototype and Phase 4 design compare them against an own shim before any commitment.
4. **A large part of the "feels like VS Code" experience is file-based behavior** — shortcuts, settings precedence, JSONC preservation, `.vscode` files, CLI flags, keybindings. This is implementable in Blood, testable against the installed VS Code `1.136.2`, and is front-loaded in Phases 1–3.
5. **TextMate grammars and themes are the hard part of declarative extensions.** A Blood tokenizer plus regex layer must be validated early in Phase 4; tree-sitter is an alternative only where grammars exist and its Blood runtime matures.
6. **Security and licensing constraints are architectural:** isolate the Node sidecar and webviews, use OS-native TLS, never hijack VS Code's state, and avoid Microsoft branding/Marketplace endpoints.

## 4. Open research questions

| Question | How it gets answered | When |
|---|---|---|
| Can a custom Blood editor hit p95 ≤16 ms keystroke-to-paint on 10k lines, and ≤33 ms on 1M lines, on the target OS? | S1/S2 benchmark harness with synthetic input events and presented-frame timing | Phase 0 |
| Does `pkg/ui` expose enough font metrics, IME, and clipboard control for a code editor without harmful upstream changes? | S2 prototype; upstream issue/PR list | Phase 0 |
| Which extension-host candidate best balances fidelity, integration cost, and license? | S4 walk-through; Phase 4 funded design with legal review | Phase 0 → Phase 4 |
| Stock Node or Electron-as-Node for native `.node` module compatibility? | Phase 4/5 runtime spike with a native-module sample | Phase 4 |
| Can native web engines (WebView2, WKWebView, WebKitGTK) be embedded in a `pkg/ui` window on every target OS? | Phase 4 embedding spike (window tracking, clipping, focus, input, CSP) | Phase 4 |
| How much of the TextMate grammar corpus can the Blood regex/tokenizer layer handle? | Phase 4 grammar coverage spike on top-30 declarative language extensions | Phase 4 |
| Which top-100 Open VSX extensions depend on proposed APIs, Microsoft services, or native modules? | Corpus audit with the compatibility harness | Phase 4–5 |
| What is the actual VS Code `1.136.2` behavior for settings precedence, keybindings, and CLI edge cases? | Recorded reference runs in `tools/compat` | Phase 2–3 |

## 5. Method and limitations

- Blood findings come from the repository documentation and package sources at the `0.0.26` baseline on the local machine; they were not runtime-benchmarked for this planning round.
- VS Code findings come from the source tree, API docs, and the locally installed `1.136.2` build. Behavior fixtures will be recorded mechanically; this document does not claim exhaustive parity.
- Theia, Lapce, and Zed findings come from their public repositories and documentation; no prototype of either was built.
- Version numbers and registry contents change quickly; the corpus and baseline are re-pinned per release and recorded in the scorecard.
