#pragma once
#include "dashboard.hpp"
ColorA patina(const World&o,const Fragment&f,Mat m,const Lighting&l){
 V p=f.p;float t=o.time;V gold(1,.73,.36);
 float x=f.uv.x,y=f.uv.y;
 float q=fbm(p*12.f,3);
 float key=clamp1(.52f+.44f*p.x+.12f*p.y-.37f*t+.27f*sinf(1.6f*t));
 float ray=G((p.x-.57f*p.y+1.6f-1.28f*t)/.24f);
 if(m.s==DIAL){
  int id=m.a;
  float lod=log2f(max(.03f,f.foot*(id?481.f:1430.f)/m.b));
  V c=charts[id].sample(x,y,lod);
  float r=2*sqrtf(sq(.5f-x)+sq(.5f-y)),az=atan2f(.5f-y,x-.5f);
  float shadow=sq(S(.76,1.f,r))*(.49f+.18f*cosf(az-1.09f));
  float ink=clamp1(.59f*c.x+.63f*c.y);
  float fleck=.65f+.34f*l.shadow;
  float patina=noise(p*155.f)*.029f+.018f*q+.014f*noise(p*302.f);
  V a=V(.72,.81,1)*(1-key)+key*V(1.13,1.01,.83);
  V rgb=c*(.86f+.28f*ink+patina)*a*fleck*(1-shadow)+V(.011,.012,.03);
  rgb+=c*ray*ink*gold*.64f;
  if(id==0){
    V v=p-V(.42456,.38227,0);
    float h=len(v);
    rgb+=V(0,.136,.26)*G(h/.19f)*(.42f+o.spell*.58f);
    rgb+=V(.31,1.13f,1.57f)*c.y*o.spell*S(.148,.114,h);
    rgb+=V(.14,.4,.47)*o.spell*G((h-.130f)/.005f);
    float burst=G((t-1.75f)/.21f);
    rgb+=V(.25,.98,1.32)*G(h/.132f)*burst*.42f;
    rgb+=V(.11,.64,.91)*G((h-.075f-.72f*(t-1.55f))/.021f)*G((t-1.82f)/.257f);
    rgb+=V(.03,.28,.39)*c.z*.4f*G((r-.57f)/.27f);
  }
  return {rgb*(id?.73f:1.f)};
 }
 if(m.s==HAND){
  V c=m.c*(m.a>0?V(1.12,1.16,1.03):V(.59,.57,.71));
  c+=V(.94,.70,.44)*(.23f*l.light+ray*.41f)*sq(1-y)+V(.31,.56,.68)*.07f;
  return {c};
 }
 if(m.s==INSTR){
  float r=sqrtf(x*x+y*y);
  V d=norm(l.ref);
  V sky=skytex[0].sample(clamp1(.44f+.53f*d.x-.084f*t),clamp1(.32f-.7f*d.y));
  float u=d.x-.43f*d.y+.51f-.57f*t;
  float top=S(.03f,.31f,d.y+.33f*d.x)*.58f;
  float rail=G((u-.12f)*4.3f)*.35f+G((u-.37f)*27)*.19f;
  float sheen=G((u+.15f)*31)*.28f+G((u+.109f)*92)*.36f;
  V c=sky*(.91f+top*.85f)+V(.031,.07,.15);
  c+=sky*gold*(ray+sheen)*.84f;
  c+=V(.63,.81,1)*G((y-.81f+.33f*x*x)*126.f)*.68f;
  float dust=ps(clamp1(noise(p*233.f)*.84f+.26f*q),9);
  c+=V(.83,.67,.41)*dust*(ray+.45f);
  float bright=G((d.x-.46f+.17f*t)*7,(d.y-.59f)*11);
  c+=V(2.9,2.43,1.56)*bright;
  float ring=G((r-.961f)*92)*.72f+G((r-.943f)*263)*.35f;
  float a=.047f+.127f*top+.33f*rail+sheen+.116f*bright+ring*.25f+.67f*l.fres;
  return {c,clamp1(a)};
 }
 if(m.s==PANEL||m.s==PLANK){
  V c=m.c;
  float n=fbm(p*53,3);
  if(m.s==PLANK){
    float w=fbm(p*V(1.41,22,7)+.25f*q,5,.64f);
    c=V(.227,.078,.061)*(.81f+.17f*w+.13f*sinf(w*4.2f)+.05f*n);
   }else c*=.81f+.048f*q+.15f*n;
  float occl=S(1.14,1.42,len(V(p.x,p.y)));
  return {c*(.64f+.29f*key)*(.66f+.34f*occl)+gold*(key*.031f+ray*.065f)+V(.018,.011,.045)};
 }
 V r=l.ref;
 float patina=.056f*q+.033f*noise(p*155.f)+.022f*fbm(p*392,2);
 float a=atan2f(p.y,p.x),rad=sqrtf(p.x*p.x+p.y*p.y);
 patina+=.026f*sinf(rad*1187.f)*S(.73,1.f,rad);
 float line=r.x-.52f*r.y;
 V hi=V(1,.78,.39),cold=V(.34,.67,1);
 float h=.136f+.33f*l.light+.17f*key+.11f*r.y+.26f*S(-.17,.13,r.y);
 float softBox=.83f*G((line-.31f)/.36f)+.61f*G((r.y+.35f)/.16f)+.57f*G((line+.74f)/.19f);
 float hot=.64f*G((line-.21f)/.054f)+.61f*G((r.y+.41f)/.037f)+.24f*G((line-.53f)/.03f);
 V c=m.c*(h+.42f*softBox+patina+.24f*ray);
 c+=cold*(.13f*G((r.y-.09f)/.23f)+.076f*l.fres);
 c+=hi*(hot*.48f+ray*softBox*.39f+.27f*l.spec(55)+.89f*l.spec(500));
 c*=.57f+.43f*l.shadow;
 if(m.s==METAL)c*=V(.77,.82,.97);
 c+=V(.027,.023,.057);
 return {c};
}

