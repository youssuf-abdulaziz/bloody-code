<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo-dark.svg">
    <img src="assets/logo-light.svg" width="420" alt="Bloody Code, Blood Lang IDE">
  </picture>
</p>

# Bloody Code

A small, fast, native code editor that works the way you know from VS Code, written in [Blood](https://github.com/anomalyco/blood).

![Bloody Code with a Blood project, its file tree and the terminal](docs/images/editor.png)

- **Familiar.** The shortcuts, command names, settings and `.vscode/settings.json` of VS Code.
- **Native.** No browser inside. One program of a few megabytes that opens in under a second.
- **Made for Blood.** Errors while you type, help, go to definition, outline, check, test and run. Any other text file can be edited too.
- **Careful with your work.** Files are saved in one step, and unsaved text comes back after a crash.

Bloody Code is young: this is version 0.1. There are no extensions, no search across files, no debugger and no Git view yet. The [roadmap](docs/roadmap.md) says what comes next.

## Download

Get it from the [website](https://youssuf-abdulaziz.github.io/bloody-code/) or the [latest release](https://github.com/youssuf-abdulaziz/bloody-code/releases/latest). Every download contains the app and the `bloody-code` command for terminals.

| System | Install it | Portable, without installing |
|---|---|---|
| Windows 10 and 11, x64 | `bloody-code-…-windows-x64-setup.exe` | `bloody-code-…-windows-x64-portable.zip` |
| Ubuntu 22.04, Debian 12 and newer, x64 | `bloody-code_…_amd64.deb` | `bloody-code-…-linux-x64-portable.tar.gz` |
| Other Linux from 2022 on, x64 | `bloody-code-…-linux-x64.tar.gz` | the same |

The Windows programs are not signed yet, so Windows may warn before it starts them. [Installing](docs/install.md) has each step, what the app needs, how to check a download, and how to update and remove it. There is no package for macOS yet.

## Use

```sh
bloody-code .                        # open this folder
bloody-code --goto src/main.blood:12 # open a file at a line
git config --global core.editor "bloody-code --wait"
```

The [user guide](docs/user-guide.md) covers the editor, its shortcuts and its settings.

## Help and take part

Something is wrong or missing? [Open an issue](https://github.com/youssuf-abdulaziz/bloody-code/issues). [CONTRIBUTING.md](CONTRIBUTING.md) tells how to build, test and package the app. [CHANGELOG.md](CHANGELOG.md) lists what changed.

The plans, the architecture and the state of the work are in [docs](docs/README.md).

## License

Bloody Code is free software under the [MIT License](LICENSE). What others wrote and Bloody Code contains is in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

Bloody Code is an independent project. It is not made or endorsed by Microsoft, and contains no code of VS Code.
