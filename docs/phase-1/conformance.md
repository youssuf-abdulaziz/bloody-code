# Phase 1 against the MVP, the roadmap and the architecture

**First look:** 2026-12-31, at `bde2d96` (after #37). Every pull request since then keeps its rows up to date. **Result: not passed yet.** Phase 1 is not finished, and this page says what is missing.

This is a check of the code and its tests against the documents, not yet the full run through the acceptance script. That run comes last, on the version that is to be released, and its result is added here. No later phase starts before that.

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
| 1. Start, folder, files | Partly | Explorer, files and dialogs work on Windows. Renaming a file only in its capitals (step 2 of the script) works on Windows, but has no test |
| 2. Tabs and editor model | Met | |
| 3. Editing | Partly | Text dragged in from another program is not taken. An input method is tested with made-up input only. Pasting several lines does not adjust the indentation of the first. Undo groups by word and place, not by time, and its history has no limit |
| 4. Find and replace | Met | |
| 5. Go to line, back and forward | Met | |
| 6. Blood | Partly | A stopped server is started again or reported in the status bar, without a button to restart. The list of commands has one |
| 7. Terminal | Partly | Pasting with the right mouse button is missing. Pasting into PowerShell is open. After a clean `exit` the panel closes instead of keeping the last screen with "[process exited with code 0]" |
| 8. Command palette, quick open | Partly | Works and is tested, but not that it stays within 100 ms with 50,000 files |
| 9. Settings, themes, keys | Partly | Unknown settings are kept, but not mentioned in a log. Five settings, among them the font, can only be changed in the file, not on the settings page. `files.autoSave` is not on the page, and only `"off"` is accepted, as the MVP says |
| 10. Saved state, recovery, changes on disk | Partly | The window's size and position are not kept. Saving does not keep hard links or, on Windows, the hidden flag and the file's own access rules |
| 11. Nothing blocks the window | Partly | Opening and saving files run on the window's thread, see [the architecture](#3-the-architecture). That no wait is longer than 50 ms is not measured |
| 12. Keyboard, screen readers, platform | Partly | Names and roles are tested without a window. A real screen reader and less motion are open |
| [Shortcuts](../mvp.md#commands-and-default-shortcuts-mvp) | Partly | All are bound as listed on Windows. Three differ on macOS (Replace, Back, Forward). No test covers the whole table |

### Acceptance script

| Step | State | Covered by |
|---|---|---|
| 1. Welcome, open the sample folder | Tried | `session_tests`; the real dialog was tried on Windows |
| 2. Explorer, create, rename, delete | Tried | `tree_tests`, `file_ops_tests`; renaming only capitals has no test and was tried on Windows |
| 3. Quick open, status bar | Partly | `acceptance_tests`, `pick_tests`; of the status bar the language and the line endings have tests; position, indentation and encoding have none |
| 4. Typing a function | Met | `typing_tests`, `suggest_tests` |
| 5. An error comes and goes | Partly | `acceptance_tests`, with the real `blood`. The 2 seconds are not tested, and in a project as large as this one it takes 3 to 4 |
| 6. Help, definition, back, symbols | Met | `acceptance_tests`, with the real `blood` |
| 7. Find, replace, undo, go to line | Met | `find_tests`, `pick_tests` |
| 8. Terminal, `blood test`, kill | Partly | `session_tests` in `pkg/ide_terminal`, `acceptance_tests`; `blood test` typed into the terminal is open |
| 9. Check and run | Tried | Check: `acceptance_tests`, `tools_tests`. Running a program and typing into it has no test and was tried on Windows |
| 10. Changes on disk | Met | `disk_tests` |
| 11. Killed while typing | Partly | `recovery_tests`; tried on Windows, but not 20 times |
| 12. Cancel, discard, start again | Partly | `files_tests`, `session_tests`, `folding_tests`; that the sizes of the parts come back has no test |

Steps 1 to 9 with only the keyboard, in one go on a clean Windows, are open.

### Speed ([budgets](../mvp.md#performance-budgets))

| Budget | State | Measured |
|---|---|---|
| Key to picture, 10,000 lines: 16 ms p95 | Partly | 4.8 ms at most on the Windows laptop ([log](../phase-0/evidence/s2_live_typing.txt)). Measured once, before most of the app was built, and without selection, matches and errors on screen; to be repeated |
| Key to picture, a million lines: 33 ms p95 | Partly | The same run |
| Open 1 MB / 10 MB: 200 / 800 ms | Partly | `spikes/s2_editor` without a window |
| Find: 100 ms / 50 ms p95 | Partly | `spikes/s2_editor` without a window |
| Quick open, 50,000 files: 100 ms | Partly | The test allows 1,000 ms |
| Word completion: 50 ms p95 | Open | |
| Cold start 1.5 s, warm start 0.8 s | Open | |
| Folder with 10,000 files: 1 s | Open | |
| Memory: 250 MB, 500 MB with terminal and server | Open | |
| At most 2 s of typing lost, 20 of 20 | Partly | Text is copied about every second, less often when a copy takes long; the drill is open |
| No wait over 50 ms | Open | |

### Tests ([plan](../mvp.md#quality-bar-and-test-plan))

| Layer | State | What is missing |
|---|---|---|
| Unit, random edits, damaged recovery files | Met | |
| Language server and output of `blood` | Met | |
| Views without a window | Met | |
| Whole script against the packaged app | Partly | Parts are tried by hand on Windows for each change |
| By hand: two weeks of use, 100 tabs, full disk, no permission | Open | |
| All budgets on every change | Missing | Typing, opening and finding were measured by GitHub's checks, which are not used now |

## 2. The roadmap

[Exit gate of Phase 1](../roadmap.md#phase-1--mvp-blood-editor):

| Demand | State | |
|---|---|---|
| Live measurements on Windows | Partly | Typing passed once, early on, and is to be repeated. A real input method, clipboard and resizing at several scalings are open |
| Acceptance script on a clean machine | Open | See above |
| Budgets pass on every change | Missing | See above |
| No known loss of data, 20 of 20 kills | Partly | No loss is known; the drill is open |
| 10 people use it for two weeks | Open | Needs Youssef |
| A new contributor can build, test and package with the README alone | Missing | The README describes Phase 0 |
| Release `0.1.0` | Missing | |

In the scope, but not in the app: notifications (messages show in the status bar and in bars above the text), settings for the font and for saving by itself on the settings page, a package to install, "Open with" in Windows (a file on the command line works). The window's size is listed above.

Nothing from the list "Not in Phase 1" was built. Folding, maximizing the panel, preview tabs, the guard for binary files and the mode for large files are in the MVP, although the roadmap also names them in Phase 2.

## 3. The architecture

| Rule | State | How it is |
|---|---|---|
| First-party code is Blood | Met | C only as a thin layer to Windows, in `pkg/ide_dialogs` |
| Slow work never on the window's thread | **Differs** | Folders, the list of names, the server, the commands and the recovery copies have their own threads. Opening, saving, looking at open files, ranking in quick open, Replace All and ending a terminal run on the window's thread |
| Queues have a limit ([§3.3](../architecture.md#33-backpressure)) | **Differs** | Only the one for recovery copies |
| Atomic saves, own copies after a crash, changes on disk | Partly | [§8.2](../architecture.md#82-atomic-writes-and-self-write-suppression), [§11.3](../architecture.md#113-recovery-journal). The checksum and damage at every byte are tested. Hard links and, on Windows, the hidden flag and own access rules are lost on saving |
| A project can't choose which programs run | Met | `blood.lsp.path` and the shell only count from the user's own settings |
| Old answers are dropped | Met | Server, index, folders, search |
| Text knows nothing of windows; the editor builds on it | Met | `ide_text`, `ide_editor` |
| Packages of [§4](../architecture.md#4-repository-and-module-boundaries), `apps/ide` only puts them together | **Differs** | Packages are in `pkg/`. Commands, settings, files, explorer, language, tools and saved state are in `apps/ide` |
| Commands have the IDs of VS Code, and conditions ([§5.2](../architecture.md#52-commands), [§5.3](../architecture.md#53-context-keys-and-when-clauses)) | **Differs** | Commands have the IDs of VS Code, or one that begins with `bloodIde.`, and the palette finds them by it. The IDs are in the code and not in `tools/compat/command_map.json`. Menus and palette share one list; the shortcuts are bound separately, and no test compares them with the keys shown. No `when` |
| Text as a tree of pieces, columns in UTF-16 ([§6.1](../architecture.md#61-representation)) | **Differs** | A list of lines, columns in bytes; converted for the language server. A million lines stayed within the budget when typing was measured |
| Files are watched by the system | **Differs** | The app looks at open files about once a second and at folders every two |
| Saved state has a version and is never overwritten when it can't be read ([§11.2](../architecture.md#112-state-files)) | Met | `session_tests`. A file that is damaged or from a newer app is set aside as `.bak` with a message, and a window that is open leaves the file of a newer app alone |
| Places of settings and state ([§11.1](../architecture.md#111-data-locations)) | **Differs** | The folder is `Bloody Code` and not `BloodIDE`, with one `session.json` for all projects |
| The version of `blood` is reported, with a warning if it is another one | Missing | |
| Log files, and times for each step ([§15](../architecture.md#15-errors-logging-and-diagnostics)) | Missing | There is only the output in the panel |
| Pictures to compare with ([§16](../architecture.md#16-testing-architecture)) | Missing | |

What to do about the rows that differ:

- **Packages, and conditions for commands,** matter as soon as people can change shortcuts, which is Phase 2, and extensions, which is Phase 4. Moving code out of `apps/ide` should be the first work of Phase 2.
- **The list of lines** can stay until a budget fails. The change would be inside `ide_text`.
- **Files on the window's thread:** measure the longest wait first. What is over 50 ms moves to a thread before Phase 1 ends.
- **Looking once a second** can stay for one folder. Large projects in Phase 2 need the system's own messages.
