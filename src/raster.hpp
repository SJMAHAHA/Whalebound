#pragma once
#include "mesh.hpp"
#include "vapor.hpp"
struct Fragment{
 V p,n,uv,view;
 float dist,foot;
};
struct ColorA{V rgb;float a=1;};
struct World{
 float time=0,t=0,s=0,focus=5,aperture=0;
 int shot=0;
 Camera cam;
 Sky sky;
 vector<Puff> clouds;float weather=.5f;V mist=V(1);float cloudStep=1.5f;
 void puff(V c,V r,int k,float den=1,float shade=1,float gloss=1,float flip=1){clouds.push_back({c,r,k,den,shade,gloss,flip});}
 Mesh g;
 V sun=norm(V(.72,.58,-.55)),suncolor=V(1,.66,.38),ambient=V(.71,.8,1),bounce=V(.69,.46,.59);
 V haze=col(0x98bcf9);
 float air=.001;
 V shadowOrigin;float shadowRadius=0;
 V otherOrigin;float otherRadius=0;
 SunMap shadow,shadow2;
 float contrast=1,vignette=.14f,saturation=1,fadeWhite=0,warmth=0,cool=0;float exposure=1,bloom=.2f,glare=.12f,fringe=.55f,grain=.007f,veiling=0,focusBlur=0;
 float eclipse=0,stars=0,spell=0,blink=0,shine=1,engine=1,flare=0;
 float wtime=0,wsize=1;
 V look;T whale,plane;
 V flareDir;
 float sunVis=1;V lightPos;
 V fog(V c,float depth,V pos)const{
  return mix(haze,c,expf(-air*depth));
 }
 float shadowAt(V p,float l)const{
  if(otherRadius&&len2(p-otherOrigin)<sq(otherRadius))return shadow2.visibility(p,l);
  return shadow.visibility(p,l);
 }
};
ColorA shade(const World &o,const Fragment &f,Mat m);
constexpr int tile=32;
struct Projected{
 int i,j,k,ref;
 int x0,y0,x1,y1;
 V u,v,z;
 float depth;
};
struct List{vector<int> opaque,blend;};
struct Buffer{
 Tex img;
 vector<float> z;
 vector<int> id;
 vector<V> pts;
 vector<Projected> triangles;
 vector<List> lists;
 vector<Point> clipped;
 int w,h,nx,ny;
 vector<float> alpha;
 Buffer():w(W),h(H),nx((w+tile-1)/tile),ny((h+tile-1)/tile),img(W,H),z(W*H),id(W*H){
  lists.resize(nx*ny);
 }
 void reset(){
  fill(z.begin(),z.end(),0.f);
  fill(id.begin(),id.end(),-1);
  triangles.clear();clipped.clear();for(auto &l:lists){l.opaque.clear();l.blend.clear();}
 }
 void bin(const Mesh&g,const Camera&cam){
  int n=g.vs.size();
  pts.resize(n);
  for(int i=0;i<n;i++){
   V p=cam.local(g.vs[i].p);
   pts[i]=p.z>=cam.near?cam.screen(p):p;
  }
  auto enqueue=[&](int i,int j,int k,int ref){
   V a=pts[i],b=pts[j],c=pts[k];
   int l=max(0,int(ceilf(min({a.x,b.x,c.x})))),r=min(w-1,int(floorf(max({a.x,b.x,c.x}))));
   if(l>r)return;
   int top=max(0,int(ceilf(min({a.y,b.y,c.y})))),bot=min(h-1,int(floorf(max({a.y,b.y,c.y}))));
   if(top>bot)return;
   float depth=a.z+b.z+c.z;
   V z=V(1/a.z,1/b.z,1/c.z);
   b-=a;c-=a;float area=b.x*c.y-b.y*c.x;if(abs(area)<1e-7f)return;
   float inv=1.f/area;
   V u=V(c.y,-c.x,-a.x*c.y+a.y*c.x)*inv,v=V(-b.y,b.x,a.x*b.y-a.y*b.x)*inv;
   int q=triangles.size();triangles.push_back({i,j,k,ref,l,top,r,bot,u,v,z,depth});
   bool tr=g.ts[ref].m.trans!=0;
   for(int y=top/tile;y<=bot/tile;y++)for(int x=l/tile;x<=r/tile;x++){
    auto&cell=lists[y*nx+x];(tr?cell.blend:cell.opaque).push_back(q);
   }
  };
  for(int a=0;a<(int)g.ts.size();a++){
   auto &t=g.ts[a];
   float za=pts[t.i].z,zb=pts[t.j].z,zc=pts[t.k].z;
   if(min({za,zb,zc})>=cam.near){enqueue(t.i,t.j,t.k,a);continue;}
   if(max({za,zb,zc})<cam.near)continue;
   int ids[3]{t.i,t.j,t.k},v[4],L=0;
   for(int j=0;j<3;j++){
    int p=ids[j],q=ids[(j+1)%3];
    float z=pts[p].z,w=pts[q].z;
    if(z>=cam.near)v[L++]=p;
    if((z>=cam.near)==(w>=cam.near))continue;
    float k=(z-cam.near)/(z-w);auto &l=g.vs[p],&r=g.vs[q];
    Point m(mix(l.p,r.p,k),mix(l.n,r.n,k),mix(l.t,r.t,k));
    v[L++]=pts.size();clipped.push_back(m);V h=cam.local(m.p);h.z=cam.near;pts.push_back(cam.screen(h));
   }
   enqueue(v[0],v[1],v[2],a);if(L==4)enqueue(v[0],v[2],v[3],a);
  }
 }
 void draw(const World&o,bool transparent){
  const Mesh&g=o.g;const Camera&cam=o.cam;
  auto v=[&](int i)->const Point&{return i<(int)g.vs.size()?g.vs[i]:clipped[i-g.vs.size()];};
  auto pixel=[&](const Projected&t,float u,float a,float rz,V dir)->ColorA{
   const Point&p=v(t.i),&q=v(t.j),&r=v(t.k);
   float f=1.f/rz;
   V w=V(1-u-a,u,a)*t.z*f;
   V normal=norm(p.n*w.x+q.n*w.y+r.n*w.z);
   if(dot(normal,dir)>0)normal=-normal;
   V pos=cam.eye+dir*f,uv=p.t*w.x+q.t*w.y+r.t*w.z;
   Fragment hit{pos,normal,uv,-norm(dir),f,f/cam.foc};
   auto value=shade(o,hit,g.ts[t.ref].m);
   value.rgb=o.fog(value.rgb,f,pos);
   return value;
  };
  #pragma omp parallel for schedule(dynamic,1)
  for(int tid=0;tid<nx*ny;tid++){
   int x0=tid%nx*tile,y0=tid/nx*tile,x1=min(w,x0+tile)-1,y1=min(h,y0+tile)-1;
   auto&list=transparent?lists[tid].blend:lists[tid].opaque;
   if(transparent)sort(list.begin(),list.end(),[&](int a,int b){return triangles[a].depth>triangles[b].depth;});
   for(int tr:list){
    auto&t=triangles[tr];
    int l=max(x0,t.x0),r=min(x1,t.x1),b=min(y1,t.y1);
    for(int y=max(y0,t.y0);y<=b;y++){
     float u=t.u.z+y*t.u.y+t.u.x*l,v=t.v.z+y*t.v.y+t.v.x*l;
     for(int x=l;x<=r;x++,u+=t.u.x,v+=t.v.x){
      if(min(u,v)<-1e-5f||u+v>1.00001f)continue;
      int k=y*w+x;
      float rz=t.z.x*(1-u-v)+t.z.y*u+t.z.z*v;
      if(rz<=z[k])continue;
      if(transparent){auto c=pixel(t,u,v,rz,cam.ray(x,y));img.px[k]=mix(img.px[k],c.rgb,c.a);}
      else{z[k]=rz;id[k]=tr;}
     }
    }
   }
   if(!transparent)for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
    int k=y*w+x;V ray=cam.ray(x,y);
    if(id[k]>=0){
     auto&t=triangles[id[k]];
     float u=t.u.z+t.u.x*x+t.u.y*y,v=t.v.z+t.v.x*x+t.v.y*y;
     img.px[k]=pixel(t,u,v,z[k],ray).rgb;
    }else img.px[k]=o.sky.sample(ray);
   }
  }
 }
 void edges(const World&o){
  // Restrained tint on discontinuities to echo the fine lines of a painted cel.
  float f=min(1.f,W/1500.f);
  #pragma omp parallel for
  for(int y=1;y<h-1;y++)for(int x=1;x<w-1;x++){
   int k=y*w+x;if(id[k]<0)continue;
   float t=z[k];
   float near=max(max(z[k-1],z[k+1]),max(z[k-w],z[k+w]));
   float far=min(min(z[k-1],z[k+1]),min(z[k-w],z[k+w]));
   float e=S(.005f,.024f,(near-t)/(t+1e-9f))*S(0.f,.25f,far/t);
   float r=S(.01f,.065f,(t-far)/t);
   img.px[k]*=V(1)-V(.22,.21,.15)*(e*f)-V(.12,.13,.09)*(r*f);
  }
 }
 template <class Layers> void particles(const World&o,const Layers&layers){
  auto &cam=o.cam;
  for(auto &s:o.g.streak){
   V a=cam.project(s.p),b=cam.project(s.q);
   if(min(a.z,b.z)<cam.near)continue;
   float R=s.width*cam.foc/a.z,alpha=s.alpha*min(1.f,R/.7f);R=max(R,.7f);
   float pad=R*1.5f;int x0=max(0,int(min(a.x,b.x)-pad)),x1=min(w-1,int(max(a.x,b.x)+pad));
   int y0=max(0,int(min(a.y,b.y)-pad)),y1=min(h-1,int(max(a.y,b.y)+pad));
   alpha*=layers.transmission((a+b)*.5f)*S(3,21,min(a.z,b.z)/s.width);
   if(alpha<.0001f)continue;
   V d=b-a;d.z=0;float inv=1.f/(len2(d)+1e-9f);
   for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
    V q=V(x-a.x,y-a.y,0);
    float t=clamp1(dot(q,d)*inv);
    if(z[y*w+x]*mix(a.z,b.z,t)>1.001)continue;
    float br=G(sqrtf(len2(q-d*t))/R)*alpha;
    img(x,y)+=s.c*br;
   }
  }
  for(auto&l:o.g.lights){
   V p=cam.project(l.p);if(p.z<cam.near)continue;
   float r=l.size*cam.foc/p.z;
   if(r<.035f)continue;
   float gain=min(1.f,sq(r/.66f)),sz=max(.66f,r),ray=l.ray;
   float t=max({sz*2.7f*l.stretch,sz*ray*5.5f,sz*3.5f});
   if(p.x<-t||p.y<-t||p.x>w+t||p.y>h+t)continue;
   if(z[clamp(int(p.y+.5f),0,h-1)*w+clamp(int(p.x+.5f),0,w-1)]*p.z>1.004f)continue;
   int x0=max(0,int(p.x-t)),x1=min(w-1,int(p.x+t)),y0=max(0,int(p.y-t)),y1=min(h-1,int(p.y+t));
   gain*=layers.transmission(p)*S(4,19,p.z/l.size);
   if(gain<.00005f)continue;
   float c=cosf(l.angle),s=sinf(l.angle);
   for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
    if(z[y*w+x]*p.z>1.006f)continue;
    float dx=(x-p.x)/sz,dy=(y-p.y)/sz,u=c*dx+s*dy,v=c*dy-s*dx;
    float d=sq(u/l.stretch)+v*v;
    float b=expf(-1.8f*d)+.115f*expf(-d*.27f);
    if(ray>0){
     float mx=max(abs(u),abs(v)),mn=min(abs(u),abs(v));
     b+=(1.f/(1+sq(mn*(1.7f+mx*1.1f))))*sq(clamp1(1-mx/(ray*5.5f)))*.62f;
    }
    img(x,y)+=l.c*(gain*b*expf(-o.air*p.z));
   }
  }
 }
};

