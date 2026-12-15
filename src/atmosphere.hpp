#pragma once
#include "raster.hpp"
#if defined(__SSE4_1__) && !defined(WHALE_PORTABLE)
#include <immintrin.h>
#endif
struct Voxel{
 float d,l,s,b;
};
#if defined(__SSE4_1__) && !defined(WHALE_PORTABLE)
inline __m128 fetch4(const Cell*a){unsigned int i;memcpy(&i,a,4);return _mm_cvtepi32_ps(_mm_cvtepu8_epi32(_mm_cvtsi32_si128(i)));}
inline Voxel fetchCloud(const Cell *g,float x,float y,float z){
 int i=x,j=y,k=z;
 __m128 a=_mm_set1_ps(x-i),b=_mm_set1_ps(y-j),c=_mm_set1_ps(z-k);
 auto p=g+(k*CQ+j)*CQ+i;
 auto lin=[](__m128 v,__m128 w,__m128 t){return v+(w-v)*t;};
 auto at=[&](int start){return lin(fetch4(p+start),fetch4(p+start+1),a);};
 auto layer=[&](int start){return lin(at(start),at(start+CQ),b);};
 Voxel o;_mm_storeu_ps(&o.d,lin(layer(0),layer(CQ*CQ),c)*_mm_set1_ps(1.f/255));
 return o;
}
#else
// Scalar fall-back for non-x86 systems. Both Clang and GCC can vectorise the four channels.
inline Voxel fetchCloud(const Cell *g,float x,float y,float z){
 int i=x,j=y,k=z;
 x-=i;y-=j;z-=k;
 const Cell*p=g+(k*CQ+j)*CQ+i;
 auto interp=[&](int t){
  auto l=[&](int q){auto at=[&](int a)->float{
   return reinterpret_cast<const u8*>(p+q+a)[t];
  };return mix(mix(at(0),at(1),x),mix(at(CQ),at(CQ+1),x),y);};
  return mix(l(0),l(CQ*CQ),z)*(1.f/255);
 };
 return {interp(0),interp(1),interp(2),interp(3)};
}
#endif
struct VaporPixel{
 V c;float a,z,ext;
};
inline VaporPixel operator+(VaporPixel a,VaporPixel b){return {a.c+b.c,a.a+b.a,a.z+b.z,a.ext+b.ext};}
inline VaporPixel operator*(VaporPixel a,float f){return {a.c*f,a.a*f,a.z*f,a.ext*f};}
inline VaporPixel bilerp(const VaporPixel *p,int w,float x,float y){
 return (p[0]*(1-x)+p[1]*x)*(1-y)+(p[w]*(1-x)+p[w+1]*x)*y;
}
struct Composite{V color;float transmission=1;};
struct Layer{
 int x0=0,y0=0,w=0,h=0;
 float res=1;
 vector<VaporPixel> pix;
 void trace(const World&o,const Puff&a,float rescale){
  auto&cam=o.cam;res=rescale;float I=1.f/res;
  V z=norm(V(-o.sun.x,0,-o.sun.z)),x=unitcross(Y,z);
  R r={x*a.flip,Y,z};
  V radius=a.radius;
  float xlo=W*2,xhi=-W,ylo=H*2,yhi=-H;
  bool inside=false,vis=false;
  for(int i=0;i<8;i++){
    V p=a.center+r*(V(i&1?1:-1,i&2?1:-1,i&4?1:-1)*radius);
    V d=cam.project(p);
    if(d.z<.001){inside=true;continue;}
    vis=true;xlo=min(xlo,d.x);xhi=max(xhi,d.x);ylo=min(ylo,d.y);yhi=max(yhi,d.y);
  }
  if(!vis)return;
  if(inside){xlo=ylo=0;xhi=W;yhi=H;}
  x0=max(-1,int(floorf(res*xlo))-2);y0=max(-1,int(floorf(res*ylo))-2);
  int x1=min(int(ceilf(res*W))+1,int(ceilf(res*xhi))+2),y1=min(int(ceilf(res*H))+1,int(ceilf(res*yhi))+2);
  if(x1<x0+2||y1<y0+2)return;
  w=x1-x0+1;h=y1-y0+1;
  pix.assign(w*h,{});
  vapor[a.index].load(a.index);
  const Cell*data=vapor[a.index].grid.data();
  V inv=V((CQ-1)*.5f)/radius;
  V origin=r.inv(cam.eye-a.center)*inv+V((CQ-1)*.5f);
  float scale=powf(radius.x*radius.y*radius.z,1.f/3);
  float density=30.9f*a.thick/scale;
  float ds=o.cloudStep;
  float weather=o.weather;
  V shadow=mix(col(0x273a85),col(0x6462a2),weather);
  V sky=mix(col(0x7097df),col(0xb9c4fa),weather);
  V violet=mix(col(0xad79c5),col(0xffa789),weather);
  V sunlight=mix(col(0xff9594),col(0xffda88),weather);
  V white=mix(col(0xffdfa7),col(0xfff3d5),weather);
  #pragma omp parallel for schedule(dynamic,4)
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){
    V ray=cam.ray((x0+i)*I,(y0+j)*I);
    V d=r.inv(ray)*inv;V rcp=V(1)/(d+V(.00000001f));
    V ta=(V(.01f)-origin)*rcp,tb=(V(CQ-1.01f)-origin)*rcp;
    V mn=min(ta,tb),mxv=max(ta,tb);
    float start=max(.025f,mx(mn)),end=-mx(-mxv);
    if(start>=end)continue;
    float step=ds/len(d),mag=len(ray),sampleLen=step*mag*density;
    V off=d*step;float n=(end-start)/step;
    if(n<.55f)continue;
    V q=origin+d*start+.5f*off;
    float direct=0,ambient=0,scatter=0,T=1,dp=0,var=0,powder=0;
    float den2=0;
    // Quantisation is stable in cloud coordinates. Only empty air takes longer steps.
    float m=.5f;
    while(m<n&&T>.005f){
      int ix=int(q.x),iy=int(q.y),iz=int(q.z);
      if((unsigned)ix>=CQ-1u||(unsigned)iy>=CQ-1u||(unsigned)iz>=CQ-1u)break;
      Voxel v=fetchCloud(data,q.x,q.y,q.z);
      if(v.d>0){
       float e=sampleLen*v.d;
       float wgt=T*e/(1+.5f*e+.08333333f*e*e);
       T-=wgt;
       direct+=v.l*wgt;ambient+=v.s*wgt;scatter+=v.b*wgt;powder+=wgt*v.d*v.l;
       dp+=m*wgt;var+=m*m*wgt;den2+=v.d*wgt;
      }
      float shift=v.d<.00001f?1.87f:1.f;
      q+=off*shift;m+=shift;
    }
    float coverage=1-T;if(coverage<.001f)continue;
    float gain=1.f/coverage;
    direct*=gain;ambient*=gain;scatter*=gain;powder*=gain;dp*=gain;
    float spread=step*sqrtf(max(0.f,var*gain-dp*dp));
    float depth=start+step*dp;
    float h01=clamp1(.5f+.5f*(cam.eye.y+ray.y*depth-a.center.y)/radius.y);
    float align=clamp1(dot(ray,o.sun)/mag);
    float silver=.21f+.74f*ps(align,5.f)+.66f*ps(align,28.f);
    float l=.43f*direct+.35f*scatter+.28f*ambient;
    l*=a.luster;
    float high=S(.68,.97,l);
    V c=mix(shadow,sky,clamp1(.06f+.54f*h01+.47f*ambient+.17f*scatter));
    c+=V(.135,.077,.082)*S(.36,.57,scatter);
    float sat=clamp1(S(.24f,.64f,l)*(.44f+.37f*weather+.17f*align));
    c=mix(c,violet,sat);
    c=mix(c,sunlight,S(.51f,.875f,l));
    c=mix(c,white,high*.95f);
    c+=V(1,.78,.48)*(.39f*powder*silver+.22f*ps(direct,2.5f)*silver)*a.luster;
    c*=o.mist*a.shade;
    c=mix(o.haze,c,expf(-o.air*.69f*max(0.f,depth-4)));
    pix[j*w+i]={c*coverage,coverage,depth*coverage,max(spread*2.4f,step)*coverage};
  }
 }
 // Within a sub-exposure a cloud is nearly rigid. Project its integrated depth into the
 // second camera position and integrate the radiance along the projected velocity.
 void exposure(const Camera&cam,const Camera&later,V center){
  if(w<2||h<2)return;
  vector<VaporPixel> out(pix.size());
  float fallback=max(2.f,cam.local(center).z),m=clamp(W*res*.012f,3.f,24.f);
  #pragma omp parallel for schedule(dynamic,8)
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    int idx=y*w+x;
    auto p=pix[idx];
    if(p.a<.00001f&&pix[y*w+max(0,x-4)].a+pix[y*w+min(w-1,x+4)].a+
      pix[max(0,y-4)*w+x].a+pix[min(h-1,y+4)*w+x].a<.00001f)continue;
    float depth=p.a>.00001f?p.z/p.a:fallback;
    float i=(x+x0)/res,j=(y+y0)/res;
    V u=later.project(cam.eye+cam.ray(i,j)*depth);
    V d=V(u.x-i,u.y-j)*res;
    float amount=len(d);
    if(amount<.39f){out[idx]=p;continue;}
    if(amount>m)d*=m/amount;
    int n=clamp(int(min(m,amount)*.71f+.96f),1,12);
    VaporPixel sum=p;
    for(int tap=-n;tap<=n;tap++){
      if(!tap)continue;
      float k=tap/(n+.5f);
      float a=clamp(x+d.x*k,0.f,w-1.001f),b=clamp(y+d.y*k,0.f,h-1.001f);
      sum=sum+bilerp(&pix[int(b)*w+int(a)],w,a-int(a),b-int(b));
    }
    out[idx]=sum*(1.f/(2*n+1));
  }
  pix.swap(out);
 }
 // Collapsing the unoccluded portion once per shutter interval saves repeatedly
 // integrating the same far clouds for every subpixel in the background.
 template<bool cached> void over(Buffer*b, Composite*sky, const int*lo=nullptr,const int*hi=nullptr)const{
  if(!w)return;
  int l=max(0,int(ceilf(x0/res))),u=min(W-1,int((x0+w-1.01f)/res));
  int t=max(0,int(ceilf(y0/res))),d=min(H-1,int((y0+h-1.01f)/res));
  #pragma omp parallel for
  for(int y=t;y<=d;y++){
   float v=y*res-y0;int j=v;v-=j;
   int left=l,right=u;
   if(lo){left=max(left,lo[y]);right=min(right,hi[y]);}
   for(int x=left;x<=right;x++){
    int k=y*W+x;
    if(lo&&b->z[k]<=0)continue;
    float a=x*res-x0;int i=a;a-=i;
    const VaporPixel*src=pix.data()+j*w+i;VaporPixel p=res==1?*src:bilerp(src,w,a,v);
    if(p.a<=.00001)continue;
    if constexpr (cached){
      sky[k].color=sky[k].color*(1-p.a)+p.c;
      sky[k].transmission*=1-p.a;
    }else{
      float s=1.f;
      if(b->z[k]>0){
       float z=p.a/b->z[k];s=S(p.z-p.ext,p.z+p.ext,z);
       if(s==0)continue;
      }
      b->img.px[k]=b->img.px[k]*(1-s*p.a)+p.c*s;
    }
   }
  }
 }
};
struct CloudPass{
 vector<Layer> layers;
 vector<Composite> sky;
 void bake(const World&o,float scale,const Camera*later=nullptr){
  layers.clear();
  // Order fixed in the art direction for stable intersections through camera moves.
  for(auto& a:o.clouds){
   layers.emplace_back();layers.back().trace(o,a,scale);
   if(later)layers.back().exposure(o.cam,*later,a.center);
  }
  sky.clear();
  if(later&&!layers.empty()){
   sky.assign(W*H,{});
   for(auto&l:layers)l.over<true>(nullptr,sky.data());
  }
 }
 float transmission(V p)const{
  float factor=1;
  for(auto&l:layers){
    float x=p.x*l.res-l.x0,y=p.y*l.res-l.y0;
    if(x<0||y<0||x>=l.w-1||y>=l.h-1)continue;
    int i=x,j=y;
    VaporPixel v=bilerp(l.pix.data()+j*l.w+i,l.w,x-i,y-j);
    if(v.a>.00001f)factor*=1-v.a*S(v.z-v.ext,v.z+v.ext,v.a*p.z);
  }
  return factor;
 }
 void over(Buffer&b)const{
  if(sky.empty()){for(auto&l:layers)l.over<false>(&b,nullptr);return;}
  vector<int> lo(H,W),hi(H,-1);
  #pragma omp parallel for
  for(int y=0;y<H;y++){
    int i0=W,i1=-1;
    for(int x=0;x<W;x++){
      int k=y*W+x;
      if(b.z[k]>0){i0=min(i0,x);i1=x;continue;}
      b.img.px[k]=b.img.px[k]*sky[k].transmission+sky[k].color;
    }
    lo[y]=i0;hi[y]=i1;
  }
  for(auto&l:layers)l.over<false>(&b,nullptr,lo.data(),hi.data());
 }
};

