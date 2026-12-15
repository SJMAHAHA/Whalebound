"""Original synchronised effects for Whalebound – tuned physical models and Foley synthesis."""
from studio import *
from scipy.interpolate import PchipInterpolator
from scipy.ndimage import maximum_filter1d, uniform_filter1d
rng=np.random.default_rng(3309)
T=grid()
mech=zero();chimes=zero();wind=zero();radial=zero();whales=zero();drop=zero();sea=zero();foley=zero()
def shape(t,keys):
 x,y=zip(*keys)
 return PchipInterpolator(x,y)(np.clip(t,x[0],x[-1]))
def wn(t):
 return rng.standard_normal(len(t))
def noiseband(t,lo,hi):
 return norm(filt(wn(t),[lo,hi],'bandpass'))
def gain(x):
 return 10**(x/20.)
def stereo(x,p):
 return pan(x,p)
def event(bus,t,x,peak,side=0):
 place(bus,pan(makeup_peak(x,peak),side),t)
def gauss(t,center,width):
 return np.exp(-.5*((t-center)/width)**2)
def reso(t,f,bright,decay=.25,air=0.):
 a=np.zeros_like(t)
 for i,(ratio,w,rate) in enumerate(bright):
  hz=f*ratio
  if hz>19500:continue
  phase=rng.uniform(-1.56,1.56)
  a+=w*np.exp(-t/(decay*rate))*np.sin(tau*hz*t+phase+air*.007*sine(t,hz*1.986))
 return a
def ratchet(time,pitch,g,side=0,longer=1):
 t=grid(.142*longer)
 a=reso(t,pitch,[(1,.76,1),(2.161,.38,.84),(3.12,.52,.5),(4.7,.25,.17),(6.47,.14,.14)],.0137*longer)
 a+=.79*noiseband(t,800,9400)*np.exp(-t*760/longer)
 a+=.66*noiseband(t,260,1900)*np.exp(-t*208/longer)+.29*noiseband(t,1390,6700)*gauss(t,.009,.0016)
 a*=S(0,.00034,t)*S(t[-1],t[-1]-.012,t)
 event(mech,time,a,g,side)
def glint(time,n,level,side,decay=.61):
 t=grid(decay*3.4)
 particle=reso(t,hz(n),[(1,.92,1),(1.004,.34,.64),(2.01,.28,.47),(2.752,.071,.21),(4.089,.094,.29),(5.19,.07,.14)],decay*.62,2.2)
 particle+=.08*noiseband(t,2700,9400)*np.exp(-t/.0097)
 particle*=S(0,.0026,t)*S(t[-1],t[-1]-.12,t)
 event(chimes,time,particle,level,side)
# The escapement accelerates and then makes two diminishing contact sounds.
ratchet(.094,832,.088,-.081)
ratchet(.289,1262,.051,-.12)
ratchet(.405,728,.107,-.11)
for j in range(23):
 x=j/23.
 t=.494+.857*(.5+.5*np.sign(x-.5)*abs(2*x-1)**1.44)
 ratchet(t+rng.uniform(-.003,.003),900+rng.uniform(-184,199)+x*336,.022+.027*abs(2*x-1)+.016*(j%4==0),-.156+.28*x,.71)
for t,p,g,panoff,l in [(1.404,526,.172,.186,1.39),(1.497,873,.095,.21,1.23),(1.614,1124,.067,.26,1.17),(1.757,1324,.039,.32,.76)]:
 ratchet(t,p,g,panoff,l)
glint(.644,86,.027,-.22)
glint(1.538,81,.089,.16,.87)
glint(1.613,88,.049,.34,.66)
glint(1.728,93,.054,.17,.57)
glint(1.914,100,.021,.43,.63)
glint(2.127,102,.012,.67,.41)
# Occasional resonance of the braced wings.
for t in (2.819,4.512,5.755,6.224,7.59,8.31):
 ratchet(t,301+rng.uniform(-32,32),.041,rng.uniform(-.43,.42),1.54)
# Nine cylinders, two revolutions per cycle. Pressure impulse train plus rattling exhaust,
# with the roughness common to a four-stroke radial at part throttle.
def motor(t):
 rpm=shape(t,[(0,1341),(.92,1306),(1.55,1357),(2.36,1506),(2.646,1910),(3.46,1963),(4.71,1855),(5.78,1678),
    (6.19,1664),(7.4,1879),(8.69,2110),(9.26,1773),(9.7,1558),(11.8,1703),(12.97,1566),(13.58,1298),(16,1497),(17.91,1423),(20,1035)])
 rpm+=11*sine(t,7.9)+17*sine(t,1.46)+7.4*norm(filt(wn(t),17))
 cycles=np.cumsum(rpm)/(120*SR)
 phase=cycles*9
 blade=cycles*4
 c=phase-np.floor(phase)
 index=np.floor(phase).astype(int)
 impulse=(np.exp(-c*10.7)-np.exp(-c*43.1))*(1+.16*sine(cycles,2)+.095*rng.standard_normal(index[-1]+1)[index])
 pulse=filt(impulse,[51,760],'bandpass')
 spark=norm(filt(pulse,[241,1241],'bandpass'))*.137
 valve=noiseband(t,90,650)*(.23+.7*np.exp(-c*7.6))
 turbulence=noiseband(t,520,2660)*(.39+.4*np.cos(tau*blade))
 roar=(norm(pulse)*.65+.117*valve+.165*norm(valve)+.13*turbulence+spark)
 roar+=.51*np.sin(tau*blade+.16*np.sin(tau*cycles*2))+.245*np.sin(tau*2*blade+.54)
 roar+=.41*np.sin(tau*cycles*6)+.308*np.sin(tau*cycles*3)
 return norm(filt(np.tanh(roar*.79),34,'highpass'))
engine=motor(T)
engamp=shape(T,[(0,.0185),(1.41,.0135),(2.31,.021),(2.569,.032),(2.76,.079),(3.28,.058),(4.42,.041),
 (5.19,.031),(5.93,.039),(6.106,.056),(6.71,.034),(7.72,.041),(8.02,.033),(8.69,.055),(9.13,.0083),(9.365,.0016),
 (9.88,.0023),(10.65,.011),(11.37,.0151),(12.27,.021),(12.99,.018),(13.48,.0022),(14.62,.0038),(15.94,.0096),
 (16.13,.024),(16.9,.014),(17.93,.0081),(19.84,.0021)])
where=shape(T,[(0,0),(2.34,.061),(2.86,.34),(3.86,.12),(4.83,.04),(5.7,-.046),(6.2,-.073),(7.34,.082),(8.06,-.091),(9.16,.08),
(9.94,-.63),(11.4,-.35),(13.275,.46),(13.537,-.11),(15.83,.28),(16.21,-.37),(18.28,.09),(20,.21)])
cabin=(1-S(2.39,2.733,T))*.92+S(9.01,9.31,T)*(1-S(10.31,11.1,T))*.99+S(13.31,13.59,T)*(1-S(15.74,16.19,T))*.98
engine=(1-cabin)*engine+cabin*filt(engine,254)
radial=stereo(engine*engamp,where)
radial=delay(radial,.024,.045,.118)
# Round stereo air with movement through several resonant bands.
def windbed(t,offset):
 low=noiseband(t,41,226);mid=noiseband(t,277,836);hi=noiseband(t,780,4240)
 v=norm(filt(wn(t),2.7))
 m=.92+.14*sine(t,.941,offset)+.15*sine(t,1.622,offset+.39)+.062*v
 return norm(low*.61+.51*mid*m+(.30+.04*sine(t,4.77,offset))*hi*m**1.3+.203*noiseband(t,3710,11300)*m)
aircurve=shape(T,[(0,.0087),(1.19,.0057),(2.38,.011),(2.73,.023),(3.89,.019),(5.36,.014),(6.08,.027),
(6.48,.018),(7.35,.032),(7.71,.026),(8.5,.037),(9.004,.022),(9.214,.0042),(9.56,.0113),
(9.87,.0321),(10.4,.021),(11.36,.015),(12.96,.024),(13.38,.019),(13.63,.0047),(14.86,.0036),
(15.92,.008),(16.11,.021),(16.78,.018),(18.73,.011),(19.94,.0038)])
wind=pan(np.stack([windbed(T,.11),windbed(T,1.24)],axis=1),.041*sine(T,.91),.92)
wind=(wind*aircurve[:,None])
wind*=1-.62*cabin[:,None]
# Four-band Doppler swishes, with separate camera-side reflections.
def sweep(bus,center,span,level,lr,pitch,depth=.26,reed=.17):
 t=grid(span*2.8)
 z=(t-1.23*span)/span
 p=np.tanh(z*2.51)*lr
 intensity=np.exp(-3.6*np.square(np.where(z>0,z*.81,z*1.39)))
 rush=noiseband(t,71,440)*.61+noiseband(t,293,1920)*.49+noiseband(t,1200,5790)*(.215+.137*np.exp(-9*z*z))
 x=osc(pitch*(1-depth*np.tanh(z*2.84)))*reed+osc(pitch*2.47*(1-.31*np.tanh(z*3.14)))*reed*.47
 a=norm((rush+x))*intensity*level
 place(bus,pan(a,p),center-span*1.23)
for args in [(2.577,.465,.037,.71,239),(3.34,.288,.022,-.66,483),(4.258,.31,.019,.39,561),
  (5.093,.54,.023,-.58,426),(6.109,.367,.032,.65,285),(6.76,.33,.021,-.62,605),(7.59,.45,.037,.69,183),
  (8.32,.43,.023,-.67,445),(8.914,.281,.034,.23,705),(10.82,.751,.021,-.488,242),(12.593,.611,.025,.61,193),
  (13.369,.279,.023,.74,182),(15.301,.413,.011,.34,438),(16.139,.572,.029,-.439,215),(17.64,.48,.019,.59,430)]:
 sweep(wind,*args)
# Bracing-wire song, dying as the cloud canopy closes overhead.
freq=shape(T,[(0,428),(2.48,573),(2.75,671),(3.92,582),(5.85,536),(7.52,616),(8.96,875),(10.2,561),(13.6,479),(20,662)])
f=osc(freq*(1+.003*sine(T,5.981)))+.32*osc(freq*1.402)
where2=.47*sine(T,.42)
wind+=pan(f*.077*aircurve*(1+S(6.4,8.75,T)*(1-S(8.79,9.22,T))),where2)
# Water under the air. Voiced glissandi with moving resonant maxima, pitched breaths,
# nonlinear onsets and quieter inharmonic sidebands.
def song(start,length,path,amp,side=0,vib=.022,timbre=1.0):
 t=grid(length)
 u=t/length
 center=shape(u,list(zip(np.linspace(0,1,len(path)),path)))
 fine=vib*(.59*sine(t,4.12,.73)+.31*sine(t,6.3,.91)+.51*norm(filt(wn(t),12.1)))
 f=center*(1+fine)
 basephase=np.cumsum(f)*tau/SR
 voicing=np.zeros_like(u)
 F1=(327+94*np.sin(3.12*u+.32))*timbre
 F2=(661+214*np.sin(4.21*u-.51))*timbre
 for k in range(1,15):
  a=(.21+1.14*gauss(f*k,F1,103)+.55*gauss(f*k,F2,93)+.15*gauss(k*f,F2*2.1,243))/k**.86
  if k==1:a+=.371
  if k==2:a+=.077
  ph=k*basephase+float(rng.uniform(0,tau))+.141*sine(t,4.52+k*.071)
  voicing+=np.sin(ph)*a
 voice=voicing+.073*osc(f*.501+.416)+.059*osc(f*1.991)
 voice+=noiseband(t,216,1210)*(.031+.083*S(.37,.1,u)+.053*S(.58,.95,u))
 voice*=shape(u,[(0,.005),(.14,.44),(.27,.84),(.43,1.04),(.53,.75),(.69,.71),(.87,.365),(1,.0)])
 voice*=S(.0,.061,u)*S(1,.92,u)
 voice=norm(filt(voice,2610))
 place(whales,stereo(voice*amp,side+.15*(2*u-1)),start)
song(1.181,1.35,[96,118,147,145,118,94],.0074,.09,.029)
song(7.249,1.77,[61,66.7,82,96,86.93,68,55],.013,-.23,.031,.92)
song(9.416,3.42,[61.6,72.1,109.64,146.81,149.35,136.1,113.19,110.05,81.8,72.4],.049,.015,.021,1.036)
song(10.277,1.61,[275,290.46,329.04,371.4,323.3,293.61,291.2],.0094,.21,.016,1.32)
song(13.492,2.31,[68.45,82.37,111.1,147.6,149.1,143.1,119.14,110.1,93.1],.0389,-.089,.024,1.07)
song(16.399,2.421,[152.6,171.2,220.9,246.94,242.1,220.4,178.2,148.1],.0201,.34,.03,1.47)
song(17.18,2.103,[92.2,111.2,113,97.8,74.1,73.46],.0135,-.319,.019,.956)
# Star droplets and the rolling bow wave of the animal.
def surge(center,width,level,side=0):
 t=grid(width*3.5)
 q=(t-width*1.16)/width
 env=np.exp(-np.square(np.where(q>0,q*1.32,q*2.19)))
 rumble=noiseband(t,33,102)
 air=noiseband(t,207,1422)+noiseband(t,1000,6400)*.428
 swell=osc(58.71-25.6*np.tanh(1.5*q))*.64
 y=(rumble*.68+swell+air*(.331+.19*env))*env
 place(sea,pan(level*y,side),center-width*1.16)
surge(7.583,.612,.028,-.08)
surge(8.73,.44,.031,.11)
surge(9.658,.846,.068,-.12)
surge(11.357,.81,.034,.18)
surge(12.64,.63,.032,.34)
surge(13.485,.27,.022,-.19)
surge(16.161,.69,.04,.071)
surge(18.49,.89,.024,-.17)
for start,span,count,level in [(7.67,.67,27,.48),(9.716,3.71,408,.97),(13.39,1.71,71,.42),(16.16,3.47,196,.63)]:
 for _ in range(count):
  phase=rng.random();t=grid(rng.uniform(.022,.107))
  f=2.**rng.uniform(8.85,12.19)
  env=S(0,.0008,t)*np.exp(-t/(.0033+.21*t[-1]))*S(t[-1],t[-1]*.61,t)
  a=osc(f*(1+.451*smooth(t/.012)))+.26*osc(f*(2.43+.17*smooth(t/.017)))+.28*wn(t)
  event(drop,start+span*phase,a*env,rng.uniform(.001,.014)*level*(1.18-phase*.62),rng.uniform(-.91,.91))
for t,f,k,p in [(7.891,90,.023,-.29),(8.09,93,.032,.067),(8.508,95,.036,.37),(8.86,100,.041,.1),
  (10.46,86,.046,-.14),(10.68,90,.055,.03),(10.941,93,.051,.31),(11.219,97,.032,.42),(11.49,100,.023,.55),
  (12.32,88,.031,-.387),(13.189,81,.031,.616),(14.15,83,.033,-.12),(15.051,90,.061,.09),
  (15.269,95,.036,.31),(15.409,102,.029,.56),(16.284,86,.029,-.53),(16.794,90,.029,.53),
  (17.03,93,.033,.44),(18.48,93,.029,.15),(18.643,98,.037,.26)]:
 glint(t,f,k,p,rng.uniform(.268,.69))
# A gliding spark crosses the upper wing and leads the camera into the clouds.
q=grid(1.25)
freq=shape(q,[(0,659.25),(.29,880.0),(.68,987.76),(.99,1318.5),(1.25,1108.73)])
shimmer=(osc(freq)+.36*osc(2.006*freq)+.14*osc(3.201*freq))
spark=shimmer*S(.011,.27,q)*S(1.241,.742,q)*(.49+.39*sine(q,1.69,.9))
event(chimes,5.003,spark,.019,.64*np.tanh(4.9*(q-.579)))
glint(5.172,88,.033,-.59,.44)
glint(5.777,93,.022,.409,.39)
glint(6.387,97,.017,-.167,.37)
glint(7.137,90,.023,.294,.38)
# Wingbeat and eyelid pass
sweep(foley,13.856,.22,.0135,-.24,291,.26,.073)
sweep(foley,14.215,.34,.012,.43,316,.21,.04)
# Physical space: a dry cockpit, distant airy reflections, and a long bass decay.
mech=mech+convolve(mech,ir_room(.46,.007,41))*.248
chimes=delay(chimes,.197,.283,.172)
chimes=chimes+convolve(chimes,ir_room(1.76,.012,55))*.378
whales=delay(whales,.346,.281,.241)
whales=whales+convolve(whales,ir_room(3.84,.047,513))*.27
drop+=convolve(drop,ir_room(1.83,.033,213))*.29
foley+=mech+chimes+drop
for name,x in [('clock',mech),('chimes',chimes),('water',drop),('wind',wind),('engine',radial),('surge',sea),('whale',whales)]:
 print(name,'RMS',round(dbr(x),2),'Peak',round(np.max(np.abs(x)),3))
fx=foley+wind+radial+sea+whales
fx*= (S(0,.023,T)*S(19.992,19.03,T))[:,None]
write('foley.wav',fx)
for name,x in [('whales',whales),('wind',wind),('engine',radial),('sea',sea),('details',foley)]:
 write(name+'.wav',x)
print('effects',dbr(fx),np.max(abs(fx)))

