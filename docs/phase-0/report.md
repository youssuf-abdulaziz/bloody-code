# Phase 0 report — feasibility gates (S1–S6)

**Status:** Phase 0 complete with a **conditional pass** for **Windows 11 x64** as the MVP target. Final Gate 0 sign-off is requested (see [§2](#2-gate-0-decision) and [§8](#8-recommendation)).  
**Date:** 2026-12-30.  
**Baselines:** Blood `0.0.26` (`#2be6ca2d`), VS Code `1.136.2` (reference), Node `26.15.1`, Git `2.50.1`.  
**Related:** [Roadmap](../roadmap.md#phase-0--feasibility-gates) · [Design](design.md) · [Threat model](threat-model.md) · [S4 extension-host recommendation](s4-extension-host.md) · [S5 build/test/package](s5-build-test-package.md) · [Dependency inventory](dependencies.md) · [Evidence directory](evidence/)

## 1. Summary

| # | Spike | Verdict | One-line basis |
|---|---|---|---|
| S1 | Window shell on Windows | **Pass with caveat** | A live native Blood window opens with the full workbench layout; 5 headless tests drive mouse, keyboard, palette/IME input, and resize. Live keyboard/IME/clipboard/resize and live latency were not exercised. |
| S2 | Editor engine benchmarks | **Headless pass (lower bound); live paint not measured** | Every dataset meets its budget in headless `ui.Scene` frames; no GPU present, decorations off, no dropped/reordered-character run. Cold long-distance jumps show outliers. |
| S3 | Collaborator processes | **Pass on the development machine** | Real `blood check` process, `walk`, `watch`, `blood lsp --stdio` initialize + diagnostics, and a `pty` ConPTY session with marker, resize, and kill. Hover/definition round-trips and `ui.terminal` were not exercised. |
| S4 | Extension boundary | **Recommendation delivered** | Trivial real VS Code extension ran in a Node sidecar with a minimal `vscode` shim (register, invoke, UI call, unknown-command error, deactivate). Recommendation: reuse MIT Code-OSS extension host on Electron-as-Node, gated by a Phase 4 boot test, license review, and ADR. |
| S5 | Build, test, package, CI | **Local pass; CI untested** | 20 workspace tests pass; portable exe + zip built and launch-checked; CI workflow defined for Windows target plus Linux/macOS compile checks but never executed; initial license inventory written. |
| S6 | Design and threat model | **Delivered** | Wireframes, Blood Dark/Light tokens with computed contrast ratios, typography/spacing, focus/accessibility rules ([design.md](design.md)); one-page threat model with phases and residual risks ([threat-model.md](threat-model.md)). |

**Bottom line:** nothing observed invalidates the plan. The native Blood stack can open a workbench window, render and edit through `ide_text`/`ide_editor`, run the required collaborators, and be built and launched as a single exe. What is **not yet proven** is the headline feel claim — GPU-presented keystroke-to-paint ≤ 16 ms p95 with decorations on, and no dropped/reordered characters in a live window. Those become the first, gating tasks of Phase 1 before feature-complete or dogfood; if they fail on Windows, the roadmap's fallback applies (Linux x64 first, then macOS arm64).

## 2. Gate 0 decision

**Decision: CONDITIONAL PASS — keep Windows 11 x64 as the Phase 1 MVP target, with live validation as a hard Phase 1 gate.**

The roadmap's Gate 0 rules:

- *Keystroke-to-paint p95 ≤ 16 ms and no dropped/reordered characters during a 10-second fast-typing run on a 10k-line Blood file.* → **Headless lower bound passes (0.59 ms p95)**, but live GPU-presented latency and input integrity are **not yet measured**. **Condition.**
- *10 MB file opens and shows a usable viewport in ≤ 800 ms.* → **Headless pass (243.41 ms including first frame build)**; no GPU present. **Met as a lower bound.**
- *100k-line file remains navigable with p95 ≤ 33 ms.* → **Headless pass** (type p95 0.54 ms; random viewport jump p95 0.58 ms, max 0.65 ms). **Met as a lower bound.**
- *Platform spike produces a working shell and PTY on at least one OS.* → **Met on Windows** (live window; ConPTY session via `pkg/pty`). **Met with caveat** that live input/IME/clipboard/resize remain unexercised.
- *S4 has no hard pass/fail; Phase 5 cannot begin without a written host-strategy decision and license review.* → Recommendation delivered; **Phase 5 gate still stands** (Phase 4 boot test + license review + ADR).

**What must be true for the conditional pass to become unconditional (and what happens if it does not):**

1. A real window run measures **event-to-GPU-present** keystroke-to-paint on the reference machine: **p95 ≤ 16 ms** (and p99 ≤ 33 ms per MVP) on a 10k-line Blood file with **decorations on**; **p95 ≤ 33 ms** on 100k-line and ~30 MB/1M-line inputs; and a **10-second fast-typing run with zero dropped or reordered characters**.
2. A **decoration benchmark** (syntax spans as currently drawn, plus diagnostics/selection/current-line highlights) replaces the current "decorations off" measurement.
3. If live p95 on Windows exceeds 16 ms after reasonable `pkg/ui` primitive work, the fallback in the roadmap applies: **the MVP ships on Linux x64 first** (macOS arm64 next), and Windows becomes a Phase 2 deliverable. Do not waive the latency budget.
4. These validation tasks run **before feature-complete/dogfood**; Phase 1 feature work that does not depend on them may start in parallel.

**Reference machine for these budgets:** a 4-core x64/arm64 2022-laptop-class CPU, 16 GB RAM, SSD, release build, power connected ([mvp.md](../mvp.md#performance-budgets)). The Phase 0 measurements were taken on the development machine (Windows 11 x64), which is **not** a characterized reference machine; treat them as indicative lower bounds, not a certified benchmark.

## 3. Spike results

### S1 — Window shell

- **Code:** [`spikes/s1_shell/`](../../spikes/s1_shell/) — native `ui.app` workbench with in-window menu bar, activity bar, Explorer sidebar, tab strip, custom `ide_editor`-rendered editor rows, bottom panel, status bar, and command-palette overlay built on `ui.TextField`. State/update/draw are shared by the live app and the headless tests.
- **Headless tests (5 pass):** workbench regions render; Explorer/tab/editor hit-testing; typing, Enter, Backspace, undo/redo, dirty marker, Ctrl+S save; command palette open/filter/execute with keyboard and IME-style text input; resize relayout.
- **Live evidence:** `blood build spikes/s1_shell -o dist\blood-ide-phase0.exe` succeeded; launch check `pid=35076 title=Blood IDE responding=True`; screenshot captured at physical resolution (1393×948 at 125% display scaling):

![S1 workbench shell — live Blood window on Windows 11](evidence/s1_shell.png)

- **Limits:** only the live window launch and render are shown above. Keyboard, mouse, IME, clipboard, and resize were verified **headlessly**, not by injecting OS-level events into the live window. No live latency was measured. Sample documents and a placeholder palette are used; real file I/O, dialogs, terminal, and themes are Phase 1 work.

### S2 — Editor engine benchmark (headless lower bounds)

**What runs:** [`spikes/s2_editor/main.blood`](../../spikes/s2_editor/main.blood) drives `ide_text.TextBuffer` + `ide_editor.HighlightCache` (Blood lexer from `syntax`) and then builds a real `ui.Scene` frame via `ui.FakeShell` + `ui.OutlineText` at 1280×800 with 54 visible rows. Typing is a per-iteration `insert("x")` + visible-line highlight refresh + headless frame build (caret placed mid-file; runs end at column 40 and restart at column 4). "Scroll" is random long-distance viewport jumps with a fresh frame — not wheel scrolling. Find is a literal substring search (`find("needle_at_end", 0)`). Undo/redo timings include highlight refresh + headless frame; find timings are pure `buffer.find` calls.

**Results (2026-12-30, development machine, headless):**

| Dataset | Open (budget) | Type p95 (budget) | Undo / Redo p95 | Find first (budget) | Find next p95 (budget) | Viewport jump p95 / max | Harness verdict |
|---|---|---|---|---|---|---|---|
| 10k lines (10,001 lines, 251,577 B) | **16.92 ms** (200 ms) | **0.59 ms** (16 ms) | 0.55 / 0.55 ms | 0.76 ms (INFO only) | 0.73 ms (INFO only) | 0.63 / 5.67 ms | PASS |
| 1 MB (39,237 lines, 1,000,019 B) | **56.39 ms** (200 ms) | **0.51 ms** (16 ms) | 0.52 / 0.50 ms | **2.96 ms** (100 ms) | **2.53 ms** (50 ms) | 6.79 / 8.90 ms | PASS |
| 100k lines (100,001 lines, 2,555,578 B) | **124.51 ms** (800 ms) | **0.54 ms** (33 ms) | 0.55 / 0.56 ms | 7.30 ms (INFO only) | 6.49 ms (INFO only) | 0.58 / 0.65 ms | PASS |
| 10 MB (386,325 lines, 10,000,038 B) | **243.41 ms** (800 ms) | **0.56 ms** (33 ms) | 0.57 / 0.56 ms | 28.50 ms (INFO only) | 26.12 ms (INFO only) | 29.14 / 32.07 ms | PASS |
| 1M lines (1,000,001 lines, 25,955,579 B ≈ 26 MB) | **393.75 ms** (800 ms) | **0.65 ms** (33 ms) | 0.60 / 0.60 ms | 73.57 ms (INFO only) | 66.96 ms (INFO only) | **0.60 / 327.24 ms** | PASS |

Selected open breakdowns: 10k = read 12.23 + parse 1.05 + first lex 1.78 + frame 1.86 ms; 1 MB = 44.40 + 3.90 + 6.78 + 1.31; 100k = 97.47 + 9.79 + 15.55 + 1.70; 10 MB = 140.96 + 40.23 + 60.39 + 1.82; 1M = 144.43 + 100.01 + 147.61 + 1.69.

**Budgets that pass as headless lower bounds:** 10k-line type p95 ≤ 16 ms; 100k-line type p95 ≤ 33 ms; 1 MB open ≤ 200 ms; 10 MB open ≤ 800 ms; 1 MB literal find first ≤ 100 ms and update p95 ≤ 50 ms. The 100k-line and 10 MB typing budgets use the MVP large-file 33 ms target; the 100k open budget (800 ms) and the 10 MB typing budget are harness-defined. 10k/100k/10 MB/1M find numbers are informational in the harness.

**Caveats to carry forward (quoted from the harness and report):**

> "Measures the pure engine (ide_text + ide_editor) plus a headless `ui.Scene` frame build with `ui.FakeShell` + `ui.OutlineText`. Headless frames include layout, text shaping masks and display list recording, but exclude GPU submission / present. Numbers are therefore a lower bound on keystroke-to-paint; the report labels them as headless."

- **No GPU present**; window presentation, compositor, and swap-chain latency are excluded. Numbers are **not** GPU-presented latency and must not be quoted as "keystroke-to-paint".
- **Decorations were not rendered** (only syntax token coloring, gutter, current-line row, and caret; no selection, diagnostics squiggles, bracket match, or find highlights). The Gate 0 budget "with decorations on" is therefore unmet as measured.
- **No dropped/reordered-character test** was run; the typing loop is synthetic and synchronous, not an OS event stream during a 10-second fast-typing run.
- **Find budgets are gated only on `1mb`**; everything else reports INFO. Only literal find was measured — no regex, replace, or capture groups.
- **The harness is `blood run`, not a test, and exits 0 even when a verdict is FAIL.** CI currently would not fail on a regression.
- **Cold long-distance jumps are outliers:** 1M-line max **327.24 ms** (p95 0.60 ms) and 10 MB max **32.07 ms** (p95 29.14 ms) — the 1M outlier needs investigation before claiming navigability at that size.
- **`ui.editor` comparison was not done.** ADR 0002 treats `ui.editor` as a reference/primitives source rather than the final editor; the roadmap S2 wording ("compare `ui.editor` against a custom Blood editor layer") remains an open, deliberately deferred item, not a completed comparison.
- Point-in-time numbers from one development-machine run, not a reference runner; the S2 evidence file is the verbatim log: [`evidence/s2_engine_bench.txt`](evidence/s2_engine_bench.txt).

### S3 — Collaborator processes

Verbatim evidence: [`evidence/s3_collab.txt`](evidence/s3_collab.txt). Probe: [`spikes/s3_collab/`](../../spikes/s3_collab/).

| Probe | Observed on Windows 11 x64 | Status |
|---|---|---|
| One-shot child process (`std.sys.Process`) | `blood check pkg/ide_text` → exit code 0 in 606 ms; stdout `ok: check`; empty stderr | Works |
| Workspace listing (`walk`) | `D:\Projects\Blood\pkg`: 10 entries, 8 files, 2 dirs, 0 ms; sample relative paths returned | Works |
| Directory watch (`watch`) | Atomic write produced 2 events: `Delete` temp file (`.a.txt.blood-tmp-…`), `Create` `a.txt` | Works; watcher must coalesce temp+rename patterns |
| LSP over stdio (`blood lsp --stdio`) | Spawned; `initialize` responded with `serverInfo`; `positionEncoding: "utf-16"`, sync mode 1, hoverProvider, definitionProvider, document/workspace symbols, folding; `publishDiagnostics` arrived with `type_mismatch` ("expected `u8`, found `str`") | Works for initialize + diagnostics; **hover and go-to-definition round-trips were not exercised** (only advertised capabilities observed) |
| PTY (`pkg/pty` + ConPTY) | Spawned `cmd.exe /Q`; typed marker seen; resize accepted; 254 bytes output; kill status `Signaled 9` | Works on Windows |

**Limits:** S3 is a Windows-only development probe. It hardcodes `D:\Projects\Blood` and `cmd.exe`, uses a virtual LSP document path, and is excluded from CI. It uses `pkg/pty` **directly, not `ui.terminal`** — `ui.terminal` is not locked in `package.lock` yet. It does not test hover/definition response content, cancellation, crash-restart, orphan-process cleanup, or a real `ui.terminal` view.

### S4 — Extension boundary

Full report: [s4-extension-host.md](s4-extension-host.md). Evidence: [`evidence/s4_ext_host.txt`](evidence/s4_ext_host.txt). Probe (throwaway): [`spikes/s4_ext_host/`](../../spikes/s4_ext_host/).

- A real manifest-declared CommonJS extension (`bloodIdeProbe.greet`) activated inside a small Node `26.15.1` sidecar through a hand-written `vscode` shim; the Blood mock registry invoked it over newline-delimited JSON and received `{"greeting":"Hello, Blood!","extensionPath":"D:\\Projects\\Blood\\spikes\\s4_ext_host\\ext","node":"v26.15.1"}`.
- UI call (`showInformationMessage`) was captured by the shim; an unknown command returned a clean `command not registered: bloodIdeProbe.missing` error while the sidecar stayed alive; `deactivate` disposed everything (`remainingCommands=[]`).
- **Recommendation for Phase 5 (not binding):** reuse the upstream MIT **Code-OSS extension host** behind Blood's WB RPC with a Blood main-thread adapter, run on **Electron launched as Node** (`ELECTRON_RUN_AS_NODE=1`) for native-module ABI match. Do not adopt Theia's EPL-2.0/GPL-Classpath plugin host as primary; keep the own shim as harness/fallback only.
- **Not proven:** Code-OSS host boot outside VS Code, Theia host, Electron-as-Node, native `.node` modules, webviews, multi-extension activation, API conformance, or performance. Phase 4 must boot-test, review licenses, and record the host+runtime ADR before Phase 5.

### S5 — Build, test, package, CI, dependencies

Full summary: [s5-build-test-package.md](s5-build-test-package.md). Evidence: [`evidence/s5_build.txt`](evidence/s5_build.txt). Inventory: [dependencies.md](dependencies.md).

- **Workspace tests:** `blood test` → `ok picked=20 executed=14 passed=20 failed=0 skipped=0 refused=0 cached=6` (9 `ide_text`, 6 `ide_editor`, 5 `s1_shell`; cached results are from repeated runs). `blood check` → `ok: check`.
- **Build:** `blood build spikes/s1_shell -o dist\blood-ide-phase0.exe` in 8.7 s → 1,655,296 bytes, SHA-256 `C46C09EAAAEDE396B5A9947EAED0A637163E2954446E427A49DD6F1E618BE0F9`; launch check passed.
- **Package:** `dist/blood-ide-phase0-windows-x64.zip` 799,307 bytes, SHA-256 `8420953CF02D1D6E2438D4BFAC82942DB3B902130FF132613B9C69C45CEF8417`; portable exe-only archive, unsigned, not an installer.
- **CI:** [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) defines a `windows-target` job (install pinned Blood 0.0.26, ensure LLVM, check, test, S2, S4, build, upload artifact) and a Linux/macOS `compile-check` matrix. **Untested:** this workspace is not a git repository and has no remote, so no job has run. S3 is intentionally not in CI (hardcoded Windows paths/shell).
- **Dependencies:** 17 locked Blood packages at `anomalyco/blood` commit `5e39bf1df33b6f948a10ad29dc8060682bf0233d` (tag `v0.0.26`); all have no per-package `license` field — MIT is assumed from the upstream repo and needs legal confirmation. `ui.terminal` is cached but not locked. Repo license not chosen. Details in [dependencies.md](dependencies.md).
- **Toolchain pin:** `workspace.blood` pins `0.0.26`; verified against the locally installed toolchain. CI relies on the official installer with LLVM fallback — untested.

### S6 — Design baseline and threat model

- [design.md](design.md): wireframes for the main workbench, Welcome, command palette/quick open (shared Quick Input), find/replace widget, dirty-close dialog (single and multi-file), plus compact Settings, notifications, banners, and menus; Blood Dark/Blood Light semantic tokens with computed WCAG contrast ratios; typography stacks/sizes; 4 px spacing grid and region dimensions; focus model, traversal, shortcuts, IME, pointer details; accessibility and responsive behavior; component states; Phase 1 handoff notes.
- [threat-model.md](threat-model.md): assets, trust-boundary diagram, 18 threat entries covering workspaces, terminals/tools, data safety, extensions, registries/VSIX, webviews, updates, IPC, privacy, supply chain, and DoS; phase-by-phase controls; explicit residual risks (extensions are not OS-sandboxed; recovery snapshots plaintext; trust is consent not containment; no audited crypto; no telemetry in MVP).
- **Not yet implemented:** tokens, wireframes, focus model, and security controls are Phase 1+ requirements. The S1 shell uses a placeholder palette and sample data. Open design/host questions (font weight support, OS appearance detection, per-user data permissions) are listed in the two documents.

## 4. Decisions status

| Decision | Record | Status at Phase 0 close |
|---|---|---|
| All first-party code in Blood; one bundled Node-compatible extension-host sidecar, disabled until an extension needs it | [ADR 0001](../adr/0001-blood-first-with-extension-sidecar.md) | **Proposed — owner sign-off still not explicitly recorded.** Work proceeded on the documented default (sidecar allowed in a separate process). S4 recommends Code-OSS host + Electron-as-Node for Phase 5; not binding until the Phase 4 ADR and license review. |
| Native Blood UI (`pkg/ui` + `ui.app`) and app-owned `ide_editor` over `ide_text`; no Electron/Monaco for the shell | [ADR 0002](../adr/0002-native-ui-and-editor-engine.md) | **Proposed — planning baseline.** S1/S2 support feasibility; live paint and decoration measurements remain the validation condition. The `ui.editor` comparison was deferred. |
| "Drop-in" is a measured ladder (D0–D5) and 24-row 1.0 scorecard, not a slogan | [ADR 0003](../adr/0003-measured-drop-in-contract.md) | **Proposed — planning baseline; scorecard thresholds unchanged and still require owner sign-off to amend.** |
| First OS | This report, [§2](#2-gate-0-decision) | **Windows 11 x64 conditionally selected** for the MVP; Linux x64 then macOS arm64 are the fallback if live S1/S2 validation fails. |
| Working name `Blood IDE`, binary `blood-ide`, optional `code` shim | Planning docs | Default retained; no conflicting direction recorded. |
| Repository license | [dependencies.md](dependencies.md) §5 | **Not chosen.** Add `LICENSE`, third-party notices, and (later) SBOM before distribution. |
| MVP scope: Blood-first editor that also edits generic text/config files | [mvp.md](../mvp.md) | Default retained; the alternative (general-purpose editor first) was not requested. |

## 5. Gaps and limitations

**Measurement validity**

- No GPU-presented latency anywhere; S2 numbers are headless lower bounds and the S1 window has no measured input-to-paint path.
- Decorations (diagnostics, selection, bracket matching, find highlights) are not in the benchmark; Gate 0 requires the 10k-line budget with decorations on.
- No dropped/reordered-character assertion; typing is synthetic and synchronous; no live IME/clipboard test.
- S2 harness returns success regardless of verdict; find gating limited to 1 MB literal search; cold-jump outliers (1M max 327.24 ms; 10 MB max 32.07 ms) unexplained; 10 MB and 1M opens are below 800 ms but the 1M file is ~26 MB, not ~30 MB, and was not in large-file mode.
- `ui.editor` comparison not done.

**Build, CI, platform, release**

- No git repository, remote, or commits exist; the CI workflow has never run; Linux/macOS compile checks are unverified; artifact upload untested.
- Build artifact is an unsigned portable exe/zip with no installer, uninstaller, icon/version resource, updater, or SBOM; Windows code signing not attempted.
- Windows build needs locally installed LLVM (`clang`/`lld-link` via Scoop); CI's Chocolatey fallback is untested. `blood toolchain install` does not cover this Windows setup; the pin was verified against a locally installed 0.0.26.
- Display scaling on the development machine is 125%; screenshots must be captured at physical resolution and checked at 100%/150%/200% in Phase 1.

**Unprobed surfaces**

- `ui.terminal` (not locked or used; S3 used `pty` directly); LSP hover/definition round-trip; PTY orphan-process cleanup; `watch` event coalescing under load; `ui.desktop` file dialogs; OS appearance detection; accessibility tree; settings JSONC parsing; recovery snapshots; S4 Code-OSS boot, Electron-as-Node, native modules, webviews, and extension host security.
- S3 probe is not portable (hardcoded root and `cmd.exe`); its evidence is a point-in-time capture.

**Design, dependencies, data safety**

- Tokens are specified, not implemented; S1 uses placeholder colors and text glyphs instead of a real icon set.
- 17 locked packages lack per-package license fields (MIT assumed); `ui.terminal` and its transitive graph are not yet inventoried; repository license missing.
- Threat-model controls are requirements, not yet code. `apps/ide` keeps copies of unsaved text for crash recovery, as plain text in a folder of the user, and saves files atomically; the Windows save dialog and saving on Windows are not tested automatically.

## 6. Phase 1 entry checklist

The state of Phase 1 as a whole is in [docs/phase-1](../phase-1/README.md).

Items marked **[gate]** block the conditional pass from becoming unconditional; **[before Phase 4/5]** belong to later hard gates but should be tracked from day one.

- [x] **[gate] Live performance harness** (`ide --measure-typing`, see [apps/ide](../../apps/ide/README.md)). It passed twice on the Windows reference laptop: p95 at most 4.8 ms for 10k, 100k and 1M lines, no lost or reordered characters ([log](evidence/s2_live_typing.txt)). Selection, find matches and diagnostics were not on screen in these runs; only the headless benchmark covers them. The gate asked for: measure real input-event-to-GPU-present in a `ui.app` window on the reference machine — 10k-line Blood file with decorations on, p95 ≤ 16 ms and p99 ≤ 33 ms; 100k-line and 1M-line/30 MB large-file p95 ≤ 33 ms; add a 10-second fast-typing run asserting zero dropped or reordered characters. Record machine specs and methodology. If Windows fails the 16 ms p95 budget after reasonable `pkg/ui` primitive work, switch the first OS to Linux x64 per Gate 0.
- [x] **[gate] Decoration benchmark:** `spikes/s2_editor` now draws every frame with syntax colors, selection, current line, bracket match, diagnostic squiggles and find matches, checks that each one was really drawn, types through real key events and compares the resulting text, and exits non-zero when over budget or when one far-jump frame takes twice the budget; CI runs it ([log from a Linux cloud machine](evidence/s2_decorations_bench.txt)). The 1M cold-jump outlier was the highlighter lexing every line above the target in one frame; `HighlightCache.advance` now spreads that over frames, so the text is briefly uncolored instead of the window freezing. Numbers are headless, so the live gate above still stands.
- [x] Regex find and replace, in `pkg/ide_search` on top of Blood's own `regex` package, with a benchmark case (split out of the item above). `spikes/s2_editor` finds every match in the 1 MB file, literal and regex, and fails above 50 ms p95; a Linux cloud machine took 1.4 and 1.5 ms. The app searches at most 4 ms per frame, so larger files do not hold up typing.
- [ ] **[gate] Live window smoke:** real OS-level keyboard, mouse, IME (at least one composed script), clipboard, and resize against the built window on Windows; capture at physical resolution on 100% and 125% scaling.
- [ ] Record owner sign-off on ADRs 0001–0003 (or amendments); confirm the working name and choose the repository license; add `LICENSE` and third-party notices.
- [x] Initialize git, push to a remote, run `.github/workflows/ci.yml` on all jobs. Actions are not pinned by SHA.
- [x] Add and lock `ui.terminal`. `ide_terminal` starts a real shell on it, with tests for input, resize, exit, shell fallback and killing child processes on Linux and macOS. On Windows starting `cmd.exe`, input, exit and killing child processes are tested, not resizing or the fallback.
- [x] Move S3-style collaborator tests into path-independent fixtures covering hover and go-to-definition round-trips, cancellation, crash/restart, and process-tree cleanup on Windows. `apps/ide/acceptance_tests.blood` goes through parts of the acceptance script on a copy of `fixtures/mvp-workspace` with the real `blood`: help, definition and back, symbols, an error that comes and goes, a restarted server, `blood check` and `blood test`. A second test there covers Windows: a stopped command and a closed terminal end what they started, and a server that dies is noticed. That a question is cancelled when a newer one is asked is only tested without a server.
- [x] Implement `ide_theme` with the [design](design.md) tokens and a token-contrast unit test; use the tokens in S1, the editor renderer and the terminal.
- [ ] Replace S1 placeholder icons (done); add headless accessibility-tree assertions (done) and golden frames for the core views (still missing).
- [ ] Resolve the design/host questions listed at the end of [design.md](design.md) (font weights, OS appearance notifications, DPI relayout) and the threat-model Phase 1 items (workspace setting scope restriction, per-user app-data permissions, recovery snapshot checksums/truncation fuzz).
- [ ] **[before Phase 4/5]** Execute the S4 Phase 4 checklist: pin Code-OSS tag matching the VS Code compatibility baseline, boot the host under Electron-as-Node, load a native-module extension, complete license/SBOM review, and record the host+runtime ADR; run the per-OS webview embedding spike.

## 7. Evidence index and reproduction

All Phase 0 evidence lives in [`docs/phase-0/evidence/`](evidence/). Commands run from the repository root on 2026-12-30 with Blood `0.0.26`:

| Evidence | Produced by | Notes |
|---|---|---|
| [s1_shell.png](evidence/s1_shell.png) | Launching `dist/blood-ide-phase0.exe` (built from `spikes/s1_shell`) and capturing the window | 1393×948 physical px at 125% scaling; placeholder palette |
| [s2_engine_bench.txt](evidence/s2_engine_bench.txt) | `blood run spikes/s2_editor` | Headless; writes temp files under `%TEMP%`; not a failing gate |
| [s3_collab.txt](evidence/s3_collab.txt) | `blood run spikes/s3_collab` | Windows dev machine only; hardcoded paths and `cmd.exe` |
| [s4_ext_host.txt](evidence/s4_ext_host.txt) | `blood run spikes/s4_ext_host` | Requires Node on `PATH` (probe used v26.15.1) |
| [s5_build.txt](evidence/s5_build.txt) | `blood build spikes/s1_shell -o dist\blood-ide-phase0.exe`, launch check, zip + SHA-256 | Artifacts in gitignored `dist/` |
| [dependencies.md](dependencies.md) | Manual inventory + upstream URLs | Not legal advice; refresh when `package.lock` changes |
| [s4-extension-host.md](s4-extension-host.md) | S4 written recommendation | Not the binding Phase 4 ADR |
| [s5-build-test-package.md](s5-build-test-package.md) | S5 summary | CI untested |
| [design.md](design.md), [threat-model.md](threat-model.md) | S6 deliverables | Not implemented yet |

Verification commands and current results:

```
blood check                          -> ok: check
blood test                           -> ok picked=20 executed=14 passed=20 failed=0 skipped=0 refused=0 cached=6
blood test spikes/s1_shell           -> ok picked=5 executed=5 passed=5 failed=0 skipped=0 refused=0
blood run spikes/s2_editor           -> completed; all dataset verdicts PASS (headless; see caveats)
blood run spikes/s3_collab           -> completed; evidence recorded
blood run spikes/s4_ext_host         -> completed; evidence recorded
blood build spikes/s1_shell -o dist\blood-ide-phase0.exe  -> ok, 8.7 s
```

`cached=6` in the workspace test run reflects cached results from earlier runs; a clean runner executes all 20. A final re-run after the documentation edits reported the same 20 passing with more cache hits (`ok listed=0 picked=20 executed=5 passed=20 failed=0 skipped=0 refused=0 cached=15`). S2/S3/S4 are executables, not test packages.

## 8. Recommendation

Proceed to **Phase 1 on Windows 11 x64** under the conditions in [§2](#2-gate-0-decision) and [§6](#6-phase-1-entry-checklist). Treat the live-paint/input harness and decoration benchmark as the first gating milestone: they decide whether Windows stays the MVP target or the roadmap's Linux x64 fallback takes over. Start the Windows CI and git setup immediately so every subsequent number is reproducible; keep the interface seams from the architecture (`ide_text`, `ide_editor`, `ide_theme`, process runner, workers) so the OS decision can change without rework. Phase 4's extension-host and webview spikes remain hard gates for Phase 5.
