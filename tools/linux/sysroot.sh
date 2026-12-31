#!/bin/sh
# Makes a folder with the C library and the window libraries of Ubuntu 22.04, for package.sh to link against.
# A program linked on a new system does not start on older ones; linked against these it runs with glibc 2.35 and
# newer. Older ones have no Wayland 1.20, which the window needs. Needs Docker.
#
#   tools/linux/sysroot.sh FOLDER
set -eu
[ $# -eq 1 ] || { echo "usage: $0 FOLDER" >&2; exit 2; }
out=$1
if [ -e "$out" ]; then echo "$out already exists." >&2; exit 2; fi
mkdir -p "$out"
# Links that start at the root of the system are made relative before they leave the container.
docker run --rm --network host ubuntu:22.04 sh -c '
    set -e
    exec 3>&1 >&2
    apt-get update -qq
    cd /var/cache/apt/archives
    apt-get install -y -qq --no-install-recommends --download-only \
        libc6-dev libgcc-12-dev libwayland-dev libxcb1-dev libxcb-randr0-dev libxkbcommon-dev \
        libfreetype6-dev libharfbuzz-dev libfontconfig1-dev
    # What the image has already is not downloaded, and the link needs some of it.
    apt-get download -qq libc6 libgcc-s1 zlib1g
    mkdir -p /made/usr/lib /made/usr/lib64
    ln -s usr/lib /made/lib
    ln -s usr/lib64 /made/lib64
    for deb in ./*.deb; do dpkg-deb --fsys-tarfile "$deb" | tar -x --keep-directory-symlink -C /made; done
    find /made -type l -lname "/*" | while read -r link; do
        ln -sfn "$(realpath -m --relative-to="$(dirname "$link")" "/made$(readlink "$link")")" "$link"
    done
    tar -c -C /made lib lib64 usr/include usr/lib usr/lib64 >&3' | tar -x --no-same-owner -C "$out"
[ -e "$out/usr/include/stdio.h" ] || { echo "The packages could not be fetched." >&2; exit 1; }
echo "$out"
