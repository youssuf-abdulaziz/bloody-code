#!/bin/sh
# Makes the pictures that Windows needs from the drawings in assets/: the icon of the programs and the two pictures of
# the setup program. Run it after a change to a drawing. Needs rsvg-convert, icotool and ImageMagick.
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
