#pragma once
#include "leviathan.hpp"
struct Lighting{
 V n,v,l,h,ref,sun,ambient,moon;float vd,ld,ndh,shadow,light,fres,rim,edge;
 Lighting(const World&o,const Fragment&f,bool use=true){
  n=f.n;v=f.view;l=o.sun;h=norm(v+l);ref=refl(v,n);
  vd=clamp1(dot(v,n));ld=dot(n,l);ndh=clamp1(dot(n,h));
  shadow=(ld<-.12||!use)?1:o.shadowAt(f.p,ld);
  light=(.34f*S(-.11f,.12f,ld)+.66f*clamp1(ld+.06f))*shadow;
  fres=sq(1.f-vd);rim=fres*fres;
  edge=ps(1-vd,3.5f)*(.08f+.92f*S(-.2f,.68f,ld))*shadow;
  sun=o.suncolor;moon=o.bounce;
  ambient=mix(o.bounce,o.ambient,.5f+.5f*n.y);
 }
 float spec(float exp)const{return ps(ndh,exp)*shadow;}
 V env()const{
   float y=ref.y;V top=mix(col(0x4ba2f6),col(0x122c78),S(.08,.94,y));
   V cloud=mix(col(0x345588),col(0xffb5a3),S(-.74,.03,y));
   return mix(cloud,top,S(.04,.13,y))+V(1,.81,.43)*(.45f*G((y-.068f)/.045f));
 }
 V paint(V c,float rough=.5f,float metal=0)const{
   V shadowColor=mix(col(0x504c7f),col(0x7292d3),(.5f+.5f*n.y));
   V lit=c*(shadowColor*.66f+ambient*.22f+sun*light*.84f)+V(.033,.034,.080)*(1-light);
   lit+=sun*spec(mix(600.f,49.f,rough))*(.52f-.39f*rough)+V(.34,.52,.74)*spec(17)*.135f;
   lit+=sun*(edge*.82f)+env()*fres*(.19f-.11f*rough);
   return lit;
 }
};
struct SkyNode{float x,y,r;};
constexpr SkyNode constellation[]={
 {.0,.48,1.17},{.16,.68,.72},{.29,.44,.83},{.49,.33,1.35},{.62,.52,.69},{.81,.34,.98},{1,.65,1.31},{.44,.81,.71},{.64,.93,.94},{.21,.12,.76},{.95,.17,.63}};
constexpr int links[][2]={{0,1},{1,2},{2,3},{3,4},{4,5},{5,6},{1,7},{7,8},{8,4},{2,9},{5,10}};
inline V skyMark(int i){
 auto a=constellation[i];return V(.264f+.399f*a.x,.73f+1.03f*a.y,a.r);
}
float segmentDist2(V a,V b,V p){V e=b-a;V t=p-a;return len2(t-e*clamp1(dot(t,e)/len2(e)));}
V galaxy(const World&o,const Fragment&f,float u,float v,float glow,float seed=0){
 V c;
 float phase=o.time;
 const float sizes[3]={140.f,328.f,731.f};
 for(int l=0;l<3;l++){
   float k=sizes[l],x=u*k+seed+43.01f,y=v*k+5.7f;
   int ix=floorf(x),iy=floorf(y);uint h=hash3(ix,iy,l+441);
   if((h&255)>(l==0?122:79))continue;
   float xx=fract(x)-.18f-.64f*((h>>8)&255)/255.f,yy=fract(y)-.18f-.64f*((h>>16)&255)/255.f;
   float d=xx*xx+yy*yy;
   if(d>.115f)continue;
   float r=.021f+.061f*sq(float(h>>24)/255.f),m=max(r,min(.18f,k*f.foot/o.wsize*.52f));
   float core=expf(-d/sq(m))*(r/m);
   float flare=(l==0?.085f:0.f)*expf(-d*22.f);
   float tw=.76f+.24f*sinf(phase*(2.1f+1.3f*l)+h%713u);
   V tint=((h&1024)?V(.43,.98,1.34):((h&512)?V(1.6,1.29,.64):V(.88,.84,1.54)));
   c+=tint*((core*1.9f+flare)*tw*glow);
 }
 return c;
}
V livingSkin(const World&o,const Fragment&f,Mat m,const Lighting&l){
 float u=f.uv.x,a=f.uv.y,v=abs(a),s=f.uv.z;
 bool fin=m.s==FLIPPER;
 float y=cosf(v);
 float fade=S(.025,.115,u)*S(.97,.81,u);
 float w=.098f*mix(.31f,1.f,fade);
 V p(u*8.f,w*8*sinf(a),w*8*y);
 if(fin)p=V(u*3,cosf(a)*.32f,sinf(a)*.32f)+V(9.2f,3,2.1f+s*2);
 float z=fbm(p*3.5f+V(5,7,2),4),q=fbm(p*V(12,11,17)+.53f*z,4,.54f);
 float r=noise(p*91.f+V(11,5,7))+noise(p*182.f+z)*.54f;
 float texture=.058f*z+.045f*q+.028f*r;
 float latitude=(v-1.34f)*.092f;
 float swirl=y+.18f*z+.096f*q+.037f*r;
 float band=(y-.23f+.29f*sinf(u*23)+.12f*sinf(u*43)+.23f*z+.073f*q+.042f*r);
 float nebula=.65f*G(band*2.78f)+.29f*G((band-.31f)*2.8f);
 float ivory,fold=1,spark=0;
 float cel=clamp1(.45f-.52f*y+texture);
 V skin=mix(col(0x0e1d53),col(0x0577a1),cel);
 skin=mix(skin,col(0x5d489b),clamp1(.14f+.3f*z+.29f*q)*(.42f+.58f*nebula));
 skin+=V(.014,.119,.16)*(S(.12,.2,swirl)*S(.7,.53,swirl));
 if(!fin){
  float mouth=1.16f+.433f*soft(u/.222f)+.049f*sinf(u*33)*S(.012,.062,u);
  float seam=mouth+.16f+.73f*S(.20,.59,u);
  float border=v-seam+(.11f*q+.035f*r+.145f*z)*S(.16,.41,u);
  ivory=S(-.017,.016,border)*S(.904,.668,u);
  float pleat=(PI-v)*19.9f*(1.f+.14f*S(.29,.61,u))+.24f*sinf(24*u+v);
  float grooves=S(.02,.15,v-seam)*S(.66,.50,u)*S(.004,.036,u);
  fold-=grooves*(.19f*ps(-cosf(pleat),3)+.094f*ps(-sinf(pleat),2));
  spark=grooves*ps(cosf(pleat-.7f),4)*.065f;
  float patch=S(.44f,.58f,q+.18f*r+.43f*z);
  ivory=max(ivory,patch*S(1.19,2.11,v)*.87f);
  ivory+=S(.64,.93,r)*S(.12,.01,abs(border))*.28f;
  float fleck=S(.78,1.19,r+.29f*q)*S(.54,.99,v)*(.26f+.68f*S(1.22,1.8,v));
  skin+=V(.39,.46,.32)*fleck;
  // shadow below the pectoral and delicate concentric lines around the eye
  float eyeRad=sqrtf(sq((u-.222f)/.024f)+sq((v-1.669f)/.182f));
  skin*=1-.38f*G((u-.319f)/.059f,(v-2.063f)/.33f);
  skin+=V(.04,.085,.12)*G((eyeRad-1.1f)/.28f)*(.55f+.45f*sinf(eyeRad*31+.9f*z));
  skin*=1-.35f*G(eyeRad/.86f);
  if(eyeRad<2.f)ivory*=S(.83,1.23,eyeRad);
  if(o.shot==5){
    float m=(v-mouth)+.012f*z;
    skin*=1-.59f*G(m/.023f)*S(.204,.167,u);
    skin+=V(.049,.21,.32)*G((m-.046f)/.013f)*S(.204,.157,u);
  }
 }else{
  float side=sinf(a);
  ivory=S(.66,.75,y+.078f*z+.14f*q+.04f*r)*.97f;
  ivory=max(ivory,S(.73,.82,-side+.16f*q+.18f*z)*.9f);
  if(s>1.5f)ivory*=.24f;
  if(s<.5f)ivory=max(ivory,S(.75,.87,u+.075f*q)*.86f);
  cel=clamp1(.37f+.35f*q);
  skin=mix(col(0x133362),col(0x008cac),cel);
  latitude=cosf(a)*.042f;nebula=.38f+.21f*z;
 }
 V pearl=mix(col(0x77bad0),col(0xfcf3d9),clamp1(.56f+texture*1.8f+.14f*l.n.y));
 V diffuse=mix(skin,pearl,clamp1(ivory))*max(.4f,1.f+texture*1.76f);
 V light=mix(col(0x5e71ae),col(0x78b0e1),.5f+.5f*l.n.y)+l.sun*l.light*.92f;
 V c=diffuse*light*fold+V(.056,.066,.117)*(.48f+.52f*ivory)+V(.41,.81,.98)*spark;
 c+=mix(col(0xbfe4ff),col(0xffeed4),l.light)*(.09f*l.spec(19)+.37f*l.spec(213))*clamp1(.69f+.25f*q+.24f*r);
 c+=l.env()*(.041f+.15f*l.fres)+V(.24,.55,.86)*l.fres*.18f;
 c+=l.sun*(l.edge*1.56f)+V(1,.53,.25)*(.47f*l.spec(44));
 float reflectedSun=S(-.32f,.28f,dot(o.sun-l.n*l.ld,l.ref));
 c+=V(.99f,.53f,.23f)*l.rim*(.18f+.35f*reflectedSun)*S(-.56,.32,l.n.x+.36f*l.n.y);
 // Shimmer flowing forward under the skin.
 float intensity=(.44f+.56f*o.spell)*(1.f-.87f*ivory);
 float tw=1+.14f*sinf(31*u-o.time*4+q);
 c+=V(.02,.32,.43)*(nebula*(.62f+.44f*S(-.32,.18,q))*tw*intensity);
 c+=V(.31,.19,.4)*S(.76,1.18,z+q*.25f)*nebula*intensity;
 if(!fin){
  float stripe=band-.083f*sinf(53*u+1.3f*z);
  c+=V(.085,.35,.36)*G(stripe*14)*(.25f+.52f*S(-.09,.64,q))*intensity;
  float streak=G((r+.45f*q-1.15f)*3.5f)*S(.34,.75,nebula);
  c+=V(.28,.55,.73)*(.54f*streak)*intensity;
 }
 c+=galaxy(o,f,fin?u*.39f:u,latitude,(.48f+1.22f*nebula)*intensity,fin?3.11f:0.f);
 if(!fin&&u>.23f&&u<.695f&&v>.48f&&v<2.01f){
   V p(u,latitude),gold(1,.83,.46),cyan(.38,.9,1.58);
   float active=clamp1(o.spell),d=1.f;
   if(o.shot==4)active*=.46f+.54f*S(.4f,.93f,o.t-(u-.264f)*2.16f);
   for(auto &ab:links){
    V a=skyMark(ab[0]),b=skyMark(ab[1]);
    a=V(a.x,(a.y-1.34f)*.092f);b=V(b.x,(b.y-1.34f)*.092f);
    if(u<min(a.x,b.x)-.02f||u>max(a.x,b.x)+.02f)continue;
    d=min(d,segmentDist2(a,b,p));
   }
   float sz=max(.00028f,.44f*f.foot/o.wsize);
   c+=mix(cyan,gold,.35f)*(.14f*expf(-d/.000016f)+.52f*expf(-d/sq(sz)))*active;
   for(int i=0;i<11;i++){
    V q=skyMark(i);
    float x=(u-q.x)/q.z,y=(v-q.y)*.092f/q.z;
    if(abs(x)>.035f)continue;
    float r=x*x+y*y;
    float h=.82f+.18f*cosf(o.time*3.7f+i*5);
    float st=abs(x)+abs(y)+abs(x*y)*1300.f;
    c+=mix(cyan,gold,(i%3==0)?.86f:.21f)*(h*(.36f+.64f*active))*
     (.56f*expf(-r/.000057f)+1.6f*G(st/.0047f)+1.2f*expf(-r/.0000039f));
   }
 }
 return c;
}
Tex eyeMirror;
V eyeShade(const World&o,const Fragment&f,Mat m,const Lighting&l){
 float u=f.uv.x,v=f.uv.y,k=f.uv.z;
 if(m.s==BROW){
  float yy=sinf(u),xx=cosf(u);
  float n=fbm(V(xx*3.5f,yy*2.7f,v*2.5f),4),grain=fbm(V(xx*47,yy*28,v*19),3);
  float veins=fbm(V(xx*14,yy*6,v*27),3);
  float cc=v+.012f*n+.009f*veins+.019f*sinf(u*5);
  float wrinkles=.46f*sinf(cc*32+.27f*sinf(5*u))+.29f*cosf(cc*68+.15f*n)+.26f*sinf(cc*9+.66f*sinf(u*11));
  V b=mix(col(0x060f2d),col(0x12608c),S(-.13,.72,cc));
  b+=V(.046,.071,.13)*(wrinkles+.25f*n+.17f*veins)*S(.04,.32,v);
  b*=.97f+.1f*n+.053f*grain+.04f*veins;
  V c=l.paint(b,.32f)*(.84f+.16f*soft(v))+l.env()*(.17f*l.fres)+V(.08,.57,.72)*G((cc-.101f)/.043f)*(.31f+.16f*veins);
  c+=V(.08,.18,.25)*G((cc-.32f)/.065f)*(.35f+.31f*veins);
  c+=V(.04,.12,.17)*S(.94,1.24,grain+.32f*veins);
  c+=V(.57,.81,1)*G((cc-.043f)/.026f)*S(.25,-.44,yy)*(.34f+.32f*n+.24f*veins);
  c+=V(.37,.52,.79)*S(.68,.85,veins+.25f*grain)*G((v-.51f)/.32f)*.58f;
  c+=galaxy(o,f,.222f-k,(.005f+.019f*v)*yy,.31f*S(.13,.77,v));
  c+=V(.04,.12,.15)*S(.2,.95,v);
  if(v>.435f){
   Fragment surf=f;
   float xx=cosf(u)*(.0111f+.0221f*v)*(1+.041f*sinf(3*u)*v);
   surf.uv=V(.222f-m.b*xx,m.b*(1.668f-k/.0877f),0);
   V skin=livingSkin(o,surf,{WHALE},l);
   c=mix(c,skin,S(.435f,.827f,v+.044f*n));
  }
  return c;
 }
 float x=u-o.look.x,y=v-o.look.y;
 float r=sqrtf(x*x+y*y*1.075f),a=atan2f(y,x);
 float br=fbm(V(cosf(a)*58,sinf(a)*58,r*3),4);
 float irisRad=1.053f;
 float t=r/irisRad;
 float roll=sin(a*138+2*br+8*t);
 V c=col(0x091326);
 float strands=.63f+.28f*br+.19f*roll+.16f*sinf(a*36+.7f*br-12*t);
 V iris=mix(col(0x9c3927),col(0xffab36),S(.97,.61,t));
 iris*=.72f+.41f*strands+.125f*cosf(28*t+2*br);
 iris+=V(1,.74,.27)*G((t-.61f+.017f*br)/.065f)*.28f;
 iris+=V(.76,.61,.35)*G((t-.926f+.009f*br)/.029f)*.41f;
 iris*=.59f+.58f*S(.18,-.71,v);
 c=mix(c,iris,S(1.05,.97,t));
 float pupil=sqrtf(x*x+sq(y*1.21f));
 c=mix(c,col(0x020616)+V(.037,.04,.083)*G((pupil-.54f)*21),S(.65f+.018f*br,.59f,pupil));
 c+=V(.19,.37,.65)*G((t-1.096f)/.025f)*.12f;
 c*=1-.73f*S(.69,1,k);
 c*=.57f+.43f*S(.64,.06,v);
 // Corneal image, with the curved horizon and the approaching plane.
 float arch=v-.24f+.23f*sq(u)+.03f*u;
 float sx=.50f+u*.217f,sy=.63f-arch*.71f;
 float angle=o.time*1.3f;
 V sky=skytex[2].sample(sx,clamp1(sy));
 float light=.12f+.44f*S(-.16,.09,arch)+.24f*G((arch-.079f)/.14f);
 float ka=S(1.f,.60f,k);
 c+=sky*(light*ka);
 if(eyeMirror.w){
  float tx=.5f+.31f*u*(1+.16f*sq(k));
  float ty=.549f-(arch-.115f*u*u+.033f*u)*.741f;
  if(tx>0&&tx<1&&ty>0&&ty<1){
   V p=eyeMirror.sample(tx,ty);
   float m=clamp1(p.z*2);
   c=mix(c,V(p.x,p.y,m*.076f)+.20f*c,m*ka*.81f*S(.09f,.48f,o.blink));
  }
 }
 c+=V(.34,.74,.97)*G((v+.42f+.11f*u-.28f*u*u)/.061f)*.28f*S(1,.27,k);
 float du=u+.47f+.14f*o.look.x,dv=v-.46f+.08f*o.look.y;
 float glint=.72f*G(du/.21f,dv/.16f)+.56f*G((du+.19f)/.087f,(dv+.144f)/.066f);
 c+=V(.89,1,1.12)*glint;
 c+=V(1.03,1.15,1.36)*(1.78f*G(du/.117f,dv/.081f)+.71f*G((du+.20f)/.045f,(dv+.156f)/.04f));
 c+=V(1,.91,.64)*G((u-.62f)/.079f,(v+.362f)/.057f)*.61f;
 c+=V(1,.84,.64)*l.spec(163)*.42f+V(.41,.58,.89)*l.fres*.22f;
 return c*(1-.68f*S(.92,1,k));
}
V metal(const Lighting&l,V base,float rough,float spec){
 V env=l.env();float y=l.ref.y;
 V val=base*(.23f+.93f*env+.21f*l.light+.16f*l.n.y);
 val+=base*(.21f+.57f*max(0.f,-l.ref.x))*G((y+.19f)/(.09f+rough*.11f));
 val+=V(.66,.76,.97)*l.fres*.29f;
 val+=l.sun*(.18f*l.spec(15)+spec*(.37f*l.spec(96)+.82f*l.spec(1100.f-980.f*rough)));
 return val;
}
#include "lacquer.hpp"
#include "patina.hpp"
ColorA shade(const World&o,const Fragment&f,Mat m){
 Lighting l(o,f,m.s!=IRIS);
 if(o.shot==1&&(m.s==PLANK||m.s==PANEL||m.s==HAND||m.s==INSTR||m.s==GILT||m.s==METAL||m.s==DIAL))return patina(o,f,m,l);
 switch(m.s){
 case PLANESKIN: case AIRFOIL: case WHEEL: case TAILART: case PROPDISK: case CLOTH: case LENS:return lacquer(o,f,m,l);
 case WHALE:case FLIPPER:return {livingSkin(o,f,m,l)};
 case BROW:case IRIS:return {eyeShade(o,f,m,l)};
 case LIP:case EYE:return {l.paint(m.c,.63f)*m.a};
 case TUBERCLE:return {l.paint(m.c,.35f)*m.a+l.sun*l.edge*.17f};
 case MAGIC:case GLINT:return {m.c*m.a};
 case METAL: case GILT:return {metal(l,m.c,m.a,1.f)};
 case RUBBER:return {l.paint(m.c,.98f)*.77f};
 case GLASS:return {l.env()+l.sun*l.spec(240)*2,clamp1(.06f+.76f*l.fres+.32f*l.spec(40))};
 case TINT:return {m.c,m.a};
 default:return {l.paint(m.c,m.a)};
 }
}

