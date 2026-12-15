#pragma once
#define FINALE
T greatPath(float t){
 float lift=track(t,{{-2,-42},{0,-10},{.7,1.6},{1.6,12.44},{2.72,20.7},{4,24.7},{5,25}});
 float pitch=track(t,{{-2,.44},{0,.418},{.7,.35},{1.72,.241},{2.59,.156},{4,.054},{5,.05}});
 float roll=.14f*sinf(t*1.11f)-.023f;
 return {V(29*t,lift,-.86f*t),RY(.082f-.063f*sinf(t*.91f))*RZ(pitch)*RX(roll),92};
}
T soar(float t){
 T wh=greatPath(t);
 float d=track(t,{{-1,-69},{0,-52},{.76,-35.1},{1.84,-18.4},{2.76,-2.4},{4,23.22},{5,47}});
 float l=track(t,{{-1,-6},{0,-7.4},{.7,-9.7},{1.71,-11.18},{2.63,-8.79},{3.4,-5.18},{4,1.85},{5,4}});
 float z=track(t,{{-1,39},{0,36},{1.12,34},{2.38,31.1},{3.4,22.5},{4,14.5},{5,13}});
 float act=.63f*cosf(t*1.75f);
 return {wh.o+V(d,l,z),RY(.05f+.317f*soft(t/4))*RZ(.235f+.08f*cosf(t*1.52f+.4f))*RX(act)};
}
T curtainWhale(float t){
 float pitch=.162f-.105f*S(.17,3.12,t)+.068f*S(2.79,4.3,t);
 return {V(31.8f*t,12.1f+4.01f*t+.77f*sinf(t*1.78f),-4.7f*t),RY(.089f+.061f*soft(t/4))*RZ(pitch)*RX(.06f-.134f*sinf(.95f*t+.93f)),92};
}
T escort(float t){
 T b=curtainWhale(t);
 float x=-37.f+16.71f*t-.34f*t*t;
 float y=6.97f+3.28f*t+2.05f*sinf(t*1.61f-.47f);
 float z=29.8f-3.18f*t;
 return {b.o+V(x,y,z),RY(.156f+.166f*cosf(t*1.63f))*RZ(.167f+.089f*cosf(t*1.63f))*RX(.33f*cosf(t*1.73f+.77f))};
}
void whaleLights(World&o,const Cetacean&b,float bright){
 Random rng{633};
 for(int s:{-1,1})for(int j=0;j<11;j++){
  V a=skyMark(j);
  V p=b.body(a.x,a.y*s,.00055f);
  auto n=b.normal(a.x,a.y*s);
  if(dot(n,o.cam.eye-p)<0)continue;
  float tw=ps(cosf(o.time*2.3f+7*j),9);
  float on=.57f+.66f*tw;
  if(o.shot==4)on+=1.31f*G((o.t-(a.x-.264f)*2.16f-.907f)/.22f);
  V gold=V(1.21,1.01,.64),blue=V(.38,.87,1.21);
  V c=(j%3==0?gold:blue)*bright*on;
  o.g.star(p,c,(.00135f+.00043f*tw)*a.z*b.tr.k,(.86f+tw*1.71f),1,.18f);
 }
 for(int j=0;j<108;j++){
   float x=rng(.029f,.914f),a=rng(.14f,2.04f);
   float tw=ps(cosf(o.time*rng(1.3f,3.7f)+j*6.04f),12);
   float radius=rng(.00043f,.00125f);if(tw<.002f)continue;
   V p=b.body(x,a,.00033f);
   o.g.star(p,V(.39,.82,1.23)*tw*bright,b.tr.k*radius,1.04f,1,.18f);
 }
}
void spindrift(World&o,const Cetacean&b,bool wide){
 auto&g=o.g;
 Random rng{12883};
 int M=wide?1820:3650;
 float life=wide?3.21f:2.37f;
 for(int j=0;j<M;j++){
   float duration=life*rng(.41f,1.01f),u=fract(rng()+o.t/duration);
   float age=u*duration;
   float x=rng(.024f,.959f),a=rng(.22f,2.919f);
   int side=rng()>.71f?-1:1;
   float now=o.t-age;
   T root=wide?curtainWhale(now):greatPath(now);
   Cetacean animal{root,b.t-age,b.phase};
   V pos=animal.body(x,a*side,rng(.0003f,.008f));
   V velocity=root.r*V(rng(-4,13),rng(-1.72f,3.66f)+5.38f*cosf(a),rng(1.71f,5.6f)*side);
   V gravity=Y*(-7.91f);
   pos+=velocity*age+.5f*gravity*age*age;
   float tw=ps(cosf(7.27f*o.time+4.7f*j),6);
   V c=mix(V(.23,.84,1.36),V(1.32,.86,.39),ps(rng(),1.51f));
   float br=(.37f+1.67f*tw)*S(1,.63f,u)*S(0,.083,u);
   float r=rng(.023,.133)*(wide?1.27f:1);
   if(!wide&&now<.2f)br*=S(-.51f,.21f,now);
   if(j%8==0){
    V end=pos+(velocity+gravity*age-X*21.f)*rng(.013,.051);
    g.line(pos,end,c*br,r*.52f,.74f);
   }else g.star(pos,c*br,r,j%23==0?tw*1.39f:0,1.18f,-.18f);
 }
 // Long, tapering threads shed from the outer edges of the tail.
 for(int side:{-1,1})for(int j=0;j<7;j++){
   float offset=rng(.06f,.185f),a=rng(0,TAU);
   int n=58;
   auto ribbon=[&](float u){
    float age=life*u;
    T tr=wide?curtainWhale(o.t-age):greatPath(o.t-age);
    Cetacean q{tr,b.t-age,b.phase};
    V c=q.flukePoint(q.caudal(),q.osc(.957f),side,min(.993f,offset/.183f),.5f).p;
    return c+V(age*8.34f,u*2.62f*sinf(a+u*4.71f+o.time*1.46f)-4.8f*u*u,u*side*4.33f*cosf(a+u*4.18f+o.time*1.17f));
   };
   for(int k=0;k<n;k++){
    float u=k/float(n);
    V v=ribbon(u),w=ribbon(u+1.f/n);
    float energy=ps(1-u,1.34f)*(.68f+.32f*cosf(11*u+a+o.time*2.33f));
    V c=mix(V(.14,.67,.91),V(.81,.71,.25),j%3==0?.92f:.17f);
    float gain=wide?.49f:.31f;
    g.line(v,w,c,.063f+.047f*cosf(a+u*3.1f),gain*energy);
   }
 }
}
void emergeScene(World&o){
 float t=o.t,u=o.s;T root=greatPath(t);
 float angle=track(t,{{0,.49f},{1.12,.306f},{2.55,.090f},{4,-.118f}});
 float radius=track(t,{{0,66},{1.12,79.17f},{2.39,84.87f},{3.2,82.7f},{4,66.8f}});
 float low=track(t,{{0,15.86f},{.68f,16.63},{1.72,16.72},{2.9,13.91},{4,7.34}});
 V from=root.o+V(radius*sinf(angle),-low,radius*cosf(angle));
 V target=root.o+V(-3.3f+10.34f*S(2.18,4.18,t),-1.11f+.43f*t,0);
 float roll=track(t,{{0,-.022f},{.82,-.078f},{2.33,-.021f},{3.57,.066f},{4,.086f}});
 orient(o,1,from,target,77.f-8.1f*soft(u),roll,V(-.19,.21,-1),124,.51,.51);
 o.wsize=root.k;o.ambient=V(.92f,.94f,1);o.air=.00124f;o.haze=col(0x78cbee);
 o.weather=.79f;o.mist=V(.98,.96,1);
 o.sun=norm(V(.747,.52,-1));o.flareDir=norm(V(.748f,-.056f,-1));o.flare=.32f+.31f*cosf(t*.93f);
 o.suncolor=V(1,.724f,.43);
 o.contrast=1.086f;o.saturation=1.052f;o.exposure=.974f;o.bloom=.167f;o.glare=.069f;o.vignette=.155f;
 o.fadeWhite=.96f*(1-S(-.015f,.498f,t));o.veiling=.033f+.154f*(1-S(0,1.28,t));o.warmth=.31f;o.cool=.14f;
 o.shadowOrigin=root.o;o.shadowRadius=57.f;
 o.spell=.43f+.57f*S(.28f,1.71f,t);o.whale=root;
 Cetacean b{root,1.94f+t,.53f};
 b.build(o.g,quality>=2?2:1);whaleLights(o,b,1.02f);spindrift(o,b,false);
 T plane=soar(t);motivate(o,plane,.53f*sinf(t*1.75f),.12f,quality?1:0);
 ribbons(o,soar,1.78f,.62f,2.17f,.46f);
 Random rng{3482};
 for(int j=0;j<10;j++){
  float x=-123+j*36;
  o.puff(V(x,rng(-52,-29),rng(-149,-71)),V(rng(31,62),rng(41,61),rng(32,73)),j%7,.97f,.97f,1.04f,j%2?1:-1);
 }
 o.puff(V(91,-18,-54),V(38,35,36),3,.81f,.98f,1.17f);
 o.puff(V(159,-16,-34),V(24,47,38),0,.96f,1.07f,1.21f);
 for(int i=0;i<9;i++){
  o.puff(V(-53+26*i,rng(-31,-22),rng(-30,8)),V(rng(23,38),rng(18,26),rng(24,36)),(i+4)%7,.88f,.97f,1.07f,i%2?-1:1);
 }
 o.puff(V(6,-27,34),V(28,25,35),2,.97f,1.04f,1.21f);
 o.puff(V(-23,-20,27),V(22,23,32),6,.86f,1.03f,1.17f);
 o.puff(V(53,-18,21),V(23,21,25),0,.93f,1.06f,1.14f,-1);
 o.puff(V(94,-12,42),V(26,23,31),3,.86f,.98f,1.07f);
 o.puff(V(111,1,58),V(31,19,29),4,.77f,1,1.17f,-1);
 o.puff(V(154,2,32),V(25,22,24),5,.96f,1,1.07f);
 o.puff(V(11,-21,52),V(31,21,30),7,.41f,1.1f,1.26f);
 o.puff(V(37,-21,44),V(30,20,29),8,.36f,1.05f,1.24f);
 airSeeds(o,V(67,12,26),V(131,48,49),1170,1.92f,524,1.17f);
}
void reflectedPlane(float t,float u){
 int w=W,h=H;float aspect=A;W=quality>=2?1008:576;H=round(W/ASPECT);A=float(W)/H;
 Buffer b;World o;
 o.time=t+13.4f;o.air=.0f;o.sun=norm(V(.93,.57,.33));o.sky.align(1,-Z);
 V at=V(4.79f-9.62f*soft(u*.93f+.035f),.13f-.39f*sinf(t*2.4f),0);
 V view=V(5.4f,2.37f,18.8f);
 o.cam.aim(view+at,at,64,-.08f);
 T tr{V(0),RY(.18f-.38f*u)*RZ(.011f+.054f*sinf(3*t))*RX(.19f*cosf(t*2.69f))};
 Postplane p{tr,o.time,.31f,0,1,quality?1:0};p.build(o.g);
 b.reset();b.bin(o.g,o.cam);b.draw(o,false);b.draw(o,true);
 for(int i=0;i<W*H;i++){
  V&c=b.img.px[i];if(b.z[i]>0)c=V(.071f+.65f*c.x,.045f+.37f*c.y,.5f);
  else c=0;
 }
 eyeMirror=move(b.img);
 W=w;H=h;A=aspect;
}
void irisScene(World&o){
 float t=o.t,u=o.s;
 reflectedPlane(t,u);
 o.whale=greatPath(4);o.wsize=92;
 float duration=(1-S(.19,.504,t))+.995f*S(.574f,1.02f,t);
 float blink=clamp1(.056f+.944f*duration);
 Cetacean b{o.whale,5.94f+t,.53f,true,blink};
 T e=b.eye(1);
 V from=e*V(.011f-.014f*soft(u),.003f-.006f*u,.067f-.035f*soft(u*.9f+.127f));
 V target=e*V(.0017f-.0032f*soft(u),.001f-.0009f*u,0);
 o.cam.aim(from,target,60.5f-.7f*u,mix(-.142f,.091f,u));
 o.focus=len(from-e*V(.0,.0,.005f));o.focusBlur=.016f;o.aperture=.0011f;
 o.sun=norm(V(.8f,.52f,-.73f));o.haze=col(0x7fabed);o.air=.0047f;
 o.spell=.63f+.37f*S(.43f,1.03f,t);o.blink=blink;
 o.look=V(-.207f+.405f*soft(u*.91f+.057f),-.024f+.118f*sinf(t*1.193f),0);
 o.shadowOrigin=e.o;o.shadowRadius=7.3f;
 o.exposure=1.026f;o.contrast=1.056f;o.saturation=1.035f;o.bloom=.179f;o.glare=.118f;o.vignette=.237f;o.fringe=.85f;
 o.warmth=.29f;o.cool=.17f;
 b.build(o.g,2);
 V glint=e*V(-.00291f,.00278f,.00685f);
 o.flareDir=norm(glint-from);
 o.flare=(.052f+.41f*G((t-1.672f)/.24f)+.51f*G((t-2.83f)/.24f))*blink;
 o.g.star(glint,V(1,.84,.41)*G((t-1.69f)/.20f)*1.4f,.018f,2.71f,1,.15f);
 airSeeds(o,e*V(0,0,.018f),V(5.1,2.11,1.3),133,.177f,747,.49f);
}
void homeScene(World&o){
 float t=o.t,u=o.s;
 T root=curtainWhale(t);
 float az=track(t,{{0,-.427},{.95,-.566},{2.32,-.682},{3.9,-.82}});
 float radius=90.8f+61.f*soft(.081f+.89f*u)+12.4f*u;
 V from=root.o+V(sinf(az)*radius,5.8f+11.1f*soft(u),cosf(az)*radius);
 V at=root.o+V(6.f+16.1f*soft(u),-1.81f+.91f*soft(u),0);
 orient(o,2,from,at,66.5f-3.8f*soft(u),mix(.061f,-.013f,soft(u)),V(.81f,-.063f,-1),98,.479,.47);
 o.haze=col(0xf6b29b);o.air=.00108f;o.weather=.73f;
 o.sun=norm(o.sky.sun()+Y*.31f);
 o.flareDir=o.sky.sun();o.flare=.79f+.29f*G((t-2.54f)/.59f);
 o.suncolor=V(1,.734,.42);o.warmth=.55f;o.cool=.28f;
 o.bloom=.169f;o.glare=.096f;o.exposure=.974f;o.saturation=1.055f;o.contrast=1.084f;o.vignette=.168f;
 o.veiling=.007f+.019f*S(1.32,3.91,t);
 o.wsize=root.k;o.shadowOrigin=root.o;o.shadowRadius=57;o.spell=1;o.whale=root;
 Cetacean b{root,t+7.66f,.21f};
 b.build(o.g,quality>=2?2:1);whaleLights(o,b,1.45f);spindrift(o,b,true);
 T calf{root.o+V(48.17f+3.37f*t,-13.2f+4.22f*t,10.71f-1.27f*t),RY(.066f)*RZ(.21f+.144f*sinf(t*1.77f))*RX(-.19f),34.2f};
 Cetacean a{calf,1.26f*t+3.26f,.191f};a.build(o.g,1);whaleLights(o,a,1.37f);
 T tr=escort(t);
 motivate(o,tr,.812f*cosf(t*1.62f),.12f,quality?1:0);ribbons(o,escort,2.27f,.72f,2.36f,.29f);
 Random rng{2513};
 for(int i=0;i<11;i++){
  o.puff(V(-77+47*i,rng(-63,-35),rng(-222,-126)),V(rng(41,85),rng(32,64),rng(69,126)),i%7,.96f,1.02f,1.15f,i%2?1:-1);
 }
 for(int j=0;j<8;j++){
  o.puff(V(-86+j*47,rng(-43,-21),rng(-67,-17)),V(rng(29,67),rng(21,34),rng(41,73)),(j+3)%7,.91f,.98f,1.03f,j%2?1:-1);
 }
 o.puff(V(-84,-11,-4),V(37,46,32),3,1,.93f,1.09f);
 o.puff(V(-51,-17,13),V(37,29,44),5,.76f,1,1.11f);
 o.puff(V(-41,-11,56),V(45,17,51),2,.73f,.97f,1.02f);
 o.puff(V(66,-17,37),V(38,22,33),0,.84f,.94f,.97f,-1);
 o.puff(V(126,-17,53),V(32,42,45),6,.96f,1.01f,1.13f);
 o.puff(V(138,-3,72),V(42,28,46),2,.91f,.95f,1.06f,-1);
 airSeeds(o,V(22,15,34),V(169,41,109),1580,2.13f,153,.85f);
}

