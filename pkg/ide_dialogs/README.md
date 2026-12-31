# ide_dialogs

The system's dialogs for opening and saving files and for choosing a folder, its trash, and showing a file in its file
manager. It also tells how fast the text cursor should blink, which files and what text were dropped on the window, and copies the access rules and the hidden flag of a file. Windows only so far; elsewhere they answer `Unsupported`.
On Linux it gives the window its icon under X11 (`linux_icon.c`, with the pixels that `tools/logo.sh` makes).

`ui.desktop` from the Blood repository has the same dialogs, also for macOS, but Blood 0.0.26 refuses to
compile its C source on Windows ("inline assembly keyword `__asm__` is not allowed on MSVC x86
targets"). Switch to it once that is fixed.
