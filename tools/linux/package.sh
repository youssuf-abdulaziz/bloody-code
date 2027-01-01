#!/bin/bash
# Builds Bloody Code for Linux x86-64 and makes three files in dist/, each with its SHA-256:
#   bloody-code-<version>-linux-x64-portable.tar.gz   unpack and run; keeps everything in its own folder
#   bloody-code-<version>-linux-x64.tar.gz            with install.sh, for one user, on any distribution
#   bloody-code_<version>_amd64.deb                   for Debian, Ubuntu and what is made from them
#
#   tools/linux/package.sh [FOLDER FOR THE RESULTS]
#
# Needs Blood, Node.js 20 or newer with npm, clang 19 with lld, curl, unzip, rsvg-convert, dpkg-deb and Docker. The program is linked against the
# libraries of Ubuntu 22.04 (see sysroot.sh), so it runs on systems from 2022 on and not only on those as new as
# this one. For that it is built with other headers in /usr/include, which only this script sees.
set -euo pipefail
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
out=$(realpath -m "${1:-$root/dist}")
cache=${BLOODY_CODE_BUILD:-$HOME/.cache/bloody-code-build}
version=$(sed -n 's/^const APP_VERSION: str = "\([0-9.]*\)"$/\1/p' "$root/apps/ide/diary.blood")
[ -n "$version" ] || { echo 'APP_VERSION was not found in apps/ide/diary.blood.' >&2; exit 1; }
mkdir -p "$out" "$cache"
work=$(mktemp -d)
trap 'rm -rf "${work:?}"' EXIT

wgpu=$cache/wgpu-29.0.0.0
if [ ! -d "$wgpu" ]; then
    curl -fsSL -o "$work/wgpu.zip" https://github.com/gfx-rs/wgpu-native/releases/download/v29.0.0.0/wgpu-linux-x86_64-release.zip
    echo "cf614af80f23c6364a13f6569e7ae4ca7367ebf6062e3d3d6e80e205264636b4  $work/wgpu.zip" | sha256sum -c - >/dev/null
    unzip -q "$work/wgpu.zip" -d "$work/wgpu"
    mv "$work/wgpu" "$wgpu"
fi
sysroot=$cache/ubuntu-22.04
if [ ! -d "$sysroot" ]; then "$root/tools/linux/sysroot.sh" "$work/sysroot"; mv "$work/sysroot" "$sysroot"; fi

# Compiling uses the headers in /usr/include, linking the older libraries.
mkdir "$work/cc"
cat > "$work/cc/clang" <<END
#!/bin/sh
if [ "\$1" = -v ]; then exec clang-19 "\$@"; fi
for a in "\$@"; do case \$a in -c|-E|-S|-fsyntax-only|-M|-MM|--version|-dump*|-print*|--print*) exec clang-19 "\$@";; esac; done
exec clang-19 --sysroot='$sysroot' -L'$wgpu/lib' '-Wl,-rpath,\$ORIGIN/lib' "\$@" -Wl,-z,nopack-relative-relocs
END
chmod +x "$work/cc/clang"

app=$work/app
mkdir -p "$app/bin" "$app/lib" "$app/share"
build() {
    # shellcheck disable=SC2016
    (cd "$root" && BLOOD_CC=$work/cc/clang unshare --map-root-user --mount sh -ec '
        mount --bind "$1/usr/include" /usr/include
        mount --bind "$2/include" /usr/local/include
        exec blood build --release "$3" -o "$4"' sh "$sysroot" "$wgpu" "$1" "$2")
}
build apps/ide "$app/bloody-code"
build apps/cli "$app/bin/bloody-code"
cp "$wgpu/lib/libwgpu_native.so" "$app/lib/"
chmod 755 "$app/bloody-code" "$app/bin/bloody-code"
chmod 644 "$app/lib/libwgpu_native.so"
if objdump -p "$app/bloody-code" "$app/bin/bloody-code" | grep GLIBC_ABI; then echo 'The program needs a newer system.' >&2; exit 1; fi
newest=$(objdump -T "$app/bloody-code" "$app/bin/bloody-code" "$app/lib/libwgpu_native.so" | grep -o 'GLIBC_[0-9.]*' | sort -Vu | tail -1)
[ "$(printf '%s\nGLIBC_2.35\n' "$newest" | sort -V | tail -1)" = GLIBC_2.35 ] || { echo "The program needs $newest." >&2; exit 1; }
readelf -d "$app/bloody-code" | grep -q 'libwgpu_native.so' || { echo 'The program was built without its window.' >&2; exit 1; }
cp "$root/LICENSE" "$root/THIRD-PARTY-NOTICES.md" "$app/"
node "$root/tools/servers/build.mjs" "$app/servers" linux
echo "$version" > "$app/version.txt"
cp "$root/assets/bloody-code.svg" "$root/tools/linux/bloody-code.desktop" "$app/share/"
# The drops of the logo are lost in a very small icon, which has a simpler drawing.
for size in 16 24 32; do rsvg-convert -w $size -h $size "$root/assets/bloody-code-small.svg" -o "$app/share/bloody-code-$size.png"; done
for size in 48 64 128 256; do rsvg-convert -w $size -h $size "$root/assets/bloody-code.svg" -o "$app/share/bloody-code-$size.png"; done

name=bloody-code-$version-linux-x64
pack() { tar -C "$work" --owner=0 --group=0 --numeric-owner --sort=name -czf "$out/$1.tar.gz" "$1"; }

cp -r "$app" "$work/$name-portable"
mkdir "$work/$name-portable/data"
cp "$root/tools/linux/README-portable.txt" "$work/$name-portable/README.txt"
echo 'Settings, open files and copies of unsaved text are kept here. Without this folder they go to your home folder.' > "$work/$name-portable/data/README.txt"
pack "$name-portable"

cp -r "$app" "$work/$name"
cp "$root/tools/linux/README-install.txt" "$work/$name/README.txt"
cp "$root/tools/linux/install.sh" "$root/tools/linux/uninstall.sh" "$work/$name/"
chmod 755 "$work/$name/install.sh" "$work/$name/uninstall.sh"
pack "$name"

deb=$work/deb
install -d "$deb/DEBIAN" "$deb/usr/bin" "$deb/usr/lib/bloody-code" "$deb/usr/share/applications" "$deb/usr/share/doc/bloody-code" "$deb/usr/share/icons/hicolor/scalable/apps"
cp -r "$app/bloody-code" "$app/bin" "$app/lib" "$app/servers" "$app/version.txt" "$deb/usr/lib/bloody-code/"
ln -s ../lib/bloody-code/bin/bloody-code "$deb/usr/bin/bloody-code"
sed 's|@PROGRAM@|/usr/lib/bloody-code/bloody-code|' "$app/share/bloody-code.desktop" > "$deb/usr/share/applications/bloody-code.desktop"
cp "$app/share/bloody-code.svg" "$deb/usr/share/icons/hicolor/scalable/apps/"
for size in 16 24 32 48 64 128 256; do install -D -m 644 "$app/share/bloody-code-$size.png" "$deb/usr/share/icons/hicolor/${size}x$size/apps/bloody-code.png"; done
cp "$root/THIRD-PARTY-NOTICES.md" "$deb/usr/share/doc/bloody-code/"
cp "$root/LICENSE" "$deb/usr/share/doc/bloody-code/copyright"
cat > "$deb/DEBIAN/control" <<END
Package: bloody-code
Version: $version
Architecture: amd64
Section: editors
Priority: optional
Maintainer: Bloody Code <noreply@github.com>
Homepage: https://github.com/youssuf-abdulaziz/bloody-code
Installed-Size: $(du -sk "$deb/usr" | cut -f1)
Depends: libc6 (>= 2.35), libgcc-s1, libstdc++6, libatomic1, libwayland-client0 (>= 1.20), libxkbcommon0, libxcb1, libxcb-randr0, libfreetype6, libharfbuzz0b, libfontconfig1, libvulkan1
Recommends: mesa-vulkan-drivers | vulkan-icd, fonts-dejavu-core
Description: Fast code editor written in Blood
 A small native editor for the Blood language and for text files, with the
 shortcuts, settings and colors that users of VS Code know.
END
chmod -R u=rwX,go=rX "$deb"
dpkg-deb --root-owner-group --build "$deb" "$out/bloody-code_${version}_amd64.deb" >/dev/null

cd "$out"
for file in "$name-portable.tar.gz" "$name.tar.gz" "bloody-code_${version}_amd64.deb"; do
    sha256sum "$file" > "$file.sha256"
    cat "$file.sha256"
done
