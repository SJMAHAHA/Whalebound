"""Whalebound. Small deterministic sample player and stereo score mixer, 48 kHz."""
import json,math,sys,os,functools,warnings,struct
from pathlib import Path
import numpy as np
from scipy import signal
from scipy.io import wavfile
warnings.filterwarnings('ignore',category=wavfile.WavFileWarning)
ROOT=Path(__file__).resolve().parent.parent
OUT=ROOT/'audio'
LIB=OUT/'library'
OUT.mkdir(exist_ok=True)
SR=48000
DURATION=20.0
N=SR*20
tau=math.tau
def unit(x):
 return np.clip(x,0.,1.)
def smooth(t):
 u=unit(t)
 return u*u*(3-2*u)
def S(a,b,x):
 return smooth((x-a)/(b-a))
def hz(n):
 return 440.*2.**((n-69.)/12.)
def sec(s):
 return round(s*SR)
def grid(d=20):
 return np.arange(sec(d),dtype=np.float64)/SR
def zero(n=N):
 return np.zeros((n,2),dtype=np.float64)
def db(v):
 return 10.**(v/20.)
def rms(x):
 return np.sqrt(np.mean(x*x)+1e-20)
def dbr(x):
 return 20*np.log10(max(1e-10,rms(x)))
def norm(x,n=1):
 return x*(n/rms(x))
def read(path):
 r,x=wavfile.read(path)
 if x.dtype.kind=='i':x=x.astype(np.float64)/(np.iinfo(x.dtype).max+1)
 else:x=x.astype(np.float64)
 if x.ndim==1:x=np.column_stack((x,x))
 return r,x
def write(name,x,depth='float'):
 if depth=='float':wavfile.write(OUT/name,SR,x.astype(np.float32))
 else:wavfile.write(OUT/name,SR,(np.clip(x,-1,1)*32767).astype(np.int16))
def filt(x,cut,mode='lowpass',order=2):
 sos=signal.butter(order,cut,btype=mode,fs=SR,output='sos')
 return signal.sosfilt(sos,x,axis=0)
def pan(x,p=0.,width=1):
 if x.ndim==1:
  return np.column_stack([x*np.sqrt(1-p),x*np.sqrt(1+p)])
 else:
  m=(x[:,0]+x[:,1])*.5
  s=(x[:,0]-x[:,1])*.5*width
  return np.column_stack([(m+s)*np.sqrt(1-p),(m-s)*np.sqrt(1+p)])
def place(dst,x,start):
 i=sec(start);a=max(0,i);b=min(len(dst),i+len(x))
 if b>a:dst[a:b]+=x[a-i:b-i]
def window(t,points):
 x,y=zip(*points)
 return np.interp(t,x,y)
def ir_room(rt=2.3,delay=.025,seed=89):
 # decorrelated stereo late field with a separate air-absorption envelope
 rng=np.random.default_rng(seed);t=grid(rt+delay+.09)
 a=np.zeros((len(t),2));u=np.maximum(t-delay,0)
 for n in range(2):
  q=rng.standard_normal(len(t));l=filt(q,3700);h=q-l
  body=l*np.exp(-6.908*u/rt)+h*np.exp(-10.63*u/rt)*.21
  body*=S(delay,delay+.041,t)
  body=filt(filt(body,135,'highpass'),10400)
  body/=np.sqrt(np.sum(body**2))
  for i in range(13):
   pos=sec(delay+.0009+rng.uniform(.002,.0077)*(i+1))
   body[pos]+=rng.uniform(.073,.209)*np.exp(-i*.14)*rng.choice([-1,1])
  a[:,n]=body
 return a
def convolve(x,ir):
 out=zero(len(x));m=x.mean(axis=1)
 for n in range(2):
  out[:,n]=signal.oaconvolve(m*.48+x[:,n]*.52,ir[:,n])[:len(x)]
 return out
def delay(x,sec1,sec2,amount):
 z=x.copy()
 for ch,d in enumerate((sec1,sec2)):
  i=sec(d)
  z[i:,ch]+=x[:-i,1-ch]*amount
 return z
def makeup_peak(x,k):
 return x*(k/max(np.max(np.abs(x)),1e-8))
def sine(t,f,phase=0):
 return np.sin(tau*t*f+phase)
def osc(f,phi=0):
 return np.sin(np.cumsum(f)*(tau/SR)+phi)
def midi_byte(n):
 v=bytearray([int(n)&127]);n=int(n)>>7
 while n>0:v.insert(0,(n&127)|128);n>>=7
 return bytes(v)
def write_midi(notes):
 instruments={'piano':0,'glock':10,'harp':46,'vn':48,'va':41,'vc':42,'db':43,'flute':73,'horn':60,'vnsp':48,'vcsp':42,'vapl':45,'tim':47,'bd':0,'cym':0}
 tracks=[]
 trackname=lambda k: b'\x00\xff\x03'+midi_byte(len(k))+k.encode('ascii')
 tracks.append(trackname("Whalebound")+b'\x00\xff\x51\x03\x07\xa1\x20\x00\xff\x2f\x00')
 for idx,k in enumerate(instruments):
  ev=[];ch=9 if k in ['bd','cym'] else idx if idx<9 else idx+1
  for ins,t,p,d,v in notes:
   if ins!=k:continue
   p=36 if k=='bd' else 49 if k=='cym' else int(round(p))
   ev+=[(round(t*960),1,p,max(1,min(127,int(88*v**.63)))),(round((t+d)*960),0,p,0)]
  if not ev:continue
  data=trackname(k)+bytes((0,192|ch,instruments[k]));prev=0
  for tt,is_on,p,v in sorted(ev):
   data+=midi_byte(max(0,tt-prev))+bytes(((144 if is_on else 128)|ch,p,v));prev=tt
  tracks.append(data+b'\x00\xff\x2f\x00')
 file=b'MThd'+struct.pack('>IHHH',6,1,len(tracks),480)
 for data in tracks:file+=b'MTrk'+struct.pack('>I',len(data))+data
 (OUT/'Whalebound.mid').write_bytes(file)
# name: pan, width, sample lead, fade-out, rolloff, frequency floor, playing gain in dB
table={
 'piano':(-.046,.88,.002,.59,9300,41,-.5),
 'glock':(.26,.51,.002,.52,9960,600,-4.9),
 'harp':(-.26,.52,.007,.57,8300,135,-3.1),
 'vn':(-.32,.69,.087,.192,9950,143,-3.1),
 'va':(.12,.55,.082,.19,9380,107,-4.2),
 'vc':(.28,.62,.087,.243,8090,62,-1.6),
 'db':(.08,.45,.084,.267,3610,32,-.2),
 'flute':(-.115,.32,.048,.148,8300,240,-2.67),
 'horn':(.26,.66,.057,.23,7420,88,-1.6),
 'vnsp':(-.34,.56,.019,.089,7640,165,-1.23),
 'vcsp':(.28,.46,.021,.084,5900,62,-.3),
 'vapl':(.12,.51,.013,.103,7440,88,-1.2),
 'tim':(-.04,.75,.008,.62,7400,35,-.7),
 'bd':(.11,.74,.008,.61,4700,29,-1.12),
 'cym':(-.17,1.04,0,.61,15700,560,-7.1)
}
def prepare():
 meta=json.loads((LIB/'analysed.json').read_text())
 samples={}
 for name,m in meta.items():
  inst=m['instr'];base=m['note']
  if inst in ('piano','harp'):base-=12
  if inst=='tim':base=m['measured'][0]
  if inst in ('piano','harp','glock','vn','va','vc','flute','horn'):
   peak=m['measured'][0]
   correction=min((peak-base-v for v in (0,12,19.0196,24,27.8631,31.0196,33.688,36)),key=abs)
   if abs(correction)<.24:base+=correction*(.4 if inst in ('vn','vc','va','flute','horn') else .82)
  samples[name]={'inst':inst,'base':base,'velocity':m['v'],'start':max(0,m['begin']-.017),'src':m['path'],'sha':m['sha']}
 return samples
class Orchestra:
 def __init__(self):
  self.src=json.loads((LIB/'bank.json').read_text()) if (LIB/'bank.json').exists() else prepare()
  self.rng=np.random.default_rng(67433)
  self.paths={k:zero() for k in table}
  self.instruments={k:[] for k in table}
  for name,m in self.src.items():self.instruments[m['inst']].append(name)
  self.notes=[];self.used={}
 @functools.lru_cache(maxsize=63)
 def sample(self,name):
  m=self.src[name]
  sr,a=read(LIB/name)
  a=a[round(m['start']*sr):]
  a-=a[:int(.84*sr)].mean(axis=0)*.09
  # Robust gain based only on the first sounding part of each sample.
  p=a[:int(.85*sr)]
  e=(p**2).mean(axis=1)
  e=e[:len(e)//441*441].reshape(-1,441).mean(axis=1)
  peak=np.percentile(e,92)**.5
  if m['inst']=='cym':peak=np.max(np.abs(a))*.25
  if m['inst'] in ('glock','piano','bd','tim','harp'):peak=max(peak,np.max(abs(p))*.245)
  a*=.1/max(.00001,peak)
  return a,sr
 def add(self,k,t,n,d,v=1,vel=2,position=None,release=None,attack=0,sw=0,roll=0,choose='',tune=0,extra=0):
  if d<=0 or v<=0:return
  pan0,width,lead,tail,lp,hp,g=table[k]
  if position is not None:pan0=position
  if release is not None:tail=release
  if k=='piano':pan0+=np.clip(.006*(n-65),-.28,.26)
  files=[name for name in self.instruments[k] if choose in name]
  def cost(q):
   m=self.src[q]
   return abs(m['base']-n)+abs(m['velocity']-vel)*(3.8 if k not in ('va','vc','horn') else 2.4)
  name=min(files,key=cost);m=self.src[name];a,sr=self.sample(name)
  ratio=(sr/SR)*2**((n-m['base']+tune)/12) if k not in ('bd','cym') else (sr/SR)*2**(tune/12)
  start=t-lead+extra
  length=min((len(a)-2)/ratio/SR,d+lead+tail)
  ts=grid(length)
  if length<.02:return
  need=min(len(a),int(len(ts)*ratio+8))
  self.used[name]=max(self.used.get(name,0),max(need,int(sr*.91)))
  u=np.arange(len(ts))*ratio
  index=u.astype(np.int32);p=(u-index)[:,None]
  x=a[index]*(1-p)+a[index+1]*p
  env=S(0,max(.0028,attack),ts)*S(length,max(.002,length-min(tail,length*.63)),ts)
  if sw:env*=1+sw*(2*S(0,length*.82,ts)-1)
  if roll:env*=1+.117*np.sin(ts*roll*2*np.pi)
  vol=env*(v*db(g+float(self.rng.uniform(-.48,.48))))
  x=pan(x,pan0,width)*vol[:,None]
  place(self.paths[k],x,start)
  self.notes.append((k,t,n,d,v))
 def mix(self):
  room=ir_room(2.30,.021,345)
  bus=zero();send=zero()
  for k,a in self.paths.items():
   pan0,width,lead,tail,lp,hp,g=table[k]
   x=filt(filt(a,hp,'highpass'),lp)
   level=0.31 if k in ('db','vcsp','tim','bd') else .52 if k in ('harp','flute','piano','glock','horn') else .41
   if k in ('vn','va','vc','horn'):x=delay(x,.0231,.0164,.21)
   if k in ('vn','vnsp'):x-=.13*filt(x,[2350,4100],'bandpass')
   if k in ('vc','piano','horn'):x-=.17*filt(x,[206,385],'bandpass')
   if k in ("vn","vnsp","piano","harp","flute"):x+=.24*filt(x,2900,"highpass")
   bus+=x;send+=x*level
   print(k,round(dbr(x),1),round(max(abs(x.flatten())),2))
  wet=convolve(send,room)
  wet=delay(wet,.259,.378,.154)
  print('direct',dbr(bus),'reverb',dbr(wet))
  mix=bus+wet*.365
  write_midi(self.notes)
  (OUT/'used.json').write_text(json.dumps(self.used,indent=1))
  print('notes',len(self.notes),'sources',len(self.used))
  return mix

