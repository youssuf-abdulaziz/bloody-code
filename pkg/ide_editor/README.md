# ide_editor

The code editor's view layer over `ide_text`.

- `editor.blood`: viewport and caret geometry, and `HighlightCache`, which re-lexes only what an edit
  touched. `HighlightCache.advance` limits lexing time per frame.
- `decorations.blood`: selection, find matches, bracket pairs and diagnostics as text ranges, plus
  bracket matching and tab/wide-character cell positions.
- `paint.blood`: `draw_document` paints the visible lines and decorations onto two `ui` groups, with
  no retained node per line or token.

Mouse hit-testing (`column_at_x`) still counts bytes, not cells, so it is off after tabs and
non-ASCII text. The painted text has no accessibility content yet.
