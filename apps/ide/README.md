# ide

The Bloody Code app: a file tree, tabs, the editor, the integrated terminal and a status bar in one window.

    blood build --release apps/ide -o bloody-code.exe
    bloody-code.exe [FOLDER] FILE...

`Ctrl+`` shows and hides the terminal. Selection, copy, cut, paste, undo and redo use the usual keys.

`Ctrl+S` saves, `Ctrl+Shift+S` saves under another name, File > Save All saves every changed file, `Ctrl+N` and `Ctrl+O` start and open files, and
`Ctrl+W` or a middle click closes a tab. Closing something with unsaved changes asks first.
On Windows, files dropped on the window open in tabs, and a folder becomes the open folder. Text dragged from another program is pasted where it is dropped, and the other program keeps it. On the welcome page it starts a new file. When the tabs don't fit, the mouse wheel moves them, and the button beside them lists every open file.

`Ctrl+B` shows and hides the file tree, and `Ctrl+Shift+E` goes to it. Arrow keys, `Home`, `End`, `Page Up`
and `Page Down` move through it. A click or `Space` opens a file as a preview, which the next preview
replaces; a double click, `Enter` or an edit keeps it. Folders are read one level at a time, on their own
thread, and read again within about two seconds after they change. Links to folders are shown but do not
open. A new terminal starts in the open folder.

The right button, or `Shift+F10`, opens a menu to create, rename (`F2`) and delete files and folders, to show them in
the system's file manager and to copy their path. A name is typed in the tree itself: `Enter` or a click elsewhere
uses it, `Escape` gives up. Deleting asks first and moves to the Recycle Bin. On a drive without one
nothing is deleted, and Windows itself asks about a file that is too large for it.
Open files follow a rename, and keep unsaved text when they are deleted. Deleting and showing files works on
Windows only so far.

Brackets and quotes close themselves, and typing the closing one steps over it. `Enter` keeps the indentation, goes one
level deeper after a bracket and goes on with a comment that fills its line. The level is a tab or 2, 4 or 8 spaces,
whatever the file mostly uses; the status bar shows it. `Ctrl+Left` and `Ctrl+Right` move by word, and `Ctrl+Backspace`
and `Ctrl+Delete` delete one (`Option` on macOS). `Ctrl+/` turns lines into comments and back, `Ctrl+C` and `Ctrl+X`
without a selection take the whole line, a triple click selects it, and `Ctrl+PageUp` and `Ctrl+PageDown` change the
tab. Undo takes back one typed word at a time, or what was typed after a pause, and goes back at most 10,000 steps or 64 MB of text (the last few steps always).
Selected text can be dragged to another place with the mouse. With `Ctrl` or `Alt` held at the end it is copied, and
`Escape` calls it off.

`Ctrl+F` finds in the open file while you type, and `Ctrl+H` also replaces. On macOS that is `Cmd+F` and `Cmd+Option+F`.
`Enter` or `F3` goes to the next match and `Shift` with either to the one before; `Up` and `Down` bring back the last ten
terms, `Tab` goes to the replacement and `Escape` closes the bar. `Alt+C`, `Alt+W` and `Alt+R` (with `Cmd` on macOS) switch
matching capitals, whole words and regular expressions. In a regular expression `$1` in the replacement is the first group,
`$0` the whole match, and `\n` and `\t` a line break and a tab. `Enter` in the replacement replaces one match,
`Ctrl+Alt+Enter` (`Cmd+Enter` on macOS) replaces all, and one undo brings them all back. At most about 500,000 matches are shown;
Replace All has no limit.

`Ctrl+P` opens a file by a part of its name or path: the words you type can be in any order, and of
equally good files the ones you had open come first. `Enter` opens the file, and a click shows it as a preview. The list
leaves out what `.gitignore` names, `node_modules` and `.git`, and holds at most 300,000 files. `Ctrl+Shift+P` or `F1` lists the
commands, the last used first, and `Ctrl+G` goes to a line, or to a line and a column with `12:5`. In the same box, `>`
at the start gives the commands and `:` a line. A command is also found by the whole ID it has in VS Code. On macOS `Cmd` takes the place of `Ctrl`. `Ctrl+P`, `Ctrl+Shift+P` and
`F1` also work while the keyboard is in the terminal, so the shell does not get them.

The menus at the top of the window (File, Edit, Selection, View, Go, Run, Terminal, Help) hold the same commands with their
shortcuts. `F10` opens the first one, and on Windows and Linux `Alt` with the first letter of a name opens that one; the
arrow keys, `Enter` and `Escape` do the rest. `F10` does nothing while a page or box is in front. While the keyboard is in the terminal, `Alt` and `F10` go to the shell.
Cut, Copy, Paste, Undo and the like in the menus work on the text, and Copy and Paste on the
terminal too; in the boxes to type in, use their keys. Help > Keyboard Shortcuts lists the shortcuts. `Ctrl+K` and then `Ctrl+O` opens a folder.

`Ctrl+J` hides the panel at the bottom and shows it again. ``Ctrl+Shift+` `` starts a new terminal in place of one that has
ended, and the basket in the head of the panel ends the one that runs. On Windows and Linux the right mouse button pastes into it, except while a program uses the mouse; then `Shift` helps.

The icons at the left show and hide the explorer, open a menu with what Blood can check, test and run, and open the
settings. In a window narrower than 400 points they are left out.

The edge between the side bar and the text, and the top of the panel, can be dragged; a double click gives them their first
size again, and dragging one shut closes it. The arrows in the head of the panel ("Maximize Panel") make it as high as it can be. "View:
Increase Current View Size" and "Decrease" do the same from the keyboard. Each folder keeps its sizes.

`Ctrl+,` opens the settings page. It has a search box and a control for each setting, and every change counts at once: `Up` and `Down` choose a row, and `Enter` and `Shift+Enter` change it. Fonts, lists of files and paths are typed: `Enter` opens the field and keeps what is in it, and `Escape` leaves it as it was. A list with a comment, a condition or a second value for the same name in it is only changed in the file. The
page writes your own `settings.json` and leaves comments and other settings in it alone; it says so when the open project
uses another value. "Open settings.json" shows the file itself, which works as well: saving it changes the app at once. It is
in `%APPDATA%\Bloody Code\User` on Windows, `~/Library/Application Support/Bloody Code/User` on macOS and
`~/.config/bloody-code/User` on Linux. `.vscode/settings.json` in the open folder goes over it. The names are those of
VS Code: `editor.fontSize` (also for the terminal), `editor.fontFamily`, `editor.lineHeight`, `editor.tabSize`, `editor.insertSpaces`, `editor.lineNumbers`, `editor.wordWrap` (remembered, without an effect yet),
`editor.cursorBlinking` (`"solid"` stands still, and every other value blinks), `editor.cursorStyle`,
`workbench.colorTheme` (a name with "light" in it gives Blood Light, any other Blood Dark; without one, or with `"auto"`, the colors follow Windows and are dark on other systems), `files.eol` and
`files.encoding` for new files, `files.trimTrailingWhitespace`, `files.insertFinalNewline`, `files.exclude`,
`search.exclude`, `files.associations` and `terminal.integrated.defaultProfile.*` for the next terminal, which
only your own file can set. Other names are
left alone. A bar says when a file has a mistake, and the last good version stays in use. Files that show their own
indentation keep it.

Without a file or folder on the command line, the app opens the folder it had last, with its tabs, carets, side bar and
terminal. Every folder has its own, and changing the folder closes the tabs of the one before, except those with unsaved
changes. A window opened for single files leaves this alone. It is kept in `session.json` beside the copies of unsaved text
described below, written about every two seconds, and holds the files used before as well. When it is damaged or from a newer version of the app, it is kept beside it as `session.json.bak`. With no file open a welcome screen lists the last eight folders.
`Ctrl+Tab` goes to the tab used last and, while `Ctrl` stays down, further back; `Shift` turns round.

Errors, help, definitions and the outline come from language servers: one for each language, side by side. `servers.blood` lists
them, and the [user guide](../../docs/user-guide.md#errors-and-help-in-your-language) says how to get each. The app looks for one in `node_modules` from the file
up to the open folder, then in npm's global folder and in `PATH`. Before the first one starts in a folder the app asks in the
corner, because a server can run code of the project, and keeps the answer in `folders.json` beside the session. Only `blood lsp` starts without a question.

In a Blood project (a folder with `workspace.blood` or `package.blood`) the app runs `blood lsp`, looked up in `PATH` or at
`blood.lsp.path` in your own settings, which must be a name or a full path. Errors and warnings are underlined and counted in the status bar, about three to four
seconds after a change in a project of this size. `Ctrl+Shift+M` lists them, and `Enter` or a click goes to one. Rest the
mouse on a name for help. `F12` or `Ctrl` and a click goes to where the name is defined, `Alt+Left` goes back and `Alt+Right`
forward (`Ctrl+-` and `Ctrl+Shift+-` on macOS). When Blood cannot check the project at all,
the status bar says "Not checked", and the list says why. It is tried again every ten seconds. With `blood.trace.server` set to
`messages`, "Language Server" in Output lists what goes to and from the server, and `verbose` adds the messages themselves, which
hold text of your files. It is off at first. `Ctrl+Shift+O` searches what the open file declares (functions, types, constants and tests) and goes to it; `@` at the start does
the same in the box of `Ctrl+P`. "Outline", below the file tree, lists it all the time: it follows the caret, a click goes to a line,
and its field filters by name. "View: Show Outline" moves the keyboard there, and `Escape` back. Both are as new as the last check
by the server. While something in the project has a mistake they come from the text itself, and show only what starts at the left edge.
The server gives no help inside a function that has an error, and does not
say where names of the standard library are defined. A file is sent to it when its tab is first shown. It is started again when it stops after running for a while, and
"Restart Language Server" in the list of commands does it at any time, and "Restart" in the head of Problems when something is wrong.
The output of the server says which Blood it is, and the status bar tells when the project asks for another version.

The arrows beside the line numbers fold what is indented below a line, in every language. `Ctrl+Shift+[` does it around the
caret, further out each time, and `Ctrl+Shift+]` opens it again; "Fold All" and "Unfold All" are in the list of commands. The
session remembers what is folded.

Words of the file are offered after two letters and a short pause, or at once with `Ctrl+Space` (also on macOS). `Enter`, `Tab` or
a click takes one, and `Escape` closes the list. It stays away in comments and strings, and once a whole word is typed, so that
`Enter` begins a new line there; `Ctrl+Space` works in those places too.

In Blood files `Tab` after `fn`, `struct`, `enum`, `match`, `test`, `for`, `while` or `if` writes the rest of it, when
nothing follows on the line. All but `match` and `if` have to begin the line; only `pub`, `priv` or `linear` can be in
front of the first three. `Tab` and `Shift+Tab` then go through the places to fill in, until the last one, `Escape`, or
a move of the caret to elsewhere. The same pieces are in the list of commands as "Insert Snippet".

`Ctrl+Shift+B` runs `blood check` for the project of the open file, and "Blood: Test" in the list of commands runs its
tests. Both save changed files first, and their output shows in the Output panel (`Ctrl+Shift+U`), with "Stop" beside it. Errors
and failed tests also go to the list of problems. `Enter` or a click on a blue line of the output goes to the place it
names, `Ctrl+C` copies the chosen line, and `F8` and `Shift+F8` go to the next and the previous problem. The panel keeps at
least the last 9,000 lines. `Ctrl+F5` runs the program of the open file, the `main` of its namespace, with `blood run` in a terminal of its own, so that it can ask for input. All of
this uses the same `blood` as above, and ends when the app is closed. A test that fails without naming a line is
only in the output.

A save replaces the file in one step, so a crash leaves the old or the new version, never half of one.
Line endings and the byte order mark stay as they were; when a file mixes line endings, the more
common one is used throughout. A file that another program changed is only
replaced after asking. On Windows a file keeps its hidden flag and its own access rules. If that is not possible, it
asks before it gives them up. A file that you may write but not delete can't be saved, because a save replaces it. A file that was moved here with the rules
of its old folder gets those of the new one. The owner, audit rules, extra data streams and the encryption by Windows (EFS)
of a file are not kept. A file with several names (hard links) is replaced under the name it was opened with, and the other
names keep the old text.

About once a second the app looks whether open files changed on disk. Without unsaved changes the new
version appears, and undo brings the old one back. With unsaved changes a bar asks which version to keep.
A deleted file is marked on its tab, closing it asks first, and saving makes it again. Undoing a reload
keeps the new line endings, and a file that is rewritten very often loses its undo history now and then.

Unsaved text is copied about once a second to a private folder: `%LOCALAPPDATA%\Bloody Code\Backups` on Windows,
`~/Library/Application Support/Bloody Code/Backups` on macOS and `~/.local/state/bloody-code/backups` on Linux.
After a crash the next start offers to restore it. Windows may not wait for an answer when you sign out or shut
down; the text is then offered at the next start too. The log is `Logs\bloody-code.log` beside that folder (`logs/bloody-code.log` on Linux): when the app started, how long files took to open and save, settings it does not know or that are wrong, failures and
turns of the window over 50 ms (one in 10 seconds at most, without drawing). It has names of files, but never their text or what you type. "Developer: Open Log File" shows it. The file dialogs work on Windows only. There is no search
across files yet, and a screen reader gets the text line by line, not as one document:
it says the line, letter or word the caret moves to, the chosen row of a list, what was selected or deleted, a problem at the caret, the count of a search and the messages of the app.

## Measuring

    bloody-code.exe --measure-typing [SCREENSHOT.png] | Out-Host
    bloody-code.exe --measure-budgets | Out-Host

The pipe matters in PowerShell: the app has no console of its own, so without it nothing is printed. Both
exit with 1 when something is over its [budget](../../docs/mvp.md#performance-budgets). They keep everything in a new folder under the
temporary one, which is removed at the end, and do not touch your settings or open files. Leave their windows alone.

**Typing** goes into files of 10k, 100k and 1M lines, 250 keys at 25 per second, with matches of the find bar and problems
on screen. It prints the time from when each key was due in the event queue to the GPU finishing the frame (on Linux,
to handing the frame over), and checks that every frame was drawn and no character was lost or reordered.
The time does not include the keyboard, the operating system's input handling or the display.

**Budgets** starts the app 60 times, kills it 20 times while it types and looks at what can be recovered, and then opens
folders and files, scrolls, finds, replaces, completes words and switches tabs in one window. It also prints how long the
window was busy at most without looking at new input. It writes about 70,000 small files.

## Files

- `app.blood`: the loop that feeds the terminal, serves the clipboard and draws.
- `workbench.blood`: state, messages, keys and the mouse. `document.blood`: one open file.
- `typing.blood`: what the editor adds to plain typing. `caret.blood`: the blinking of the text cursor.
- `find.blood`: the find bar. The search itself is `pkg/ide_search`.
- `pick.blood`: the box for files, commands and lines. `commands.blood` has the commands, and `index.blood` reads the
  names of all files on its own thread.
- `language.blood`: what a language server says about open files. The servers themselves are run by `pkg/ide_lsp`.
- `servers.blood`: the list of known servers, how each is found, where the user lets them run, and how several share the app. `servers_live_tests.blood` tries the installed ones on a folder that `BLOODY_CODE_SERVERS` names; without it that test does nothing.
- `suggest.blood`: the list that opens while typing, and the words of the file in it. `complete.blood`: what language servers offer for it. `about.blood`: the description beside it. `calls.blood`: how a function is called.
- `problems.blood`: the list of problems and the help box. `history.blood`: going back and forward.
- `tools.blood`: `blood check`, `blood test` and what they print. `output.blood`: the panel and the output in it.
- `notices.blood`: messages in the corner about what did not work. `diary.blood`: the app's log file.
- `disk.blood`: noticing files that other programs change.
- `files.blood`: opening, saving and closing files.
- `view.blood`: what is drawn. `terminal_input.blood`: window events as terminal input.
- `measure.blood`: `--measure-typing`. `budgets.blood` and `budgets_window.blood`: `--measure-budgets`, outside and inside the window.
