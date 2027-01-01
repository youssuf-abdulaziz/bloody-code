# Making a release

1. **Version.** Change it in `apps/ide/diary.blood` (`APP_VERSION`), `apps/cli/args.blood` (`VERSION`), `apps/ide/package.blood` and `apps/cli/package.blood`. In `CHANGELOG.md`, give the version its date.
2. **Test.** `blood check`, `blood test` and `blood lint` on Windows and Linux, and the [acceptance script](mvp.md) for a larger release.
3. **Tag.** `git tag v0.1.0 && git push origin v0.1.0` on `main`. The workflow [release.yml](../.github/workflows/release.yml) builds both systems with the scripts below and puts the files into a draft release, with the text from `CHANGELOG.md`.
4. **Try the files** of the draft on both systems: the setup program, the portable versions, the `.deb` and the installer.
5. **Publish** the draft.
6. **Website.** Its links follow the newest release by themselves. Bring the version, names and sizes written in `website/public/index.html` up to date too, for visitors without JavaScript, and look at its numbers and its list of what is missing.

Without GitHub's machines, run `tools\windows\package.ps1` on Windows and `tools/linux/package.sh` on Linux, and add what they put in `dist` to the release by hand.

| Script | Makes |
|---|---|
| [tools/windows/package.ps1](../tools/windows/package.ps1) | Portable zip and setup program |
| [tools/logo.sh](../tools/logo.sh) | Icon and pictures of the setup program, from the drawings in `assets`. They are in the repository, so this is only for a change to a drawing |
| [tools/servers/build.mjs](../tools/servers/build.mjs) | The folder `servers`, which both packages have: Node.js, TypeScript and the servers for CSS, HTML and JSON. Versions and hashes are in it and in `package-lock.json` beside it. Look for newer ones before each release, above all of Node.js |
| [tools/linux/package.sh](../tools/linux/package.sh) | Portable archive, archive with an installer, `.deb` |

`THIRD-PARTY-NOTICES.md` belongs to Blood 0.0.26 and wgpu-native 29.0.0.0. Bring it up to date when one of them changes.
