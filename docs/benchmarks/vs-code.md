# Next to VS Code

Bloody Code 0.1.1 and VS Code 1.136.2 on the same computer, started and measured by the same script, [`tools/bench-vs-code.py`](../../tools/bench-vs-code.py). Measured on 1 January 2027.

| | Bloody Code 0.1.1 | VS Code 1.136.2 |
|---|---|---|
| Start until the text of the file is drawn, median of 10 (min to max) | 200 ms (190 to 212) | 1,215 ms (1,152 to 1,247) |
| Memory with a folder and three files open, median of 5 (min to max) | 163 MB (162.8 to 163.2) | 856 MB (822 to 879) |
| The same as private bytes, which counts memory that Windows has moved out too | 233 MB | 1,322 MB |
| Processes | 1 | 10 |
| Size on disk | 7.4 MB, 6 files | 1,076 MB, 2,470 files |

1 MB is 1,000,000 bytes. A complete run before this one gave 196 and 1,190 ms, and 163 and 866 MB.

## How

- **Computer:** a Windows 11 laptop with an Intel Core Ultra 9 275HX (24 cores) and 32 GB of memory, on mains power, at a scale of 125 %, with Microsoft Defender on.
- **Files:** a folder with three plain text files of 1,000 lines each, so that no language support runs in either editor.
- **Settings:** each editor had a temporary profile of its own, without extensions added by a user. VS Code started without its welcome page, updates, telemetry and the question about trust.
- **Start:** from `CreateProcess` until a picture of the window shows at least eight lines of text. Both are looked at in the same way, about every 30 ms. One start of each came before and is not counted, and the two took turns.
- **Memory:** the private working set of all processes of the editor, 30 seconds after the start, with nothing done in between.
- **Size on disk:** the folder of the program. Microsoft lists about the same for its Linux package of this version: 1,094 MB installed. For Bloody Code that is the portable version without its `data` folder.

## What to keep in mind

- **VS Code does much more.** Extensions, Git, a debugger, language support and a chat are part of it, and were left as they are. How much they add was not measured.
- Its window was larger too, about 1,820 × 1,140 pixels against 1,393 × 947. Each editor opened at the size it chooses itself.
- A start can be up to about 40 ms shorter than measured, because of the time between two looks. That matters more for the shorter of the two.
- All starts were warm. The first one after the computer was switched on takes longer, and was not measured.
- The windows were on a desktop that nobody sees. The time until the screen shows the picture is not in the numbers, and neither is the memory of the graphics card.
- The [measurements of phase 1](../phase-1/measurements.md) give 207 MB for the app with three files. That was an older build, and how it was counted is not written down, so the two don't compare.
- This is one fast laptop and plain text. It says nothing about work in JavaScript, PHP or another language.

## Doing it again

On Windows, with Python 3.10 or newer:

```sh
python tools/bench-vs-code.py --work NEW_FOLDER --bloody BLOODY_EXE --code CODE_EXE --phase start
```

The phases are `probe` (two starts of each, with pictures to look at), `start`, `memory` and `size`. Run `start` before `memory`, because `memory` has no warm-up of its own. `--bloody` is `bloody-code.exe` of an unpacked portable version, and `--code` is `Code.exe`. VS Code adds the test folder to the recent list of its taskbar icon; the head of the script says how to put that back.
