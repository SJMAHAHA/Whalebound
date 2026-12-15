#!/usr/bin/env python3
"""Check a shot or a film for broken frames, brightness jumps and duplicates."""
from pathlib import Path
import argparse
import subprocess
import numpy as np

CUTS = [0, 2.6, 6.1, 9.4, 13.4, 16.1, 20]
W, H = 384, 162

def analyse(movie, fps, shot, out):
    start = CUTS[shot - 1] if shot else 0
    end = CUTS[shot] if shot else CUTS[-1]
    cmd = ['ffmpeg', '-nostdin', '-v', 'error', '-xerror', '-threads', '2', '-i', str(movie),
           '-map', '0:v:0', '-filter_threads', '2',
           '-vf', f'scale={W}:{H}:flags=area,format=gray', '-fps_mode', 'passthrough',
           '-f', 'rawvideo', '-']
    stats = []
    prev = None
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as reader:
        while True:
            raw = reader.stdout.read(W * H)
            if not raw:
                break
            if len(raw) < W * H:
                raise ValueError('Incomplete frame')
            frame = np.frombuffer(raw, np.uint8).astype(np.float32)
            delta = abs(frame - prev) if prev is not None else np.zeros_like(frame)
            stats.append([frame.mean(), frame.std(), delta.mean(), (delta > 60).mean(),
                          np.percentile(delta, 99), np.mean(frame >= 252)])
            prev = frame
        if reader.wait():
            raise RuntimeError('FFmpeg failed to decode the picture')
    a = np.asarray(stats)
    expected = round((end - start) * fps)
    if len(a) != expected:
        raise ValueError(f'Got {len(a)} frames, expected {expected}')
    times = start + np.arange(len(a)) / fps
    print(f'{movie} • {len(a)} frames @ {fps} fps')
    for j, (s, e) in enumerate(zip(CUTS, CUTS[1:]), 1):
        if shot and j != shot:
            continue
        i = round((s - start) * fps)
        n = round((e - start) * fps)
        q, t = a[i+1:n], times[i+1:n]
        jumps = ', '.join(f'{t[k]:.3f}s ({q[k,2]:.2f})' for k in np.argsort(q[:,2])[-3:][::-1])
        print(f'Shot {j} • Y {q[:,0].min():.1f}–{q[:,0].max():.1f} • '
              f'average delta {q[:,2].mean():.2f} • largest changes {jumps}')
        print(f'  Peak near-white area {100*q[:,5].max():.2f}% • '
              f'largest exposure step {np.max(abs(np.diff(a[i:n,0]))):.2f} • '
              f'cut delta {a[i,2]:.2f}')
    twins = times[1:][a[1:,2] == 0]
    print('Repeated luma maps', twins.round(4).tolist())
    np.savetxt(out, np.c_[times, a], delimiter=',', fmt='%.6f',
               header='Time,Luma,Sigma,Delta,Mask,P99,White')
    return a

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('movie', type=Path)
    parser.add_argument('fps', type=int, choices=(30, 60), nargs='?', default=60)
    parser.add_argument('--shot', type=int, choices=range(1, 7))
    parser.add_argument('--out', type=Path)
    args = parser.parse_args()
    analyse(args.movie, args.fps, args.shot, args.out or str(args.movie) + '.csv')

