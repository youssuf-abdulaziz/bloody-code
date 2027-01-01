# User guide

## From the terminal

```
bloody-code [options] [folder] [file...]
```

| Option | |
|---|---|
| `-g`, `--goto FILE:LINE[:COLUMN]` | Opens a file at a line, and at a column |
| `-w`, `--wait` | Comes back only when the window is closed, for `git commit` and the like |
| `-n`, `--new-window` | Accepted as in VS Code. Every start opens a new window |
| `-v`, `--version` and `-h`, `--help` | Print the version, or this list |

Without a folder or file it opens the folder you had last. Files have to exist; to make a new one, use the file tree in the app, or `Ctrl+N` on Windows. The exit status is 0 when the app started, 1 when a file is missing or no window could be opened, and 2 for an option it does not know. Without `--wait` the command looks for less than half a second, so a later failure is not in the status.

To write Git's commit messages with it:

```sh
git config --global core.editor "bloody-code --wait"
```

## Shortcuts

Help > Keyboard Shortcuts shows them in the app. They cannot be changed yet.

| | |
|---|---|
| `Ctrl+P` | Open a file by a part of its name |
| `Ctrl+Shift+P`, `F1` | All commands |
| `Ctrl+G`, `Ctrl+Shift+O` | Go to a line, to a symbol |
| `Ctrl+Tab` | The tab used before |
| `Ctrl+B`, `Ctrl+J` | Show or hide the side bar, the panel |
| `` Ctrl+` ``, `` Ctrl+Shift+` `` | Terminal, new terminal |
| `Ctrl+Shift+E`, `F6` | File tree, next part of the window |
| `Ctrl+N`, `Ctrl+O`, `Ctrl+K Ctrl+O` | New file, open a file, open a folder (the last two only on Windows) |
| `Ctrl+S`, `Ctrl+Shift+S`, `Ctrl+W` | Save, save as (only on Windows), close |
| `Ctrl+F`, `Ctrl+H`, `F3` | Find, replace, next match |
| `Ctrl+/`, `Ctrl+Space` | Comment lines, offer what fits here |
| `Ctrl+Shift+Space` | How the function is called whose call the caret is in |
| `Ctrl+Shift+[`, `Ctrl+Shift+]` | Fold, unfold |
| `F12`, `Alt+Left`, `Alt+Right` | Go to definition, back, forward |
| `F8`, `Ctrl+Shift+M` | Next problem, all problems |
| `Ctrl+Shift+B`, `Ctrl+F5` | Check the Blood project, run the open file |
| `Ctrl+,` | Settings |

## Errors and help in your language

Errors, help on a name, `F12`, the outline and the list of what fits while you type come from language servers, which are programs of their own. Those for **JavaScript, TypeScript, React, HTML, CSS, SCSS, Less and JSON come with the app**, so they work at once, also for a single file. `package.json`, `tsconfig.json` and `jsconfig.json` have help for what goes into them, and other JSON files when they name a schema of the project in `$schema`. Schemas on the internet are not fetched yet.

For the other languages the app uses the server in your project, or the one on your computer. The same goes for your own version of those that come along, once you allow it:

| Language | To get it |
|---|---|
| JavaScript, TypeScript, React | `npm install -g typescript` (version 7 or later), or `typescript-language-server` beside an older TypeScript |
| Vue | `npm install -g @vue/language-server typescript-language-server`, and TypeScript 5.3 to 6 in the project. Version 3 of Vue's server is needed |
| PHP | `npm install -g intelephense` (free to use, with paid extras and a license of its own) |
| Python | `npm install -g pyright` |
| CSS, SCSS, Less, HTML, JSON | `npm install -g vscode-langservers-extracted` |
| Svelte | `npm install -g svelte-language-server` |
| Go | `go install golang.org/x/tools/gopls@latest` |
| Rust | `rustup component add rust-analyzer` |
| C, C++, Objective-C | clangd, a part of LLVM |

Those from npm need [Node.js](https://nodejs.org), except TypeScript 7. Open the folder of your project, not only a file. The first time, the app asks whether servers may run in that folder, because some run code from it. Say yes only to projects you trust. The servers that come with the app run no code of a project, so they start without a question. Version 7 of TypeScript checks your project, and it no longer knows some older options, such as `baseUrl`. To use the older TypeScript of your project instead, install `typescript-language-server` with npm and run "Allow Language Servers in This Folder". For JavaScript, TypeScript's server may ask npm, if you have it, for descriptions of the packages that you use, as it does in VS Code. The answer counts for the folders in it too. In the list of commands, "Allow Language Servers in This Folder" and "Turn Off Language Servers in This Folder" change it later, and "Restart Language Server" looks again for a server that you installed in the meantime. Packages of a Python environment are only found when `pyrightconfig.json` names it.

The list shows after the first letter of a name, and after signs such as `.`. `Enter` or `Tab` takes the chosen entry, and `Escape` closes the list. A name from another file brings its import along, when the server knows it. If an entry has places to fill in, `Tab` goes to the next one. A box beside the list describes the chosen entry. Without a server, or when it has nothing to offer, the list has the words of the file.

After an opening bracket or a comma, a box shows how the function is called, with the parameter at the caret marked. `Escape` closes it, and `Ctrl+Shift+Space` brings it back.

## Blood projects

In a folder with `workspace.blood` or `package.blood` the app runs `blood lsp`, which it looks up in `PATH` or at `blood.lsp.path` in your settings. Errors and warnings are underlined and counted in the status bar, a few seconds after a change. Rest the mouse on a name for help. "Blood: Test" in the list of commands runs the tests.

## Settings

`Ctrl+,` opens a page with every setting, and "Open settings.json" there shows the file itself. The names are those of VS Code, such as `editor.fontSize`, `editor.tabSize`, `workbench.colorTheme` and `files.exclude`. `.vscode/settings.json` in the open folder goes over your own settings.

| | Your settings |
|---|---|
| Windows | `%APPDATA%\Bloody Code\User\settings.json` |
| Linux | `~/.config/bloody-code/User/settings.json` |
| Portable version | `data/settings.json` beside the program |

## Your text after a crash

Unsaved text is copied about once a second. After a crash, the next start offers to bring it back.

## Privacy

Bloody Code sends nothing anywhere: it has no telemetry and no updates by itself. Its log stays on your computer and holds names of files, but never their text or what you type.

## Every detail

[apps/ide/README.md](../apps/ide/README.md) describes each part of the app and its limits.
