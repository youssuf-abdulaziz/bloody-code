# Phase 1 against the MVP, the roadmap and the architecture

**Checked:** 2026-12-31, the code and its tests at `1aac674` (#44), and the whole acceptance script in the installed app on Windows at `8ce7578` (#43). **Result: most of what the MVP asks for works, but the phase is not finished.** The acceptance script passes with keys that a program sends. The [exit gate of the roadmap](#2-the-roadmap) still asks for things that need other people, another computer or real devices.

What stands between this and the end of the phase, all of it explained below:

| Missing | Who can do it |
|---|---|
| Ten people use it for two weeks | Youssef |
| Someone new builds, tests and packages it with the README alone | Youssef, or one of the ten |
| The script and the budgets on a clean computer like the one the MVP names | Whoever has such a computer |
| A real keyboard for Japanese or Chinese, a screen reader, the clipboard, resizing at several scalings | A person at the computer |
| A test by hand on Windows with a full disk | Whoever may set up a small disk there |
| Agreement to the three [architecture decisions](../adr/) | Youssef |
| Budgets measured on every change | Needs a computer that does it by itself. GitHub's checks only run the speed check of Phase 0 |
| Gaps in the app that nobody has decided on yet | [Listed on the page of the phase](README.md#what-is-left) |

The rows still have to be checked again on the released version 0.1.0. Phase 2 started beside it as a [written exception](../phase-2/README.md), and can't end before that.

| Word | Meaning |
|---|---|
| **Met** | Works, and an automatic test covers it |
| **Tried** | Works in the running app on Windows, without an automatic test for all of it |
| **Partly** | Some of it is missing; the row says what |
| **Missing** | Not there |
| **Open** | Not checked or not measured |

## 1. The MVP

### What the app does ([mvp.md](../mvp.md#functional-scope))

| Section | State | What is missing or not checked |
|---|---|---|
| Layout of the window | Met | |
| 1. Start, folder, files | Partly | Everything works on Windows. A clean Windows is open |
| 2. Tabs and editor model | Met | |
| 3. Editing | Partly | Text dragged in from another program was not tried with a real mouse. An input method is tested with made-up input only |
| 4. Find and replace | Met | |
| 5. Go to line, back and forward | Met | |
| 6. Blood | Met | A stopped server is started again or reported in a message with a button to restart it |
| 7. Terminal | Partly | Pasting into PowerShell is open. After a clean `exit` the panel closes, as in VS Code, instead of keeping the last screen as the MVP says |
| 8. Command palette, quick open | Met | |
| 9. Settings, themes, keys | Partly | Every setting has a control on the settings page (`prefs_tests`). A list with a comment, a condition or a second value for the same name in it is only changed in the file. A setting that changed in the file while it was typed is not overwritten. `files.autoSave` is not on the page, and only `"off"` is accepted, as the MVP says |
| 10. Saved state, recovery, changes on disk | Met | `files_tests`, `disk_tests`, `recovery_tests`. What saving does not keep is in the [README of the app](../../apps/ide/README.md); hard links are [decided](README.md#decided-on-the-way) |
| 11. Nothing blocks the window | Partly | Opening and saving files run on the window's thread, see [the architecture](#3-the-architecture). With 10 MB that takes 26 ms at most on a fast laptop, within the 50 ms |
| 12. Keyboard, screen readers, platform | Partly | Names and roles are tested without a window. Less motion follows the setting of Windows; the text cursor stands still then too, and the rest is about what the window library moves. A real screen reader is open |
| [Shortcuts](../mvp.md#commands-and-default-shortcuts-mvp) | Partly | All are bound as listed on Windows. `commands_tests` compares every shortcut that is shown with what it does. Three differ on macOS (Replace, Back, Forward) |

### Acceptance script

Done from start to end on 2026-12-31 on Windows 11, in the app installed from its package (`8ce7578`), with an empty data folder and a copy of `fixtures/mvp-workspace`. A program sent the keys and clicks, to a window on a desktop that nobody sees. All 12 steps passed, and steps 1 to 9 passed with keys alone.

| Step | State | What was seen | Automatic tests |
|---|---|---|---|
| 1. Welcome, open the sample folder | Tried | The folder was opened in the real dialog of Windows | `session_tests` |
| 2. Explorer, create, rename, delete | Tried | The file went to the Recycle Bin | `tree_tests`, `file_ops_tests` |
| 3. Quick open, status bar | Met | | `acceptance_tests`, `pick_tests`, `commands_tests` |
| 4. Typing a function | Met | 25 steps back and forward gave the exact text. A selection that comes back was not looked at here | `typing_tests`, `suggest_tests` |
| 5. An error comes and goes | Tried | Shown 0.95 to 1.1 s after the first key and at most 0.2 s after saving; gone at most 0.3 s after saving. In a project as large as this one it takes 3 to 4 s, nearly all of it in `blood lsp` ([decided](README.md#what-is-left)) | `acceptance_tests`, without the time |
| 6. Help, definition, back, symbols | Met | | `acceptance_tests` |
| 7. Find, replace, undo, go to line | Met | One undo gave the exact file | `find_tests`, `pick_tests` |
| 8. Terminal, `blood test`, kill | Tried | `blood test` was typed and passed. PowerShell, its console and a running `ping` all ended | `session_tests` in `pkg/ide_terminal`, `acceptance_tests` |
| 9. Check and run | Met | The program took typed input | `acceptance_tests`, `tools_tests` |
| 10. Changes on disk | Met | | `disk_tests` |
| 11. Killed while typing | Met | The exact text came back, still unsaved, and its copy was gone after saving | `recovery_tests`; `--measure-budgets` kills the app 20 times |
| 12. Cancel, discard, start again | Met | Tabs, cursors, folds and sizes came back. Output was open and started closed, as meant. A terminal that was open comes back, tried with the build of #45 | `files_tests`, `session_tests`, `folding_tests` |

This does not show how a real keyboard, an input method, the clipboard or a screen reader behaves. The computer is one that is in use, not a clean one. In steps 10 to 12 the buttons were clicked, not reached with keys.

### Speed ([budgets](../mvp.md#performance-budgets))

Measured on a fast laptop with Windows; the numbers and what they leave out are in [measurements.md](measurements.md). The slower computer that the MVP names is open for all of them, so none is more than partly met.

| Budget | State | Measured |
|---|---|---|
| Key to picture, 10,000 lines: 16 ms p95 | Partly | 5.3 ms |
| Key to picture, a million lines: 33 ms p95 | Partly | 5.7 ms |
| Open 1 MB / 10 MB: 200 / 800 ms | Partly | 10 / 45 ms |
| Find: 100 ms / 50 ms p95 | Partly | 13 / 12 ms |
| Quick open, 50,000 files: 100 ms | Partly | 10 ms p95 |
| Word completion: 50 ms p95 | Partly | 13 ms |
| Cold start 1.5 s, warm start 0.8 s | Partly | 228 ms p90 with 10 tabs, 168 ms p90 with nothing open. The window of the installed app was there after 134 ms at most in four starts. The MVP measures both with the file of the app already in memory; the first start after switching the computer on is not measured |
| Folder with 10,000 files: 1 s | Partly | 25 ms |
| Memory: 250 MB, 500 MB with terminal and server | Partly | 207 MB, 331 MB |
| At most 2 s of typing lost, 20 of 20 | Partly | 1,261 ms at most, 20 of 20 |
| No wait over 50 ms | Partly | 26 ms at most |

### Tests ([plan](../mvp.md#quality-bar-and-test-plan))

| Layer | State | What is missing |
|---|---|---|
| Unit, random edits, damaged recovery files | Met | |
| Language server and output of `blood` | Met | |
| Views without a window | Met | |
| Whole script against the packaged app | Tried | On Windows, for `8ce7578`. It does not run by itself |
| By hand: two weeks of use, 100 tabs, full disk, no permission | Partly | On Windows on 2026-12-31, with [#47](https://github.com/youssuf-abdulaziz/bloody-code/pull/47): 100 files opened as tabs, moved through and all there after a restart. In a folder and for a file that may not be written, the app says "Permission denied", the disk stays as it was and the text stays in the editor. A full disk was only tried on Linux, with the function that saves and not in the app. Two weeks of use are open |
| All budgets on every change | Partly | `--measure-budgets` and `--measure-typing` measure all but the memory with a terminal and the first start after switching the computer on, with one command each, but nobody runs them for every change by itself |

## 2. The roadmap

[Exit gate of Phase 1](../roadmap.md#phase-1--mvp-the-editor-with-blood-as-its-first-language):

| Demand | State | |
|---|---|---|
| Live measurements on Windows | Partly | Typing passes. A real input method, clipboard and resizing at several scalings are open |
| Acceptance script on a clean machine | Partly | [All steps passed](#acceptance-script), but not on a clean computer |
| Budgets pass on every change | Partly | See above |
| No known loss of data, 20 of 20 kills | Met | [20 of 20](measurements.md), nothing older than 1.3 s was lost |
| 10 people use it for two weeks | Open | Needs Youssef |
| A new contributor can build, test and package with the README alone | Open | The README tells how; nobody new has tried it |
| Release `0.1.0` | Met | [Released](https://github.com/youssuf-abdulaziz/bloody-code/releases/tag/v0.1.0) on 2026-12-31 for Windows and Linux, as setup program, `.deb`, installer and portable versions ([#48](https://github.com/youssuf-abdulaziz/bloody-code/pull/48)) |

In the scope, but not in the app: a control for saving by itself on the settings page, because `"off"` is its only value. The packages are not signed.

Nothing from the list "Not in Phase 1" was built. Folding, maximizing the panel, preview tabs, the guard for binary files and the mode for large files are in the MVP, although the roadmap also names them in Phase 2.

## 3. The architecture

| Rule | State | How it is |
|---|---|---|
| First-party code is Blood | Met | C only as a thin layer to Windows, in `pkg/ide_dialogs` |
| Slow work never on the window's thread | **Differs** | Folders, the list of names, the server, the commands and the recovery copies have their own threads. Opening, saving, looking at open files, copying the text for recovery, ranking in quick open, Replace All and ending a terminal run on the window's thread |
| Queues have a limit ([§3.3](../architecture.md#33-backpressure)) | Partly | A thread hands the window at most 64 messages and then waits for room; both tools share one queue. The window never waits while it is open. It keeps what a thread has no room for, and that has no limit of its own. For lists of files the newest question replaces the one before; answers about errors are not replaced but taken in order. A language server that leaves 64 MB unread is ended. A log keeps its last lines without a mark for the lost ones |
| Atomic saves, own copies after a crash, changes on disk | Partly | [§8.2](../architecture.md#82-atomic-writes-and-self-write-suppression), [§11.3](../architecture.md#113-recovery-journal). The checksum and damage at every byte are tested. A file of Windows keeps its hidden flag and its own access rules, with the exceptions in the [README of the app](../../apps/ide/README.md). Hard links are not kept, which is [decided](README.md#decided-on-the-way) |
| A project can't choose which programs run | Met | `blood.lsp.path` and the shell only count from the user's own settings |
| Old answers are dropped | Met | Server, index, folders, search |
| Text knows nothing of windows; the editor builds on it | Met | `ide_text`, `ide_editor` |
| Packages of [§4](../architecture.md#4-repository-and-module-boundaries), `apps/ide` only puts them together | **Differs** | Packages are in `pkg/`. Commands, settings, files, explorer, language, tools and saved state are in `apps/ide` |
| Commands have the IDs of VS Code, and conditions ([§5.2](../architecture.md#52-commands), [§5.3](../architecture.md#53-context-keys-and-when-clauses)) | **Differs** | Commands have the IDs of VS Code, or one that begins with `bloodIde.`, and the palette finds them by it. The IDs are in the code and not in `tools/compat/command_map.json`. Menus and palette share one list; the shortcuts are bound separately, and `commands_tests` compares them with the keys shown. No `when` |
| Text as a tree of pieces, columns in UTF-16 ([§6.1](../architecture.md#61-representation)) | **Differs** | A list of lines, columns in bytes; converted for the language server. A million lines stay within the budget for typing |
| Files are watched by the system | **Differs** | The app looks at open files about once a second and at folders every two |
| Saved state has a version and is never overwritten when it can't be read ([§11.2](../architecture.md#112-state-files)) | Met | `session_tests`. A file that is damaged or from a newer app is set aside as `.bak` with a message, and a window that is open leaves the file of a newer app alone |
| Places of settings and state ([§11.1](../architecture.md#111-data-locations)) | **Differs** | The folder is `Bloody Code` and not `BloodIDE`, with one `session.json` for all projects |
| The version of `blood` is reported, with a warning if it is another one | Met | `language_tests`. It is in Output, and the status bar tells when the project asks for another one |
| Log files, and times for each step ([§15](../architecture.md#15-errors-logging-and-diagnostics)) | Partly | `diary_tests`. One file for the app, with failures, settings that are not known or wrong, and turns of the window over 50 ms (one in 10 seconds at most, without drawing), and an older one beside it. The level of a line can not be chosen, and there are no times for each step and no report of a crash |
| Pictures to compare with ([§16](../architecture.md#16-testing-architecture)) | Met | `pictures_tests` compares nine views with `fixtures/pictures`. They hold letters, icons and colors by place, not pixels |

What to do about the rows that differ:

- **Packages, and conditions for commands,** matter as soon as people can change shortcuts, which is Phase 2, and extensions, which is Phase 4. Code moves out of `apps/ide` in Phase 2 as it is touched: first colors, then language servers.
- **The list of lines** can stay until a budget fails. The change would be inside `ide_text`.
- **Files on the window's thread:** the longest wait is 26 ms with 10 MB, so they can stay there in Phase 1. A larger file (20 MB open without a question), a slow disk or a network drive can still hold the window up; Phase 2 moves them to a thread.
- **Looking once a second** can stay for one folder. Large projects in Phase 2 need the system's own messages.
