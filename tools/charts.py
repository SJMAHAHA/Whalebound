#!/usr/bin/env python3
"""Draw the etched and enamelled dials as editable SVG."""
from math import *
from pathlib import Path
from random import Random
rng=Random(876)
gld='#f7d58c'
g2='#cb8b4a'
light='#fff0bd'
sil='#9ae9f3'
cyan='#32b5cf'
blue='#104477'
night='#051530'
def p(a,r):
 a=radians(a)
 return (sin(a)*r,-cos(a)*r)
def sf(z):
 return f"{z:.3f}"
def xy(t):
 return ' '.join(map(sf,t))
def shape(name,**attrs):
 s=' '.join(f'{k.replace("_","-")}="{x}"' for k,x in attrs.items())
 parts.append('<'+name+' '+s+'/>')
def circle(x,y,r,c,stroke='none',w=1,alpha=1,dash='none'):
 shape('circle',cx=sf(x),cy=sf(y),r=sf(r),fill=c,stroke=stroke,stroke_width=w,opacity=alpha,stroke_dasharray=dash)
def ring(r,c,w=1,alpha=1,dash='none'):
 circle(0,0,r,'none',c,w,alpha,dash)
def path(d,fill='none',stroke='none',w=1,alpha=1,dash='none'):
 shape('path',d=d,fill=fill,stroke=stroke,stroke_width=w,opacity=alpha,stroke_dasharray=dash)
def line(a,b,c,w=1,alpha=1,dash='none'):
 path('M'+xy(a)+' L'+xy(b),'none',c,w,alpha,dash)
def arc(start,end,r,c,w=1,alpha=1,dash='none'):
 path(f'M{xy(p(start,r))} A{r} {r} 0 {int(end-start>180)} 1 {xy(p(end,r))}','none',c,w,alpha,dash)
def star(x,y,r,fill,angle=0,k=.28,stroke='none',w=1):
 coords=[]
 for j in range(8):
  a,b=p(j*45+angle,r if j%2==0 else r*k)
  coords.append(sf(a+x)+','+sf(b+y))
 shape('polygon',points=' '.join(coords),fill=fill,stroke=stroke,stroke_width=w)
def text(x,y,s,size,c,rot=0,font='URW Bookman',weight='normal'):
 parts.append(f'<text transform="translate({x:.3f} {y:.3f}) rotate({rot})" text-anchor="middle" fill="{c}" font-family="{font}" font-weight="{weight}" font-size="{size}">{s}</text>')
def group(a):parts.append('<g transform="'+a+'">')
def end():parts.append('</g>')
def begin():
 global parts
 parts=['''<svg xmlns="http://www.w3.org/2000/svg" width="2048" height="2048" viewBox="-1024 -1024 2048 2048">
 <defs>
 <radialGradient id="blue" cx=".42" cy=".53" r=".6">
  <stop offset="0" stop-color="#226694"/><stop offset=".38" stop-color="#0b4168"/>
  <stop offset=".78" stop-color="#081e3f"/><stop offset="1" stop-color="#030b1c"/>
 </radialGradient>
 <linearGradient id="gold" x1="0%" y1="0%" x2="76%" y2="83%">
  <stop stop-color="#ffefaf"/><stop offset=".37" stop-color="#f9c070"/>
  <stop offset=".63" stop-color="#fff8be"/><stop offset="1" stop-color="#c77542"/>
 </linearGradient>
 <linearGradient id="whale" x1="10%" y1="0%" x2="0%" y2="90%">
  <stop stop-color="#ffffff"/><stop offset=".49" stop-color="#9ffbff"/><stop offset="1" stop-color="#53bce8"/>
 </linearGradient>
 <radialGradient id="black">
 <stop stop-color="#193040"/><stop offset=".77" stop-color="#122335"/><stop offset="1" stop-color="#030d20"/>
 </radialGradient>
 </defs>''']
def save(file):
 Path('art/'+file+'.svg').write_text('\n'.join(parts)+'\n</svg>')
def whale(x,y,a=0):
 group(f'translate({x} {y}) rotate({a})')
 circle(0,0,136,night,gld,3)
 ring(126,cyan,1.7,.7)
 for j in range(48):
  line(p(j*7.5,130),p(j*7.5,135),gld,2)
 path('M -80 12 C -50 8 -24 -30 20 -33 C 49 -35 73 -28 91 -33 Q 111 -36 103 -16 C 96 14 50 29 9 26 C -35 22 -54 10 -80 19 Q -90 43 -113 48 Q -110 24 -91 15 Q -119 21 -122 -2 Q -100 -9 -80 12 Z','url(#whale)',light,1.5)
 path('M -77 15 Q -26 6 19 18 Q 75 26 98 -17 Q 63 12 25 8 C -14 4 -26 -10 -77 15',night)
 path('M 20 -1 Q 10 18 -39 44 Q -10 50 24 27 L 39 6',sil,night,3)
 circle(60,-11,5.2,night)
 for i in range(3):
  path('M -74 59 q 21 -12 42 0 t 42 0 t 42 0 t 42 0','none',gld,3,.77)
  group('translate(0 10) scale(.87 1)')
 end();end();end()
 star(32,-73,24,light,k=.25)
 star(-29,-49,12,sil)
 star(-67,-34,9,gld)
 star(70,-60,7,gld)
 arc(0,360,117,sil,2,.34)
 end()
def dial():
 begin()
 circle(0,0,1026,'url(#blue)')
 # Faint engraved celestial meridians and oblique orbits.
 for j in range(24):
  a=j*15
  line(p(a,276),p(a,851),cyan,1.5,.44 if j%3==0 else .24)
 for j in range(8):ring(315+j*67,cyan,2,.29,'2,7' if j%2 else 'none')
 for angle in (-34,27,112):
  group(f'rotate({angle})')
  for r in [132,251,399,543]:
   shape('ellipse',cx=0,cy=0,rx=850,ry=r,stroke=cyan,stroke_width=1.7,fill='none',opacity=.25)
  end()
 for a in range(1200):
  x,y=p(rng.uniform(0,360),rng.uniform(266,835))
  if x>180 and y<-188:continue
  r=rng.random()**3
  circle(x,y,.77+2.1*r,light if rng.random()>.61 else sil,alpha=.3+.61*r)
 for i in range(57):
  x,y=p(rng.uniform(0,360),rng.uniform(298,681))
  r=rng.uniform(4,14)
  star(x,y,r,[sil,light,cyan][i%3])
 if True:
  # dashed navigator's route
  for i in range(3):
   path('M-525 -472 Q-128 -714 234 -472 T 533 89 Q 342 388 -124 413 Q -557 446 -637 151 T -525 -472 Z','none',gld if i==0 else sil,3.6 if i==0 else 2.1,.67 if i==0 else .26,'6,10' if i==0 else 'none')
   group('scale(.976)')
  end();end();end()
  for a,r in [(-53,693),(-119,633),(-73,563),(86,532),(142,470),(13,540),(31,487)]:
   x,y=p(a,r);circle(x,y,10,gld);ring2=None
   circle(x,y,21,'none',gld,2,.77)
   star(x,y,28,light)
 ring(1000,g2,7)
 ring(986,light,2)
 ring(975,cyan,2)
 ring(891,gld,4)
 ring(880,g2,2)
 ring(851,gld,3)
 ring(842,cyan,2)
 for j in range(360):
  major=j%10==0
  mid=j%5==0
  line(p(j,893 if major else 917 if mid else 943),p(j,974),gld if mid else sil,7.4 if major else 5.6 if mid else 2.6,.99 if mid else .83)
  if major:
   arc(j,j+5,865,gld,16,.97)
   line(p(j+5,854),p(j+5,877),g2,2)
  if j%30==0:star(*p(j,985),13,light,j)
 for j in range(36):
  a=10*j
  if j%9==0:continue
  group(f'rotate({a})')
  text(0,-782,str(a),47 if j%3==0 else 34,gld if j%3==0 else sil)
  end()
 for j,t in enumerate('NESW'):
  a=j*90
  group(f'rotate({a})')
  path('M -85 -773 L -56 -817 H 56 L 85 -773 L 0 -647 Z',night,gld,2.5)
  if not j:path("M -29 -824 L 0 -886 L 29 -824 Z",'#ff5a29',light,3.6)
  x,y=0,-768
  group(f'translate(0 {y}) rotate({-a})')
  text(0,35,t,103,light if j else '#ff9a4d',font='Nimbus Roman',weight='bold')
  end()
  star(0,-645,19,light)
  end()
 for j in range(8):
  a=j*45
  if j!=1:
   group(f'rotate({a})')
   arc(-5,5,597,gld,1.5)
   path('M -11 -615 L 0 -595 L 11 -615 M-16 -615 L0 -640 L16 -615', 'none',gld,3.5)
   end()
 # Faceted compass rose.
 for j in range(8):
  group(f'rotate({j*45+22.5})')
  path('M -64 -132 L 0 -368 L 64 -132 Z',night,gld,2)
  path('M 0 -138 L 0 -348 L 52 -138 Z',cyan)
  end()
 for j in range(8):
  group(f'rotate({j*45})')
  y=-587 if j%2==0 else -376
  if j==4:y=-330
  path(f'M-77 -116 L0 {y} L77 -116 Z','#082948',gld,5)
  path(f'M0 -141 L0 {y+19} L64 -148 Z','url(#gold)')
  path(f'M-35 -180 L0 {y+62} L0 -184 Z',blue,sil,1.4)
  end()
 for r,w,c in ((252,7,g2),(246,3,gld),(231,5,cyan),(215,2,gld),(137,7,gld),(109,4,gld)):
  ring(r,c,w,.85)
 for j in range(128):line(p(j*360/128,236),p(j*360/128,244),gld,2)
 # The same eleven star positions are used in the whale's skin coordinates.
 coords=[(0,.48,1.17),(.16,.68,.72),(.29,.44,.83),(.49,.33,1.35),(.62,.52,.69),(.81,.34,.98),(1,.65,1.31),(.44,.81,.71),(.64,.93,.94),(.21,.12,.76),(.95,.17,.63)]
 pts=[((x-.5)*637,y*247+372,r) for x,y,r in coords]
 for a,b in [(0,1),(1,2),(2,3),(3,4),(4,5),(5,6),(1,7),(7,8),(8,4),(2,9),(5,10)]:
  line(pts[a][:2],pts[b][:2],gld,2.7,.83)
 for i,(x,y,r) in enumerate(pts):
  circle(x,y,r*9,light)
  star(x,y,r*24,light if i%3==0 else sil,0,.18)
  if i%3==0:circle(x,y,r*19,'none',gld,2,.74)
 whale(*p(48,585),-9)
 save('astrolabe')
def gauge(kind):
 begin()
 circle(0,0,1026,'url(#black)')
 ring(950,gld,6,.78)
 ring(930,sil,3,.8)
 ring(420,g2,2,.73)
 ring(411,gld,1,.71)
 arc(-132,132,899,gld,7)
 arc(-133,-101,881,'#ed5940',18)
 arc(80,131,881,'#ed5940',18)
 arc(-55,54,881,'#6ce2cb',14)
 for i in range(81):
  a=i*3.3-132
  line(p(a,878),p(a,721 if i%10==0 else 773 if i%5==0 else 812),light,16 if i%10==0 else 7.5,.94)
  if i%10==0:
   x,y=p(a,612);text(x,y+42,str(int(i/10)*(5 if kind else 1)),137,light,font='Liberation Sans',weight='bold')
 text(0,501,'RPM' if kind else 'OIL',127,gld,0,'Liberation Sans','bold')
 text(0,615,'×100' if kind else 'kg/cm²',68,light,0,'Liberation Sans')
 arc(128,232,734,gld,3)
 star(0,-246,85,gld)
 for i in range(3):
  for side in [-1,1]:
   line((side*(70+22*i),-235-28*i),(side*(218+30*i),-235-28*i),gld,13)
 save('tach' if kind else 'oil')
dial()
gauge(0)
gauge(1)

