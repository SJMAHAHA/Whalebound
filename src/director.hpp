#pragma once
#include "postplane.hpp"
#include "light.hpp"
#include "atmosphere.hpp"
#include "film.hpp"
constexpr int FPS=60,END=1200;
constexpr int cut[]={0,156,366,564,804,966,1200};
int shotAt(int f){
 return clamp(int(upper_bound(cut,cut+7,f)-cut),1,6);
}
float lerpKeys(float t,initializer_list<Key> k){return track(t,k);}
float jitterCam(float t,float h=0){return sinf(t*21.3f+h)*.32f+.32f*sinf(t*12.5f+h*1.23f)+.24f*sinf(t*37.1f+h*5.4f)+.12f*sinf(t*69.4f);}
void orient(World&o,int sky,V eye,V at,float fov,float roll,V aim,float pan,float x=.5f,float y=.5f){
 o.cam.aim(eye,at,fov,roll);o.focus=len(eye-at);
 o.sky.align(sky,aim,pan,x,y);o.sky.pan=pan*RAD;
}
void motivate(World&o,T tr,float roll,float elev,int lod,float k=1){
 o.plane=tr;Postplane plane{tr,o.time,roll,elev,k,lod};plane.build(o.g);
 if(o.shadowRadius>0){o.otherOrigin=tr.o;o.otherRadius=5.6f*tr.k;}
 else{o.shadowOrigin=tr.o;o.shadowRadius=5.6f*tr.k;}
}
// Persistent, tapered trails. Each point belongs to the path of the emitting wing tip.
template<typename F> void ribbons(World&o,F path,float span,float alpha,float thick=1,float light=.48f){
 auto&g=o.g;
 for(float side:{1.f,-1.f}){
  for(int n=0;n<2;n++){
   int N=42;
   auto p=[&](float u){
    T tr=path(o.t-u*span);
    V tp=tr*V(.257,1.372,side*(4.917-n*.049f));float t=o.time-u*span;
    tp.y+=u*(.37f*sinf(t*8.4f+side)+.82f*u+.18f*n);
    tp.z+=u*(side*.72f*u+.43f*cosf(12.48f*t)+.19f*n);
    return tp;
   };
   int a=0;
   for(int j=0;j<=N;j++){
    float u=float(j)/N;V pt=p(u);
    V dir=norm(p(u+.001f)-pt);
    V right=unitcross(dir,o.cam.eye-pt);
    float w=thick*(n?.012f+.072f*u:.014f+.095f*u);
    int i=g.add(pt-right*w,o.cam.up,V(u,0));
    int h=g.add(pt+right*w,o.cam.up,V(u,1));
    V c=mix(V(1.08f,1.02f,.88f),V(.65f,.90f,1.18f),light);
    if(j)g.quad(i-2,i-1,h,i,{TINT,c,alpha*(n?.33f:.82f)*ps(1-u,1.32f),0,1});
   }
  }
 }
}
void airSeeds(World&o,V origin,V range,int count,float w,uint seed,float strength=1.f){
 Random rng{seed};
 for(int j=0;j<count;j++){
  V p=origin+V(rng(-1,1),rng(-1,1),rng(-1,1))*range;
  float a=rng(0,TAU),t=o.time,s=rng(.3,1.2);
  p.y+=s*(.38f*sinf(t*.7f+a)+.19f*sinf(t*1.87f+a));
  p.z+=s*(.16f*sinf(t*1.4f+a));
  V c=mix(V(.37,.81,1.28),V(1.25,.83,.36),rng());
  float radius=rng(.012f,.066f);
  float glow=.25f+.74f*ps(cosf(a+t*2.77f),4);
  o.g.star(p,c*glow*strength,radius*w,rng()>.918f?1.15f:0,1.1f,.14f);
 }
}
void compassScene(World&o){
 float t=o.t,u=o.s;
 o.sun=norm(V(.68f+.17f*sinf(t),.64f,.49f));
 o.air=0;
 float advance=.14f*u+.86f*soft(.93f*u+.023f);
 float k=jitterCam(t,.7);
 V eye(-1.48f+2.205f*advance,-.89f+.75f*advance,3.958f-1.935f*advance);
 V look(-.177f+.565f*advance,-.015f+.378f*advance,0);
 eye+=V(.006f*k,.006f*jitterCam(t,3),.004f*k);
 look+=V(.002f*k,.002f*jitterCam(t,3),0);
 o.cam.aim(eye,look,52.f,mix(.151f,-.162f,advance)+.0028f*k);
 o.shadowRadius=2.48f;
 o.spell=S(1.51f,1.84f,t);
 o.focus=len(eye-(look+Z*.038f));
 o.focusBlur=.037f;
 o.aperture=.0020f;
 o.contrast=1.061f;o.saturation=1.029f;o.bloom=.172f;o.glare=.108f;
 o.grain=.0082f;o.exposure=.978f;o.vignette=.28f;
 o.flareDir=norm(V(.57f,.63f,.03f)-eye);
 o.flare=.23f*G((t-.86f)/.54f)+.17f*G((t-1.76f)/.178f);
 o.fringe=.84f;
 FlightDeck d{t};d.build(o.g);
 Random rng{411};
 for(int i=0;i<125;i++){
  V p=V(rng(-2,2),rng(-1.41f,1.23f),rng(.3f,1.21f));
  float a=rng(0,TAU);
  p+=V(.032f*t+.040f*sin(t*2+a),.081f*t+.013f*cos(1.71f*t+a),.05f*sin(t*.85f));
  float bright=G((p.x-.41f*p.y+1.6f-1.34f*t)/.43f);
  o.g.star(p,V(1,.71,.29)*(.083f+.33f*bright)*(.76f+.24f*sinf(3*t+a)),rng(.0015f,.006f));
 }
}
// A small will-o'-the-wisp appears ahead of the plane. Its trail lies in world
// coordinates so its suspended droplets peel away along the flight path.
template <typename F> void messenger(World&o,F path,float duration,float energy,float scale){
 if(energy<.00001f)return;
 auto&g=o.g;float t=o.t;
 V now=path(t);float p=.75f+.25f*cosf(o.time*9.54f);
 float r=.116f*scale;
 V hot(1.15f,.78f,.31f),cold(.15f,.82f,1.39f);
 g.star(now,cold*(.53f*energy),r*3.19f);
 g.star(now,hot*(2.24f*energy),r*(.78f+.31f*p),1.73f+.67f*p,1,.147f);
 g.star(now,cold*(1.47f*energy),r*.824f,.793f,1,.87f);
 Random rng{235};
 for(int j=0;j<3;j++){
  auto position=[&](float u){
    float x=t-u*duration;
    float a=x*12.6f+j*2.095f+u*2.37f;
    return path(x)+V(-.03f,.123f*sinf(a),.204f*cosf(a))*sqrtf(u)*scale;
  };
  for(int i=0;i<43;i++){
    float u=i/43.f;
    V c=mix(cold,hot,j==0?.87f:.14f);
    float b=ps(1-u,2.43f)*energy;
    g.line(position(u),position((i+1.f)/43.f),c,(.014f+.019f*(1-u))*scale,.51f*b);
  }
 }
 for(int j=0;j<116;j++){
  float u=fract(t/duration+rng()),a=rng(0,TAU)+1.2f*u;
  V pos=path(t-u*duration)+V(-.049f*u,rng(.04,.83)*sinf(a),rng(.09,1.08)*cosf(a))*sqrtf(u)*scale;
  float b=energy*sq(1-u)*(.71f+.48f*sinf(a+o.time*4.6f));
  g.star(pos,mix(hot,cold,rng())*b,scale*rng(.009f,.035f),j%9==0?.87f:0);
 }
}
T dogleg(float t){
 float u=t/3.5f;
 V body(43.f*t,1.38f+.85f*sinf(2.21f*t+.12f)-1.4f*u+.58f*sq(u),-.83f*sinf(t*.88f)-1.24f*t);
 float bank=track(t,{{0,.086},{.65,-.21},{1.51,.09},{2.46,.32},{3,.06},{3.5,-.405}});
 float pitch=.035f+.072f*cosf(t*2.03f)-.112f*S(2.92,3.63,t);
 return {body,RY(.041f+.043f*sinf(1.9f*t))*RZ(pitch)*RX(bank)};
}
void flightScene(World&o){
 float t=o.t,u=o.s;
 T tr=dogleg(t);V body=tr.o;
 float drift=soft(.89f*u+.051f);
 float yaw=mix(.911f,-.445f,drift);
 float radius=track(t,{{0,7.15},{.91,10.21},{1.94,12.65},{2.94,12.72},{3.5,10.68}});
 float lift=track(t,{{0,-.51},{.85,.41},{1.6,1.02},{2.42,.04},{2.95,.83},{3.5,2.12}});
 V from=body+V(radius*sinf(yaw),lift,radius*cosf(yaw));
 V at=body+V(mix(1.21f,-.91f,soft(u*1.74f))+.61f*S(2.39,3.5,t),.01f+.38f*sinf(t*1.2f)-.18f*soft(u),0);
 V shake(.006f*jitterCam(t),.014f*jitterCam(t,1.72f),.011f*jitterCam(t,2.4f));
 float roll=track(t,{{0,-.071},{.82,.117},{1.87,-.042},{2.72,-.108},{3.5,.143}});
 orient(o,0,from+shake,at+shake*.43f,57.8f+1.7f*sinf(t*1.04f),roll+.0017f*jitterCam(t),V(-.123f,-.018f,-1),143,.5,.471);
 o.haze=col(0x9e9ada);o.air=.0033f;
 o.sun=norm(V(.79f,.53f,.39f));
 o.flareDir=norm(V(.82,.332,-1.24));
 o.flare=.11f+.22f*G((t-1.92f)/.67f);
 o.suncolor=V(1,.69,.39);
 o.engine=1+.16f*sinf(t*2.26f);
 o.weather=.093f+.17f*u;
 o.exposure=.984f;o.cool=.38f;o.veiling=.015f;o.contrast=1.088f;o.bloom=.124f;o.glare=.085f;o.saturation=1.035f;
 o.warmth=.19f;o.aperture=.007f;o.vignette=.171f;o.focusBlur=.0094f;
 o.focus*=.961f;
 motivate(o,tr,.54f*sinf(t*3.21f),.117f*cosf(t*4),quality>=1?2:1);
 ribbons(o,dogleg,.34f,.26f+.088f*sinf(2.01f*t),.9f);
 // The layers occupy a long corridor. The plane advances forty-three metres each second.
 Random rng{2901};
 for(int i=0;i<13;i++){
  float x=-124+i*35.f;
  o.puff(V(x,rng(-44,-28),rng(-108,-81)),V(rng(35,68),rng(18,44),rng(30,55)),i%7,1.06f,.83f,1.f,i%2?1:-1);
 }
 o.puff(V(-38,3,-64),V(34,37,27),2,1,.88f,1.06f);
 o.puff(V(51,-26,-49),V(39,27,32),3,1,.92f,1.06f);
 o.puff(V(169,-41,-91),V(47,41,53),1,1,.87f,1.2f);
 o.puff(V(214,4,-60),V(36,36,42),5,1,.934f,1.09f,-1);
 o.puff(V(115,-10,-28),V(18,16,21),0,1,.92f,.89f);
 for(int i=0;i<10;i++){
  float x=-21+24*i;
  o.puff(V(x,rng(-20,-15),rng(-18,-4)),V(rng(13,29),rng(11,18),rng(13,20)),(i*5)%7,.77f,.9f,.92f,i%2?-1:1);
 }
 o.puff(V(23,-4,6),V(12,3.4,4.4),7,.35f,.98f,.91f);
 o.puff(V(54,-4.41,7),V(17,3.87,6),4,.72f,.96f,1.1f,-1);
 o.puff(V(80,3.76,5.5),V(11,2.71,4),8,.28f,1,1.02f);
 o.puff(V(104,-4.55,3),V(17,5.4,6.2),6,.79f,.91f,1.06f);
 o.puff(V(138,-5.17,2),V(11,5.12,5),7,.37f,.98f,.98f);
 o.puff(V(156,.1,5.59),V(9,6,6),7,.71f,1,.89f);
 airSeeds(o,V(74,0,-12),V(96,9.7,20),315,.86f,332,.71f);
 messenger(o,[](float t){
   float a=(t-2.53f)/.97f;
   return dogleg(t).o+V(-8.7f+19.18f*a,1.27f+.63f*sinf(6.18f*a+.88f)+.81f*a,-3.77f+.49f*sinf(4.77f*t));
 },.369f,S(2.42f,2.69f,t),.506f);
}
T chase(float t){
 float h=track(t,{{-.8f,5.4},{0,3.1},{.82f,-.89},{1.7f,-1.81},{2.33f,-.5},{2.84,4.83},{3.3,15.92},{4,33}});
 float z=track(t,{{-1,1.4},{0,0},{.78,-3.39},{1.73,1.06},{2.53,2.97},{3.3,1.39},{4,.0}});
 float pitch=track(t,{{0,-.09},{.83,-.052},{1.66,.029},{2.2,.173},{2.71,.302},{3.3,.542}});
 float yr=track(t,{{0,.085},{.63,.013},{1.53,-.124},{2.13,-.05},{2.86,.048},{3.3,.091}});
 float roll=track(t,{{0,-.387},{.38,-.149},{.96,.61},{1.72,.27},{2.17,-.471},{2.72,-.16},{3.07,.234},{3.30,.071}});
 return {V(44.5f*t,h,z),RY(yr)*RZ(pitch)*RX(roll)};
}
void chaseScene(World&o){
 float t=o.t,u=o.s;
 T tr=chase(t);V body=tr.o;
 float lag=track(t,{{0,8.64},{.61,13.18},{1.73,16.72},{2.31,13.42},{2.88,11.93},{3.3,10.12}});
 float angle=track(t,{{0,.315f},{.62,.214f},{1.45,.112f},{2.04,.148f},{2.55,-.04f},{3.3,-.32f}});
 float az=track(t,{{0,.33},{.61,.021},{1.47,-.10},{2.54,.118},{3.3,.038}});
 V from=body+V(-cosf(az)*cosf(angle),sinf(angle),sinf(az)*cosf(angle))*lag;
 V look=body+V(.0f,.50f+.87f*S(.1,1.2,t)-.82f*S(2.29,3.26,t),-.41f*sinf(t*2));
 float roll=track(t,{{0,.08},{.62,-.03},{1.31,-.319},{2.22,.149},{2.74,.247},{3.3,-.08}});
 V shake=V(0,.023f*jitterCam(t),.02f*jitterCam(t,1));
 orient(o,2,from+shake,look+shake*.39f,74.5f-12.1f*soft(u),roll,V(1,0,.021),143,.586,.504);
 o.haze=col(0xb5b2e6);o.air=.00382f;o.weather=.29f+.68f*soft(u);
 o.sun=norm(V(1,.46,.24));o.flareDir=o.sky.sun();
 o.flare=.106f+.121f*S(2.04,3.05,t);o.veiling=.009f+.126f*S(2.68,3.31,t);
 o.exposure=1-.16f*G((t-1.79f)/.59f);o.cool=.51f;o.contrast=1.085f;o.bloom=.14f;o.glare=.084f;o.vignette=.214f;
 o.fadeWhite=S(3.061f,3.31f,t)*.975f;
 o.spell=S(.83,1.52,t);
 o.focusBlur=.004f;
 motivate(o,tr,cosf(t*3.66f),.36f*sinf(4.2f*t),quality?2:1);
 ribbons(o,chase,.58f,.61f,1.31f,.77f);
 Random rng{556};
 for(int i=0;i<12;i++){
  V p(233+rng(-28,71),rng(-49,-22),rng(-157,157));
  o.puff(p,V(rng(35,96),rng(25,68),rng(38,73)),i%7,.91f,.86f,1.06f);
 }
 o.puff(V(171,10,-48),V(43,49,49),2,1,.95f,1.14f);
 o.puff(V(195,23,66),V(49,47,54),3,1,.93f,1.11f);
 o.puff(V(158,13,8),V(33,19,33),5,.89f,1.12f,1.24f);
 o.puff(V(167,-11,2),V(48,32,42),1,.95f,.98f,1.1f);
 for(int j=7;j>=0;j--){
   for(int s:{1,-1}){
    float width=rng(15,33);
    V p(21.f*j+rng(1,12),rng(-9,11),s*(.63f*width+rng(9.5,16)));
    o.puff(p,V(rng(17,30),rng(16,33),width),(j*3+s+9)%7,rng(.96,1.3),rng(.76,.96),rng(.77,1.14),s);
   }
   V p(j*21.f,-14.8f-.03f*j,rng(-7,7));
   o.puff(p,V(24,12,23),(j*2+1)%7,1,.81f,1.01f,j%2?1:-1);
 }
 o.puff(V(132,13,6),V(26,16,21),7,1.16f,1.14f,1.29f);
 o.puff(V(143,16,-11),V(18,26,19),0,.92f,1.16f,1.34f);
 o.puff(V(126,2,19),V(17,14,16),2,.97f,1.06f,1.21f);
 o.puff(V(103,-4.83,3),V(18,5.3,16),8,.128f,.83f,1.06f);
 o.puff(V(76,-7.86,3),V(15,6,13),7,.42f,.9f,1.05f,-1);
 o.puff(V(57,1.41,-13),V(16,10,9),7,.49f,.83f,.92f);
 o.puff(V(14,-.7,-3),V(12,6,11),8,.122f,.91f,.92f);
 airSeeds(o,V(84,4,0),V(92,16,14),620,1.02f,899,.71f);
 messenger(o,[](float t){
   V p=chase(t+.244f).o;
   float v=2.27f+1.11f*cosf(4.67f*t+.35f);
   float z=-4.15f*cosf(4.12f*t+.16f);
   return p+V(0,v,z);
 },.374f,1.21f*S(3.086f,2.57f,t),1.014f);
 // Scattered, suspended lights leading into the rising corridor.
 for(int j=0;j<132;j++){
  float age=rng(.004f,4);
  V pos=chase(age).o+V(16,rng(.81f,3.88f)+1.47f*cosf(age*4.94f),rng(-1.22f,1.22f)-2.36f*sinf(age*4.16f));
  float tw=.57f+.43f*sinf(t*7.2f+j);
  V color=mix(V(.22,.91,1.31),V(1.21,.81,.31),rng());
  o.g.star(pos,color*(.97f*tw),rng(.016,.062),rng()<.22f?1.23f:0,1,.18f);
 }
}

