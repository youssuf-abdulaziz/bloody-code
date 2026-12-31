# Dependency and license inventory (initial)

**Status:** initial Phase 0 inventory, 2026-12-30. This is an engineering record, not legal advice or a complete legal clearance.  
**Sources:** `workspace.blood`, `package.lock`, member `package.blood` files, installed Blood `0.0.26` toolchain files, the local VS Code `1.136.2` install, and upstream license files fetched on 2026-12-30 (URLs below).

## 1. Blood toolchain and first-party code

| Item | Version / pin | License | Evidence and notes |
|---|---|---|---|
| Blood toolchain | `0.0.26` (`#2be6ca2d`, store vintage `#33f2e756`); archive SHA-256 `99ce754484151e748bb0a02d67c5e2889c25ba56f1b1a805a28bc4d96d3f3cbb` | MIT, Copyright (c) 2026 Anomaly | `C:\Users\me\AppData\Local\Programs\Blood\LICENSE`, `.blood-install-manifest.json`. Pin is enforced by `workspace.blood`. |
| Blood first-party packages in this repo | `ide_text 0.0.1`, `ide_editor 0.0.1` | Project license not yet chosen | First-party Blood source in `pkg/`. Choose and add a repo `LICENSE` before public distribution. |
| Disposable spikes | `s1_shell`, `s2_editor`, `s3_collab`, `s4_ext_host` (`0.0.1`) | Same as project | Not product code; do not ship as first-party libraries. |

The installed toolchain ships `THIRD-PARTY-NOTICES.md` and `UNICODE-LICENSE.txt`. Notices summarized at Phase 0: Unicode License V3; Apache-2.0 (notcurses, Project Wycheproof, Dragonbox with LLVM exception or Boost-1.0, 1BRC, Zoekt); BSD (Zstandard, jsdiff 3-clause); MIT (libdeflate, Ghostty, musl, Brotli, image-rs dual MIT/Apache-2.0, tree-sitter-javascript, OpenCode, OpenTUI, wayland-protocols); `LicenseRef-FDLIBM` (FDLIBM); HPND-sell-variant (wlr-protocols). The installed notices file is the authoritative list for the toolchain; re-check it at every toolchain bump.

## 2. Locked Blood packages

All 17 packages below resolve from `https://github.com/anomalyco/blood.git` at commit `5e39bf1df33b6f948a10ad29dc8060682bf0233d` (tag `v0.0.26`; version `0.1.0` in each lock entry) and are pinned by BLAKE3 hashes in `package.lock`. Their `package.blood` files have **no `license` field**; they are part of the Blood repository, whose top-level license is MIT (Copyright (c) 2026 Anomaly). Confirm this assumption in legal review before shipping binaries, and carry the upstream notices.

| Locked package | Path in Blood repo | Hash prefix | In our lock because |
|---|---|---|---|
| `abi` | `pkg/abi` | `b12dd6455b46` | Transitive via `ui` |
| `color` | `pkg/color` | `484063e81d43` | Transitive via `ui` (and `syntax`/UI color use) |
| `git.config` | `pkg/git/config` | `605c1f19e66b` | Transitive via `walk` (declared in its `package.blood`) |
| `gpu` | `pkg/gpu` | `0e9491dc755e` | Transitive via `ui` |
| `motion` | `pkg/motion` | `ae0fdf7f5fab` | Transitive via `ui` |
| `pty` | `pkg/pty` | `fbec7233eeba` | Direct in `s3_collab`; ships C/Win32 ConPTY bindings and declares FFI symbols |
| `syntax` | `pkg/syntax` | `b8f85e4544f4` | Direct in `ide_editor`, `s1_shell`, `s2_editor` |
| `ui` | `pkg/ui` | `c7e703518677` | Direct in `s1_shell`, `s2_editor`; native host shims for Win32/DirectComposition/D3D12/DirectWrite/IMM32/UIA, macOS, Linux |
| `ui.app` | `pkg/ui/app` | `ec85a5fee105` | Direct in `s1_shell` |
| `ui.authority` | `pkg/ui/authority` | `956769adefe0` | Transitive via `ui` |
| `ui.doc` | `pkg/ui/doc` | `f2bbd5fbc98d` | Transitive via `ui` |
| `ui.handoff` | `pkg/ui/handoff` | `2c70316937e7` | Transitive via `ui` |
| `ui.render_plan` | `pkg/ui/render_plan` | `0cfcb6d2f1c6` | Transitive via `ui` |
| `ui.tokens` | `pkg/ui/tokens` | `639667957ded` | Transitive via `ui` |
| `walk` | `pkg/walk` | `22b17827023a` | Direct in `s3_collab` |
| `watch` | `pkg/watch` | `32e70c9dfdbf` | Direct in `s3_collab` |

Full hashes and URLs are in [`package.lock`](../../package.lock). The local package cache also contains packages not in this lock (for example `ui.terminal`, `vt`, `http`, `tls`, `image`, `schedule`); they are not part of the Phase 0 build and are not inventoried as shipped dependencies. **`ui.terminal` is not yet a locked dependency** — Phase 1 must add and pin it, at which point its transitive graph (`vt`, `image`, `http`, etc.) enters this inventory. `ui.terminal` carries `.Clock .Fs .Net .Process .Random .Scheduler` capabilities and should be reviewed with that in mind.

First-party capability posture at Phase 0:

- `ide_text` and `ide_editor`: `caps: []` (pure; no host capabilities, no `ui` dependency in `ide_editor`).
- `s1_shell`, `s2_editor`: `ui`/`ui.app` with FFI allowed for the native UI host.
- `s3_collab`: `ffi: Ffi {}`; `walk` gets `.Env .Fs`; `watch` gets `.Clock .Env .Fs`; `pty` needs FFI. The spike declares broad host capabilities to exercise OS integration.

## 3. External runtimes, tools, and reference software

| Item | Version / license | Role now | Role planned | Notes / obligations |
|---|---|---|---|---|
| Node.js | `26.15.1`; MIT | Runs the S4 shim probe; not bundled | Fallback runtime for a pure-JS sidecar, or tooling | If bundled, ship Node's license and third-party notices. |
| VS Code (Microsoft build) | `1.136.2`; `package.json` license MIT; installed `LICENSE` is Electron contributors / GitHub Inc. MIT | Behavior reference on the development machine | Not bundled or redistributed | Microsoft's distributed product adds proprietary services, branding, Marketplace, and extensions; do not copy those. Only the open-source MIT parts are reusable. |
| Code-OSS (`microsoft/vscode`) | baseline `1.136.x`; MIT (`LICENSE.txt`, Copyright 2015–present Microsoft Corporation) | Studied as host candidate | Recommended Phase 5 extension-host source, pending Phase 4 boot test and legal review | Preserve copyright/license; ship third-party notices for bundled parts; pin an exact tag/commit (do not track `main`). |
| Electron | pin to the Electron major shipped by the chosen Code-OSS tag; MIT (Electron contributors / GitHub Inc.) | Not used | Recommended runtime for the extension-host sidecar (`ELECTRON_RUN_AS_NODE=1`) | Larger bundle; Chromium/Node third-party notices; follows Electron security cadence. |
| Theia (`@theia/plugin-ext`) | `1.78.0`; `EPL-2.0 OR GPL-2.0-only WITH Classpath-exception-2.0` | Studied and rejected as primary host | Not planned | Repo license files: `LICENSE-EPL`, `LICENSE-GPL-2.0-ONLY-CLASSPATH-EXCEPTION`, `LICENSE-MIT.txt`, `LICENSE-vscode.txt`, `NOTICE.md`. Any use needs legal review. |
| System `git` / shells / language servers | User-installed; varying licenses | External collaborators driven over CLI/PTY/stdio | Same | Not redistributed; user supplies them. Do not bundle third-party shells or language servers without a separate inventory. |
| Test/runtime helpers inside Blood packages | Part of the pinned Blood packages | Compile-time/test only or bundled by the Blood toolchain | Same | Native C/Objective-C shims in `ui`/`pty` are covered by upstream Blood notices. |

Upstream license URLs checked on 2026-12-30:

- <https://raw.githubusercontent.com/microsoft/vscode/main/LICENSE.txt> (MIT)
- <https://raw.githubusercontent.com/microsoft/vscode/main/package.json> (`"license": "MIT"`, `"name": "code-oss-dev"`)
- <https://raw.githubusercontent.com/eclipse-theia/theia/master/packages/plugin-ext/package.json> (`"license": "EPL-2.0 OR GPL-2.0-only WITH Classpath-exception-2.0"`)
- <https://raw.githubusercontent.com/eclipse-theia/theia/master/LICENSE-EPL>
- <https://raw.githubusercontent.com/eclipse-theia/theia/master/LICENSE-GPL-2.0-ONLY-CLASSPATH-EXCEPTION>

## 4. Build artifacts (not dependencies, recorded for provenance)

| Artifact | Size | SHA-256 | Committed? |
|---|---|---|---|
| `dist/blood-ide-phase0.exe` | 1,655,296 bytes | `C46C09EAAAEDE396B5A9947EAED0A637163E2954446E427A49DD6F1E618BE0F9` | No (`dist/` is ignored) |
| `dist/blood-ide-phase0-windows-x64.zip` | 799,307 bytes | `8420953CF02D1D6E2438D4BFAC82942DB3B902130FF132613B9C69C45CEF8417` | No (`dist/` is ignored) |

The artifacts are unsigned Phase 0 spikes built from `spikes/s1_shell`; they are not distributable products.

## 5. Open items before any public release

Since the first release, what is shipped and its licenses are in [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md). Items 1, 2 and 6 are done.

1. Choose a license for this repository and add its `LICENSE` plus third-party notices file.
2. Add `ui.terminal` (and its transitive packages) to the lock and inventory when Phase 1 imports it.
3. Legal review of the chosen Code-OSS + Electron bundle, including notices, source-offer/source-attribution obligations, Chromium/Node third-party licenses, and Microsoft trademark/branding rules.
4. Produce an SBOM per release and automate license scanning in CI; this Phase 0 file is manual.
5. Confirm handling of test-only/transitive packages and any `test_deps` pulled in by upstream packages.
6. Record the license of any bundled fonts (the Phase 0 S1/S2 UI uses platform/font-provider defaults; no font files are committed).
