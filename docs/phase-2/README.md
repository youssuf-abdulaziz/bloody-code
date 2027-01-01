# Phase 2: languages and daily use

**Status:** started 2027-01-01 with its first part, the languages.

Bloody Code is for every language that VS Code supports, such as JavaScript, TypeScript, React, Vue and PHP. Blood is one of them. That decision came after Phase 1, which was planned for Blood first.

Phase 1 is [not closed yet](../phase-1/README.md#what-is-left): what is left there needs people and another computer, not code. So this phase starts beside it, as an exception to the rule that one phase follows the other. The [check of Phase 1](../phase-1/conformance.md) still has to pass before Phase 2 can end.

## Where it stands

What `main` does in a file of each language; version 0.1.1 has colors only for the JavaScript row, for Python, Rust, C, C++ and the row with Kotlin, and for Blood. Opening, editing, finding, folding by indentation, completing words from the file and the terminal work in every language. So do comments and brackets; in a page, a Vue or a PHP file, `Ctrl+/` writes the comment of the part that the line belongs to. In languages without colors the app also counts brackets inside of strings.

| Language | Colors | Errors, help, definitions, outline | Completion that knows the code |
|---|---|---|---|
| JavaScript, TypeScript, React (`.jsx`, `.tsx`) | Yes | Yes | Yes |
| Vue, Svelte | Yes | Yes | Yes |
| PHP | Yes, in Blade only the HTML and the PHP in tags or between `@php` and `@endphp` | Yes | Yes |
| HTML, CSS, SCSS, Less | Yes | Errors and the outline; help where the server has some | Yes |
| XML, Markdown | Yes | No | No |
| Python, Rust, C, C++, Go | Yes | Yes | Yes |
| Kotlin, Swift, SQL, shell, JSON, YAML, TOML | Yes | No | No |
| Java, C#, Ruby, Dart, Scala, Groovy, Lua, PowerShell | Yes | No | No |
| Blood | Yes | Yes | No, its server can't yet |

## The plan

In this order, because each step is useful by itself and the next one builds on it.

1. **Colors** for PHP, Vue, HTML, CSS and Markdown, then Go, Java, C#, Ruby and others. Right names in the status bar, and right comments in files with several languages. *Done; the lexers are in [`pkg/ide_syntax`](../../pkg/ide_syntax/README.md). They look at single words and marks, not at the grammar, so step 7 will still be better in rare places.*
2. **Language servers for any language.** The app runs one for each language of a project, side by side, from a list of known servers in `apps/ide/servers.blood`. Errors, help, definitions and the outline come with it. *Done for JavaScript, TypeScript, React, PHP, Python, CSS, HTML, Svelte, Vue, Go, Rust, C and C++; each was tried on Linux with its real server. For Vue two servers work together. Still to do: settings to change or add a server; telling servers about files that change outside of the editor; Python environments; a try of each on Windows. Rust's server can report no errors at first in a large project, until it has read all of it.*
3. **Completion from the server,** with imports. *Done for the languages of step 2. So are help for the parameters of a call and the description of the chosen entry. Still to do: choosing between several ways to call a function.*
4. **What VS Code knows by itself, without installing anything:** JavaScript, TypeScript, React, HTML, CSS and JSON. Their servers come with the app or are fetched by it when somebody agrees; which of the two needs a look at their licenses and size, and at how they run without Node.js. JSON has only colors so far.
5. **Rename, references, formatting and quick fixes.**
6. **Running things:** the scripts of `package.json` and `composer.json`, and other tasks, next to the commands for Blood.
7. **VS Code's own grammars** (TextMate), which cover many more languages; the rest come with extensions in Phase 4. Each grammar that the app brings along needs a look at its license first. The roadmap had the engine for them in Phase 4.

The rest of the phase, such as several cursors, split editors and search across files, is in the [roadmap](../roadmap.md#phase-2--languages-and-daily-driver-editor).

The app does not bring language servers along. It looks for them in the project and on the computer, and says how to get one that is missing. A server can run code of the project, so the app asks once for each folder before it starts one; `blood lsp` only reads, and starts without a question. For the languages that VS Code knows by itself this changes with step 4. VS Code gets errors, help and completion for nearly all other languages from extensions, and so will this app: more colors and snippets in Phase 4, and what runs code, such as help and completion, in Phases 5 and 6. Until then it talks to the same language servers directly.
