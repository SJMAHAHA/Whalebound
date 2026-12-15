#!/usr/bin/env bash
# Render portrait art with its own 3D scene and camera.
set -euo pipefail
out=${1:-Whalebound-Poster.png}
mkdir -p bake
ffmpeg -nostdin -v error -y -i art/title.png -pix_fmt rgba -f rawvideo bake/title.rgba
./poster bake/poster.ppm 2400 0 16 bake/title.rgba
ffmpeg -nostdin -v error -y -i bake/poster.ppm -frames:v 1 -compression_level 9 -pix_fmt rgb24 -color_primaries bt709 -color_trc iec61966-2-1 "$out"

