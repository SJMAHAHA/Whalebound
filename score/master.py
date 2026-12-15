"""Stereo final mix. K-weighted gain, restrained bus compression and a linked peak limiter."""
from studio import *
from scipy.ndimage import maximum_filter1d,uniform_filter1d
from scipy.interpolate import PchipInterpolator
def curve(t,points):
 x,y=zip(*points)
 return PchipInterpolator(x,y)(np.clip(t,x[0],x[-1]))
def loudness(v):
 b=np.asarray([[1.53512485958697,-2.69169618940638,1.19839281085285,1,-1.69065929318241,.73248077421585],[1,-2,1,1,-1.99004745483398,.99007225036621]])
 a=signal.sosfilt(b,v,axis=0)
 sub=(a**2).sum(axis=1).reshape(-1,4800).mean(axis=1)
 blocks=np.convolve(sub,np.ones(4)/4,mode='valid')
 v=-.691+10*np.log10(blocks+1e-10)
 absolute=v>-70
 loud=-.691+10*np.log10(blocks[absolute].mean())
 return -.691+10*np.log10(blocks[absolute&(v>loud-10)].mean())
def output(x):
 x=filt(x,26,'highpass')
 # Clear a little space for the whistle of air in the upper midrange.
 x-=.073*filt(x,[216,403],'bandpass')
 x+=.089*filt(x,3900,'highpass')
 m=.5*(x[:,0]+x[:,1]);s=.5*(x[:,0]-x[:,1])
 s=filt(s,90,'highpass')
 x=np.stack((m+s,m-s),axis=1)
 a=np.sqrt(np.maximum(0,uniform_filter1d((x**2).mean(axis=1),sec(.149))))
 env=np.maximum(-27,20*np.log10(a+1e-9))
 over=np.logaddexp(0,(env+17)*.71)/.71
 x*=10**(-over[:,None]*.219/20)
 # 4x interpolated true-peak bound, same gain on both channels.
 def protect(v,peak):
  up=signal.resample_poly(v,4,1,axis=0)
  top=np.max(np.abs(up.reshape(-1,8)),axis=1)
  bound=maximum_filter1d(top,sec(.062))
  reduction=np.minimum(1,peak/(bound+1e-12))
  reduction=uniform_filter1d(reduction,sec(.025))
  reduction=uniform_filter1d(reduction,sec(.022))
  return v*reduction[:,None],np.min(reduction)
 v=x
 for j in range(2):
  v*=db(-14.22-loudness(v))
  v,r=protect(v,.833)
  print('pass',j,'peak attenuation',round(20*np.log10(r),2),'LUFS',round(loudness(v),2))
 print('peak',max(abs(v.flatten())),'correlation',round(float(np.corrcoef(v.T)[0,1]),3))
 return v
def source(k):
 r,x=read(OUT/(k+'.wav'));assert r==SR and len(x)==N
 return x
t=grid()
music=source('score')
# The call and its quieter answer are part of the melody.
whale=source('whales')
motor=source('engine')
air=source('wind')
sea=source('sea')
details=source('details')
spotlight=curve(t,[(0,1.11),(1.941,1.016),(2.713,.974),(3.63,1),(6.21,.997),(7.9,1.022),(8.81,.98),(9.24,.65),
(9.647,1.043),(10.366,.976),(11.3,1.02),(13.15,1.022),(13.82,.977),(15.49,1.004),(16.326,1.015),(18.77,1),(20,.988)])
x=music*spotlight[:,None]
final=(S(.0,.026,t)*S(19.994,19.348,t))[:,None]
x+=(.94*whale+.86*motor+.93*air+.92*sea+1.13*details)*final
mix=output(x)
mix*=S(19.999,19.83,t)[:,None]*S(0,.019,t)[:,None]
write('master.wav',mix)
for a,b in zip([0,2.6,6.1,9.4,13.4,16.1],[2.6,6.1,9.4,13.4,16.1,20]):
 u=mix[sec(a):sec(b)]
 print(round(a,2),round(dbr(u),1),'corr',round(float(np.corrcoef(u.T)[0,1]),3), 'crest',round(20*np.log10(abs(u).max()/rms(u)),2))

