# Contributing

Bug reports, ideas and pull requests are welcome. For something large, please open an issue first.

## Build, test, run and package on Windows

1. **Get the tools.** Git, the Visual Studio Build Tools with the C++ desktop workload and a Windows SDK, LLVM (`clang.exe` and `lld-link.exe` on the `PATH`, for example with `winget install LLVM.LLVM`), and Blood `0.0.26`, the version that `workspace.blood` asks for:

   ```powershell
   Invoke-WebRequest -Uri 'https://blood-lang.org/install.ps1' -OutFile install-blood.ps1
   powershell -ExecutionPolicy Bypass -File install-blood.ps1 -Version 0.0.26
   ```

   Open a new terminal, and `blood --version` says `0.0.26`.
2. **Get the code and test it.** The first run also fetches Blood's own packages, and takes some minutes.

   ```powershell
   git clone https://github.com/youssuf-abdulaziz/bloody-code
   cd bloody-code
   blood check
   blood test
   blood lint
   ```

   One test by its name: `blood test apps/ide -k "part of the name"`. Tests that compare pictures of the window keep them in `fixtures/pictures`; when a change of the looks is meant, set `BLESS_PICTURES=1` for one run and look at what `git diff` says.
3. **Run it.**

   ```powershell
   blood build --release apps/ide -o dist\bloody-code.exe
   dist\bloody-code.exe fixtures\mvp-workspace
   ```

   What it can do, its settings and how to measure its speed are in [apps/ide/README.md](apps/ide/README.md).
4. **Package it.** This makes the portable zip and the setup program in `dist`, each with its SHA-256. The setup program needs [NSIS 3](https://nsis.sourceforge.io) (`winget install NSIS.NSIS`); `-NoSetup` leaves it out.

   ```powershell
   powershell -ExecutionPolicy Bypass -File tools\windows\package.ps1
   ```

## Build, test, run and package on Linux

1. **Get the tools.** Git, Clang 19 with `lld`, the development packages of the window libraries, a Vulkan driver, and [wgpu-native 29](https://github.com/gfx-rs/wgpu-native/releases/tag/v29.0.0.0) with its headers in `/usr/local/include` and its library in `/usr/local/lib`. On Ubuntu 24.04:

   ```sh
   sudo apt install git clang-19 lld-19 libwayland-dev libxcb1-dev libxcb-randr0-dev libxkbcommon-dev libfreetype-dev libharfbuzz-dev libfontconfig-dev mesa-vulkan-drivers
   curl -fsSL https://blood-lang.org/install.sh -o install-blood.sh
   sh install-blood.sh --version 0.0.26
   ```

2. **Test and run it.** `blood check`, `blood test` and `blood lint` as above, and then

   ```sh
   BLOOD_CC=clang-19 blood build --release apps/ide -o dist/bloody-code
   dist/bloody-code fixtures/mvp-workspace
   ```

3. **Package it.** `tools/linux/package.sh` makes the portable archive, the archive with an installer and the `.deb` in `dist`. It also needs Docker, `rsvg-convert`, `dpkg-deb`, `curl` and `unzip`, and links against the libraries of Ubuntu 22.04, so that the result runs on older systems than yours.

## Pull requests

1. **Talk first about large things.** Open an issue before a new feature or a change of the architecture. Small fixes can go straight to a pull request.
2. **Work in a fork.** Name the branch after the change, such as `feat/tab-colors` or `fix/save-on-close`, and start each commit message in the style of [Conventional Commits](https://www.conventionalcommits.org): `feat:`, `fix:`, `docs:`, `chore:`.
3. **One change per pull request.** Keep it small, add tests for what it changes, and leave out unrelated clean-ups. [AGENTS.md](AGENTS.md) has the rules for the code, and [docs/phase-1](docs/phase-1/README.md) changes together with it.
4. **Say how you tested it.** Run `blood check`, `blood test` and `blood lint`, and write in the pull request on which systems you did. GitHub runs the check and the tests on Windows, only a part of them on Linux and macOS, and never `blood lint`.
5. **You answer for what you send.** Code written with an AI tool is welcome if you have read it, understand it and tested it. Say in the pull request that you used one.
6. **Only send what may be shared.** Your change becomes part of Bloody Code under its [MIT License](LICENSE). Name the source and the license of anything you did not write yourself.

## Who decides and who merges

- [@youssuf-abdulaziz](https://github.com/youssuf-abdulaziz) maintains Bloody Code and decides what goes in. The maintainer, or a tool working on the maintainer's behalf, merges pull requests. Nobody else merges without the maintainer's approval.
- `main` changes only through pull requests. A pull request from anyone else needs the maintainer's approval, and a new push after the approval needs a new one. [.github/rulesets/protect-main.json](.github/rulesets/protect-main.json) holds these rules in the form that GitHub imports.
- Changes to the workflows, the packaging scripts and the rules in `.github` get a closer look, because they run on other people's machines or decide who can change the code.
- A pull request can be declined even when the code is good, for example when it does not fit the [roadmap](docs/roadmap.md). You will get a reason.
- Write access is by invitation from the maintainer only. Please don't ask for it in a first contribution.

Found a security problem? Don't open an issue. [SECURITY.md](SECURITY.md) says how to report it in private.

How a release is made is in [docs/releasing.md](docs/releasing.md).
