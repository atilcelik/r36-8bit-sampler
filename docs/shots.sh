#!/bin/bash
# README gorsellerini yeniden uretir (gcc ve ffmpeg gerekir).
set -e
cd "$(dirname "$0")/.."; W=$(mktemp -d)
gcc -O1 src/shots.c src/core.c -o "$W/shots" && "$W/shots" "$W"
for n in liste ritim select pad nota ses sarki wav; do ffmpeg -v error -y -i "$W/$n.ppm" -vf scale=720:720:flags=neighbor "docs/$n.png"; done
