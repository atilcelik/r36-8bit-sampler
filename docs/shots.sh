#!/bin/bash
# README gorsellerini yeniden uretir (gcc ve ffmpeg gerekir).
set -e
cd "$(dirname "$0")/.."; W=$(mktemp -d)
gcc -O1 src/shots.c src/core.c -o "$W/shots" && "$W/shots" "$W" && "$W/shots" "$W" adimlar
for n in liste ritim select pad nota ses sarki wav; do ffmpeg -v error -y -i "$W/$n.ppm" -vf scale=720:720:flags=neighbor "docs/$n.png"; done
mkdir -p docs/adimlar
for f in "$W"/[0-9][0-9]-*.ppm; do ffmpeg -v error -y -i "$f" -vf scale=480:480:flags=neighbor "docs/adimlar/$(basename "$f" .ppm).png"; done
