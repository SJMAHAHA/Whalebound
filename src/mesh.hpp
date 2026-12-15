#pragma once
#include "base.hpp"
enum Surface {
 PAINT, METAL, RUBBER, GILT, GLINT, LENS, CLOTH, GLASS, PROPDISK, TINT, FAN, HAIR,
 DIAL, INSTR, PANEL, PLANK, HAND, PLANESKIN, AIRFOIL, PLATE, WHEEL, FUSELOGO, TAILART,
 WHALE, FLIPPER, TUBERCLE, THROAT, LIP, BROW, EYE, IRIS, CORNEA, MAGIC, TRAIL, EXHAUST,
};
struct Mat{Surface s=PAINT;V c=1;float a=1,b=0,trans=0;};
struct Point{
 V p,n,t;
 Point(V p=0,V n=0,V t=0):p(p),n(n),t(t){}
};
struct Quad{int i,j,k;Mat m;};
struct Glow{
 V p,c;float size,ray,stretch,angle;
};
struct Streak{V p,q,c;float width,alpha;};
struct Mesh{
 vector<Point> vs;
 vector<Quad> ts;
 vector<Glow> lights;
 vector<Streak> streak;
 void clear(){vs.clear();ts.clear();lights.clear();streak.clear();}
 void star(V p,V color,float radius,float ray=0,float stretch=1,float angle=0){lights.push_back({p,color,radius,ray,stretch,angle});}
 void line(V p,V q,V c,float w,float a=1){streak.push_back({p,q,c,w,a});}
 int add(V p,V n,V uv=0){int i=vs.size();vs.emplace_back(p,n,uv);return i;}
 void tri(int i,int j,int k,Mat m){ts.push_back({i,j,k,m});}
 void quad(int a,int b,int c,int d,Mat m){tri(a,b,c,m);tri(a,c,d,m);}
 template<typename F> void grid(int U,int L,Mat m,F fn,int wrap=0){
  int a=vs.size();;
  for(int j=0;j<=L;j++)for(int i=0;i<=U;i++)
   vs.push_back(fn(i/(float)U,j/(float)L));
  auto v=[&](int i,int j)->Point&{return vs[a+j*(U+1)+i];};
  for(int j=0;j<=L;j++)for(int i=0;i<=U;i++){
   auto &b=v(i,j);
   if(len2(b.n)<.01f){
    V dx=v(i==U?((wrap&1)?1:U):i+1,j).p-v(i==0?((wrap&1)?U-1:0):i-1,j).p;
    V dy=v(i,j==L?((wrap&2)?1:L):j+1).p-v(i,j==0?((wrap&2)?L-1:0):j-1).p;
    b.n=unitcross(dx,dy);
   }
   if(i<U&&j<L){int k=a+j*(U+1)+i;quad(k,k+1,k+2+U,k+1+U,m);}
  }
 }
 void sphere(T tr,V r,Mat m,int U=16,int L=8){
  V ir=V(1)/r;
  grid(U,L,m,[&](float u,float v){
    float a=u*TAU,b=(v-.5f)*PI;
    V n(cosf(a)*cosf(b),sinf(b),sinf(a)*cosf(b));
    return Point(tr*(r*n),tr.r*norm(n*ir),n);
  });
 }
 void ball(V p,float r,Mat m,int U=10){sphere(T{p},r,m,U,max(4,U/2));}
 void tube(V a,V b,float ra,float rb,Mat m,int U=8,bool cap=false){
  if(len2(b-a)<1e-17)return;
  R r=axis(b-a);int k=vs.size();float f=(ra-rb)/len(b-a);
  for(int i=0;i<=U;i++){
   float t=float(i)/U,u=TAU*t;V d=r.y*cosf(u)+r.z*sinf(u);V n=norm(d+r.x*f);
   add(a+d*ra,n,V(0,t,ra));add(b+d*rb,n,V(1,t,rb));
   int j=k+i*2;if(i)quad(j-2,j,j+1,j-1,m);
  }
  if(cap)for(int i=0;i<2;i++)disk(i?b:a,i?r.x:-r.x,i?rb:ra,m,U);
 }
 void rod(V a,V b,float r,Mat m,int U=8,bool cap=false){tube(a,b,r,r,m,U,cap);}
 void disk(V p,V d,float rad,Mat m,int U=32){
  R r=axis(d);int k=add(p,r.x,V(.5,.5,0));
  for(int i=0;i<=U;i++){
   float a=TAU*i/U,c=cosf(a),s=sinf(a);
   int j=add(p+(r.y*c+r.z*s)*rad,r.x,V(c*.5f+.5f,-s*.5f+.5f,1));
   if(i)tri(k,j-1,j,m);
  }
 }
 void annulus(T tr,float ri,float ro,Mat m,int U=64){
  grid(U,1,m,[&](float u,float v){float a=u*TAU,c=cosf(a),s=sinf(a);V p=V(c,s,0)*mix(ri,ro,v);return Point(tr*p,tr.r.z,V(p.x/ro*.5f+.5f,.5f-p.y/ro*.5f,v));});
 }
 void torus(T tr,float r,float small,Mat m,int U=48,int L=8){
  grid(U,L,m,[&](float u,float v){
    V d=V(cosf(u*TAU),sinf(u*TAU),0),n=d*cosf(v*TAU)+Z*sinf(v*TAU);
    return Point(tr*(d*r+n*small),tr.r*n,V(u,v,r));
  });
 }
 // A turned surface around local Z. Profile pairs are (radius, height).
 void turnZ(T tr,initializer_list<V> p,Mat m,int U=96){
   auto a=p.begin();int L=int(p.size())-1;
   grid(U,L,m,[&](float t,float u){
    int i=roundf(u*L);
    V r=V(cosf(t*TAU),sinf(t*TAU),0),h=a[i],d=a[min(i+1,L)]-a[max(0,i-1)];
    return Point(tr*(r*h.x+Z*h.y),tr.r*norm(r*d.y-Z*d.x),V(t,u,h.x));
   });
 }
 template<typename F,typename D> void pipe(F f,D rad,Mat m,int L=32,int U=8,V up=Y){
  R last;int a=vs.size();
  for(int j=0;j<=L;j++){
   float t=j/(float)L;
   V center=f(t),tangent=norm(f(min(1.f,t+.5f/L))-f(max(0.f,t-.5f/L)));
   R r=axis(tangent,j?last.y:up);last=r;
   for(int i=0;i<=U;i++){
    float u=i*TAU/U;V d=r.y*cosf(u)+r.z*sinf(u);
    int k=add(center+d*rad(t),d,V(t,u,rad(t)));
    if(i&&j)quad(k,k-1,k-2-U,k-1-U,m);
   }
  }
 }
 void box(T tr,V r,Mat m){
  for(int i=0;i<3;i++)for(int s:{-1,1}){
   V x,y,z;x[i]=s;y[(i+1)%3]=1;z[(i+2)%3]=1;
   grid(1,1,m,[&](float u,float v){return Point(tr*(r*(x+y*(2*u-1)+z*(2*v-1))),tr.r*x,V(u,v));});
  }
 }
};
struct SunMap{
 V origin,i,j,k;float radius,scale;
 int w=0;
 vector<float> d;
 vector<V> p;
 V proj(V a)const{a-=origin;return V(dot(a,i)*scale+w*.5f,dot(a,j)*scale+w*.5f,dot(a,k)*scale);}
 void build(const Mesh &g,V center,float rad,V light,int res){
  w=res;scale=.5f*w/rad;radius=rad;origin=center;k=light;i=unitcross(k,Y);j=cross(i,k);
  p.resize(g.vs.size());d.assign(w*w,-1e20f);
  for(int l=0;l<(int)p.size();l++)p[l]=proj(g.vs[l].p);
  for(auto &t:g.ts){
   if(t.m.trans||t.m.s==MAGIC||t.m.s==GLINT||t.m.s==TRAIL)continue;
   V a=p[t.i],b=p[t.j],c=p[t.k];
   int x0=max(0,int(ceilf(min({a.x,b.x,c.x})))),x1=min(w-1,int(floorf(max({a.x,b.x,c.x}))));
   if(x0>x1)continue;
   int y0=max(0,int(ceilf(min({a.y,b.y,c.y})))),y1=min(w-1,int(floorf(max({a.y,b.y,c.y}))));
   if(y0>y1)continue;
   b-=a;c-=a;float det=b.x*c.y-b.y*c.x;if(abs(det)<1e-9)continue;
   float inv=1.f/det;float dx=c.y*inv,dy=-c.x*inv,ex=-b.y*inv,ey=b.x*inv;
   for(int y=y0;y<=y1;y++){
    float u=(x0-a.x)*dx+(y-a.y)*dy,v=(x0-a.x)*ex+(y-a.y)*ey;
    for(int x=x0;x<=x1;x++,u+=dx,v+=ex){
     if(u>=0&&v>=0&&u+v<=1){auto &z=d[y*w+x];z=max(z,a.z+b.z*u+c.z*v);}
    }
   }
  }
 }
 float visibility(V pos,float ndl)const{
  if(!w)return 1;
  V a=proj(pos);int x=floorf(a.x),y=floorf(a.y);
  if(x<2||y<2||x>=w-3||y>=w-3)return 1;
  float bias=.9f+min(3.6f,.75f/(.04f+abs(ndl)));a.z+=bias;
  float sum=0;
  for(int v=-1;v<=2;v++){
    float t=1.5f-abs(y+v-a.y);float wy=clamp1(t);
    for(int u=-1;u<=2;u++){
      float wx=clamp1(1.5f-abs(x+u-a.x));
      sum+=float(d[(y+v)*w+x+u]<=a.z)*(wx*wy);
    }
  }
  return sum*.25f;
 }
};

