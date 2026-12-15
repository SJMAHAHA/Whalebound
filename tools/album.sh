#!/usr/bin/env bash
# Embed the key art as a front cover in the lossless soundtrack.
set -euo pipefail
cover=${1:-Whalebound-Poster.png}
out=${2:-Whalebound-Score.flac}
mkdir -p bake
ffmpeg -nostdin -v error -y -i "$cover" -frames:v 1 -vf scale=800:1200:flags=lanczos -pix_fmt yuvj444p -q:v 2 bake/cover.jpg
ffmpeg -nostdin -v error -y -i audio/score.wav -i bake/cover.jpg -map 0:a:0 -map 1:v:0 \
 -c:a flac -af 'volume=-0.75dB,aresample=out_sample_fmt=s32:output_sample_bits=24:dither_method=triangular' \
 -sample_fmt s32 -bits_per_raw_sample 24 -compression_level 8 -ar 48000 \
 -c:v copy -disposition:v:0 attached_pic -metadata:s:v:0 title="循鲸" -metadata:s:v:0 comment="Cover (front)" \
 -metadata title="A Needle for the Sky" -metadata album="循鲸 · Whalebound" -metadata track="1" -metadata genre="Soundtrack" \
 -metadata comment="Original score. Instrument samples from VSCO 2 CE (CC0) by Versilian Studios and Ivy Audio." \
 "$out"

