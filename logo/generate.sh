#!/bin/sh
# Makes every size of the logos that the project uses from the 1200x1200 originals in this folder. Run it again after
# changing an original; the results are committed, so the build doesn't need ImageMagick.
#
#   v-gears.png, v-gears-installer.png            Main logos, transparent. Desktop, window and file icons.
#   v-gears-alt.png, v-gears-installer-alt.png    For dark backgrounds, transparent. Documentation in dark mode.
#   v-gears-bg*.png, v-gears-installer-bg*.png    With a square background. Android icons made for old launchers.
#
# Output:
#   icons/<size>x<size>/                Linux hicolor icons, and the installer's window icon.
#   v-gears.ico, v-gears-installer.ico  Windows executables (all the sizes in one file).
#   doc/                                Logos for the documentation headers (light and dark) and for Doxygen.
#   ../android/res/mipmap-*/            Android launcher icon: adaptive foreground, and a legacy square icon.
#   ../data/engine/images/logo/         The logo of the begin menu.
set -eu

cd "$(dirname "$0")"
MAGICK="magick"
command -v magick > /dev/null 2>&1 || MAGICK="convert"

# Resizes $1 to a $3x$3 square in $2. The originals are already square, with the drawing centred.
resize(){
    mkdir -p "$(dirname "$2")"
    "$MAGICK" "$1" -filter Lanczos -resize "$3x$3" -strip -define png:color-type=6 "$2"
}

for name in v-gears v-gears-installer; do
    for size in 16 22 24 32 48 64 128 256 512; do
        resize "$name.png" "icons/${size}x${size}/$name.png" "$size"
    done
    "$MAGICK" "$name.png" -filter Lanczos -define icon:auto-resize=256,128,64,48,32,24,16 -strip "$name.ico"
done

# Documentation headers are drawn 50 pixels wide: 100 for high density screens. Doxygen wants 55 pixels high at most.
resize v-gears.png doc/v-gears.png 100
resize v-gears-alt.png doc/v-gears-alt.png 100
resize v-gears.png doc/v-gears-doxygen.png 55

# Begin menu of the game (data/engine/images/logo): the logo for dark backgrounds, cut to the drawing with a small margin,
# 600 pixels wide so it stays sharp on big screens.
mkdir -p ../data/engine/images/logo
"$MAGICK" v-gears-alt.png -trim +repage -bordercolor none -border 12 -filter Lanczos -resize 600x -strip \
    -define png:color-type=6 ../data/engine/images/logo/v-gears.png

# Android. The adaptive icon is a 108dp foreground over the background colour of v-gears-bg.png (#F7F6FF, set in
# res/values/colors.xml), and the launcher masks it to a circle or another shape of at least 66dp. The drawing is 64dp
# wide: the corners of its bounding box are empty, so it stays in the circle. The legacy square icon is for launchers
# without adaptive icons.
RES=../android/res
for density in mdpi:1 hdpi:1.5 xhdpi:2 xxhdpi:3 xxxhdpi:4; do
    folder="$RES/mipmap-${density%%:*}"
    scale="${density##*:}"
    legacy=$(echo "48 * $scale / 1" | bc)
    canvas=$(echo "108 * $scale / 1" | bc)
    drawing=$(echo "64 * $scale / 1" | bc)
    resize v-gears-bg.png "$folder/ic_launcher.png" "$legacy"
    "$MAGICK" v-gears.png -filter Lanczos -resize "${drawing}x${drawing}" -background none -gravity center \
        -extent "${canvas}x${canvas}" -strip -define png:color-type=6 "$folder/ic_launcher_foreground.png"
done
