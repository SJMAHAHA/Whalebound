#!/usr/bin/env bash
set -euo pipefail
# Render a range as a 12-bit RGB lossless digital intermediate.
# Usage: tools/render.sh SHOT START STOP SPP VOL_SCALE VOL_SPP [QUALITY]
label=$1; a=$2; b=$3; n=$4; v=$5; m=$6; q=${7:-3}
mkdir -p cut
target="cut/$label.mkv"
exe=${WHALE_EXE:-./whale}
"$exe" - 2560 "$a" "$b" "$n" "$q" "$v" "$m" 1 16 2>"cut/$label.log" |
 ffmpeg -nostdin -y -v error -framerate 60 -f image2pipe -c:v ppm -i - -filter_threads 2 -vf 'format=gbrp12le,setsar=1' -threads 2 -c:v ffv1 -g 1 -level 3 -slicecrc 1 -slices 12 -coder 1 -context 1 -f matroska "$target.tmp"
count=$(ffprobe -v error -count_packets -select_streams v -show_entries stream=nb_read_packets -of csv=p=0 "$target.tmp")
if [[ "$count" != "$((b-a))" ]]; then echo "Wrong count: $count" >&2; exit 2; fi
mv "$target.tmp" "$target"
echo "$label ok ($count frames)"
