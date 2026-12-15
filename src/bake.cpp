#include "vapor.hpp"
using namespace std;
constexpr int N=CQ,N2=N*N,N3=N*N*N;
struct Field{
 vector<float> v;
 Field():v(N3){}
 float& operator()(int x,int y,int z){return v[(z*N+y)*N+x];}
 float at(float x,float y,float z)const{
  if(min({x,y,z})<0||max({x,y,z})>=N-1)return 0;
  int i=x,j=y,k=z;x-=i;y-=j;z-=k;
  auto a=v.data()+i+N*j+N2*k;
  auto l=[&](int t){return mix(mix(a[t],a[t+1],x),mix(a[t+N],a[t+N+1],x),y);};
  return mix(l(0),l(N2),z);
 }
};
struct Lump{V c,r;};
vector<Lump> lobes(int id){
 Random rng{uint(1000+78*id)};
 vector<Lump> p;
 p.push_back({V(0,-.15f,0),V(.682,.352,.56)});
 p.push_back({V(rng(-.17,.19),.13f,.04),V(.431,.478,.421)});
 for(int i=0;i<20;i++){
   float a=i*2.399963f;
   float u=rng(-.59f,.85f),w=sqrtf(1-u*u),f=rng(.71,.93);
   V m=V(cosf(a)*w,u,sinf(a)*w)*f*V(.692,.61,.604);
   m.y-=.036f;
   float r=rng(.187,.404);
   p.push_back({m,V(r,r*rng(.82,1.06),r*rng(.82,1.12))});
 }
 if(id==1||id==4||id==6){
  for(auto&b:p){b.c.y*=.72f;b.r.y*=.68f;}
 }
 if(id==8)p.resize(1);
 return p;
}
void bake(int id){
 double start=seconds();
 vector<Lump> l=lobes(id);
 Field density;
 vector<Cell> grid(N3);
 #pragma omp parallel for schedule(dynamic)
 for(int z=0;z<N;z++)for(int y=0;y<N;y++)for(int x=0;x<N;x++){
  V p=V(x,y,z)*(2.f/(N-1))-V(1);
  V q=p+V(32.56f+id,22.4f,7.3f*id);
  float edge=1-max({abs(p.x),abs(p.y),abs(p.z)});
  float d=-10;
  for(auto &b:l){
   V r=(p-b.c)/b.r;
   float a=b.r.x*(1-sqrtf(len2(r)));
   float k=.085f;d=max(d,a)+k*.25f*sq(max(0.f,1.f-abs(a-d)/k));
  }
  if(d<-.28f)continue;
  if(id<7){
   V warp(noise(q*4.4f),noise(q*4.8f+13.f),noise(q*4.3f-8.3f));
   float cum=fbm((q+warp*.046f)*5.45f,6,.531f);
   float puffs=fbm(q*13.5f+warp*.7f,5,.57f);
   float erosion=abs(puffs)*.038f;
   d+=.116f*cum-erosion+.058f*noise(q*21+cum*1.08f)+.025f*noise(q*38+puffs*.64f)+.017f*noise(q*63+cum*.52f);
   d=min(d-.047f,edge-.052f);
   float a=S(-.012f,.066f,d);
   density(x,y,z)=a*(.69f+.31f*S(-1,.24,puffs))+.0074f*S(-.094f,.025f,d)*S(.017,.205,edge);
  }else if(id==7){
   float v=fbm(q*V(3,6,5),6,.6f);
   d+=.185f*v-.169f;
   density(x,y,z)=S(-.145,.192,d)*S(.026,.25,edge)*.344f;
  }else{
   float v=fbm(q*V(4,11,5),6,.52f);d+=.114f*v;
   density(x,y,z)=S(-.312,.25,d)*S(.034,.255,edge)*.153f;
  }
 }
 double b=seconds();
 // Integrate light back toward the sun and use broad, offset sky probes to model multiple scattering.
 #pragma omp parallel for schedule(dynamic)
 for(int z=0;z<N;z++)for(int y=0;y<N;y++)for(int x=0;x<N;x++){
  float den=density(x,y,z);
  if(den<=.001f)continue;
  V p(x,y,z);
  auto probe=[&](V dir,int count,float k,float step){
   float total=0,ds=step,s=.52f*step;
   for(int i=0;i<count;i++){
    V a=p+dir*s;
    if(min({a.x,a.y,a.z})<0||max({a.x,a.y,a.z})>N-1)break;
    total+=ds*density.at(a.x,a.y,a.z);
    ds*=k;s+=ds;
   }
   return total*(2.f/N);
  };
  float tau=probe(norm(V(.16,.59,-.81)),21,1.14f,1.39f);
  float a=expf(-18.1f*tau);
  float up=probe(Y,12,1.28,1.9);
  float al=probe(norm(V(-1,.58,.52)),12,1.28f,2.53f);
  float ar=probe(norm(V(1,.73,.43)),12,1.28f,2.53f);
  float am=.52f*expf(-8.6f*up)+.23f*expf(-9.8f*al)+.25f*expf(-9.8f*ar);
  float scatter=.57f*expf(-6.8f*tau)+.23f*expf(-7.5f*probe(norm(V(.47,.61,-.72)),14,1.21f,2.4f))+
   .20f*expf(-7.5f*probe(norm(V(-.41,.61,-.72)),14,1.21f,2.4f));
  auto cv=[](float x){return (u8)(clamp1(x)*255+.5f);};
  grid[z*N2+y*N+x]=Cell{cv(den),cv(a),cv(am),cv(scatter)};
 }
 FILE*f=fopen(cloudFile(id).c_str(),"wb");if(!f)exit(1);fwrite(grid.data(),sizeof(Cell),grid.size(),f);fclose(f);
 fprintf(stderr,"Baked cloud %d | %.2f + %.2f s\n",id,b-start,seconds()-b);
}
int main(int argc,char**argv){
 omp_set_num_threads(workerCount());initNoise();
 if(argc==1)for(int i=0;i<NCLOUD;i++)bake(i);
 else for(int j=1;j<argc;j++)bake(atoi(argv[j]));
}
