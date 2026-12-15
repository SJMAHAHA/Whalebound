#!/usr/bin/env bash
# Run from the project root. A generated file list can be supplied as argument 2.
set -euo pipefail
out=${1:-Whalebound.mp4}
list=${2:-cut/film.ffconcat}
mkdir -p cut
if [[ $# -lt 2 ]]; then
  printf 'ffconcat version 1.0\n' > "$list"
  for s in 01_compass 02_flight 03_chase 04_rise 05_eye 06_sunrise; do
    [[ -s cut/$s.mkv ]] || { echo "Missing cut/$s.mkv" >&2; exit 2; }
    printf "file '%s.mkv'\n" "$s" >> "$list"
  done
fi
# Both versions use the camera originals and retain the exact 60 Hz edit.
size=""
profile=(-level:v 5.1 -crf 13)
audio=320k
if [[ ${WHALE_COMPACT:-0} == 1 ]]; then
  size='w=1920:h=810:'
  profile=(-level:v 4.2 -crf 17 -maxrate 8650k -bufsize 11000k)
  audio=256k
fi
filter="settb=expr=1/60000,setpts=N*1000,format=gbrp16le,zscale=${size}matrixin=gbr:matrix=709:primariesin=709:primaries=709:transferin=709:transfer=709:rangein=full:range=limited:chromal=left:filter=spline36:dither=ordered,format=yuv420p,setsar=1"
ffmpeg -v warning -nostdin -y -f concat -safe 0 -i "$list" -i audio/master.wav \
 -map 0:v:0 -map 1:a:0 -vf "$filter" -r 60 -fps_mode cfr -t 20 -c:v libx264 \
 -preset slow -profile:v high "${profile[@]}" -threads 4 -g 120 -keyint_min 1 \
 -x264-params 'aq-mode=3:aq-strength=0.87:deblock=-1,-1:chroma-qp-offset=-2:rc-lookahead=65' \
 -force_key_frames 2.6,6.1,9.4,13.4,16.1 -pix_fmt yuv420p -color_range tv \
 -color_trc bt709 -colorspace bt709 -color_primaries bt709 -chroma_sample_location left \
 -video_track_timescale 60000 -c:a aac -b:a "$audio" -ar 48000 -movflags +faststart+write_colr \
 -metadata title="循鲸  ·  Whalebound" -metadata:s:a:0 title="A Needle for the Sky" \
 -metadata comment="Original animated short • 20 seconds • Stereo" "$out"
ffprobe -v error -count_packets -show_entries 'stream=codec_name,width,height,pix_fmt,r_frame_rate,duration,nb_read_packets,channels,sample_rate' -of compact "$out"

