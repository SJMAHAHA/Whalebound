#pragma once
#include "raster.hpp"
inline Tex compress2(const Tex&src,bool extract=false){
 int w=src.w/2,h=src.h/2;
 Tex b(w,h);
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  V sum;
  for(int j=0;j<2;j++)for(int i=0;i<2;i++){
   V c=src(x*2+i,y*2+j);
   if(extract){
    float sparkle=mx(c),k=.49f*lum(c)+.51f*sparkle;
    float f=(S(.63f,1.11f,k)*.8f+.59f*max(0.f,k-.91f));
    c=min(c,V(2.6))*min(3.3f,f);
   }
   sum+=c;
  }
  b(x,y)=sum*.25f;
 }
 return b;
}
Tex soften(const Tex&src,int r){
 int w=src.w,h=src.h;
 Tex a(w,h),b(w,h);
 float f=1.f/(2*r+1);
 #pragma omp parallel for
 for(int y=0;y<h;y++){
  V c=src(0,y)*r;
  for(int i=0;i<=r;i++)c+=src(min(i,w-1),y);
  for(int x=0;x<w;x++){
   a(x,y)=c*f;
   c+=src(min(w-1,x+r+1),y)-src(max(0,x-r),y);
  }
 }
 #pragma omp parallel for
 for(int x=0;x<w;x++){
  V c=a(x,0)*r;for(int i=0;i<=r;i++)c+=a(x,min(h-1,i));
  for(int y=0;y<h;y++){
   b(x,y)=c*f;
   c+=a(x,min(h-1,y+r+1))-a(x,max(0,y-r));
  }
 }
 return b;
}
Tex streaks(const Tex&src){
 int w=src.w,h=src.h;
 Tex a(w,h);
 #pragma omp parallel for
 for(int y=0;y<h;y++){
  V m=0;float d=expf(-54.f/w);
  for(int x=0;x<w;x++){m=m*d+src(x,y)*(1-d);a(x,y)=m;}
  m=0;
  for(int x=w-1;x>=0;x--){m=m*d+src(x,y)*(1-d);a(x,y)=(m+a(x,y))*.5f;}
 }
 return a;
}
void focusImage(Tex&src,const vector<float>&z,const World&o){
 if(o.focusBlur<.000001f)return;
 int w=src.w,h=src.h;
 Tex b(w,h);
 float cx=o.focusBlur*o.cam.foc,iz=1.f/o.focus;
 int count=quality>=3?60:quality>1?32:16;
 vector<V> disk;
 for(int i=0;i<count;i++){
  float a=i*2.39996323f;float r=sqrtf((i+.43f)/count);
  disk.emplace_back(cosf(a)*r,sinf(a)*r);
 }
 #pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   int k=y*w+x;float r=clamp(cx*abs(z[k]-iz),.0f,W*.018f);
   if(r<.62f){b.px[k]=src.px[k];continue;}
   V c=src.px[k];float wgt=1.f;
   int samples=min(count,10+int(r*6));
   float gain=r*sqrtf(float(count)/samples);
   for(int i=0;i<samples;i++){
    float u=x+disk[i].x*gain,v=y+disk[i].y*gain;
    int p=clamp(int(v+.5f),0,h-1)*w+clamp(int(u+.5f),0,w-1);
    float f=clamp1((abs(z[p]-iz)*cx+1)/r);
    V pix=src.samplep(u,v);float weight=f*(1+1.7f*S(.78,1.18,mx(pix)));
    c+=pix*weight;wgt+=weight;
   }
   b.px[k]=mix(src.px[k],c/wgt,S(.62f,1.6f,r));
 }
 src=move(b);
}
static V highlightRoll(V c){
 float m=mx(c);if(m<.883f)return c;
 float k=(m-.883f)/.117f;
 float q=.883f+.117f*k/sqrtf(k*k+1.f);
 float d=clamp1(1-expf(-.78f*max(0.f,m-.954f)));
 V base=c*(q/m);
 return mix(base,V(q),d*.87f);
}
void grade(Tex&src,const World&o,int frame){
 int w=src.w,h=src.h;
 Tex sharp=compress2(src);
 vector<Tex> bloom;
 Tex soft=compress2(src,true);Tex line=streaks(soft);
 for(int j=0;j<7&&soft.h>=6;j++){
  Tex a=soften(soft,2);
  bloom.push_back(soften(a,2));soft=compress2(a);
 }
 const float mixs[]={.33,.25,.182,.137,.105,.089,.078};
 V sp=o.cam.project(o.cam.eye+o.flareDir*1000);
 float fx=sp.x/W-.5f,fy=(sp.y-h*.5f)/W;
 float glint=o.flare*o.sunVis;
 if(o.flare<=0||sp.z<=0||abs(fx)>1.55f||abs(fy)>1.f){glint=0;fx=fy=0;}
 struct Ghost{float x,y,r;V c;};
 vector<Ghost> ghosts;
 for(auto e:initializer_list<Ghost>{{-.93,0,.054,{.09,.75,.64}},{-.64,0,.013,{.35,.68,1}},{-.586,0,.006,{.40,.68,.91}},{-.27,0,.039,{.46,.09,.18}},{.33,0,.011,{1,.51,.19}},{.48,0,.021,{1,.16,.05}},{-1.55,0,.108,{.21,.25,.73}}}){
   e.y=e.x*fy;e.x*=fx;ghosts.push_back(e);
 }
 Tex dest(w,h);
 #pragma omp parallel for schedule(dynamic,16)
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  float u=(x+.5f)/w,v=(y+.5f)/h;
  float ox=u-.5f,oy=(v-.5f)/A,ry=v-.5f;
  float radius=sq(ox)+sq(ry)*.81f;
  V c=src(x,y);
  float d=o.fringe*w*.0015f*radius;
  c.x=src.samplep(x+ox*d,y+oy*d).x;
  c.z=src.samplep(x-ox*d,y-oy*d).z;
  V blur=sharp.samplep(u*sharp.w-.5f,v*sharp.h-.5f);
  V detail=max(V(-.07),min(V(.07),c-blur));
  c+=.29f*detail;
  V sum;
  for(int j=0;j<bloom.size();j++){
    auto &b=bloom[j];sum+=b.samplep(u*b.w-.5f,v*b.h-.5f)*mixs[j];
  }
  V streak=line.samplep(u*line.w-.5f,v*line.h-.5f);
  c+=sum*o.bloom*V(1,.89,1.08)+streak*o.glare*V(.78,.91,1.09);
  if(glint>0){
    float dx=ox-fx,dy=oy-fy;
    float r=sqrtf(sq(dx)+sq(dy));
    V f=V(1,.53,.22)*(.19f*G(r/.19f)+.05f*G(r/.39f));
    f+=V(1,.72,.49)*(.44f*G(r/.042f)+.91f*G(r/.013f));
    f+=V(.97,.61,.24)*(.41f*G(dx/.151f,dy/.0021f)+.21f*G(dx/.311f,dy/.00061f));
    if(r<.27f){
     float a=atan2f(dy,dx);float spokes=ps(abs(cosf(5*a+.33f)),42.f)+.43f*ps(abs(cosf(8*a-.09f)),84.f);
     f+=V(1,.78,.42)*spokes*.41f*G(r/.062f);
    }
    for(auto &g:ghosts){
     float s=(sq(ox-g.x)+sq(oy-g.y))/sq(g.r);
     if(s<1.3f)f+=g.c*(.028f*clamp1(1-s)+.025f*G((s-.84f)*6.f)+.012f*S(1.f,.78f,s));
    }
    f+=V(.17,.41,.67)*G((r-.391f)/.015f)*.06f*::soft(ox*-3);
    c+=f*glint;
  }
  c+=V(1,.54,.31)*o.veiling*(.4f+u);
  c*=o.exposure;
  float mid=lum(c);
  c=mix(V(mid),c,o.saturation);
  c=(c-.398f)*o.contrast+.398f;
  c+=V(.017,.007,.027)*(1-S(.10,.54,mid));
  c+=V(-.016,.026,.073)*o.cool*(1-S(.12,.68,mid));
  c+=V(.103,.022,-.041)*o.warmth*S(.08,.9,mid);
  c*=1.f-o.vignette*clamp1(radius*2.17f);
  c=highlightRoll(c);
  c=mix(c,V(1.f,.991f,.962f),o.fadeWhite);
  float n=(rf(hash3(x,y,frame*2))+rf(hash3(x,y,frame*2+1))-1.f);
  c+=o.grain*n*(1.32f-.51f*clamp1(mid));
  dest(x,y)=sat(c);
 }
 src=move(dest);
}

