#!/usr/bin/env python3
"""Create the vector mark which accompanies the portrait key art."""
from math import radians,sin,cos
from pathlib import Path
parts=['''<svg xmlns="http://www.w3.org/2000/svg" width="2400" height="3600" viewBox="0 0 2400 3600">
<defs>
 <linearGradient id="ivory" x1="0%" y1="0%" x2="16%" y2="100%">
  <stop stop-color="#fff1bf"/><stop offset=".36" stop-color="#fffceb"/><stop offset=".72" stop-color="#ffffff"/><stop offset="1" stop-color="#d0f3ff"/>
 </linearGradient>
 <radialGradient id="h">
   <stop stop-color="#eeffff" stop-opacity=".7"/><stop offset=".29" stop-color="#afdfff" stop-opacity=".37"/><stop offset="1" stop-color="#64b6ff" stop-opacity="0"/>
 </radialGradient>
</defs><g transform="translate(1200 615)">''']
p=parts.append
gold='#ffdf95'
white='#fffdf4'
ice='#a5e4ff'
def line(points,c=gold,w=2,a=1):
 p(f'<path d="{points}" fill="none" stroke="{c}" stroke-width="{w}" opacity="{a}"/>')
def star(x,y,r,aspect=1.75,c=white,glow=0):
 p(f'<g transform="translate({x} {y})">')
 if glow:
  p(f'<circle r="{r*glow:.2f}" fill="url(#h)"/>')
 p(f'<path d="M1 0 Q.09 .02 0 1 Q-.09 .02 -1 0 Q-.09 -.02 0 -1 Q.09 -.02 1 0Z" transform="scale({r} {r*aspect})" fill="{c}"/>')
 p('</g>')
def arc(xc,yc,r,start,stop,w,c,a):
 def pos(i):
  return f'{xc+r*sin(radians(i)):.2f} {yc-r*cos(radians(i)):.2f}'
 line(f'M{pos(start)} A{r} {r} 0 {int(stop-start>180)} 1 {pos(stop)}',c,w,a)
# Celestial protractor. Its longest marks match the first shot's brass face.
for sign in (1,-1):
 p(f'<g transform="scale({sign} 1)">')
 arc(0,913,1206,3,32,2.4,gold,.76)
 arc(0,913,1222,5.5,21.25,1.55,ice,.58)
 for i in range(4,31):
  a=radians(i)
  r=1206
  k=21 if i%5==0 else 9
  x1=r*sin(a);x2=(r+k)*sin(a)
  y1=913-r*cos(a);y2=913-(r+k)*cos(a)
  line(f'M{x1:.2f} {y1:.2f}L{x2:.2f} {y2:.2f}',gold,2.7 if i%5==0 else 1.7,.92-i*.018)
 star(639,-110,16,1.2,ice,2.16)
 star(301,-269,8,1.3,white)
 star(731,-53,7,1.37,gold)
 p('</g>')
# Compass needle and Polaris
p('<g transform="translate(0 -303)">')
for i in (1,-1):
 arc(0,0,49,90*i-72,90*i+72,2.25,gold,.94)
 arc(0,0,63,90*i-21,90*i+21,2.35,ice,.72)
 p(f'<g transform="rotate({90*i})"><path d="M -12 0 L 0 -71 L 12 0Z" fill="{gold}"/></g>')
p(f'<path d="M 0 -109L 16 0L 0 85L-16 0Z" fill="{gold}"/><path d="M0 -109L0 85L-16 0Z" fill="{white}"/>')
p('<circle r="11.6" fill="#1a4e97"/><circle r="6" fill="#fffee5"/>')
p('</g>')
for x,s in ((-262,'循'),(262,'鲸')):
 p(f'<text font-family="Noto Serif CJK SC" font-weight="normal" text-anchor="middle" font-size="414" x="{x}" y="150" fill="url(#ivory)">{s}</text>')
star(0,8,36,2.79,white,3.4)
star(0,8,93,.017,white)
for x,y,r in [(0,140,4),(0,-117,5),(-591,26,8),(591,26,8),(-624,27,4),(624,27,4)]:
 p(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{gold}"/>')
p('<text font-family="Nimbus Roman" font-size="62" text-anchor="middle" letter-spacing="26.6" x="0" y="342" fill="#fff6da">WHALEBOUND</text>')
for sign in (-1,1):
 p(f'<g transform="scale({sign} 1)">')
 line('M399 321 H533',gold,2.4,.87)
 star(551,321,10,1.4,gold)
 p('</g>')
p('</g></svg>')
Path('art/wordmark.svg').write_text('\n'.join(parts),encoding='utf-8')

