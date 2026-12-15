#!/usr/bin/env python3
"""Unpack the six art plates into the renderer's RGB format."""
from pathlib import Path
import subprocess
def decode():
 root=Path(__file__).resolve().parent.parent
 (root/'bake').mkdir(exist_ok=True)
 dims={'astrolabe':(3072,3072),'oil':(1024,1024),'tach':(1024,1024),'dawn':(1921,819),'azure':(1918,820),'sunrise':(1921,819)}
 for name,(w,h) in dims.items():
  src=root/'art'/(name+'.png')
  dst=root/'bake'/(name+'.rgb')
  subprocess.run(['ffmpeg','-nostdin','-v','error','-y','-i',str(src),'-frames:v','1','-pix_fmt','rgb24','-threads','1','-f','rawvideo',str(dst)],check=True)
  if dst.stat().st_size!=w*h*3:raise ValueError(f'Expected {src} at {w} x {h}.')
  print('RGB',w,h,name)
if __name__=='__main__':decode()

