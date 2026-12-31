# Phase 1: measurements

How fast the app is, against the [budgets of the MVP](../mvp.md#performance-budgets). Two are not measured: the first start after the computer was switched on, and files over 10 MB. How to run them yourself is in the [README of the app](../../apps/ide/README.md#measuring).

**Computer:** a Windows 11 laptop with an Intel Core Ultra 9 275HX (24 cores), 31 GB of memory, on mains power, at a scale of 125 %. The app most likely drew on the Intel graphics. This laptop is much faster than the one the MVP names (4 cores, from 2022), so passing here does not prove passing there.

**What the numbers leave out:** the time from the key to the app, and from the finished picture to the screen. The windows were on a desktop that nobody sees. All starts were warm, because the file of the app had been read just before.

## Everything but typing

2026-12-31, at `f85ffb4`. All within budget. No turn of the window took longer than 26 ms (limit 50 ms).

| Budget | Measured | Limit |
|---|---|---|
| Start with nothing open, 20 times | 168 ms p90, 198 ms at most | 800 ms |
| Start with 10 tabs, 20 times | 228 ms p90, 237 ms at most | 1,500 ms |
| Typing lost when the app is killed, 20 times | 1,263 ms at most, nothing else lost (on Linux; the keys come faster and slower since the last run on Windows) | 2,000 ms |
| Folder with 10,000 files, all in one folder | 25 ms | 1,000 ms |
| Unfold a folder with 100 files | 12 ms | 50 ms |
| Quick open among 50,000 files | 10 ms p95 | 100 ms |
| Command palette | 12 ms p95 | 100 ms |
| Open 1 MB / 10 MB | 10 ms / 45 ms | 200 / 800 ms |
| Find in 1 MB: first match / after a change | 13 ms / 12 ms p95 | 100 / 50 ms |
| The same with a regular expression | 12 ms / 6 ms p95 | 100 / 50 ms |
| Word completion in 10,000 lines | 13 ms p95 | 50 ms |
| Another tab | 13 ms p95 | 50 ms |
| Memory of the app alone with three files (at `3eaed98`) | 207 MB | 250 MB |
| Memory with a terminal and the language server (at `3eaed98`) | 331 MB | 500 MB |

## Typing

From the moment a key is due until the graphics card has finished the picture that shows it, 250 keys at 25 a second. Matches of a search, errors and a pair of brackets are on screen all the time.

| File | `3eaed98` (p95, two runs) | `f85ffb4` (p95, two runs) | Limit |
|---|---|---|---|
| 10,000 lines | 6.0 / 6.1 ms | 5.2 / 5.3 ms | 16 ms |
| 100,000 lines | 12.1 / 11.1 ms | 4.7 / 5.4 ms | 33 ms |
| 1,000,000 lines | **33.2 / 34.0 ms** | 5.7 / 5.7 ms | 33 ms |

The largest file missed its limit by a little at first. Three things were in the way, and all are changed since:

- **Find started over after every key.** Now the matches follow the edit, and only the lines that changed are searched.
- **The copy for crash recovery** was made between a key and its picture. Copying a million lines takes about 25 ms. Now it waits until the picture is there, for 0.2 seconds at most.
- **The measurement itself** began while the file was still being colored down to where it types. Now it waits for that.
