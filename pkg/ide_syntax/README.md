# ide_syntax

Colors text line by line, for more languages than Blood's own `syntax` package knows, and for files with several
languages in them.

- `start(name)` makes a `Lexer` for a language, by its extension or the name that VS Code has for it.
- `lex_line` gives the spans of one line and remembers what goes on in the next one.
- `Lexer.is_open` and `Lexer.ending` say whether a comment or string is open, and `Lexer.next_part` what the next line of a
  file with several languages belongs to: markup, script, style or PHP.

| File | What it does |
|---|---|
| `lexer.blood` | Picks the language of each part of a file |
| `code.blood` | PHP, Go, Java, C#, Ruby, Dart, Scala, Groovy, Lua, PowerShell and Makefiles |
| `words.blood` | The words that these languages reserve |
| `style.blood` | CSS, SCSS and Less |
| `markup.blood` | HTML, XML, Vue, Svelte and Astro, with the scripts and styles in them |
| `markdown.blood` | Markdown, with the code in it |

Every other language goes to `syntax`. `html` also stands for templates of Handlebars and EJS, and Blade files count
as PHP: most of their own marks get no colors yet. The spans of a line always cover all of it, in order. The lexers are
written for this project and only look at single words and marks, so they can be wrong where a real parser is needed.
