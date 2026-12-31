#!/bin/sh
# Makes the pictures that are not made while packaging from the drawings in assets/: the icon of the Windows programs,
# the two pictures of the Windows setup program, and the pixels that the window shows under X11. Run it after a change to a drawing. Needs rsvg-convert, icotool and ImageMagick.
set -eu
cd "$(dirname "$0")/../assets"
work=$(mktemp -d)
trap 'rm -rf "${work:?}"' EXIT
# The drops of the real mark are lost in a very small icon, which has a simpler drawing.
for size in 16 24 32; do rsvg-convert -w $size -h $size bloody-code-small.svg -o "$work/$size.png"; done
for size in 48 64 128 256; do rsvg-convert -w $size -h $size bloody-code.svg -o "$work/$size.png"; done
icotool -c -o bloody-code.ico "$work/16.png" "$work/24.png" "$work/32.png" "$work/48.png" "$work/64.png" "$work/128.png" --raw="$work/256.png"
# The setup program takes only this old kind of bitmap. Twice the size, because it is shrunk to fit and stays sharp on
# screens with scaling.
for name in installer-side installer-header; do
    rsvg-convert -z 2 $name.svg -o "$work/$name.png"
    convert "$work/$name.png" -alpha off -type TrueColor "BMP3:$name.bmp"
done
# Each picture is its width, its height and its pixels, 0xAARRGGBB.
{
    echo '/* Made by tools/logo.sh from the drawings in assets. */'
    echo 'static const uint32_t icon_pixels[] = {'
    for size in 16 32 64; do
        echo "$size, $size,"
        convert "$work/$size.png" -depth 8 BGRA:- | od -An -v -tx4 -w48 | sed 's/ \([0-9a-f]\{8\}\)/0x\1,/g'
    done
    echo '};'
} > ../pkg/ide_dialogs/icon_pixels.h
