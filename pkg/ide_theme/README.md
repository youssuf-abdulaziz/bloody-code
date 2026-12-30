# ide_theme

Typed Blood Dark / Blood Light token tables from `docs/phase-0/design.md` §3.

- `Theme.dark()` / `Theme.light()` return packed sRGB (`0xRRGGBB`) tokens for surfaces, text,
  feedback, syntax, and editor decorations.
- `Theme.from_dark(bool)` selects a default; `Theme.name(t)` returns the display name.
- `theme_tests.blood` recomputes WCAG 2.1 contrast for every text and UI pair and checks the
  normative ratios recorded in the design document.

The package is pure Blood (`caps: []`) and has no UI dependency; views convert tokens with
`ui.Color.from_rgb(token, 1.0)`.
