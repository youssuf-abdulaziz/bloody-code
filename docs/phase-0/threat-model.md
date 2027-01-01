# S6 — Threat model (one page)

**Status:** Phase 0 baseline, 2026-12-30. Covers the Blood IDE MVP (Phase 1) and the surfaces added through Phase 7 (updates, workspace trust, extensions, webviews). It is an engineering baseline for design and test planning — **not a security audit, certification, or legal advice**.  
**Related:** [Design baseline](design.md) · [Architecture §12–§15](../architecture.md#12-extension-architecture) · [S4 host recommendation](s4-extension-host.md) · [Dependency inventory](dependencies.md) · [Roadmap](../roadmap.md)

**Phase 0 note:** no product code exists yet. "MVP / P1" mitigations below are requirements for Phase 1, not claims about the spikes. Controls marked *planned* arrive with the phase in parentheses; the roadmap's security reviews at Phases 4, 5, and 7 are the formal checkpoints.

## 1. Assets

| Asset | Why it matters |
|---|---|
| User work | Source text, unsaved buffers, undo history, clipboard contents. Loss or corruption is the highest-impact failure. |
| Local files and machine | Anything the user account can read or write — not just the opened folder. |
| Secrets | Git/registry credentials, tokens, extension secrets (OS credential store or extension memory). |
| Workspace and config data | Settings, keybindings, snippets, `.vscode/*` files, extension state, recent workspaces. |
| Privacy | File names, paths, source contents, and usage patterns in logs, snapshots, and diagnostics bundles. |
| Supply chain | Build toolchain, locked packages, release artifacts, updates, extension registry, and host runtime. |
| Availability | Workbench responsiveness and integrity, and the user's ability to stop or remove anything running. |

## 2. Trust boundaries

```
                 ┌────────────────────── User (trusted) ───────────────────────┐
                 │ keyboard/pointer · menus · palette · native file dialogs    │
                 └─────────────────────────────┬───────────────────────────────┘
                                               │ explicit consent / input
┌────────────────────────── Blood workbench (trusted, Blood code) ───────────────────────────┐
│ UI · editor engine (canonical documents) · command/config services · recovery · logging    │
│                                                                                             │
│  workspace files (.vscode)   local IPC broker (P3)   logs/backups   ide_ext_bridge (P5)   │
│  registry/update client (P2/P4)                                                             │
└──────┬────────────────────────────┬──────────────────────┬───────────────────┬─────────────┘
       │ data (untrusted)           │ per-user endpoint    │ user-private      │ WB RPC      │ OS TLS
       ▼                            ▼                      ▼                   ▼             ▼
  Workspace data             Other local processes   Disk / sync /      Extension host   Open VSX /
  (untrusted/semi-trust)    (untrusted)             backup (same user) (Electron-as-   update servers
                                                                        Node, P5+)       (untrusted)
                                                                          │                │
                                                                          ▼ (P5+)          │
       Child processes (user privileges; explicit action in P1+, trust-gated in P3+)       │
       shells/PTY · blood lsp · blood check/test/run · language servers · debug adapters ·  ▼
       git · webview engines (WebView2 / WKWebView / WebKitGTK, sandboxed OS engine, P5+)
```

The workbench is trusted code. Everything it opens, executes, or renders from outside is untrusted input. **Workspace trust** (Phase 3) and **install consent** (Phases 4–5) are consent boundaries, not containment: once the user allows execution, the code runs with the user's privileges. Only webviews run inside an OS/engine sandbox.

## 3. Threats and mitigations

### 3.1 Workspaces and files

| ID | Phase | Threat / abuse case | Primary mitigations | Residual risk |
|---|---|---|---|---|
| WS-1 | P1+ | Workspace-controlled executable settings: `.vscode/settings.json` sets `blood.lsp.path`, a terminal profile, or a similar executable path to malicious code that runs when the server starts or the terminal opens | Machine-scoped executable keys cannot be set from workspace settings — only user/machine settings; fixed argv arrays, no shell; no automatic `blood check`/`test`/`run` on open; the terminal starts only from explicit user action; `blood lsp` starts by itself when a Blood file is shown, with the project as its current folder, but the program comes only from `PATH` or from a full path in the user's own settings, and it checks code without running it; unsupported workspace keys reported and ignored | Opening and running project code is the user's own decision; a project's Blood code can do anything the user can when they run it (same as any editor). |
| WS-4 | P2+ | A language server runs code of the project: it comes from `node_modules` or `vendor`, or it loads a part from there, as TypeScript's does | No server starts in a folder before the user agreed for that folder, except one that never runs project code (`blood lsp`); programs and arguments come only from the built-in list and the user's own settings; started directly, never through a shell | Who agrees trusts the project as with any editor. Trust is consent, not containment. |
| WS-2 | P3+ | Untrusted folder ships `.vscode/tasks.json`, extension recommendations, symlinks to sensitive paths, or deceptive names to trigger automatic execution | Workspace Trust: Restricted mode by default for new folders gates tasks, exec settings, and extension activation; recommendations prompt only, never silent installs; tree shows symlinks without following them; canonical path checks; `.git` hidden by default; delete goes to OS trash with confirmation | Before Phase 3 the only trust prompt is the one for language servers (WS-4); other code runs only on explicit user action. Trust is consent, not containment. |
| WS-3 | P4+ | Archive traversal ("zip slip"): malicious VSIX/update contains `../`, absolute paths, symlink entries, oversized entries, or a zip bomb that writes outside the install root or fills the disk | Each entry's canonical path must stay under the target extension/version directory; reject traversal, absolute paths, symlink/device entries; cap file size, total size, entry count, and compression ratio; atomic staging with rollback; never extract into the workspace or a world-writable directory | Archive-parser bugs; parser fuzz tests and review are required before Phase 4 ships. |

### 3.2 Terminals, tools, and data safety

| ID | Phase | Threat / abuse case | Primary mitigations | Residual risk |
|---|---|---|---|---|
| TERM-1 | P1 | Hostile terminal output uses OSC 52 clipboard writes, title sequences, hyperlinks, or control characters to alter the clipboard/title or spoof UI; user pastes dangerous multi-line text | VT parser treats output as untrusted display; clipboard-write sequences (OSC 52) disabled by default; window/tab titles sanitized; links open only on explicit modifier click; bounded scrollback; paste size guard and confirmation for >5-line pastes; bracketed paste | The terminal faithfully displays hostile text; a shell the user runs can still delete files or worse. |
| TERM-2 | P1 | App close/crash leaves orphaned shells, LSP, or test processes holding files/ports; runaway child output floods memory or blocks the UI | Kill the process group/Job Object on close (bounded wait, then force-kill); output on background workers with bounded buffers and backpressure; explicit cancel for checks/tests; no blocking I/O on the UI thread | OS crash or power loss may leave children; cleanup paths need explicit tests. |
| TERM-3 | P1+ | `blood lsp` is missing, hangs, crashes, or emits huge/fake diagnostics; diagnostics text is rendered as markup/escapes in another surface | `blood lsp` resolved through a user/machine-level setting with argv array; LSP framing with size limits, request IDs, cancellation; a server that hangs is ended within about two seconds on quit or restart; stale document-version diagnostics discarded; diagnostics treated as inert, sanitized display strings; trace off by default; crash notification with explicit Restart; graceful degradation when missing | Any language server binary the user points at runs with user privileges. |
| DATA-1 | P1 | Recovery snapshots or logs leak source text or paths; corruption or truncation restores wrong/corrupt text; a snapshot overwrites a newer disk edit | Snapshots/logs under per-user app data, never in the workspace; log lines exclude document text; LSP trace opt-in; snapshots deleted on save/discard; checksum + schema version + base hash; restore only as a dirty buffer over current disk, with a conflict choice if disk changed; truncation-at-every-byte fuzz tests | **Accepted in MVP:** snapshots are plaintext at rest (no encryption); backup/sync/AV tools or anyone with the user's OS account can read them. |
| DATA-2 | P1 | Non-atomic save truncates the original; save failure (permission, disk full, lock) loses the buffer; clean shutdown discards changes | Temp file in the same directory → flush → atomic replace; never truncate in place; failures keep the document dirty and show the OS error; dirty-close prompts on tab/window close; state files written atomically and validated on load | Filesystem/hardware failures outside the app's control; recovery bounds loss to the snapshot interval (~2 s). |
| DOS-1 | P1+ | Huge/binary/invalid-UTF-8/minified files, 50k-file folders, giant pastes, or catastrophic-backtracking regex freeze or exhaust the app | Binary detection (NUL in first 8 KB); binary message; >20 MB prompt + large-file mode (limits highlighting, completion, find-all, LSP); 10 MB normal target with budgets; lazy tree; reads/search/highlighting/recovery on workers; chunked cancellable search with regex limits; paste size guard; bounded scrollback and snapshot deltas | Pathological regex runs until its cancellation bound; memory limits are OS-level. |

### 3.3 Extensions, registries, and webviews

| ID | Phase | Threat / abuse case | Primary mitigations | Residual risk |
|---|---|---|---|---|
| EXT-1 | P5+ | Malicious or compromised extension executes arbitrary code with the user's privileges: reading files, spawning processes, exfiltrating code | Explicit per-extension install consent showing publisher/name/version/source; never auto-install from workspace recommendations; workspace-trust gating for activation; separate extension-host process; typed, versioned, schema-validated WB RPC with deadlines and size limits; canonical documents stay in Blood, edits arrive as versioned workspace edits (stale rejected); activation timeouts; crash containment and quarantine; global kill switch (`--disable-extensions`, setting) leaves the IDE fully usable | **Explicitly accepted and disclosed:** the Node/Electron runtime is not an OS sandbox. Installed extensions are third-party code trusted like any locally installed program; OS-level containment is not promised for 1.0. |
| EXT-2 | P4+ | Typosquatted or hijacked publisher, registry compromise, tampered VSIX, manifest misrepresenting identity or contributions | Open VSX or user-provided VSIX only (not Microsoft Marketplace); OS-native TLS (WinHTTP / NSURLSession / system libcurl) — never unaudited Blood `std.crypto`/TLS; checksum verification and provenance recorded; strict manifest parsing; publisher, display name, version, and contributions shown before install; per-extension storage; local VSIX supported offline; extension updates require consent | Registry and publisher trust remain; no reputation scanning or publisher verification beyond the registry in MVP; legal review precedes Phase 4. |
| EXT-3 | P5 | Malformed WB RPC frames, slow or stuck host, crash loops, host mirror/state drift corrupting editor state | Frame size limits and schema validation on the Blood side; capability negotiation; request IDs, deadlines, cancellation; workbench ignores host state as authority; restart resends open documents without text loss; repeated crashes quarantine the extension | Resource exhaustion inside the host is bounded only by OS limits; full RPC hardening is a Phase 5 deliverable. |
| WEB-1 | P5 | Webview HTML/JS escapes its sandbox: Node access, arbitrary local-file read, cross-view cookie/storage access, or workbench control | Native web engine in a reserved child surface (WebView2 / WKWebView / WebKitGTK) with engine sandbox; no Node integration; per-view storage/cookie partition; CSP injected per VS Code rules; scripts off when `enableScripts` is false; validated `postMessage` payloads; local resources only from allowed roots via `asWebviewUri` with traversal/symlink checks; failure isolated to the rectangle with reload | Browser-engine 0-day escapes are outside the app's control (patched via OS/engine updates); extension-supplied HTML is untrusted content. Embedding must pass the Phase 4 per-OS spike first. |

### 3.4 Updates, IPC, privacy, and supply chain

| ID | Phase | Threat / abuse case | Primary mitigations | Residual risk |
|---|---|---|---|---|
| UPD-1 | P2+ | Modified or downgraded update package, compromised update server, or an update installing over unsaved work | OS-native TLS; signature verification with offline-pinned keys plus OS package signature checks; expected channel and monotonic version; staged rollout and rollback if the health check fails; install only after explicit restart and save/discard decision — never silently while dirty; checksums published with releases; signing keys kept out of the repo/CI env | Signing-key or OS trust-store compromise; update-server compromise within a valid signature; CDN outage. |
| IPC-1 | P3+ | Another local user/process connects to the single-instance broker, injects open-file/URI requests, or spoofs replies; `blood-ide://` handling abused | Per-user endpoint only: Unix domain socket (0600 in the runtime dir) or Windows named pipe with user-only ACL; peer credential check plus a per-user random secret in user data; length-prefixed, versioned, size-limited messages; never a TCP listener; stale-endpoint handling; canonicalize CLI/URI paths; validate `blood-ide://`; do not hijack `vscode://`; the `code` shim forwards argv without a shell | Same-user malware can always act as the user; broker availability. |
| PRIV-1 | P1+ | Telemetry or crash reporting leaks code/paths; logs expose more than intended | No telemetry and no crash-reporting backend in MVP; logs are local with minimal metadata; opt-in diagnostics bundles (P2) allow preview and redaction; LSP tracing off by default; no automatic uploads | OS crash dumps (e.g. Error Reporting) may contain memory; document how to disable them. |
| SUP-1 | P1+ | Compromised toolchain/package/upstream runtime; license contamination | Toolchain pin: Blood `0.0.26` in `workspace.blood`; `package.lock` with BLAKE3 hashes for all 17 packages; Code-OSS/Electron pinned to exact tags with notices and SBOM before bundling; MIT/EPL review; no GPL code copying; GitHub Actions pinned by commit SHA once CI runs; dependency inventory kept current ([dependencies.md](dependencies.md)) | Upstream compiler compromise; locked Blood packages have no per-package license field (MIT assumed from the repo — confirm in legal review); CI workflow is untested. |
| SEC-1 | P5+ | Secrets (tokens, passwords) end up in settings JSON, logs, workspace state, recovery snapshots, or crash reports; extensions read them | Secrets live only in the OS credential store (Keychain, Credential Manager/DPAPI, libsecret); excluded from settings/logs/state/snapshots; redacted from support bundles; stored per extension through VS Code secret-storage API | Extensions run with user privileges and can read anything the user can; there is no secret vault isolated from extensions in 1.0. |

## 4. Controls by phase

| Phase | Security work required before its exit gate |
|---|---|
| **1 — MVP** | WS-1 (block machine-scoped keys from workspace settings — tested), no automatic workspace execution, TERM-1/2, DATA-1/2 (atomic saves, snapshot checksums, truncation fuzz, restore-as-dirty), DOS-1 guard rails, PRIV-1 (no telemetry), SUP-1 pin/lock. Headless/unit tests for settings precedence, recovery codec, and path handling. No secrets storage yet. |
| **2 — Languages and daily driver** | Consent before a language server starts (WS-4), with a test that a new folder starts none; auto-update signing/key design and rollback tests (UPD-1), opt-in crash reporting design (PRIV-1), platform sandbox checks for file dialogs/credential store, full regex limits and large-file coverage. |
| **3 — Workspace & CLI** | Workspace Trust enforcement tests (zero automatic task/extension execution in Restricted mode), IPC permissions/peer verification (IPC-1), `code` shim and URI-handler input validation, single-instance hardening. |
| **4 — Declarative extensions** | VSIX validation and extraction hardening (WS-3), Open VSX OS-native TLS and checksum verification (EXT-2), declarative-only extensions execute no code, Code-OSS/Electron license and SBOM review, extension-host ADR, webview embedding spike per OS with focus/input/clipping and isolation review. |
| **5 — Procedural extensions** | EXT-1/3 and WEB-1 implemented and tested: consent UX, trust gating, WB RPC fuzz/validation, crash quarantine, kill switch, webview CSP/partition/message tests, secret storage, per-extension process hygiene. Security review signed off before the alpha gate. |
| **6 — Ecosystem breadth** | Each new API slice (debug adapters, SCM, tasks, tests, notebooks, custom editors) goes through the same WB RPC validation, explicit user action, and process cleanup rules; new surface requires its own short abuse-case review. |
| **7 — Drop-in 1.0** | Full threat-model sign-off, dependency/license audit and SBOM per release, signed artifacts, fuzz/soak tests, accessibility audit, staged-update and rollback drills, and a published supported/unsupported list. |

## 5. Explicit non-claims and accepted residual risks

1. **Installed extensions are not sandboxed.** The separate process protects the workbench from crashes and direct state corruption; it does not protect the machine from malicious extension code. Install consent, workspace trust, and clear disclosure are the primary defenses.
2. **Workspace trust is consent, not containment.** It prevents accidental automatic execution from untrusted folders; once the user runs project code/tools, that code has the user's privileges.
3. **Recovery snapshots and logs are plaintext** under the user's account in the MVP. At-rest encryption and vault isolation are not claimed.
4. **Webview security depends on the OS web engine** (WebView2, WKWebView, WebKitGTK) and its sandbox; engine escapes are handled by OS/engine updates.
5. **No audited cryptography in Blood is assumed.** Production network paths use OS trust APIs and pinned/signature verification; Blood `std.crypto`/TLS is not used for updates or registries at baseline.
6. **No telemetry or remote crash reporting exists in the MVP.** OS-level crash dumps are outside the app's control.
7. **Assumes a healthy OS and user account.** Threats from a compromised OS, malware running as the same user, physical access, or malicious hardware are out of scope.

## 6. Open items for later phases

- Verify per-user app-data permissions for snapshots and logs on Windows, macOS, and Linux (Phase 1).
- Finalize the complete list of machine-scoped executable settings and add negative tests that workspace `.vscode/settings.json` cannot override them (Phase 1/3).
- Define WB RPC frame-size limits, schema registry, and fuzz corpus (Phase 4/5 design).
- Decide whether any OS-level containment (job objects, AppContainer, seatbelt, namespaces) can isolate the extension host without breaking unmodified extensions — record the outcome even if rejected (Phase 4/5).
- Evaluate update signing scheme, key custody/rotation, and rollback policy (Phase 2, revisited Phase 7).
- Legal review of Code-OSS + Electron + Open VSX obligations and Blood package licensing; produce SBOM tooling (Phase 4, revisited Phase 7).
- Webview parity tests against VS Code `1.136.x` CSP and resource-root rules (Phase 4/5).
