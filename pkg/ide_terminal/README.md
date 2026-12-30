# ide_terminal

The integrated terminal, on top of the locked `ui.terminal` pane.

- `profile.blood`: which shells to try, from the configured profile, `$SHELL` and platform defaults.
- `session.blood`: `Session` owns one shell process and its screen. Call `pump` every frame and
  `input` for events. It is linear: the compiler rejects code that can drop it without `close`, which
  kills the shell and what it started. The screen stays readable after the shell exits.
- `theme.blood`: `ide_theme` tokens as terminal colors.

It is not connected to the workbench window yet. The tests start real shells; `cmd.exe` on Windows
and `/bin/sh` elsewhere.
