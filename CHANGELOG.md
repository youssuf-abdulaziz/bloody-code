# Changelog

## Not released yet

- **Languages:** errors, help and completion for JavaScript, TypeScript, React, HTML, CSS and JSON work without installing anything and without a question, also in a single file. Their language servers and Node.js come with the app. `package.json` and `tsconfig.json` have help for what goes into them.
- **Languages:** while you write a call, a box shows how the function is called and which parameter is next (`Ctrl+Shift+Space` brings it back). Another box describes the chosen entry of the list that opens while you type.
- **Languages:** the list that opens while you type has what the language server offers, such as the members after a dot, with imports and with places to fill in. It also opens after the first letter now. The words of the file show when the server has nothing.
- **Languages:** errors while you type, help, go to definition and the outline also for Vue, PHP, Python, Svelte, Go, Rust, C and C++, from the same language servers that other editors use. The app finds them in the project or on the computer, runs them side by side, and says how to get one that is missing. It asks once for each folder before it starts one of these, because they can run code of the project. After a yes, the project's own server for JavaScript, TypeScript, CSS and HTML takes the place of the app's.
- **Languages:** colors for PHP, Vue, Svelte, Astro, HTML, XML, CSS, SCSS, Less, Markdown, Go, Java, C#, Ruby, Dart, Scala, Groovy, Lua and PowerShell, beside JavaScript, TypeScript, React, Python, Rust, C, C++ and others that had them. Scripts, styles and PHP inside of a page have their own colors, and so has code in Markdown.
- **Languages:** in a page, a Vue or a PHP file, `Ctrl+/` writes the comment that fits the line, and quotes close in scripts, styles, PHP and attributes.
- **Languages:** files such as `Dockerfile`, `Makefile`, `.env.local`, `Gemfile` and `tsconfig.json` are known by their name.

## 0.1.1 (2027-01-01)

- **Safety:** on Windows a saved file keeps its own access rules and its hidden flag. When that is not possible, the app asks before it saves.
- **Editor:** the text cursor blinks. It stands still while you type or move it, and turns pale when the keyboard is somewhere else. `editor.cursorBlinking` and `editor.cursorStyle` change that.
- **Editor:** the mouse pointer is an I-beam over text, input fields and the terminal.
- **Editor:** on Windows, text dragged from another program can be dropped into a file.
- **Safety:** a program or a language server with endless output no longer fills the memory.
- **Accessibility:** the app follows the Windows setting that turns off animations.
- **Look:** a new logo for the app icon, the welcome screen, the setup program and the README. Windows shows the name of the app in the taskbar's menu and the Task Manager, and its version in the properties of the file. On Linux the window has the icon under Wayland also when the app opens with a file, and under X11 also in the portable version.

## 0.1.0 (2026-12-31)

The first release, for Windows and Linux on x64.

- **Editor:** tabs, syntax colors for Blood, automatic indentation and closing pairs, comments, folding, word completion, snippets, find and replace with regular expressions, undo by word, dragging text, files of up to a million lines.
- **Workbench:** file tree with new, rename and delete, quick open, list of commands, menus, integrated terminal, settings page, light and dark colors, session and window size remembered for each folder.
- **Blood:** errors while you type, help, go to definition, outline and symbols, check, test and run with a list of problems.
- **Safety:** files are saved in one step, changes by other programs are noticed, and unsaved text comes back after a crash.
- **Command:** `bloody-code` opens folders and files from a terminal, with `--goto` and `--wait`.
- **Packages:** setup program and portable zip for Windows; `.deb`, installer and portable archive for Linux.

Known limits:

- No extensions, search across files, debugger, Git view or changeable shortcuts yet.
- The Windows programs are not signed, so Windows may warn about them.
- On Linux there are no dialogs for choosing files, so a tab made with `Ctrl+N` cannot be saved: make new files in the file tree. There is also no deleting from the tree and no screen reader support yet, and no input methods under Wayland.
- No package for macOS.
