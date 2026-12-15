#pragma once
#include <algorithm>
#include <array>
#include <vector>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <cstdlib>
#include <string>
#include <cmath>
#include <cassert>
#include <cstring>
#include <chrono>
#include <functional>
#include <numeric>
#include <memory>
#ifdef _OPENMP
#include <omp.h>
#else
inline void omp_set_num_threads(int){}
inline double omp_get_wtime(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
#endif
inline int workerCount(){
 const char* n=std::getenv("WHALE_THREADS");
 return n?std::clamp(std::atoi(n),1,96):4;
}
using namespace std;
using uint=unsigned int;
using u8=unsigned char;
constexpr float PI=M_PI, TAU=2*M_PI, RAD=PI/180;
inline float sq(float x){return x*x;}
inline float clamp1(float x){return max(0.f,min(1.f,x));}
inline float fract(float x){return x-floorf(x);}
inline float soft(float t){t=clamp1(t);return (3-2*t)*t*t;}
inline float ease(float x){x=clamp1(x);return x*x*x*(10+x*(6*x-15));}
inline float S(float a,float b,float x){return soft((x-a)/(b-a));}
inline float G(float x){return expf(-x*x);}
inline float G(float x,float y){return expf(-x*x-y*y);}
inline float ps(float x,float k){return powf(max(0.f,x),k);}
inline float spow(float x,float k){return copysignf(powf(abs(x),k),x);}
inline float tri(float x){return abs(fract(x+.5f)-.5f);}
inline float turn(float x){return x-floorf(x/TAU+.5f)*TAU;}
template<typename T> inline T mix(T x,T y,float t){return x+(y-x)*t;}
struct V{
  float x,y,z;
  constexpr V(float a=0):x(a),y(a),z(a){}
  constexpr V(float a,float b,float c=0):x(a),y(b),z(c){}
  V operator-()const{return {-x,-y,-z};}
  V &operator+=(V a){x+=a.x;y+=a.y;z+=a.z;return *this;}
  V &operator-=(V a){x-=a.x;y-=a.y;z-=a.z;return *this;}
  V &operator*=(V a){x*=a.x;y*=a.y;z*=a.z;return *this;}
  V &operator/=(float a){return *this*=1.f/a;}
  float& operator[](int i){return (&x)[i];}
  float operator[](int i)const{return (&x)[i];}
};
inline V operator+(V a,V b){return a+=b;}
inline V operator-(V a,V b){return a-=b;}
inline V operator*(V a,V b){return a*=b;}
inline V operator/(V a,float b){return a/=b;}
inline V operator/(V a,V b){return {a.x/b.x,a.y/b.y,a.z/b.z};}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float len2(V a){return dot(a,a);}
inline float len(V a){return sqrtf(len2(a));}
inline float lum(V a){return dot(a,V(.23,.69,.08));}
inline float mx(V a){return max(max(a.x,a.y),a.z);}
inline V max(V a,V b){return {max(a.x,b.x),max(a.y,b.y),max(a.z,b.z)};}
inline V min(V a,V b){return {min(a.x,b.x),min(a.y,b.y),min(a.z,b.z)};}
inline V norm(V a){return a*(1.f/sqrtf(len2(a)+1e-25f));}
inline V unitcross(V a,V b){return norm(cross(a,b));}
inline V refl(V d,V n){return n*(2*dot(d,n))-d;}
inline V powv(V a,float p){return {ps(a.x,p),ps(a.y,p),ps(a.z,p)};}
inline V expv(V a){return {expf(a.x),expf(a.y),expf(a.z)};}
inline V sat(V a){return min(max(a,V(0)),V(1));}
inline V col(uint c){return V((c>>16)&255,(c>>8)&255,c&255)*(1.f/255);}
constexpr V X(1,0,0),Y(0,1,0),Z(0,0,1);
struct R{
 V x=X,y=Y,z=Z;
 V operator*(V v)const{return x*v.x+y*v.y+z*v.z;}
 R operator*(R w)const{return {(*this)*w.x,(*this)*w.y,(*this)*w.z};}
 V inv(V v)const{return {dot(x,v),dot(y,v),dot(z,v)};}
 R inv()const{return {{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}};}
};
inline R RX(float a){float c=cosf(a),s=sinf(a);return {X,{0,c,s},{0,-s,c}};}
inline R RY(float a){float c=cosf(a),s=sinf(a);return {{c,0,-s},Y,{s,0,c}};}
inline R RZ(float a){float c=cosf(a),s=sinf(a);return {{c,s,0},{-s,c,0},Z};}
inline R axis(V x,V up=Y){x=norm(x);if(abs(dot(up,x))>.9999f)up=abs(x.z)>.92f?X:Z;V z=unitcross(x,up);return {x,cross(z,x),z};}
struct T{
 V o; R r;float k=1;
 V operator*(V p)const{return o+r*(p*k);}
 T operator*(T a)const{return {(*this)*a.o,r*a.r,k*a.k};}
 V inv(V p)const{return r.inv(p-o)/k;}
};
inline uint hash1(uint x){x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;return x^(x>>16);}
inline uint hash3(int x,int y,int z=0){return hash1(uint(x)*198491317u+uint(y)*6542989u+uint(z)*357239u+8675349u);}
inline float rf(uint n){return (n>>8)*(1.f/16777216);}
struct Random{
 uint n;
 float operator()(){return rf(hash1(++n));}
 float operator()(float a,float b){return mix(a,b,(*this)());}
 V ball(){float a=(*this)()*TAU,h=(*this)(-1,1),r=sqrtf(1-h*h);return V(r*cosf(a),h,r*sinf(a));}
};
constexpr int NS=128,NM=NS-1;
float noisevol[NS*NS*NS];
void initNoise(){for(int i=0;i<NS*NS*NS;i++)noisevol[i]=rf(hash1(i+237))*2-1;}
inline float nv(int x,int y,int z){return noisevol[((z&NM)*NS+(y&NM))*NS+(x&NM)];}
inline float noise(float x,float y,float z=0){
 int i=floorf(x),j=floorf(y),k=floorf(z);x-=i;y-=j;z-=k;
 x*=x*(3-2*x);y*=y*(3-2*y);z*=z*(3-2*z);
 auto layer=[&](int l){return mix(mix(nv(i,j,l),nv(i+1,j,l),x),mix(nv(i,j+1,l),nv(i+1,j+1,l),x),y);};
 return mix(layer(k),layer(k+1),z);
}
inline float noise(V p){return noise(p.x,p.y,p.z);}
inline float fbm(V p,int N=4,float k=.51f){
 float a=0,s=1;
 for(int i=0;i<N;i++){a+=s*noise(p);s*=k;p=V(1.6f*p.x+1.22f*p.y,-1.22f*p.x+1.6f*p.y,p.z*-2.03f)+V(11,24,19);}
 return a;
}
template<class K> K cubic(K a,K b,K c,K d,float t){
 return b+(c-a+((a*2.f-b*5.f+c*4.f-d)+((b-c)*3.f-a+d)*t)*t)*(.5f*t);
}
template<class K> K curve(float t,initializer_list<K> p){
 int n=p.size()-1;
 t=clamp1(t)*n;int i=min(n-1,(int)t);t-=i;
 auto a=p.begin();return cubic(a[max(0,i-1)],a[i],a[i+1],a[min(n,i+2)],t);
}
struct Key {float t,v;};
float track(float t,initializer_list<Key> p){
 auto a=p.begin();int n=p.size();
 if(t<=a[0].t)return a[0].v;
 int i=1;while(i<n&&t>a[i].t)i++;
 if(i>=n)return a[n-1].v;
 Key b=a[i-1],c=a[i],l=a[max(0,i-2)],r=a[min(n-1,i+1)];
 float d=c.t-b.t,u=(t-b.t)/d;
 return mix(b.v,c.v,u*u*(3-2*u))+u*(1-u)*d*((1-u)*(c.v-l.v)/(c.t-l.t)-u*(r.v-b.v)/(r.t-b.t));
}
inline float fracloop(float x){return abs(fract(.5f*x)*2-1);}
struct Tex{
 int w=0,h=0;
 vector<V> px;
 Tex(){}
 Tex(int x,int y):w(x),h(y),px(x*y){}
 V& operator()(int x,int y){return px[y*w+x];}
 V operator()(int x,int y)const{return px[y*w+x];}
 void load(string file,int W,int H){
  w=W;h=H;FILE *f=fopen(file.c_str(),"rb");if(!f){cerr<<"Missing "<<file<<endl;exit(1);}
  vector<u8> d(w*h*3);
  if(fread(d.data(),1,d.size(),f)!=d.size()){cerr<<"Size error "<<file<<endl;exit(1);}
  fclose(f);px.resize(w*h);
  for(int i=0;i<w*h;i++)px[i]=V(d[3*i],d[3*i+1],d[3*i+2])/255;
 }
 V samplep(float x,float y)const{
  x=clamp(x,0.f,w-1.001f);y=clamp(y,0.f,h-1.001f);int i=int(x),j=int(y);x-=i;y-=j;
  const V *a=px.data()+i+j*w;
  return mix(mix(a[0],a[1],x),mix(a[w],a[w+1],x),y);
 }
 V sample(float u,float v)const{return samplep(u*(w-1),v*(h-1));}
 void save(FILE*f,int depth=8)const{
  fprintf(f,"P6\n%d %d\n%d\n",w,h,depth==8?255:65535);
  vector<u8> out(w*h*3*(depth/8));int k=0;
  for(V c:px)for(int j=0;j<3;j++){
    float v=clamp1(c[j]);
    if(depth==8)out[k++]=int(v*255+.5f);
    else{int u=int(v*65535+.5f);out[k++]=u>>8;out[k++]=u&255;}
  }
  fwrite(out.data(),1,out.size(),f);
 }
 void save(string name,int d=8)const{FILE*f=fopen(name.c_str(),"wb");assert(f);save(f,d);fclose(f);}
};
struct Mips{
 vector<Tex> a;
 void make(Tex&&t){
  a.clear();a.push_back(move(t));
  while(min(a.back().w,a.back().h)>=8){
    Tex&b=a.back();Tex c(b.w/2,b.h/2);
    for(int j=0;j<c.h;j++)for(int i=0;i<c.w;i++)c(i,j)=b.samplep(i*2+.5f,j*2+.5f);
    a.push_back(move(c));
  }
 }
 V sample(float x,float y,float lod)const{
  int i=clamp(int(lod),0,int(a.size()-2));return mix(a[i].sample(x,y),a[i+1].sample(x,y),clamp1(lod-i));
 }
};
double seconds(){return omp_get_wtime();}
constexpr float ASPECT=64.f/27;
int W=960,H=405,quality=1;
float A=ASPECT;
struct Camera{
 V eye,fwd,right,up;
 float tanX=1,foc,dx=0,dy=0,near=.025;
 void aim(V pos,V at,float fov,float roll=0,V above=Y){
  eye=pos;fwd=norm(at-pos);V rx=unitcross(fwd,above),uy=cross(rx,fwd);
  right=rx*cosf(roll)+uy*sinf(roll);up=cross(right,fwd);tanX=tanf(fov*.5*RAD);foc=W*.5/tanX;
 }
 void jitter(float jx,float jy,float u,float v,float focus){
  eye+=right*u+up*v;dx=jx+u*foc/focus;dy=jy-v*foc/focus;
 }
 V local(V p)const{V d=p-eye;return V(dot(d,right),dot(d,up),dot(d,fwd));}
 V screen(V p)const{return V(W*.5f+dx+foc*p.x/p.z,H*.5f+dy-foc*p.y/p.z,p.z);}
 V project(V w)const{return screen(local(w));}
 V ray(float x,float y)const{return fwd+right*((x-W*.5f-dx)/foc)+up*((H*.5f-y+dy)/foc);}
};
Tex skytex[3];
void loadSky(){
 skytex[0].load("bake/dawn.rgb",1921,819);
 skytex[1].load("bake/azure.rgb",1918,820);
 skytex[2].load("bake/sunrise.rgb",1921,819);
}
struct Sky {
 int index=0;
 V F=-Z,Rt=X,Up=Y;
 float f=.4f,cu=.5,cv=.5,bright=1,pan=0;
 V tint=1;
 void align(int id,V dir,float hfov=95,float u=.5,float v=.5){
  index=id;F=norm(dir);Rt=unitcross(F,Y);Up=cross(Rt,F);
  f=.5f/tanf(.5f*hfov*RAD);cu=u;cv=v;
 }
 V direction(float u,float v)const{if(pan){float a=(u-cu)*pan,b=(cv-v)*pan/2.34f;return norm((F*cosf(a)+Rt*sinf(a))*cosf(b)+Up*sinf(b));}return norm(F+Rt*((u-cu)/f)+Up*((cv-v)/(f*2.34f)));}
 V sun()const{return direction(.7067f,.633f);}
 V uv(V d)const{if(pan){float a=dot(d,Rt),b=dot(d,F);return V(cu+atan2f(a,b)/pan,cv-atan2f(dot(d,Up),sqrtf(a*a+b*b))*2.34f/pan);}float s=f/max(.05f,dot(d,F));return V(cu+dot(d,Rt)*s,cv-dot(d,Up)*s*2.34f);}
 V sample(V d)const{
  V p=uv(d);
  float x=p.x,y=p.y;
  float edge=clamp1(max(abs(x-.5f),abs(y-.5f))-.5f);
  x=abs(x-2*floorf(x*.5f+.5f));
  y=abs(y-2*floorf(y*.5f+.5f));
  V c=skytex[index].sample(x,y)*bright*tint;
  if(index==2)c+=V(2.25,1.96,1.36)*G((x-.7067f)*310,(y-.6328f)*131);
  if(edge>0){
    V fog=mix(col(0xffb995),col(0x1767cd),S(-.15,.26,d.y));
    c=mix(c,fog,soft(edge*1.65f));
  }
  return c;
 }
};

