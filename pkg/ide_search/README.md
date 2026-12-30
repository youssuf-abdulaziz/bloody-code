# ide_search

Finds and replaces text in an `ide_text.TextBuffer`: plain text or a regular expression, with or without matching
capitals and whole words. It uses the backtracking engine of Blood's `regex` package, so lookbehind and backreferences work.

- `Search` goes through a document in short steps, so a window can draw in between.
- `find_all` and `replace_all` do everything at once. `replacement` gives the text for one match.
- Lines are searched one by one, so `^`, `$` and `\s` stay within a line. Only a pattern that names a line break (`\n`)
  is matched against the whole text, and then a single step can take as long as one match needs.
- A pattern that takes too long on some text stops with an error instead of hanging.
