#include "director.hpp"
#include "finale.hpp"
// Portrait key art. This uses the film's models but a different camera and staging.
void design(World&o,int n){
 o.time=12.48f;o.t=2.727f;o.shot=4;o.s=.66f;
 float phi=(n==0?.40f:n==1?.365f:.424f);
 float wave=n==0?2.442f:n==1?2.48f:2.036f;
 T tr{V(0,.00f,0),RY(-.194f)*RZ(phi)*RX(-.11f),92};
 o.wsize=92;o.whale=tr;
 V from=V(n==2?19:25,-11,110),to=V(-2.85f,5.36f,0);
 orient(o,2,from,to,n==2?46.8f:46.5f,-.017f,to-from,152,.582f,.469f);
 o.sun=norm(o.sky.sun()+.42f*Y);
 o.suncolor=V(1,.695,.362);o.flareDir=o.sky.sun();o.flare=.77f;
 o.shadowOrigin=tr.o;o.shadowRadius=61;
 o.haze=col(0x9bc3ef);o.air=.001353f;o.weather=.66f;
 o.spell=1;o.sky.bright=.986f;
 o.contrast=1.096f;o.saturation=1.083f;o.exposure=.983f;o.warmth=.41f;o.cool=.013f;
 o.grain=.006f;o.bloom=.18f;o.glare=.06f;o.vignette=.139f;o.fringe=.21f;
 o.cloudStep=quality>=2?.96f:2.1f;
 Cetacean whale{tr,wave,.41f};
 whale.build(o.g,quality>=2?2:1);whaleLights(o,whale,1.89f);
 auto planePath=[&](float t){
   float d=o.t-t;
   V p=V((n==2?-.77f:n==1?-.16f:1.45f)-41.f*d,(n==1?-18.9f:-19.72f)-14.82f*d-4.88f*d*d,42.1f-(n==1?17.4f:5.36f)*d-.65f*d*d);
   return T{p,RY((n==0?-.223f:n==1?-.507f:.34f)-.163f*d)*RZ(.321f-.041f*d)*RX((n==0?.275f:n==1?.52f:-.261f)+.17f*sinf(t*2.3f)),n==0?1.502f:n==1?1.37f:1.56f};
 };
 T plane=planePath(o.t);motivate(o,plane,.464f,.17f,2);
 ribbons(o,planePath,1.27f,.86f,1.99f,.33f);
 // A trail of stardust under the ventral surface
 Random rng{79243};
 for(int j=0;j<2410;j++){
  int side=rng()>.24f?1:-1;
  float s=rng(.027f,.975f),a=rng(.471f,2.90f)*side,q=rng();
  V p=whale.body(s,a,.002f);
  p+=V(-q*rng(8,24),q*rng(-12,5)-7.16f*q*q,side*q*rng(.5,18));
  V c=mix(V(.32,.84,1.4),V(1.38,.81,.36),rng());
  o.g.star(p,c*rng(.36f,1.61f),rng(.020,.149),j%51==0?1.87f:0,1,.14f);
 }
 for(float side:{-1.f,1.f})for(int j=0;j<8;j++){
   float r=rng(.22,.973f);
   V p=whale.flukePoint(whale.caudal(),whale.osc(.957f),side,r,.5f).p;
   auto f=[&](float u){return p+V(-43.f*u, -13.f*u+3.15f*sinf(2.25f*u)-.65f*j*u,side*6.19f*u+2.f*cosf(j)*u);};
   for(int k=0;k<79;k++)o.g.line(f(k/79.f),f((k+1.f)/79.f),V(.36,.84,1.15),.037f+.045f*sq(sinf(2.671f*j)),.46f*sq(1-k/79.f));
 }
 airSeeds(o,V(0,19,-9),V(87,118,59),885,2.13f,423,.89f);
 for(int j=0;j<260;j++){
  float x=rng(.0f,1.f),y=rng(.0f,.68f);
  if(y>.071f&&y<.249f&&fabs(x-.50f)<.326f)continue;
  V p=from+o.cam.ray(x*W,y*H)*154;
  o.g.star(p,mix(V(.59,.82,1.13),V(1.37,.87,.45),rng())*rng(.25,.88),rng(.036,.22),j%11==0?1.16f:0,1,.26f);
 }
 // Back and side walls of cloud.
 for(int j=0;j<8;j++){
  o.puff(V(-191+50*j,rng(-112,-79),rng(-193,-117)),V(rng(41,72),rng(22,57),rng(45,81)),j%7,1,.94f,1.08f,j%2?1:-1);
 }
 o.puff(V(-121,-21,-79),V(53,72,57),0,1,.94f,1.09f);
 o.puff(V(83,-38,-34),V(42,52,45),3,1,.951f,1.148f);
 for(int j=0;j<6;j++){
  o.puff(V(-83+32*j,rng(-81,-68),rng(-75,-31)),V(rng(25,41),rng(21,37),rng(27,42)),(j+2)%7,.93f,.973f,1.11f,j%2?1:-1);
 }
 o.puff(V(-67,-31,-27),V(34,33,32),5,.97f,.914f,1.079f,-1);
 o.puff(V(58,-46,6),V(24,33,32),3,1,.931f,1.18f);
 o.puff(V(27,-63,16),V(21,15,24),1,1,.961f,1.11f);
 o.puff(V(-18,-54,25),V(24,16,31),0,.87f,.941f,1.07f,-1);
 o.puff(V(-32.65f,-41.37f,41),V(27,24,23),4,1,.89f,1.07f);
 o.puff(V(49,-27,53),V(25,36,22),5,1,.913f,1.03f,-1);
 o.puff(V(28,-44,66),V(31,19,19),4,.9f,.87f,1.09f);
 o.puff(V(-20,-30,74),V(25,16,18),6,.76f,.82f,1.04f);
}
int main(int argc,char**argv){
 if(argc<5){cerr<<"poster file width pose supersampling [title-rgba]\n";return 1;}
 W=atoi(argv[2]);H=W*3/2;A=float(W)/H;
 int pose=atoi(argv[3]),samples=atoi(argv[4]);quality=samples>=4?3:1;
 omp_set_num_threads(workerCount());initNoise();loadSky();
 World o;design(o,pose);
 Buffer buf;CloudPass pass;pass.bake(o,quality>=3?.966f:.567f);
 o.shadow.build(o.g,o.shadowOrigin,o.shadowRadius,o.sun,quality>=3?3560:1280);
 o.shadow2.build(o.g,o.otherOrigin,o.otherRadius,o.sun,quality>=3?1536:892);
 Tex film(W,H);
 for(int i=0;i<samples;i++){
  float u=fract(.5f+i*.754877666f),v=fract(.5f+i*.569840291f);
  o.cam.jitter(u-.5f,v-.5f,0,0,1);
  buf.reset();buf.bin(o.g,o.cam);
  buf.draw(o,false);buf.edges(o);buf.draw(o,true);pass.over(buf);buf.particles(o,pass);
  #pragma omp parallel for
  for(int k=0;k<W*H;k++)film.px[k]+=buf.img.px[k]*(1.f/samples);
 }
 grade(film,o,0);
 if(argc>5){
  FILE *f=fopen(argv[5],"rb");if(!f)return 2;
  vector<u8> d(W*H*4);
  if(fread(d.data(),1,d.size(),f)!=d.size())return 3;fclose(f);
  for(int i=0;i<W*H;i++)film.px[i]=mix(film.px[i],V(d[i*4],d[i*4+1],d[i*4+2])/255.f,d[i*4+3]/255.f);
 }
 film.save(argv[1],8);
}
