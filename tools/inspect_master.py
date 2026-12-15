#!/usr/bin/env python3
"""Check the MP4 structure, frame timing and sound against the stereo mix."""
import sys
import json
from pathlib import Path
from fractions import Fraction
import subprocess
import numpy as np
from scipy import signal
from scipy.io import wavfile
from continuity import CUTS, analyse

def probe(path, *opts):
    cmd = ['ffprobe', '-v', 'error', *opts, '-of', 'json', str(path)]
    return json.loads(subprocess.check_output(cmd))

def check(ok, message):
    if not ok:
        raise ValueError(message)

def verify(path, reference, report):
    info = probe(path, '-show_streams', '-show_format')
    v = next(s for s in info['streams'] if s['codec_type'] == 'video')
    a = next(s for s in info['streams'] if s['codec_type'] == 'audio')
    check(v['codec_name'] == 'h264' and v['pix_fmt'] == 'yuv420p', 'Expected H.264, 4:2:0')
    check(v['sample_aspect_ratio'] == '1:1', 'Non-square pixels')
    check((v['width'], v['height']) in ((2560,1080), (1920,810)), 'Unexpected frame size')
    check(all(v[k] == 'bt709' for k in ['color_space','color_primaries','color_transfer']), 'Colour tags')
    check(v['color_range'] == 'tv', 'Expected video levels')
    check(v['avg_frame_rate'] == '60/1' and int(v['nb_frames']) == 1200, 'Frame count or rate')
    check(a['codec_name'] == 'aac' and a['channels'] == 2 and a['sample_rate'] == '48000', 'AAC format')
    for stream in (v,a):
        check(float(stream['start_time']) == 0 and float(stream['duration']) == 20, 'Track duration')
    packets = probe(path, '-select_streams','v:0', '-show_packets',
                    '-show_entries', 'packet=pts,duration,flags')['packets']
    check(len(packets) == 1200, 'Incorrect packet count')
    keyframes = []
    tick = Fraction(v['time_base'])
    for i, p in enumerate(sorted(packets, key=lambda item: int(item['pts']))):
        check(int(p['pts']) * tick == Fraction(i, 60), f'PTS at frame {i}')
        check(int(p['duration']) * tick == Fraction(1, 60), f'Duration at frame {i}')
        if 'K' in p['flags']:
            keyframes.append(i)
    check(set(round(s * 60) for s in CUTS[:-1]) <= set(keyframes), 'Missing keyframe on cut')
    print('Frame grid and cuts OK • keyframes', keyframes)
    raw = subprocess.check_output(['ffmpeg','-nostdin','-v','error','-xerror','-i',str(path),'-map','0:a:0',
                                   '-f','f32le','-c:a','pcm_f32le','-'])
    stereo = np.frombuffer(raw, dtype='<f4').reshape(-1, 2)
    check(960000 <= len(stereo) <= 961024, f'Audio samples {len(stereo)}')
    stereo = stereo[:960000]
    check(np.isfinite(stereo).all() and np.max(np.abs(stereo)) < 1, 'Audio peak outside full scale')
    sr, original = wavfile.read(reference)
    check(sr == 48000 and stereo.shape == original.shape, 'Reference track format')
    for ch in range(2):
        corr = signal.correlate(stereo[:,ch], original[:,ch], method='fft')
        lag = int(np.argmax(corr) - (len(stereo)-1))
        r = np.corrcoef(stereo[:,ch], original[:,ch])[0,1]
        print(f'Audio channel {ch+1} • delay {lag} samples • correlation {r:.5f}')
        check(lag == 0 and r > .98, 'Sound / picture alignment')
    print(f'{v["width"]} × {v["height"]} • {float(v["duration"]):.3f} s • '
          f'{float(info["format"]["size"])/1000000:.2f} MB')
    frames = analyse(path, 60, None, report)
    check(frames[:,0].min() > 2, 'Black frame')
    print(f'Technical checks passed. Frame statistics in {report}')

if __name__ == '__main__':
    movie = Path(sys.argv[1] if len(sys.argv)>1 else 'Whalebound.mp4')
    path = Path(sys.argv[2] if len(sys.argv)>2 else movie.stem + '.csv')
    verify(movie, Path('audio/master.wav'), path)

