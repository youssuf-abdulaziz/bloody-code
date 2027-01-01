# Installing

All downloads are on the [releases page](https://github.com/youssuf-abdulaziz/bloody-code/releases/latest). Each contains the app, the command `bloody-code` for terminals, and the language servers for JavaScript, TypeScript, HTML, CSS and JSON with the Node.js that runs them, which are most of its size. Installed or portable is the same program; they differ in where it keeps your settings.

| | Installed | Portable |
|---|---|---|
| Menu entry, "Open with", command in every terminal | Yes | No |
| Settings, open files, copies of unsaved text | In your profile or home folder | In the folder `data` beside the program |
| Remove it | Like any other program | Delete the folder |

## What it needs

- **Windows:** Windows 10 or 11, x64. It is tested on Windows 11.
- **Linux:** x86-64 with glibc 2.35 or newer, such as Ubuntu 22.04, Debian 12 or Fedora 36, under Wayland or X11, with a Vulkan driver (`mesa-vulkan-drivers` for Intel and AMD).
- **Both:** a processor with AVX2, which most have since about 2015.
- **For Blood projects:** [Blood](https://github.com/anomalyco/blood) 0.0.26 in your `PATH`. Everything else works without it.

There is no package for macOS yet.

## Windows

**Setup program.** Start `bloody-code-…-windows-x64-setup.exe`. It installs for you alone, in `%LOCALAPPDATA%\Programs\Bloody Code`, and needs no administrator rights. It adds an entry to the Start menu, "Open with" in the Explorer, and the command `bloody-code`, which works in terminals opened after that. It does not change which program opens your files.

The programs are not signed yet. If Windows says "Windows protected your PC", choose **More info** and then **Run anyway**, after [checking the download](#check-a-download) if you like.

- **Update:** start the newer setup program. Open windows go on with the old version until you close them.
- **Remove:** Settings > Apps > Installed apps > Bloody Code > Uninstall. Your settings stay in `%APPDATA%\Bloody Code` and copies of unsaved text in `%LOCALAPPDATA%\Bloody Code`; delete those folders to remove everything.
- **Without questions,** for scripts: `bloody-code-…-setup.exe /S`

**Portable.** Unpack `bloody-code-…-windows-x64-portable.zip` and start `bloody-code.exe`. The command for terminals is `bin\bloody-code.exe`.

## Linux

**Ubuntu, Debian and relatives:**

```sh
sudo apt install ./bloody-code_0.1.1_amd64.deb   # install or update
sudo apt remove bloody-code                     # remove
```

**Any distribution, for you alone and without root:**

```sh
tar xzf bloody-code-0.1.1-linux-x64.tar.gz
./bloody-code-0.1.1-linux-x64/install.sh     # install or update
~/.local/lib/bloody-code/uninstall.sh        # remove
```

It goes to `~/.local`; `--prefix FOLDER` chooses another place. If a terminal does not find `bloody-code` afterwards, add `~/.local/bin` to your `PATH`. Removing leaves your settings in `~/.config/bloody-code` and copies of unsaved text in `~/.local/state/bloody-code`.

**Portable:**

```sh
tar xzf bloody-code-0.1.1-linux-x64-portable.tar.gz
./bloody-code-0.1.1-linux-x64-portable/bin/bloody-code .
```

On Linux the app has no dialogs for choosing files yet: open folders and files from the terminal or with `Ctrl+P`. A tab made with `Ctrl+N` cannot be saved there, and neither can a file under another name: make new files in the file tree. Deleting files from the tree does not work there either.

## Portable: moving and updating

Everything the portable version keeps is in its folder `data`. Take the whole folder along to use it on another computer. To update, unpack the new version, delete its folder `data`, and move `data` from the old folder there. If you delete `data`, the program uses your profile or home folder, as the installed one does.

## Check a download

Each file has a `.sha256` file beside it.

```sh
sha256sum -c bloody-code_0.1.1_amd64.deb.sha256
```

```powershell
(Get-FileHash bloody-code-0.1.1-windows-x64-setup.exe).Hash
```

## When it does not start

In a terminal, `bloody-code --wait` says whether the app ended with an error. When no window opens, the usual reason is the graphics driver: bring it up to date, or on Linux install a Vulkan driver. On Linux it also prints the details, and "error while loading shared libraries" names a missing package. The log, if the app came that far, is `bloody-code.log`: in `%LOCALAPPDATA%\Bloody Code\Logs` on Windows, `~/.local/state/bloody-code/logs` on Linux, and `data/Logs` for the portable version.
