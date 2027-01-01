#!/bin/sh
# Installs Bloody Code for the current user, without root: the program in ~/.local/lib/bloody-code, the command
# bloody-code in ~/.local/bin, and an entry in the menu. Running it again brings a newer version.
#
#   ./install.sh [--prefix FOLDER]
set -eu
unset CDPATH
prefix=$HOME/.local
if [ $# -eq 2 ] && [ "$1" = --prefix ]; then prefix=$2; elif [ $# -ne 0 ]; then echo "usage: $0 [--prefix FOLDER]" >&2; exit 2; fi
mkdir -p "$prefix"
prefix=$(cd "$prefix" && pwd)
from=$(cd "$(dirname "$0")" && pwd)
to=$prefix/lib/bloody-code
[ -x "$from/bloody-code" ] || { echo "bloody-code is missing. Unpack the whole archive first." >&2; exit 1; }
[ "$from" != "$to" ] || { echo "This is the place to install to. Unpack the archive somewhere else first. Nothing was changed." >&2; exit 1; }
if [ -e "$prefix/bin/bloody-code" ] && [ ! -L "$prefix/bin/bloody-code" ]; then
    echo "$prefix/bin/bloody-code is there already and is not from this installer. Nothing was changed." >&2; exit 1
fi
if [ -e "$to" ] && [ ! -e "$to/version.txt" ]; then
    echo "$to is there already and is not from this installer. Nothing was changed." >&2; exit 1
fi
if [ -e "$to/data" ]; then
    echo "$to is a portable copy: its folder data holds settings and maybe unsaved text. Move it elsewhere first. Nothing was changed." >&2; exit 1
fi

# The new one is whole before it takes the place of the old one, whose open windows go on.
mkdir -p "$prefix/lib" "$prefix/bin" "$prefix/share/applications"
new=$(mktemp -d "$prefix/lib/bloody-code.XXXXXX")
# Whatever stops this, the old one goes back when no new one is in its place.
clean() { if [ -e "$new/old" ] && [ ! -e "$to" ]; then mv "$new/old" "$to" || exit 1; fi; rm -rf "${new:?}"; }
trap clean EXIT
trap 'exit 1' HUP INT PIPE TERM
mkdir "$new/new"
cp -R "$from/bloody-code" "$from/bin" "$from/lib" "$from/servers" "$from/version.txt" "$from/uninstall.sh" "$from/LICENSE" "$from/THIRD-PARTY-NOTICES.md" "$new/new/"
if [ -e "$to" ]; then mv "$to" "$new/old"; fi
mv "$new/new" "$to"
rm -rf "${new:?}"
# The whole path, because ~/.local/bin can itself be a link to another place.
ln -sfn "$to/bin/bloody-code" "$prefix/bin/bloody-code"

for size in 16 24 32 48 64 128 256; do
    mkdir -p "$prefix/share/icons/hicolor/${size}x$size/apps"
    cp "$from/share/bloody-code-$size.png" "$prefix/share/icons/hicolor/${size}x$size/apps/bloody-code.png"
done
mkdir -p "$prefix/share/icons/hicolor/scalable/apps"
cp "$from/share/bloody-code.svg" "$prefix/share/icons/hicolor/scalable/apps/"
# First what has a meaning in the entry, then what has one for sed.
program=$(printf '%s' "$to/bloody-code" | sed 's/[\\"`$]/\\\\&/g; s/%/%%/g; s/[&|\\]/\\&/g')
sed "s|@PROGRAM@|$program|" "$from/share/bloody-code.desktop" > "$prefix/share/applications/bloody-code.desktop"
if command -v update-desktop-database >/dev/null 2>&1; then update-desktop-database -q "$prefix/share/applications" || true; fi

echo "Bloody Code $(cat "$to/version.txt") is installed. It is in the menu, and in a terminal it is: bloody-code"
missing=$(ldd "$to/bloody-code" 2>/dev/null | sed -n 's/^[[:space:]]*\(.*\) => not found$/  \1/p')
if [ -n "$missing" ]; then echo "It does not start yet, because these libraries are missing:"; echo "$missing"; fi
missing=$(ldd "$to/servers/node" 2>/dev/null | sed -n 's/^[[:space:]]*\(.*\) => not found$/  \1/p')
if [ -n "$missing" ]; then echo "Errors and help in CSS, HTML and JSON need these libraries, which are missing:"; echo "$missing"; fi
case ":$PATH:" in
    *":$prefix/bin:"*) ;;
    *) echo "$prefix/bin is not in your PATH. Add it, for example in ~/.profile, or sign in again: many systems add it when it exists." ;;
esac
