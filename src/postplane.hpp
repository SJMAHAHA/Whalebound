#pragma once
#include "mesh.hpp"
// "Cicada No.7", a fictional open-cockpit postal aircraft.
struct Postplane{
 T root;
 float tm=0,ail=0,pitch=0,power=1;
 int lod=2;
 Mat red={PAINT,col(0xf43724),.32}, cream={PAINT,col(0xffedbf),.48},dark={PAINT,col(0x27243a),.68},
 navy={PAINT,col(0x172038),.68},tire={RUBBER,col(0x100f24)},gold={GILT,col(0xf9b552),.33},
 iron={METAL,col(0x594f55),.52},copper={METAL,col(0xb45f30),.45},
 silver={METAL,col(0xc3cfda),.28},leather={CLOTH,col(0x612d25),.79};
 V shape(float x)const{
  static constexpr float k[]={-4.04,-3.93,-3.5,-2.77,-2.15,-1.68,-1.33,-.91,-.42,.0,.45,1.12,1.49,1.72,1.80,1.83};
  static constexpr V p[]={{.06,.011,.04},{.062,.075,.112},{.052,.099,.164},{.015,.151,.246},
    {-.01,.232,.326},{-.016,.307,.413},{-.012,.37,.482},{-.02,.458,.528},
    {-.032,.536,.586},{-.041,.584,.625},{-.045,.608,.658},{-.03,.626,.667},
    {-.014,.624,.635},{0,.594,.603},{0,.563,.563},{0,.533,.533}};
  int i=clamp(int(upper_bound(k,k+16,x)-k),1,15),l=max(0,i-2),h=min(i+1,15);
  float d=k[i]-k[i-1],u=clamp1((x-k[i-1])/d);
  return mix(p[i-1],p[i],soft(u))+((p[i]-p[l])*((1-u)/(k[i]-k[l]))-(p[h]-p[i-1])*(u/(k[h]-k[i-1])))*(d*u*(1-u));
 }
 V skin(float x,float a,float add=0)const{
  V h=shape(x);return V(x,h.x+(h.z+add)*cosf(a),(h.y+add)*sinf(a));
 }
 V canopy(float a,float dr=0)const{
  float x=-.572f+.637f*cosf(a);
  float angle=(.765f+dr)*sinf(a);
  return skin(x,angle,.008f);
 }
 void body(Mesh&g)const{
  int n=lod>=2?68:lod?36:19;
  for(int h=0;h<3;h++)g.grid(h==1?n:n/2,n,{PLANESKIN,red.c},[&](float u,float v){
    float x,ang=0;
    if(h==1){x=-.572f-.637f*cosf(PI*u);ang=.765f*sinf(PI*u);}
    else x=h==0?mix(-4.04f,-1.209f,u):mix(.065f,1.83f,u);
    float a=mix(ang,TAU-ang,v);
    return Point(skin(x,a),{},V(x,a,0));
  });
  g.grid(n,4,{CLOTH,col(0x20172b),.82},[&](float u,float v){
   V p=canopy(TAU*u);return Point(mix(p,V(-.572f,-.02f,0),v),{},V(u,v));
  },1);
  g.pipe([&](float u){return canopy(u*TAU);},[](float){return .034f;},leather,n,8);
  if(lod)g.pipe([&](float u){return canopy(u*TAU,.074f);},[](float){return .009f;},gold,n,6);
  // Cowling, intake louvers and riveted bulkheads
  int N=lod==2?64:36;
  for(float x:{1.73f,1.44f,1.384f,.31f,-1.43f,-2.94f}){
   if(!lod&&x<1)continue;
   g.pipe([&](float u){return skin(x,TAU*u,.0015f);},[&](float){return x>1?.011f:.0065f;},x>1?gold:Mat{PAINT,col(0xa32823),.5},N,5);
  }
  if(lod)for(int side:{1,-1}){
   for(int i=0;i<7;i++){
    float x=.79f+.085f*i;float a=1.84f*side;
    T tr{skin(x,a,.002f),RX((PI/2-a))};
    g.sphere(tr,V(.042,.158,.024),{PAINT,col(0x751819),.52f},9,5);
    g.sphere(tr*T{V(-.013,0,.013)},V(.018,.147,.023),{PAINT,col(0xe44828),.38f},9,5);
   }
   for(float x:{1.53f,.342f,-1.48f}){
    for(int i=0;i<16;i++)g.ball(skin(x,side*(.041f+i*.196f),.0025f),x>1?.015f:.010f,gold,7);
   }
   // Golden swallow insignia on either side of the cockpit
   auto badge=[&](float x,float h,float offset){return skin(-.53f+x,(1.434f-h*1.77f)*side,offset);};
   for(int i=0;i<4;i++){
    float y=.114f-.051f*i,w=.387f-.042f*i;
    g.grid(18,1,{PAINT,col(0xffcf68),.42},[&](float u,float v){
     float x=-w+u*(w-.035f);float p=y-.06f*sinf(PI*u*.75f)+.033f*v*S(0,.17,u);
     return Point(badge(x,p,.009f));
    });
   }
   for(int j=0;j<3;j++){
    float r=j==0?.167f:j==1?.13f:.116f;
    g.grid(42,3,j==0?gold:j==1?cream:navy,[&](float u,float v){
     float a=u*TAU;
     return Point(badge(cosf(a)*r*v,sinf(a)*r*v,.011f+.003f*j));
    });
   }
   for(int j=0;j<8;j++){
    auto q=[&](int j){float a=j*PI/4,r=j%2?.039f:(j%4==0?.103f:.096f);return V(r*cosf(a),r*sinf(a));};
    g.grid(2,2,cream,[&](float u,float v){V p=mix(q(j),q(j+1),u)*v;return Point(badge(p.x,p.y,.022f));});
   }
  }
  // Curved glass windscreen and a hand-riveted surround.
  auto glass=[&](float u,float v){
   V p=canopy((u-.5f)*PI);
   float height=.352f*ps(sinf(PI*u),.64f);
   p.x-=height*v*.55f;p.y+=height*v+.013f;
   return p;
  };
  g.grid(n/2,6,{GLASS,1,1,0,1},[&](float u,float v){return Point(glass(u,v));});
  g.pipe([&](float u){return glass(u,1);},[](float){return .013f;},gold,n/2,6);
  g.rod(glass(.5,0),glass(.5,1),.009f,gold);
  // Padded head rest behind the pilot.
  g.sphere(T{V(-1.105,.419,0),RZ(.29)},V(.178,.308,.207),leather,16,10);
  if(lod)g.sphere(T{V(-1.229,.369,0),RZ(.86)},V(.265,.206,.208),red,18,9);
 }
 void rider(Mesh&g)const{
  V base(-.717f,.713f+.004f*sinf(tm*30),.017f*sinf(tm*4));
  R heading=RY(-.097f-.21f*sinf(tm*1.82f))*RZ(.04f+.10f*sinf(tm*2.77f));
  T hd{base,heading};
  Mat cap={CLOTH,col(0x613224),.78},coat={CLOTH,col(0x1c3148),.72},belt={CLOTH,col(0x341f24),.8};
  Mat silk={CLOTH,col(0xffbe19),.25f};
  g.sphere(T{V(-.76,.411f,0),RZ(-.12)},V(.221,.307,.324),coat,18,10);
  g.sphere(hd,V(.197,.223,.198),cap,24,14);
  g.sphere(hd*T{V(.073,-.043,0)},V(.166,.164,.163),{PAINT,col(0xed965a),.71},18,10);
  if(lod)g.sphere(hd*T{V(.228,-.024,0)},V(.038,.037,.036),{PAINT,col(0xf9ae72),.72},10,6);
  // Goggles, buckles & helmet seams
  g.sphere(hd*T{V(-.002,.023,0)},V(.204,.065,.205),belt,24,10);
  for(int side:{1,-1}){
   g.sphere(hd*T{V(-.02,-.052,side*.169)},V(.129,.166,.045),cap,14,8);
   g.sphere(hd*T{V(-.035,-.049,side*.207)},V(.058,.069,.018),gold,12,6);
   T tr=hd*T{V(.203,.024,.092*side),RY(-side*.43f)*RZ(.04)};
   g.sphere(tr,V(.051,.093,.097),belt,15,9);
   g.sphere(tr*T{X*.024f},V(.048,.077,.082),gold,16,10);
   g.sphere(tr*T{X*.038f},V(.047,.066,.071),{LENS,col(0x174574),.25f},20,12);
   if(lod)g.pipe([&](float u){
     float a=PI*u-.18f;
     return hd*V(.17f*cosf(a),.197f*sinf(a),.096f*side);
   },[](float){return .007f;},leather,16,5);
  }
  g.sphere(T{V(-.73,.56,0),RZ(.083)},V(.279,.094,.23),silk,18,10);
  g.sphere(T{V(-.903,.623,.123)},V(.085,.069,.088),silk,13,7);
  // Travelling waves along two loose scarf ends.
  for(int s=0;s<2;s++){
   auto scarf=[&](float u,float v){
    float q=u*(s?1.18f:1.71f);
    float a=8.1f*q-tm*15.8f+.47f*s,b=12.2f*q-tm*19.6f;
    float turn=.36f-.63f*sinf(a*.79f)+.36f*sinf(b);
    float amp=S(0,.33f,u);
    V p(-.89f-q,.634f+.145f*amp-.066f*s,.109f-.041f*s);
    p.y+=amp*(.056f*sinf(a)+.027f*cosf(b)+.064f*sinf(q*3.1f-4.5f*tm+s));
    p.z+=amp*(.125f*sinf(a*.63f)+.092f*cosf(b*.47f)+.12f*s);
    float w=(v-.5f)*(.118f-.024f*s)*(.72f+.28f*S(0,.5,u));
    p+=V(.24f*sinf(b)*w,w*cosf(turn),w*sinf(turn)+w*w*5);
    p.x+=.035f*abs(v-.5f)*S(.9,1,u);
    return p;
   };
   g.grid(lod?48:22,6,{CLOTH,col(s?0xff8d17:0xffcf20),.36f,1},[&](float u,float v){return Point(scarf(u,v),{},V(u,v,s));});
   if(lod)for(float v:{.065f,.932f})g.pipe([&](float u){return scarf(u,v);},[](float){return .004f;},cream,40,4);
  }
 }
 void wing(Mesh&g,int up)const{
  float span=up?4.96f:4.66f;
  float y=up?1.308f:-.478f;
  float x=up?.584f:.249f;
  auto air=[&](float s,float a){
   float z=s*span,t=abs(s);
   float chord=(up?.827f:.758f)*(1-.075f*t);
   chord*=sqrtf(max(.0001f,1-sq(clamp1((t-.849f)/.151f))));
   float mid=x-.16f*t*t;
   float v=cosf(a),c=sinf(a);
   float h=chord*(.097f*c*(1+.35f*v)+.029f*(1-v*v)+.037f*v);
   float tip=.081f*t*t+(up?0.f:.095f*abs(s));
   float trim=S(.48,.545,t)*S(.958,.879,t)*min(0.f,v+.52f)*ail*(s>0?1:-1);
   h+=.16f*trim;
   if(up)h+=.048f*S(.19,.06,t)*S(-.12,-.99,v);
   if(lod)h+=.0029f*sinf(2*PI*s*19)*S(.81,.65,t)*sinf(a);
   float recess=up?.317f*S(.18f,.033f,t)*S(-.22,-.99,v):0;
   return V(mid+chord*v+recess,y+tip+h,z);
  };
  g.grid(lod>1?164:lod?90:52,lod>1?36:20,{AIRFOIL,red.c,float(up)},[&](float u,float v){
    float s=2*u-1;return Point(air(s,v*TAU),{},V(s,v*TAU,up));
  },2);
  for(int side:{-1,1}){
   V top=air(side*.724f,-1.68f);
   if(up){
    for(int j=0;j<2;j++){
     V a(.77f-.91f*j,-.301f,side*3.423f),b=air(.712f*side,j?-2.313f:-.775f);
     V d=norm(b-a);
     g.rod(a,b,.037,navy,9);g.rod(a+d*.15f,b-d*.135f,.039f,red,10);
     if(lod){
      g.rod(a,a+d*.044f,.048f,gold);g.rod(b,b-d*.048f,.048f,gold);
      g.sphere(T{b},V(.109,.051,.058),navy,11,6);g.sphere(T{a},V(.093,.058,.052),navy,10,5);
     }
     V foot(.98f-.84f*j,.31f,side*(.432f+.044f*j)),head=air(side*.190f,j?-2.21f:-.838f);
     g.rod(foot,head,.036f,navy,9);
     g.rod(foot,foot+.11f*(head-foot),.047f,gold);
     // Double bracing wires
     V r(0,0,.013f*side);
     for(float k:{-.012f,.024f}){
      if(!lod&&k>0)continue;
      g.rod(a+X*k,head+X*k,.0072f,iron,5);
      g.rod(b+X*k,V(.68f-.72f*j,-.41f,side*.55f)+X*k,.0072f,silver,5);
     }
    }
    g.rod(air(side*.708f,-.8f),V(-.129f,-.327f,side*3.412f),.0082f,iron);
    g.rod(air(side*.708f,-2.25f),V(.738f,-.326f,side*3.412f),.0082f,silver);
    V p=air(.994f*side,.39f);
    V bulb=side>0?V(.16,1,.69):V(1,.23,.14);
    g.ball(p,.055f,{GLINT,bulb,1.9f},10);
    g.star(p+Z*(side*.039f),bulb*(1.3f+.46f*cosf(tm*3.6f)),.072f,.87f);
   }
   if(lod){
    float a=2.133f;
    g.pipe([&](float u){return air(side*mix(.461f,.906f,u),a)+Y*.001f;},[](float){return .008f;},dark,21,5);
    for(float s:{.461f,.906f})g.pipe([&](float u){return air(side*s,mix(a,PI,u))+Y*.001f;},[](float){return .006f;},dark,12,5);
   }
  }
 }
 void rudder(Mesh&g)const{
  // Fixed tailplane with separate movable trailing surface.
  g.grid(lod?60:30,18,{AIRFOIL,red.c,2},[&](float u,float v){
   float s=u*2-1,a=v*TAU,q=sqrtf(max(.00001f,1-s*s));
   float c=cosf(a);
   V p(-3.295f-.27f*s*s+q*.735f*c,.095f+q*.052f*sinf(a)+pitch*.17f*min(0.f,c+.22f),s*1.529f);
   return Point(p,{},V(s,TAU*v,2));
  },2);
  g.grid(36,24,{TAILART,red.c,.4},[&](float u,float v){
    float a=v*TAU,h=u;
    float w=curve<float>(u,{.761f,.75f,.68f,.552f,.413f,.304f,.015f});
    float x=-3.317f-.368f*soft(u)+w*cosf(a);
    float z=w*.112f*sinf(a)-.174f*ail*max(0.f,-x-3.64f);
    return Point(V(x,.062f+1.18f*h,z),{},V(x,h,sinf(a)));
  },2);
  for(int s:{1,-1}){
   g.rod(V(-3.48,.81,.028*s),V(-3.45,.091,1.186*s),.011,gold);
   g.rod(V(-3.22,-.034,.048*s),V(-3.28,.079,1.12*s),.021,red);
  }
  g.rod(V(-3.59,.008,0),V(-3.794,-.276,0),.036,iron);
  g.torus(T{V(-3.794,-.28,0)},.088f,.049f,tire,16,7);
  g.rod(V(-3.794,-.28,.045),V(-3.794,-.28,-.045),.067,gold,10,true);
 }
 void wheels(Mesh&g)const{
  for(int side:{-1,1}){
   V c(.855f,-1.441f,side*1.117f);
   V a(1.218f,-.412f,side*.384f),b(-.332f,-.416f,side*.364f);
   g.rod(a,c,.067,red);g.rod(b,c,.048,iron);
   g.rod(a,mix(a,c,.23f),.076f,navy);g.rod(c,mix(c,a,.28f),.078f,navy);
   g.rod(c,mix(c,a,.244f),.079f,gold);
   g.torus(T{c},.238f,.101f,tire,lod?32:18,10);
   g.rod(c-.104f*Z,c+.104f*Z,.174f,iron,24,true);
   g.rod(c-.127f*Z,c+.127f*Z,.095f,gold,18,true);
   // Wheel spats
   g.grid(32,16,{WHEEL,red.c,.32},[&](float u,float v){
    float x=2*u-1,a=(v-.5f)*3.91f,q=sqrtf(max(1e-5f,1-x*x))*(.84f+.25f*x);
    V p=c+V(-.14f+x*.595f,q*.444f*cosf(a)-.046f*x,q*.172f*sinf(a));
    return Point(p,{},V(x,a,0));
   });
  }
 }

 void motor(Mesh&g)const{
  int n=lod>=2?72:42;
  T face{V(1.8,0,0),RY(PI/2)};
  g.rod(X*1.785f,X*2.09f,.533f,navy,n,true);
  g.rod(X*1.82f,X*2.293f,.31f,iron,n,true);
  // Nine air-cooled cylinders, brass rocker caps and pushrod tubes.
  for(int j=0;j<9;j++){
    R r=RX(j*TAU/9);
    T c{V(2.111f,0,0),r};
    V a=c*V(0,.233f,0),b=c*V(0,.605f,0);
    g.tube(a,b,.108f,.151f,tire,12,true);
    if(lod)for(int k=0;k<(lod>1?9:5);k++){
     float h=.291f+.266f*k/(lod>1?9.f:5.f);
     g.rod(c*V(0,h,0),c*V(0,h+.016f,0),.109f+.079f*h,iron,12);
    }
    g.sphere(c*T{Y*.619f},V(.161,.080,.139),iron,14,7);
    for(int s:{-1,1}){
     V q=c*V(.045f,.659f,.079f*s);
     g.sphere(T{q,r},V(.136,.057,.061),gold,10,6);
     g.rod(c*V(.17f,.25f,.076f*s),c*V(.174f,.584f,.093f*s),.016f,silver,6);
     if(lod)g.rod(c*V(.156f,.524f,.089f*s),c*V(.159f,.632f,.089f*s),.031f,iron,7);
    }
    if(lod){
     g.pipe([&](float u){float a=u*PI*.5f;return c*V(-.111f-.225f*sinf(a),.551f+.155f*(1-cosf(a)),.07f);},[](float){return .044f;},copper,11,7);
    }
  }
  g.torus(T{X*1.853f,face.r},.677f,.061f,copper,n,9);
  g.turnZ(face,{{.629f,-.117f},{.664f,-.089f},{.703f,-.046f},{.715f,.022f},{.715f,.042f}},red,n);
  g.torus(T{X*1.84f,face.r},.715f,.022f,gold,n,8);
  for(int s:{-1,1}){
   V a(1.828f,-.371f,s*.579f),b(1.163f,-.573f,s*.533f),n=norm(b-a);
   g.rod(a,b,.068f,copper,14);
   g.rod(b,b-n*.064f,.075f,gold,12);
   g.disk(b,n,.068f,tire,14);
  }
  g.turnZ(face,{{.29,.368},{.274,.417},{.214,.488},{.175,.506},{.145,.513},{.094,.553},{.064,.608}},silver,n);
  g.rod(X*2.301f,X*2.482f,.141f,iron,22);
  // The physical shutter integrates the propeller sweep in the surface shader.
  g.disk(X*2.447f,X,1.373f,{PROPDISK,1,1,0,1},n*2);
  g.turnZ(face,{{.227,.672},{.231,.71},{.202,.792},{.135,.874},{.092,.90},{.038,.912},{.0001,.914}},red,n);
  g.torus(T{X*2.481f,face.r},.221f,.017f,gold,n,7);
  g.sphere(T{X*2.719f},V(.045,.070,.070),gold,14,8);
 }
 void build(Mesh&g)const{
  int a=g.vs.size(),b=g.lights.size(),c=g.streak.size();
  body(g);rider(g);wing(g,0);wing(g,1);rudder(g);wheels(g);motor(g);
  for(int i=a;i<g.vs.size();i++){
   Point&p=g.vs[i];p.p=root*p.p;p.n=root.r*p.n;
  }
  for(int i=b;i<g.lights.size();i++){auto &p=g.lights[i];p.p=root*p.p;p.size*=root.k;}
  for(int i=c;i<g.streak.size();i++){auto&p=g.streak[i];p.p=root*p.p;p.q=root*p.q;p.width*=root.k;}
 }
};

