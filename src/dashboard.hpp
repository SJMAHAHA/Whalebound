#pragma once
#include "mesh.hpp"
Mips charts[3];
void loadCharts(){
 if(charts[0].a.size())return;
 for(int i=0;i<3;i++){
  Tex q;int n=i?1024:3072;
  q.load(i?(i==1?"bake/tach.rgb":"bake/oil.rgb"):"bake/astrolabe.rgb",n,n);
  charts[i].make(move(q));
 }
}
struct FlightDeck{
 float t;
 Mat ox={METAL,col(0x643424),.55f},gold={GILT,col(0xf4ab57),.41f},bright={GILT,col(0xffdf8d),.31f},dull={GILT,col(0x99602c),.62f};
 Mat steel={METAL,col(0x3a434e),.52f},black={RUBBER,col(0x120f1e)},navy={PAINT,col(0x17223a),.62f};
 static float rotation(float t){
  float phase=clamp1((t-.34f)/1.33f);
  float f=-119.f+167.f*(1-powf(1-ease(phase),1.43f));
  f+=2.23f*sinf(10.3f*t+.3f)*(1-S(.28,.89,t))-.33f*sinf(23*t);
  float d=max(t-1.407f,0.f);
  f+=14.7f*sinf(d*21.f)*expf(-d*5.6f);
  return f*RAD;
 }
 void screw(Mesh&g,T e,float a,float size,bool brass=true)const{
  e=e*T{V(0),RZ(a),size};
  Mat m=brass?bright:steel;
  g.turnZ(e,{{1,-.03},{1,.107},{.918,.245},{.845,.35},{.71,.398},{.396,.452},{.001,.47}},m,20);
  g.box(e*T{V(0,0,.465)},V(.816,.101,.008),black);
  g.box(e*T{V(0,.116,.465)},V(.761,.019,.011),dull);
 }
 void pointHand(Mesh&g,T e,int type)const{
  float phi=type==0?rotation(t):type==1?.482f+.84f*S(.26,1.47,t)+.019f*sinf(26*t):-.35f+.1f*cosf(5*t)+.03f*sinf(26*t);
  T hand=e*T{V(0,0,.074f),RZ(-phi)};
  auto polar=[&](float s,float x,float h){return hand*V(x,s,h);};
  auto blade=[&](float from,float to,float wide,V c,float h){
   for(float side:{1.f,-1.f}){
    g.grid(27,4,{HAND,c,side,float(type)},[&](float u,float v){
     float w=curve<float>(u,{.53f,.91f,1,.71f,.52f,.31f,.023f})*wide;
     return Point(polar(mix(from,to,u),v*side*w,h+.019f*(1-v)),{},V(u,v,side));
    });
    g.pipe([&](float u){float w=curve<float>(u,{.53f,.91f,1,.71f,.52f,.31f,.023f})*wide;
     return polar(mix(from,to,u),side*w,h);},[](float){return .0061f;},bright,38,6);
   }
  };
  if(type==0){
   blade(0,-.744f,.052f,col(0x91cad8),.006f);
   blade(0,.448f,.069f,col(0xff3915),.006f);
   T ring=hand*T{V(0,.571289f,.018f)};
   g.torus(ring,.148f,.014f,bright,92,9);
   g.torus(ring,.167f,.0056f,ox,92,7);
   g.torus(ring,.139f,.004f,{GLINT,V(.54,.98,1.54),.5f+.58f*S(1.45,1.71,t)},82,6);
   for(int side:{-1,1})for(int j=0;j<2;j++){
    auto path=[&](float u){
     float x=curve<float>(u,{.015f,.024f,.058f,.090f,.101f,.110f})+j*.021f*sinf(PI*u);
     float y=curve<float>(u,{.135f,.256f,.353f,.397f,.427f,.466f});
     return polar(y,x*side,.012f);
    };
    g.pipe(path,[&](float u){return j?.0042f:.0087f;},gold,25,7);
   }
   blade(.71f,.877f,.056f,col(0xff5b18),.012f);
   for(int j=0;j<4;j++){
    float a=PI*.5f*j;
    V p=ring*(V(cosf(a),sinf(a),0)*.159f);
    g.ball(p,.022f,gold);
    g.ball(p+Z*.012f,.014f,{GLINT,V(.27,1,1.31),.66f+S(1.48,1.83,t)*.64f});
   }
   float align=S(1.48,1.74,t),k=G((t-1.79f)/.18f);
   g.star(polar(.874f,0,.04f),V(1,.62,.23)*(.64f+2*k),.028f,.9f+k*1.3f,1,.13f);
   V icon=V(.42456f,.38227f,.023f);
   g.star(icon+V(.015,.083,0),V(.51,.98,1.14)*(align*1.52f+k*.83f),.017f+.017f*k,1.04f+k,1,.12f);
   g.star(icon+V(-.07,.029,0),V(.39,.88,1.22)*align,.016f,.91f);
   // Responding lights on the star chart.
   for(int j=0;j<11;j++){
    auto q=constellation[j];float x=(q.x-.5f)*637.f/1024.f,y=-(q.y*247+372)/1024.f;
    float age=t-.48f-.069f*j,k=.54f*S(.0,.09,age)+1.22f*G((age-.14f)/.093f);
    V color=j%3==0?V(1.26,.88,.44):V(.41,.98,1.22);
    g.star(e*V(x,y,.031f),color*k,.0155f*q.r,1.21f,1,.15f);
   }
  }else{
   blade(-.247f,.909f,.059f,col(0xff6335),.015f);
   g.rod(hand*V(0,0,0),hand*V(0,0,.105f),.15f,navy,42,true);
  }
  T hub=hand*T{Z*.011f};
  g.turnZ(hub,{{.135f,-.032},{.145f,-.021},{.149f,-.013},{.145f,.026},{.131f,.036},{.11f,.04},{.104f,.062},{.086f,.072},{.055f,.074},{.001f,.075}},gold,96);
  g.torus(hub*T{Z*.047f},.111f,.010f,ox,72,7);
  g.torus(hub*T{Z*.074f},.079f,.009f,bright,71,8);
  if(type==0){
   g.sphere(hub*T{Z*.076f},V(.073,.073,.04),{LENS,col(0x00aba7),.31f},32,14);
   g.star(hub*V(-.02,.021,.119),V(.71,.91,1.15)*(.66f+.48f*cosf(7*t)),.012,.81f);
  }else screw(g,hub*T{Z*.075f},.7f,.083f);
 }
 void device(Mesh&g,T e,int type=0)const{
  int U=type?116:256;
  auto lathe=[&](initializer_list<V> p,Mat m){g.turnZ(e,p,m,U);};
  auto band=[&](float h,float r,float w,Mat m){g.torus(e*T{Z*h},r,w,m,U,10);};
  g.grid(U,2,{DIAL,V(1),float(type),e.k},[&](float u,float v){
   V d=V(cosf(u*TAU),sinf(u*TAU))*v;
   return Point(e*d,e.r.z,V(.5f+.5f*d.x,.5f-.5f*d.y,0));
  });
  lathe({{1.196,-.30},{1.237,-.265},{1.243,-.193},{1.23,-.149},{1.219,-.116},{1.147,-.062},{1.126,.07},{1.116,.121}},type?steel:ox);
  band(-.164f,1.218f,.027f,dull);
  band(-.09f,1.17f,.017f,bright);
  lathe({{1.139,-.043},{1.147,.014},{1.147,.115},{1.145,.147},{1.127,.177},{1.115,.189},{1.076,.198},{1.038,.181},{1.015,.172},{.995,.141},{.987,.115},{.986,.078},{.996,-.006}},type?steel:gold);
  band(.191,1.114,.012f,bright);band(.195,1.068,.009f,ox);band(.178,1.035,.006f,bright);
  band(.149,1.0,.009f,dull);band(.125,.987,.007f,bright);band(.011,.99,.011f,dull);
  band(.019,.986,.004f,bright);
  if(!type)for(int j=0;j<180;j++){
   float a=j*TAU/180;
   T tr=e*T{V(0),RZ(a)};
   g.box(tr*T{V(1.145,0,.064)},V(.009,.010,.058),j%5?dull:bright);
   if(j%3==0)g.sphere(tr*T{V(1.09,0,.197)},V(.005,.007,.005),ox,6,4);
  }
  int bolts=type?6:8;
  for(int j=0;j<bolts;j++){
   float a=(j+.5f)*TAU/bolts;
   T tr=e*T{V(0),RZ(a)};
   g.torus(tr*T{V(1.089,0,.195)},.031f,.006f,ox,21,6);
   screw(g,tr*T{V(1.089,0,.197)},j*1.71,.0295f,true);
  }
  pointHand(g,e,type);
  g.grid(U,32,{INSTR,V(1),float(type),1,1},[&](float u,float v){
    V d=V(cosf(u*TAU),sinf(u*TAU))*v;
    float h=.243f-.101f*v*v;
    return Point(e*(d+Z*h),e.r*norm(Z+.202f*d),d);
  });
 }
 void build(Mesh&g)const{
  loadCharts();
  g.box(T{V(0,0,-.415f)},V(6,3,.1),{PLANK,col(0x2f1110)});
  g.box(T{V(0,0,-.276f)},V(1.344,1.347,.024),{PANEL,col(0x15364a)});
  for(int s:{-1,1}){
   for(float a:{-1.f,1.f}){
    screw(g,T{V(s*1.207,a*1.197,-.24)},.82f*s+.33f*a,.071f);
    g.rod(V(1.328*s,1.337*a,-.245),V(.901*s,1.337*a,-.245),.011f,gold);
    g.rod(V(1.328*s,1.337*a,-.245),V(1.328*s,.901*a,-.245),.011f,gold);
   }
   g.rod(V(1.446*s,-2.831,-.299),V(1.446*s,2.831,-.299),.022f,ox);
   g.rod(V(1.478*s,-2.831,-.299),V(1.478*s,2.831,-.299),.008f,bright);
   device(g,T{V(2.346*s,.246f,-.126f),RZ(-s*.08f),.667f},s==1?1:2);
   for(int j=0;j<3;j++){
    T d{V(s*(1.746f+j*.449f),-1.02f,-.27)};
    g.rod(d*V(0),d*(Z*.08f),.158f,steel,40,true);
    g.torus(d*T{Z*.093f},.14,.022,gold,40);
    g.sphere(d*T{Z*.129f},V(.114,.114,.103),j==1?Mat{PAINT,col(0xce2618),.27f}:navy,18,11);
    if(j!=1)g.rod(d*V(0,0,.198),d*V(0,.071,.331),.036f,bright,11,true);
   }
  }
  device(g,T{V(0)});
  for(float s:{-1.f,1.f})g.rod(V(-8,s*1.621,-.181),V(8,s*1.621,-.181),.216f,leather());
 }
 static Mat leather(){return {CLOTH,col(0x582822),.79f};}
};

