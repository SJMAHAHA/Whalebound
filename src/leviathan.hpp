#pragma once
#include "raster.hpp"
// Parametric humpback. All dimensions here are fractions of its full length.
struct Cetacean{
 T tr;
 float t=0,phase=0;
 bool hero=false;
 float open=1;
 // Dorsal profile, ventral profile and beam from rostrum to caudal peduncle.
 V section(float s)const{
  static constexpr float knots[]={0,.004,.013,.032,.074,.132,.183,.22,.277,.335,.417,.513,.602,.67,.704,.745,.82,.87,.916,.948,.977};
  static constexpr V prof[]={
  {.023,.022,.001},{.035,.002,.024},{.042,-.016,.039},{.047,-.034,.052},{.050,-.055,.064},
  {.055,-.071,.075},{.067,-.080,.081},{.080,-.085,.085},{.094,-.091,.09},{.097,-.092,.091},
  {.091,-.085,.087},{.077,-.070,.076},{.062,-.056,.063},{.052,-.043,.048},{.047,-.037,.042},
  {.035,-.030,.034},{.024,-.023,.022},{.020,-.019,.016},{.016,-.015,.014},{.012,-.012,.016},{.001,-.001,.002}};
  constexpr int N=sizeof(knots)/sizeof(float);
  int i=clamp(int(upper_bound(knots,knots+N,s)-knots),1,N-1),j=max(0,i-2),k=min(i+1,N-1);
  float v=knots[i]-knots[i-1],u=clamp1((s-knots[i-1])/v);
  return mix(prof[i-1],prof[i],soft(u))+((prof[i]-prof[j])*((1-u)/(knots[i]-knots[j]))-(prof[k]-prof[i-1])*(u/(knots[k]-knots[i-1])))*(u*(1-u)*v);
 }
 float osc(float s)const{return phase+t*1.64f-4.9f*s;}
 V spine(float s)const{
  float a=osc(s),k=clamp1((s-.18f)*1.24f);
  return V(.422f-s+.021f*ps(k,3.f)*(1+.6f*cosf(2*a)),(.009f+.122f*sq(k))*sinf(a),.024f*k*sinf(a*.7f+.5));
 }
 R frame(float s)const{
  R r=axis(spine(s-.0004f)-spine(s+.0004f));
  return r*RX(.053f*sinf(osc(s)+.5f));
 }
 V pose(float s,float y,float z)const{return tr*(spine(s)+frame(s)*V(0,y,z));}
 float maw(float s)const{return 1.16f+.433f*soft(s/.222f)+.049f*sinf(s*33)*S(.012,.062,s);}
 float chin(float s)const{return maw(s)+.16f+.73f*S(.20,.59,s);}
 V slice(float s,float a)const{
  V b=section(s);float c=cosf(a),v=sinf(a),aa=abs(turn(a)),m=maw(s),nose=S(.26f,.08f,s);
  c=spow(c,1.f-.11f*nose);
  float y=mix(b.y,b.x,c*.5f+.5f);
  float z=b.z*spow(v,1.f-.085f*nose);
  // The lower jaw is wider and carries the bowed lip.
  z*=1+S(m-.04f,m+.06f,aa)*nose*.052f;
  float bump=(.00185f*G((aa-m-.04f)/.055f)-.0016f*G((aa-m)/.027f))*S(.23,.185,s)*S(0,.018,s);
  bump+=.00135f*G(turn(a)/.096f)*S(0,.018,s)*S(.26,.16,s);
  bump+=.003f*G((aa-.22f)/.13f,(s-.231f)/.029f);
  // Throat furrows converge along the belly.
  float throat=S(chin(s)-.06f,chin(s)+.1f,aa)*S(.64,.47,s)*S(.008,.056,s);
  float grooves=(PI-aa)*19.9f*(1.f+.14f*S(.29,.61,s))+.24f*sinf(24*s+aa);
  bump+=throat*(.00076f*cosf(grooves)-.00043f*sq(max(0.f,-cosf(grooves))));
  float socket=G((s-.222f)/.017f,(aa-1.669f)/.154f);
  bump-=.0026f*socket;
  bump+=.00046f*noise(s*36,cosf(a)*4,sinf(a)*4)*S(.005,.08,s);
  return V(0,y+c*bump,z+v*bump);
 }
 V body(float s,float a,float offset=0)const{
  V p=slice(s,a);return pose(s,p.y+cosf(a)*offset,p.z+sinf(a)*offset);
 }
 V normal(float s,float a)const{
  V n=unitcross(body(s+.00015f,a)-body(s-.00015f,a),body(s,a+.001f)-body(s,a-.001f));
  return dot(n,tr.r*frame(s)*V(0,cosf(a),sinf(a)))<0?-n:n;
 }
 T eye(int side)const{
  const float s=.222f,a=side*1.668f;
  V n=norm(normal(s,a)+tr.r.x*.10f);
  V right=unitcross(tr.r*frame(s).y,n);
  return T{body(s,a,.00007f),{right,cross(n,right),n},tr.k};
 }
 void orb(Mesh&g,int side)const{
  T e=eye(side);
  int n=hero?144:48;
  auto lid=[&](float u,float k){
   float x=cosf(u),y=sinf(u),kk=soft(k);
   float xx=x*(.0111f+.0221f*k)*(1+.041f*sinf(3*u)*k);
   float height=(y>0?.00565f:.00485f)*open+.0157f*k;
   float wave=.00041f*sinf(8*u+.78f*sinf(3*u))+.00025f*sinf(17*u+.64f)+.00063f*cosf(3*u);
   float cy=(.00067f-.0011f*sq(x))*(1-.55f*k)+.00049f*x*side+.00026f*cosf(3*u)+.00037f*xx;
   float yy=cy+height*y*(1-.32f*sq(x))+wave*(.22f+.78f*kk);
   float h=.00126f*G((k-.08f)/.109f)+.00083f*G((k-.305f-.024f*cosf(4*u))/.097f);
   h+=.00032f*G((k-.51f-.03f*sinf(3*u))/.073f)+.000165f*G((k-.72f-.036f*cosf(6*u))/.052f);
   h+=.000041f*sinf(u*28+.45f*sin(32*k))*sinf(PI*k);
   float zz=.00268f*(1-soft(k))*S(1.f,.38f,k)+h;
   return V(xx,yy,zz);
  };
  auto wrap=[&](V p,float k){
    float t=S(.12f,.70f,k);
    float s=.222f-side*p.x,a=side*(1.668f-p.y/.0877f);
    V skin=body(s,a,.00047f*(1-k)-.00036f*S(.82f,1.f,k));
    return mix(e*V(p.x,p.y,0),skin,t)+e.r.z*(p.z*tr.k);
  };
  g.grid(n,hero?72:26,{BROW,1,1,(float)side},[&](float u,float v){
   float a=u*TAU;V p=lid(a,v);
   return Point(wrap(p,v),{},V(a,v,p.y));
  },1);
  g.grid(n,hero?64:18,{IRIS,1,1,(float)side},[&](float u,float v){
   V q=lid(u*TAU,0);float k=.00001f+.99999f*v;
   V p=mix(V(0,.0003f,q.z),q,k);p.z+=.0036f*(1-k*k)*open;
   return Point(e*p,{},V(p.x/.0058f,(p.y-.0003f)/.0058f,k));
  },1);
  for(int j=0;j<3;j++)g.pipe([&](float f){
    float a=PI*(.009f+.982f*f)+(j==1?PI:0);
    float k=j==2?.168f:.007f;
    return wrap(lid(a,k),k)+e.r.z*(.000087f*tr.k);
  },[&](float f){return tr.k*(.00001f+(j==2?.000065f:j==1?.00012f:.00031f)*ps(sinf(PI*f),.61f));},
  {j==2?LIP:EYE,col(j==2?0x196789:j==1?0x56aec7:0x03112b),j==0?.41f:1.f},n/2,7);
 }
 void pec(Mesh&g,int side,int detail)const{
  float a=osc(.42f)*.86f+.55f*side+.27f;
  float lift=.455f+.317f*sinf(a);
  auto p=[&](float u,float v){
   float ang=v*TAU,k=cosf(ang),flap=lift+.24f*u*cosf(a-.65);
   float reach=.253f*u,width=.0042f+.037f*ps(sinf(PI*(.06f+.94f*u)),.66f)*(.96f+.34f*cosf(2.2f*PI*u));
   width*=1-.94f*ps(u,8);
   float lead=.0038f*ps(sinf(10.f*PI*powf(u,1.24f)+.2f),4.f)*S(.03,.22,u)*S(.97,.68,u)*S(.18,.97,k);
   float dx=width*k+lead;
   float x=.317f+.173f*u+.047f*u*u-.020f*sinf(PI*u)-dx;
   float thickness=width*.263f*sinf(ang)+dx*(.14f+.28f*cosf(a+2.23f*u));
   float y=-.041f-reach*sinf(flap)+thickness*cosf(flap)+.037f*sq(u)*sinf(a-1.28f)+.010f*sinf(u*PI*1.59f);
   float z=side*(.057f+reach*cosf(flap)+thickness*sinf(flap)+dx*.56f);
   return V(x,y,z);
  };
  T shoulder=tr*T{spine(.317f),frame(.317f)};
  auto target=[&](V p){return shoulder*V(.317f-p.x,p.y,p.z);};
  g.grid(130*detail,24*detail,{FLIPPER,1,1,0},[&](float u,float v){
   V q=p(u,v);
   return Point(target(q),{},V(u,v*TAU,0));
  },2);
  for(int j=1;j<10;j++){
   float u=powf((j+.425f)/10,1/1.24f);V q=p(u,0);
   if(j<8)g.ball(target(q),tr.k*(.0013f+.0006f*sinf(PI*u)),{TUBERCLE,col(0xbbefff),.7f},10);
  }
 }
 Point flukePoint(T tail,float a,int side,float u,float v)const{
   float angle=TAU*v,f=cosf(angle);
   float q=powf(max(.0001f,1-u*u),.58f);
   float front=.037f*q-.017f*u-.068f*sq(u);
   float rear=-.036f-.022f*S(0,.053,u)-.021f*sinf(PI*u)-.023f*u-.005f*sq(u);
   rear+=.0012f*sinf(36*PI*u)*sinf(PI*u);
   rear=mix(rear,front,ps(u,15));
   float x=mix(rear,front,.5f+.5f*f);
   float z=side*.183f*u;
   float y=.0096f*sinf(angle)*q*(1-.68f*u)+.022f*sinf(3.83f*u)*cosf(a-.3f)-.021f*sq(u)+x*(.22f+u*.35f)*sinf(a);
   return Point(tail*V(x,y,z),{},V(u,angle,1));
 }
 T caudal()const{
  return tr*T{spine(.948f),frame(.948f)*RZ(-.28f*cosf(osc(.957f))),1};
 }
 void fluke(Mesh&g,int side,int detail)const{
  float a=osc(.957f);T tail=caudal();
  g.grid(96*detail,24*detail,{FLIPPER,1,1,1},[&](float u,float v){return flukePoint(tail,a,side,u,v);},2);
 }
 void build(Mesh&g,int detail=1)const{
  int U=(detail>1?400:210),L=(detail>1?342:168);
  if(!detail){U=100;L=74;}
  g.grid(U,L,{WHALE,1,1,0},[&](float u,float v){
   float s=.977f*(.53f*u+.47f*u*u),a=(v-.5f)*TAU;
   V p=slice(s,a);
   if(hero){
    float radius=sqrtf(sq((s-.222f)/.0318f)+sq((a-1.668f)/.219f));
    p.z-=.0046f*S(.94f,.62f,radius);
   }
   return Point(pose(s,p.y,p.z),{},V(s,a,p.y));
  },2);
  // Dorsal fin with a gently hooked tip.
  g.grid(30,26,{FLIPPER,1,1,2},[&](float u,float v){
   float w=ps(1-u,.63f);
   float x=.673f+.047f*u+.014f*u*u+.043f*cosf(TAU*v)*w;
   return Point(pose(x,.033f+.048f*u,.011f*sinf(v*TAU)*w),{},V(u,v*TAU,2));
  },2);
  Random rng{5242};
  for(int side:{1,-1}){
   pec(g,side,max(1,detail));fluke(g,side,max(1,detail));
   if(detail||hero)orb(g,side);
   // mouth and facial folds
   for(int k=0;k<4 && !hero;k++){
    auto f=[&](float u){
     float s=.001f+.202f*u;
     float a=maw(s)+curve<float>(u,{.06f,0.f,-.02f,0.f,.013f,.071f})+(k==0?0:k==1?.040f:k==2?.081f:-.038f)*S(0,.18,u);
     return body(s,a*side,(k==0?.0016f:.00079f)*(1-.83f*S(.84f,1.f,u)));
    };
    g.pipe(f,[&](float u){return tr.k*(.045f+.955f*ps(sinf(PI*u),.44f))*(k==0?.00148f:k==1?.00115f:.00036f);},
     {LIP,col(k==0?0x03132d:k==1?0x8ad0df:k==2?0x326493:0x3794ad),k==0?.27f:1.f},detail>1?150:82,8);
   }
   for(int j=0;j<4;j++)for(int k=0;k<10;k++){
    if(j==0&&side==-1)continue;
    float s=.013f+.0165f*k+rng(-.004f,.004f),a=j==0?0:j==1?.52f:j==2?1.04f:maw(s)+.19f;
    a=side*(a+rng(-.068f,.068f));
    float r=rng(.002f,.0049f)*(.76f+.24f*sinf(21*s));
    V n=normal(s,a),p=body(s,a,-r*.18f);
    V f=unitcross(n,tr.r.z);if(abs(dot(n,tr.r.z))>.94f)f=unitcross(tr.r.y,n);
    T d{p,{f,cross(n,f),n},tr.k*r};
    g.sphere(d,V(1.23,.88,.61),{TUBERCLE,col(j==3?0x6daaca:0x205990),1},12,7);
    if(rng()>.29f)g.sphere(d*T{V(0,0,.53f)},V(.28,.28,.22),{TUBERCLE,col(0xb2f4fb),1.18f},9,5);
   }
   if(detail)for(int j=0;j<165;j++){
    float s=rng(.013f,.215f),a=(maw(s)+rng(.076f,.324f))*side;
    if(rng()>.5f&&s>.08f)continue;
    float r=rng(.00028f,.00083f)*tr.k;
    if(hero&&s>.175f)continue;g.ball(body(s,a,.00005f),r,{TUBERCLE,col(rng()>.5f?0xc4ffff:0x66acc6),rng(.86,1.1)},8);
   }
   // Paired blowholes.
   g.pipe([&](float f){float s=.20f+.039f*f;return body(s,side*(.073f+.065f*f),.00015f);},[&](float f){return tr.k*(.0001f+.0017f*sinf(PI*f));},{LIP,col(0x0c2447),.4f},18,6);
  }
 }
};

