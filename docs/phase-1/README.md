# Phase 1: the MVP

**Status:** in progress. Most of what the [MVP](../mvp.md) asks for works, and its acceptance script passes on Windows with keys that a program sends. What is missing is listed [below](#what-is-left). The phase is not finished until the [check against the MVP, the roadmap and the architecture](conformance.md) passes.
**Started:** 2026-12-30. **First system:** Windows 11 x64. **Toolchain:** Blood `0.0.26`.

This folder is about Phase 1 only. [Phase 0](../phase-0/report.md) and [Phase 2](../phase-2/README.md) have their own, and every later phase gets one when it starts.

| Document | What is in it |
|---|---|
| This page | What was built, what is left, what was decided on the way |
| [conformance.md](conformance.md) | Each demand of the MVP, the roadmap and the architecture, and whether the app meets it |
| [measurements.md](measurements.md) | How fast the app is, against the budgets of the MVP |
| [apps/ide/README.md](../../apps/ide/README.md) | How to use the app, and what its files are for |

## What was built

| Part | Pull requests |
|---|---|
| Terminal session, theme colors, marks in the editor | [#2](https://github.com/youssuf-abdulaziz/bloody-code/pull/2) |
| The window: editor, tabs, terminal, status bar | [#3](https://github.com/youssuf-abdulaziz/bloody-code/pull/3) |
| Opening, saving, files that change on disk, crash recovery | [#4](https://github.com/youssuf-abdulaziz/bloody-code/pull/4), [#5](https://github.com/youssuf-abdulaziz/bloody-code/pull/5), [#6](https://github.com/youssuf-abdulaziz/bloody-code/pull/6) |
| Explorer: browse, create, rename, delete, type to find a name | [#7](https://github.com/youssuf-abdulaziz/bloody-code/pull/7), [#8](https://github.com/youssuf-abdulaziz/bloody-code/pull/8), [#27](https://github.com/youssuf-abdulaziz/bloody-code/pull/27) |
| Find and replace in a file | [#9](https://github.com/youssuf-abdulaziz/bloody-code/pull/9) |
| Quick open, command palette, go to line | [#10](https://github.com/youssuf-abdulaziz/bloody-code/pull/10) |
| Indentation, closing brackets, comments, moves by word | [#11](https://github.com/youssuf-abdulaziz/bloody-code/pull/11) |
| Settings file, settings page, font | [#12](https://github.com/youssuf-abdulaziz/bloody-code/pull/12), [#21](https://github.com/youssuf-abdulaziz/bloody-code/pull/21), [#31](https://github.com/youssuf-abdulaziz/bloody-code/pull/31), [#45](https://github.com/youssuf-abdulaziz/bloody-code/pull/45) |
| Welcome page, last session, Ctrl+Tab | [#13](https://github.com/youssuf-abdulaziz/bloody-code/pull/13) |
| Blood: errors, help, definitions, outline, symbols | [#14](https://github.com/youssuf-abdulaziz/bloody-code/pull/14), [#15](https://github.com/youssuf-abdulaziz/bloody-code/pull/15), [#17](https://github.com/youssuf-abdulaziz/bloody-code/pull/17) |
| Blood: check, test, run, and the log of the language server | [#16](https://github.com/youssuf-abdulaziz/bloody-code/pull/16), [#33](https://github.com/youssuf-abdulaziz/bloody-code/pull/33), [#35](https://github.com/youssuf-abdulaziz/bloody-code/pull/35), [#36](https://github.com/youssuf-abdulaziz/bloody-code/pull/36) |
| Folding, word completion, snippets | [#18](https://github.com/youssuf-abdulaziz/bloody-code/pull/18), [#19](https://github.com/youssuf-abdulaziz/bloody-code/pull/19), [#20](https://github.com/youssuf-abdulaziz/bloody-code/pull/20) |
| Menus, sizes of the parts, icon bar, drawn icons | [#22](https://github.com/youssuf-abdulaziz/bloody-code/pull/22), [#23](https://github.com/youssuf-abdulaziz/bloody-code/pull/23), [#24](https://github.com/youssuf-abdulaziz/bloody-code/pull/24), [#37](https://github.com/youssuf-abdulaziz/bloody-code/pull/37) |
| Large files, binary files, files that are not UTF-8 | [#25](https://github.com/youssuf-abdulaziz/bloody-code/pull/25) |
| Word at the caret, line endings, light and dark of Windows | [#26](https://github.com/youssuf-abdulaziz/bloody-code/pull/26), [#28](https://github.com/youssuf-abdulaziz/bloody-code/pull/28) |
| Save All, IDs of the commands, files used before | [#39](https://github.com/youssuf-abdulaziz/bloody-code/pull/39) |
| Many tabs, dragging text, dropping files | [#29](https://github.com/youssuf-abdulaziz/bloody-code/pull/29), [#30](https://github.com/youssuf-abdulaziz/bloody-code/pull/30), [#32](https://github.com/youssuf-abdulaziz/bloody-code/pull/32) |
| Pasted lines, limit of undo, restart button, version of Blood | [#40](https://github.com/youssuf-abdulaziz/bloody-code/pull/40) |
| Measuring all budgets, faster typing in huge files | [#41](https://github.com/youssuf-abdulaziz/bloody-code/pull/41) |
| Log file, messages in the corner, pictures to compare with | [#42](https://github.com/youssuf-abdulaziz/bloody-code/pull/42) |
| Window size and position, package to install | [#43](https://github.com/youssuf-abdulaziz/bloody-code/pull/43) |
| Fields on the settings page for fonts, lists and paths | [#44](https://github.com/youssuf-abdulaziz/bloody-code/pull/44) |
| Access rules and the hidden flag of a file on saving | [#47](https://github.com/youssuf-abdulaziz/bloody-code/pull/47) |
| Limits for the queues, less motion | [#54](https://github.com/youssuf-abdulaziz/bloody-code/pull/54) |
| Text dropped from other programs | [#55](https://github.com/youssuf-abdulaziz/bloody-code/pull/55) |
| I-beam pointer over text | [#58](https://github.com/youssuf-abdulaziz/bloody-code/pull/58) |
| Blinking text cursor and its shapes | [#57](https://github.com/youssuf-abdulaziz/bloody-code/pull/57) |
| Setup program, portable version, packages for Linux, command `bloody-code`, icon | [#48](https://github.com/youssuf-abdulaziz/bloody-code/pull/48) |
| New logo: icon, welcome screen, setup program | [#53](https://github.com/youssuf-abdulaziz/bloody-code/pull/53) |
| Names for screen readers | [#34](https://github.com/youssuf-abdulaziz/bloody-code/pull/34) |

## What is left

In the order in which it is planned. Every single gap is in [conformance.md](conformance.md).

1. **The acceptance script and the measurements on a clean, slower computer** like the one the MVP names. On the fast laptop [all budgets that were measured pass](measurements.md).
2. **By hand on Windows,** because a program can't show it: an input method for Japanese or Chinese, a screen reader, pasting into PowerShell, the clipboard, and resizing at several scalings. Also a full disk. 100 tabs and a folder without permission work.
3. **The check** in [conformance.md](conformance.md) once more, on the released version 0.1.0.

Decided: in a very large project an error may take longer than 2 seconds to show. In the sample project of the MVP it takes 0.2 seconds after saving. In this project, with 30,000 lines, `blood lsp` 0.0.26 alone needs 2.2 to 3.6 seconds for each look (measured without the app, on Linux with 4 cores), because it checks the whole project every time. The app adds 0.3 seconds after the last key and nothing after saving. It can't make that shorter, so this is measured again with each new version of Blood.

The packages are not signed yet. The license is MIT. Two things need Youssef, not code: agreement to the three [architecture decisions](../adr/), and people who use the app for two weeks.

## Decided on the way

- Installing on Windows is a setup program around a script, and not an MSI, because it needs no administrator rights and the script can be tested by itself. The portable version is the same program with a folder `data` beside it, where it then keeps everything, as in VS Code.
- On Linux there is a `.deb`, an archive with an installer for one user, and a portable archive. They are linked against the libraries of Ubuntu 22.04, because Blood's window needs Wayland 1.20 and a program linked on a newer system does not start on older ones.
- The command `bloody-code` is a program of its own, `apps/cli`: the app has no console on Windows, and on Linux it would hold the terminal. This was planned for Phase 3; `--goto` and `--wait` are there, and the shim named `code` is not.
- The setup program lists the app under "Open with" and never makes it the one that opens a file type.
- A folder opens where the window was when it was last open. Changing to another folder in the same window does not move it. After a change of the scaling the window can come back too small or too large once. A window that was moved away with a screen that is gone opens where a new one would.
- Saving a file with several names (hard links) replaces it under one of them. Keeping them would mean writing into the old file, and the MVP forbids that, because a crash could then destroy it.
- Folding goes by indentation, not by `blood lsp`, whose answers are about the last text without mistakes.
- Several targets of a definition need no list, because `blood lsp` 0.0.26 always answers with one.
- The marks for folding stay characters of the font. They look like the drawn icons, and the editor draws them with every picture.
- After a clean `exit` the terminal's panel closes, as in VS Code. The MVP would keep the last screen; after any other end it stays.
- File dialogs are our own package (`pkg/ide_dialogs`), because `ui.desktop` does not compile on Windows with Blood 0.0.26.
- The app looks at open files about once a second and at folders every two seconds instead of using `pkg/watch`.
- `Blood: Run Active File` runs `<namespace>.main` in its package, because Blood runs a file path without the rest of its package.
- Since 2026-12-31 GitHub's own checks are not used. Every pull request is reviewed and tested on Linux and Windows before it is merged. macOS was last checked with #32.
- Where the app differs from the architecture, and what is to be done about it, is in [conformance.md](conformance.md#3-the-architecture).
