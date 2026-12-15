"""《循鲸》 original chamber score, 'A Needle for the Sky'."""
from studio import *
orch=Orchestra()
note=orch.add
def piano(t,p,length=1.03,g=.49,vel=1,**extra):
 note('piano',t,p,length,g,vel=vel,**extra)
def pluck(t,p,g=.53,d=.85,side=-.29):
 note('harp',t,p,d,g,position=side)
def run(t,step,ns,g=.55,d=.72,curve=0):
 for i,p in enumerate(ns):
  q=i/max(1,len(ns)-1)
  dt=step*i*(1+curve*(1-q))
  pluck(t+dt,p,g*(.9+.13*math.sin(4.6*q)+.16*(i%3==0)),d,-.46+.51*q)
def bell(t,p,g=.37):
 note('glock',t,p,.83,g,1,release=.78)
def stroke(k,t,p,length,g,vel=2,sw=.05,fade=.11,**more):
 note(k,t,p,length,g,vel,attack=fade,sw=sw,**more)
def stringpad(t,d,ns,g=.43,vel=2,sw=.16,fade=.138):
 # bass, celli, divisi and violins
 for i,p in enumerate(ns):
  if not p:continue
  k=['db','vc','va','vn','vn'][i]
  m=[.87,.95,.67,.55,.48][i]
  stroke(k,t+(.003,.0,.013,.007,.019)[i],p,d-(.042 if i==0 else .0),m*g,vel,sw,fade)
def boom(t,g=1,bass=0):
 if bass:note('tim',t,bass,.46,g*.68,3)
 note('bd',t,0,.52,g,choose='bdrum_f_1' if g>.69 else '3_mp_1',tune=-1.99 if g>.67 else .11)
def shimmer(t,g=.51):
 note('cym',t,0,1.36,g,choose='softmall_p.wav',tune=-1.6)
def phrase(t,dt,mel,flute=.65,pno=.41,strings=0,vel=1):
 for i,(b,n,d,g) in enumerate(mel):
  a=t+b*dt
  if flute:note('flute',a,n,dt*d*.94,g*flute,1,attack=.037,release=.114)
  if pno:piano(a+.003,n,dt*d+.136,pno*g,vel)
  if strings:note('vn',a-.015,n,dt*d+.026,g*strings,vel,attack=.078,release=.144,sw=.091)
# I — the needle. The B–D–F#–E turn reappears in the wind and high strings.
piano(.034,35,1.71,.336)
piano(.068,54,1.61,.31)
pluck(.084,59,.27,1.3)
stringpad(.12,2.26,[35,54,57,62,0],.171,1,.65,.48)
for i,(t,n,v) in enumerate([(.183,71,.65),(.641,74,.42),(.935,78,.57),(1.224,76,.39),(1.569,81,.67)]):
 piano(t,n,1.12 if i==4 else .78,v)
 bell(t+.011,n+12,v*(.56 if i==4 else .36))
pluck(.82,54,.18,.67)
pluck(1.41,64,.22,.69)
pluck(1.567,69,.34,.93)
piano(1.608,50,1.32,.42)
stroke('vc',1.52,52,1.09,.33,1,.54,.28)
stroke('vn',1.71,69,.98,.19,1,.43,.23)
run(2.107,.081,[45,52,59,64,69,71],.33,.37,.22)
# II — outside, 2 bars of flight. Delicate, irregular harp against the pistons.
beat=.4375
for i,(bass,cell,va,top,arp) in enumerate([
 (31,50,59,66,[43,50,57,59,62,66,71,69]),
 (33,52,61,69,[45,52,57,61,64,71,76,73])]):
 t=2.60+beat*i*4
 stringpad(t,1.66,[bass,cell,va,top,0],.484,1,.178)
 piano(t,bass+12,1.1,.51,2)
 stroke('horn',t+.06,va-12,1.43,.264,1,.37,.152)
 for j,n in enumerate(arp):
  q=t+.5*j*beat
  gain=[.69,.44,.49,.37,.58,.41,.48,.31][j]
  pluck(q,n,gain,.53)
  if j in (0,2,3,5,6):note('vapl',q+.012,va+(0 if j!=3 else 3 if i==0 else 3),.15,gain*.54)
  if j in (0,1,3,4,6,7):
   note('vcsp',q-.008,[bass+12,cell,cell,bass+12,cell,cell,bass+12,cell][j],.132,gain*.677,1 if j%4 else 2)
  if j in (0,3,4,7):note('vnsp',q-.002,top,.151,.24 if j else .37,1)
 boom(t,.59,bass+12)
 if i:boom(t+beat*2.5,.226)
phrase(2.6,beat,[(0,71,1.31,1),(1.5,74,.48,.78),(2,78,.94,.91),(3,76,.54,.82),(3.5,74,.47,.66),
 (4,73,.95,.89),(5,76,.46,.66),(5.5,81,1.21,1),(6.91,79,.56,.68),(7.5,76,.52,.72)],.587,.471,.303)
shimmer(2.591,.61)
bell(3.478,90,.238)
bell(5.014,93,.257)
stroke('vc',4.787,57,.62,.23,1,.21)
stroke('vc',5.433,59,.59,.24,1,.22)
# III — through the cloud corridor. Four rising harmonies moving toward silence.
b=.4125
for j,(bass,fifth,mid,hi,ar) in enumerate([
 (30,49,57,64,[54,57,61,64]),
 (35,54,62,69,[59,62,66,69]),
 (31,50,59,66,[59,62,66,71]),
 (33,52,62,69,[57,64,69,71])]):
 t=6.10+2*b*j
 d=.772 if j<3 else .462
 stringpad(t,d,[bass,fifth,mid,hi,0],.486+.061*j,2,.11,.087)
 stroke('horn',t,fifth,d,.427+.048*j,2,.22,.106,release=.18)
 for i in range(4 if j!=3 else 2):
  a=t+i*b*.5
  accent=[.75,.42,.66,.51][i]*(1+.071*j)
  note('vcsp',a,bass+12 if i!=2 else fifth,.137,.73*accent,2)
  note('vnsp',a+.008,ar[(i+1)%4],.139,.58*accent,2)
  note('vnsp',a+.092,ar[3] if i%2==0 else ar[1],.084,.38*accent,1)
  pluck(a+.01,ar[i],.42,.34)
  if i==0 or i==3:piano(a,ar[i],.46,.48*accent,2)
 boom(t,.64+.045*j,bass+12)
 if j<3:boom(t+1.47*b,.246)
phrase(6.1,b,[(0,78,1.38,.77),(1.5,76,.51,.68),(2,74,1.32,.74),(3.5,73,.46,.66),(4,74,.96,.81),(5,78,.94,.83),(6,81,.69,.87)],.323,.424,.579,2)
note('cym',6.45,0,2.13,.42,choose='roll2_',attack=.3,sw=.8,release=.35)
timing=[8.58,8.705,8.809,8.891,8.974]
for n,t in zip([64,69,71,76,81],timing):pluck(t,n,.31+.07*(n-64)/17,.212)
# IV — the lift. Broad D major sonority, a bass inversion and answering horns.
stringpad(9.48,1.87,[38,45,54,64,69],.685,2,.181,.243)
stringpad(11.41,1.87,[33,52,61,64,71],.56,2,.04,.139)
stroke('horn',9.55,50,1.71,.735,2,.138,.196)
stroke('horn',9.71,57,1.49,.437,2,.157,.18,position=-.16,tune=.035)
stroke('horn',11.41,52,1.74,.62,2,.131,.145)
stroke('horn',11.478,57,1.63,.36,2,.047,.21,position=-.21)
stroke('vc',10.506,54,.465,.37,2,.05,.08)
stroke('vc',11.006,55,.396,.331,2,.05,.08)
piano(9.58,38,1.76,.68,2)
piano(9.613,57,1.053,.59,2)
piano(9.659,66,1.23,.482,2)
piano(11.404,45,1.21,.658,2)
piano(11.45,57,1.13,.43,2)
piano(11.477,64,1.18,.41,2)
run(9.422,.069,[38,45,54,57,62,66,69,76,78,81,86],.63,1.316,.15)
run(11.401,.132,[45,52,57,61,64,69,71,76],.479,.76)
boom(9.646,1,50);shimmer(9.77,1.05)
boom(11.419,.46,45)
phrase(9.524,.5,[(0,78,1.54,1.03),(1.52,76,.48,.76),(2,74,1.25,.87),(3.31,69,.66,.69),
 (3.89,76,1.36,1),(5.25,73,.74,.74),(6,71,1.21,.795),(7.21,69,.49,.58)],.418,.52,.82,2)
bell(9.736,90,.349)
bell(11.489,88,.267)
# V — a moment suspended in the iris.
stringpad(13.263,1.68,[35,54,57,62,0],.262,1,-.29,.23)
stroke('vc',13.496,50,1.039,.291,1,-.16,.105)
piano(13.442,47,1.23,.463)
piano(13.513,54,.946,.39)
piano(13.59,62,.793,.29)
pluck(14.087,71,.47,.837)
piano(14.13,71,.844,.55)
piano(14.504,74,.87,.52)
piano(14.918,78,.938,.59)
bell(15.077,90,.365)
piano(15.24,76,.553,.445)
stringpad(14.845,1.155,[33,52,62,69,0],.29,1,.62,.214)
stroke('horn',15.271,52,.822,.299,1,.76,.184)
run(15.617,.079,[45,52,57,62,64,69],.39,.663,.13)
# VI — answer from the smaller traveller. A widening IV–V–I cadence.
for i,(t,d,bass,vc,va,vn,up) in enumerate([(16.099,.96,31,50,59,66,69),(17.106,.82,33,52,61,64,71),(17.961,1.67,38,45,54,64,69)]):
 stringpad(t,d,[bass,vc,va,vn,up],[.622,.521,.58][i],2,[.12,.054,-.31][i],.113)
 stroke('horn',t+.009,[55,57,50][i],d,[.569,.498,.51][i],2,-.1,.096)
 piano(t,bass+12 if i!=2 else 38,d,.619,2)
 piano(t+.036,va,d,.47,2)
 boom(t,[.73,.367,.666][i],[43,45,50][i])
run(16.101,.112,[43,50,54,59,62,66,71,74],.532,.82)
run(17.119,.109,[45,52,57,61,64,69,73,76],.471,.753)
run(17.985,.077,[38,45,54,57,62,66,69,74,81],.553,.975,.08)
phrase(16.109,.5,[(0,71,.64,.87),(.68,74,.48,.81),(1.24,78,.79,.94),(2.02,76,1.44,.93),
 (3.70,74,2.14,1.04)],.456,.56,.702,2)
shimmer(16.11,.62)
bell(16.737,90,.246)
bell(17.962,86,.29)
piano(18.455,81,.85,.426,1,release=.547)
pluck(18.647,86,.266,.77,.38)
music=orch.mix()
t=grid()
arc=window(t,[ (0,.86),(1.15,1),(2.36,.95),(2.64,1),(6.18,1),(8.36,1.03),(8.86,.97),(9.19,.44),(9.48,.47),(9.73,1.05),(10.3,1.15),(12.91,1.01),(13.48,.79),(14.12,.91),(15.72,1),(16.21,1.12),(18.22,1.16),(19.75,.87)])
arc*=S(0,.09,t)*S(19.996,19.15,t)
music*=arc[:,None]
music=norm(music,.125)
print('score rms/peak',dbr(music),np.max(abs(music)))
write('score.wav',music)

