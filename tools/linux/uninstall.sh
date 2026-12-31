#!/bin/sh
# Removes what install.sh made. Settings and copies of unsaved text stay in ~/.config/bloody-code and
# ~/.local/state/bloody-code.
set -eu
unset CDPATH
to=$(cd "$(dirname "$0")" && pwd)
case $to in
    */lib/bloody-code) prefix=${to%/lib/bloody-code} ;;
    *) echo "Start the uninstall.sh of the installed program: ~/.local/lib/bloody-code/uninstall.sh" >&2; exit 1 ;;
esac
if [ -L "$prefix/bin/bloody-code" ] && [ "$(readlink -f "$prefix/bin/bloody-code")" = "$(readlink -f "$to/bin/bloody-code")" ]; then rm -f "${prefix:?}/bin/bloody-code"; fi
if [ -L "$prefix/bin/bcode" ] && [ "$(readlink -f "$prefix/bin/bcode")" = "$(readlink -f "$to/bin/bloody-code")" ]; then rm -f "${prefix:?}/bin/bcode"; fi
rm -f "${prefix:?}/share/applications/bloody-code.desktop" "${prefix:?}/share/icons/hicolor/scalable/apps/bloody-code.svg"
for size in 48 128 256; do rm -f "${prefix:?}/share/icons/hicolor/${size}x$size/apps/bloody-code.png"; done
if command -v update-desktop-database >/dev/null 2>&1; then update-desktop-database -q "$prefix/share/applications" || true; fi
cd /
# Only what the installer made, by its names.
rm -f "${to:?}/bin/bloody-code" "${to:?}/lib/libwgpu_native.so" "${to:?}/bloody-code" "${to:?}/version.txt" "${to:?}/LICENSE" "${to:?}/THIRD-PARTY-NOTICES.md" "${to:?}/uninstall.sh"
rmdir "$to/bin" "$to/lib" "$to" 2>/dev/null || echo "$to has files that are not from the installer. They are still there."
echo 'Bloody Code is removed. Your settings are still in ~/.config/bloody-code, and unsaved text in ~/.local/state/bloody-code.'
