#include "director.hpp"
#include "finale.hpp"
// Command: whale file-pattern width start-frame [stop (exclusive)] [samples] [detail] [cloud ratio] [cloud samples] [stride] [bits].
// '-' on stdout is a raw PPM stream used by ffmpeg.
void setup(World&o,float time,int shot){
 o.time=time;o.shot=shot;o.t=time-float(cut[shot-1])/FPS;o.s=(o.t*FPS)/(cut[shot]-cut[shot-1]);
 o.cloudStep=quality<1?2.74f:quality==1?2.04f:quality==2?1.51f:1.17f;
 switch(shot){
  case 1:compassScene(o);break;
  case 2:flightScene(o);break;
  case 3:chaseScene(o);break;
#ifdef FINALE
  case 4:emergeScene(o);break;
  case 5:irisScene(o);break;
  case 6:homeScene(o);break;
#endif
 }
}
int main(int argc,char**argv){
 if(argc<4){cerr<<"whale file-pattern width start-frame [stop] [spp] [detail] [volume-res] [cloud-spp] [step] [bits]\n";return 1;}
 W=atoi(argv[2]);H=round(W/ASPECT);A=float(W)/H;
 int start=atoi(argv[3]),end=argc>4?atoi(argv[4]):start+1,samples=argc>5?atoi(argv[5]):1;
 quality=argc>6?atoi(argv[6]):1;
 float res=argc>7?atof(argv[7]):.58f;
 int cloudSamples=argc>8?atoi(argv[8]):1,step=argc>9?atoi(argv[9]):1,depth=argc>10?atoi(argv[10]):8;
 if(W<64||W>8192||start<0||end>END||start>=end||step<=0||samples<1||cloudSamples<1||cloudSamples>samples||res<.05f||res>1.f||(depth!=8&&depth!=16))return 2;
 omp_set_num_threads(workerCount());initNoise();loadSky();
 Buffer buf;double begin=seconds();
 for(int frame=start;frame<end;frame+=step){
  int shot=shotAt(frame);
  double t=seconds(),assembly=0,clouds=0,draw=0,comp=0;
  World o;Tex film(W,H);CloudPass pass;
  int lastCloud=-1;vector<float> depthMap;
  float shutter=shot==1?.42f:shot==3?.525f:shot==5?.39f:.46f;
  for(int i=0;i<samples;i++){
   float s=(i+.5f)/samples,dt=(s-.5f)*shutter;
   float u=samples==1?.5f:fract(.5f+i*.754877666f+.072f),v=samples==1?.5f:fract(.5f+i*.569840291f-.059f);
   float jx=u-.5f,jy=v-.5f;
   float lens= samples==1?0:sqrtf(fract(.53f+i*.6823278f));
   float aa=(i+.257f)*2.399963f;
   o.g.clear();o.clouds.clear();o.shadowRadius=o.otherRadius=0;
   double clock=seconds();
   setup(o,(frame+.5f+dt)/FPS,shot);
   assembly+=seconds()-clock;
   clock=seconds();
   int layer=cloudSamples*i/samples;
   if(layer!=lastCloud){
     lastCloud=layer;
     if(!o.clouds.empty() && samples>=3 && quality>0){
      const float center=(frame+.5f+shutter*((layer+.5f)/cloudSamples-.5f))/FPS;
      World v,w;setup(v,center,shot);setup(w,center+.5f*shutter/(cloudSamples*FPS),shot);
      pass.bake(v,res,&w.cam);
     }
     else pass.bake(o,res);
   }
   clouds+=seconds()-clock;
   float ap=lens*o.aperture;
   o.cam.jitter(jx,jy,ap*cosf(aa),ap*sinf(aa),o.focus);
   clock=seconds();buf.reset();buf.bin(o.g,o.cam);
   int mapW=quality<=0?760:quality==1?1312:quality==2?2048:2688;
   if(o.shadowRadius>0)o.shadow.build(o.g,o.shadowOrigin,o.shadowRadius,o.sun,mapW);
   if(o.otherRadius>0)o.shadow2.build(o.g,o.otherOrigin,o.otherRadius,o.sun,mapW/2);
   buf.draw(o,false);buf.edges(o);buf.draw(o,true);
   draw+=seconds()-clock;clock=seconds();
   if(i==samples/2)depthMap=buf.z;
   pass.over(buf);buf.particles(o,pass);
   #pragma omp parallel for
   for(int k=0;k<W*H;k++)film.px[k]+=buf.img.px[k]*(1.f/samples);
   comp+=seconds()-clock;
  }
  double a=seconds();
  focusImage(film,depthMap,o);grade(film,o,frame);
  if(!strcmp(argv[1],"-"))film.save(stdout,depth);
  else{char path[1024];snprintf(path,sizeof(path),argv[1],frame);film.save(path,depth);}
  fprintf(stderr,"%04d | scene %d %6lu tri | geo %.2f vol %.2f obj %.2f cmp %.2f post %.2f | total %.2fs | avg %.2f\n",
    frame,shot,o.g.ts.size(),assembly,clouds,draw,comp,seconds()-a,seconds()-t,(seconds()-begin)/(1+(frame-start)/step));
 }
}
