# S5 — Build, test, and package

**Status:** Phase 0 complete locally on Windows 11 x64; GitHub Actions workflow defined but **not executed** (no git remote exists in this workspace yet).  
**Evidence:** [s5_build.txt](evidence/s5_build.txt) · [dependencies.md](dependencies.md) · [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml)  
**Related:** [Roadmap S5](../roadmap.md#phase-0--feasibility-gates) · [Report](report.md)

## 1. Repository skeleton

| Path | Purpose | State |
|---|---|---|
| `workspace.blood` | Workspace pin: `toolchain: "0.0.26"` and six members | Present |
| `package.lock` | Pins 17 transitive Blood packages to `anomalyco/blood` commit `5e39bf1df33b6f948a10ad29dc8060682bf0233d` (tag `v0.0.26`) with BLAKE3 hashes | Present |
| `pkg/ide_text` | Pure text buffer (`caps: []`) and tests | 9 tests pass |
| `pkg/ide_editor` | Pure editor engine over `ide_text` + `syntax` (`caps: []`, no `ui` dependency) and tests | 6 tests pass |
| `spikes/s1_shell` | Native workbench shell + headless UI tests | 5 tests pass; live window screenshot |
| `spikes/s2_editor` | Editor benchmark harness over `ui.FakeShell` + `ui.Scene` | Runs; evidence recorded |
| `spikes/s3_collab` | Process/walk/watch/LSP/PTY probe | Runs on the development machine |
| `spikes/s4_ext_host` | Throwaway Node sidecar + minimal `vscode` shim + real trivial extension | Runs; evidence recorded |
| `.github/workflows/ci.yml` | Windows target job + Linux/macOS compile-check jobs | Written, not run |
| `dist/` | Build output; ignored by `.gitignore` | Contains Phase 0 exe and zip |
| `docs/` | Planning docs, ADRs, Phase 0 evidence and reports | This report set |

`.gitignore` excludes `dist/`, `node_modules/`, compiled objects, and spike build outputs. `.gitattributes` normalizes text files to LF.

## 2. Toolchain pin and local setup

- Development machine: Windows 11 x64; Blood `0.0.26` installed at `C:\Users\Youssuf\AppData\Local\Programs\Blood` (`blood 0.0.26 (#2be6ca2d, store vintage #33f2e756)`).
- `workspace.blood` pins `0.0.26`; `blood check`, `blood test`, and `blood run` auto-sync workspace dependencies before running.
- Fresh Windows install command used by CI (and documented for contributors):

  ```powershell
  Invoke-WebRequest -Uri 'https://blood-lang.org/install.ps1' -OutFile install-blood.ps1
  pwsh -File install-blood.ps1 -Version 0.0.26 -InstallRoot "$env:LOCALAPPDATA\Programs\Blood" -NoPathUpdate -SkipDoctor
  ```

  `-NoPathUpdate` and `-SkipDoctor` are for non-interactive/CI installs; normal developer installs can omit them. A Windows build also needs LLVM `clang.exe` and `lld-link.exe` on `PATH` (the local machine gets them from Scoop; the CI workflow installs LLVM through Chocolatey if absent).
- Fresh Unix install command used by CI:

  ```sh
  curl -fsSL https://blood-lang.org/install.sh -o install-blood.sh
  sh install-blood.sh --version 0.0.26 --root "$HOME/.blood"
  export PATH="$HOME/.blood/bin:$PATH"
  ```

## 3. Local verification run (2026-12-30)

| Command | Result |
|---|---|
| `blood check` (workspace root) | `ok: check` |
| `blood test` (workspace root) | `ok listed=0 picked=20 executed=14 passed=20 failed=0 skipped=0 refused=0 cached=6` |
| `blood test spikes/s1_shell` | `ok listed=0 picked=5 executed=5 passed=5 failed=0 skipped=0 refused=0` |
| `blood check spikes/s3_collab` | `ok: check` |
| `blood check spikes/s4_ext_host` | `ok: check` |
| `blood run spikes/s2_editor` | Completed; all dataset verdicts PASS; output in [evidence/s2_engine_bench.txt](evidence/s2_engine_bench.txt) |
| `blood run spikes/s3_collab` | Completed; output in [evidence/s3_collab.txt](evidence/s3_collab.txt) |
| `blood run spikes/s4_ext_host` | Completed; output in [evidence/s4_ext_host.txt](evidence/s4_ext_host.txt) |
| `blood build spikes/s1_shell -o dist/blood-ide-phase0.exe` | Succeeded in 8.7 s |

The 20 workspace tests are `ide_text` (9), `ide_editor` (6), and `s1_shell` (5: workbench regions render; explorer/tab/editor hit-testing; typing/Enter/Backspace/undo/redo/dirty/Save; command palette keyboard + IME input; resize relayout). Spikes `s2_editor`, `s3_collab`, and `s4_ext_host` are executables, not test packages. `cached=6` means the test runner reused cached results for six tests in that run; a clean runner should execute all 20.

### Headless UI test example

`spikes/s1_shell/workbench_tests.blood` drives the real `AppState`, `update`, and `draw` through `ui.Scene` + `ui.FakeShell` + `ui.OutlineText`. It simulates clicks, key presses with modifiers, text/IME input, and resize, then asserts rendered nodes and model state. This is the pattern Phase 1 adopts for palette, quick open, tabs, dialogs, and focus tests.

### Build and artifact evidence

From [evidence/s5_build.txt](evidence/s5_build.txt):

| Item | Value |
|---|---|
| Build command | `blood build spikes/s1_shell -o dist\blood-ide-phase0.exe` |
| Build time | 8.7 s |
| Executable | `dist/blood-ide-phase0.exe`, 1,655,296 bytes |
| Executable SHA-256 | `C46C09EAAAEDE396B5A9947EAED0A637163E2954446E427A49DD6F1E618BE0F9` |
| Launch check | `launch_ok pid=35076 title=Blood IDE responding=True` (process killed after the check) |
| Portable archive | `dist/blood-ide-phase0-windows-x64.zip`, 799,307 bytes |
| Archive SHA-256 | `8420953CF02D1D6E2438D4BFAC82942DB3B902130FF132613B9C69C45CEF8417` |
| Contents | `blood-ide-phase0.exe` (extract and run) |

This is a **portable Phase 0 artifact**, not a signed installer: no code signing, installer/uninstaller, icon/version resource, updater, SBOM, or third-party notices bundle yet. Those are Phase 1/2 release-engineering items. The S2 harness ran on the development machine's local temp directory (not in CI) and writes test files under `%TEMP%`; benchmark numbers from shared CI runners would be informational, not Gate 0 reference results.

## 4. Continuous integration workflow

`.github/workflows/ci.yml` has two jobs, both pinned to Blood `0.0.26` via the official installers with SHA-256 verification inside the installer:

| Job | Runner | Steps |
|---|---|---|
| `windows-target` | `windows-latest` | Checkout → install Blood `0.0.26` with `install.ps1` (`-NoPathUpdate -SkipDoctor`) → `blood --version` → ensure `clang.exe`/`lld-link.exe` (Chocolatey LLVM fallback) → `blood check` → `blood test` → `blood run spikes/s2_editor` → `blood run spikes/s4_ext_host` → `blood build spikes/s1_shell -o dist/blood-ide-phase0.exe` → upload artifact `blood-ide-phase0-windows-x64` |
| `compile-check` matrix | `ubuntu-latest`, `macos-latest` | Checkout → install `clang`/`lld` via apt on Linux → install Blood `0.0.26` with `install.sh --version 0.0.26 --root "$HOME/.blood"` → `blood --version` → `blood check` |

**Why S3 is not in CI yet:** `spikes/s3_collab/main.blood` hardcodes `D:\Projects\Blood` for its LSP root/probe and uses `cmd.exe /Q` for the PTY probe. It is a disposable Windows development-machine probe, not a portable test. Phase 1's real collaboration tests must use path-independent fixtures and per-OS shell profiles.

**Status: unexecuted.** This workspace is not a git repository and has no GitHub remote, so the workflow could not be run or validated by Actions. Static review was done; first push must watch the first run, especially (a) Blood install and LLVM availability on `windows-latest`, (b) `blood check` on Linux/macOS against the native `ui`/`pty` FFI declarations, (c) Node availability for S4, and (d) installer/checksum behavior. If Linux or macOS `blood check` fails for a platform-specific reason, treat it as an upstream portability finding and mark the job appropriately rather than dropping the compile check.

## 5. Gaps and next steps

1. Initialize git, publish to a remote, push, and confirm all three CI jobs green; pin Actions by commit SHA if the repo's supply-chain policy requires it.
2. Make `blood test` and the build **blocking** branch checks; keep S2 benchmark numbers informational until a dedicated reference runner exists.
3. Add a release job for versioned artifacts, checksums, notices, and signing (Phase 1/2).
4. Add a `code`/`blood-ide` CLI shim and installer (Phase 1/3).
5. Add `ui.terminal` to the lock and inventory when Phase 1 imports it.
6. Add tests for S3 collaborators and an automated live-window smoke test once a headless/CI-capable native UI harness exists.
