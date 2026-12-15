#pragma once
inline float bar(float x,float lo,float hi,float e=.004f){return S(lo-e,lo+e,x)*S(hi+e,hi-e,x);}
ColorA lacquer(const World&o,const Fragment&f,Mat m,const Lighting&l){
 V uv=f.uv;
 V base=m.c;float x=uv.x,a=uv.y,b=uv.z;
 V gold=col(0xffbb43),cream=col(0xfff1ce),red=col(0xff301f),ox=col(0x820f1a),navy=col(0x14243f);
 float rough=.35f,metallic=0,shine=1;
 if(m.s==PROPDISK){
   float u=2*x-1,v=2*a-1,r=sqrtf(u*u+v*v);
   if(r>.999f||r<.067f)return {V(0),0};
   float phi=atan2f(v,u)+.13f*r;
   // Two fast wooden blades. A small residual temporal component implies rotation.
   float q=phi+o.time*52.f+o.engine*2.1f;
   float blade=G(turn(2*q)*1.39f)+.29f*G(turn(2*q+1.16f)*.94f);
   float br=bar(r,.858f,.892f,.01f)+bar(r,.927f,.956f,.01f);
   V c=mix(col(0x382938),col(0xffd282),br);
   c+=V(.5,.69,1)*(.31f*G(turn(2*phi-1.28f)*3.f)+.24f*G(turn(2*phi-1.97f)*2.4f));
   c+=l.sun*G(turn(2*q-.20f)*4.5f)*.68f;
   float alpha=(.062f+.16f*blade)*(.92f+.083f/r)*S(1,.919,r)+br*.151f+.039f*G((r-.985f)/.013f);
   return {c,clamp1(alpha)};
 }
 if(m.s==PLANESKIN){
   a=abs(turn(a));
   float q=clamp1((x+3.8f)/5.65f);
   float line=1.76f-.617f*sq(1-q)+.26f*sinf(PI*q);
   float w=.076f+.061f*(1-q);
   base=mix(red,col(0xb40c17),.43f*S(1.03,2.8,a));
   base=mix(base,cream,bar(a,line-w,line+w));
   base=mix(base,gold,bar(a,line+w+.056f,line+w+.129f));
   base=mix(base,navy,bar(a,line-.134f-w,line-.056f-w));
   base=mix(base,cream,S(2.57,2.61,a)*.91f);
   base=mix(base,ox,.38f*G((x-1.446f)/.026f));
   base=mix(base,col(0x6a1a23),.5f*S(1.639,1.736,x));
   // Stamped panels, seams and fasteners.
   float seam=G(tri(x*1.12f+.17f)*156.f)*.18f+G(tri(a*1.77f-.1f)*182.f)*.21f;
   base*=1-seam;
   base+=V(.10,.078,.043)*G(tri(x*1.12f+.191f)*128.f);
   base*=.97f+.026f*noise(x*18,a*7,51);
   float aoc=.28f*G((x-.21f)/1.03f,(a-2.34f)/.37f)+.17f*G((x+.56f)/.88f,a/.89f);
   base*=1-aoc;
   rough=.28f;
 }else if(m.s==AIRFOIL){
   float t=abs(x),h=cosf(a);
   bool tail=b>1.5f;
   float w=tail?1.4f:1.f;float start=tail?.52f:.747f;
   base=mix(red,col(0xca1126),.21f+.19f*h);
   base=mix(base,cream,bar(t,start,start+.072f*w,.0012f*w));
   base=mix(base,gold,bar(t,start-.037f*w,start-.015f*w,.0012f*w));
   base=mix(base,navy,bar(t,start+.082f*w,start+.103f*w,.0012f*w));
   base=mix(base,cream,bar(t,start+.112f*w,start+.128f*w,.0012f*w));
   base=mix(base,cream,S(.946,.961,h)*.85f);
   base=mix(base,gold,bar(h,.856f,.89f,.008f)*.915f);
   float rib=tri(x*(tail?10.f:19.f));
   base*=1.f-.104f*G(rib*13.5f)-.044f*G(rib*3.5f);
   base+=V(.05,.03,.011)*G((rib-.091f)*18);
   if(h<-.61f&&t>.417f)base*=.92f;
   if(tail)base*=1-.325f*G((h+.297f)/.019f);
   if(!tail&&t>.36f&&t<.63f){
    V p((t-.512f)*4.75f,(h-.06f)*.787f);
    float r=len(p);
    base=mix(base,cream,S(.465,.447,r));base=mix(base,navy,S(.417,.398,r));
    float u=abs(p.x),v=abs(p.y);
    base=mix(base,gold,S(.37,.337,u+v+5.9f*u*v));
    base=mix(base,cream,S(.195,.142,abs(u-v)*4.7f+.83f*(u+v))*.99f);
   }
   rough=.34f;
 }else if(m.s==TAILART){
   float t=-x-.20f*a;
   base=mix(red,cream,S(.55,.565,a));
   base=mix(base,gold,bar(a,.45,.51,.009));
   base=mix(base,navy,bar(a,.79,.855,.009));
   base*=1-.41f*G((t-3.522f)*118);
   float u=(x+3.5f-.106f*a)*6.9f,v=(a-.284f)*5.18f;
   float zero=abs(sqrtf(sq((u+.56f)*1.9f)+sq(v))- .805f)-.21f;
   float seven=min(max(abs(u-.54f)-.49f,abs(v-.79f)-.19f),max(abs(u-.342f*v-.599f)-.185f,abs(v+.12f)-.86f));
   base=mix(base,cream,S(.1f,0.f,min(zero,seven)));
   rough=.36f;
 }else if(m.s==WHEEL){
   base=mix(red,cream,bar(abs(a),1.065f,1.32f,.024f));
   base=mix(base,gold,bar(abs(a),.872f,.98f,.02f));
 }else if(m.s==CLOTH){
   base=m.c;rough=.93f;shine=.22f;
   if(m.b>.5f){
    base=mix(base,cream,bar(x,.839f,.874f,.008f)+bar(x,.911f,.932f,.006f));
    return {base*(V(.74,.53,.44)+V(.46,.5,.36)*abs(l.ld))+V(.052,.03,.046)+l.sun*l.edge*.42f};
   }
 }else if(m.s==LENS){
   return {mix(l.env()*V(.93,1,1.2),m.c,.48f)+l.sun*(l.spec(80)+.9f*l.edge)+V(.22,.53,.72)*G((l.ref.y-.16f)*21)};
 }
 float warm=clamp1(l.n.y*.39f+.56f);
 V shaded=base*mix(V(.58,.415,.56),V(.83,.60,.76),warm)+V(.052,.025,.083);
 V lit=base*V(1.11,.927,.831)+V(.072,.028,.017);
 V c=mix(shaded,lit,clamp1(l.light*1.28f));
 c+=V(.09,.13,.24)*l.fres*.47f;
 c+=l.env()*((.052f+.148f*l.fres)*shine);
 c+=l.sun*(.92f*l.edge+shine*(l.spec(320.f)*1.16f+.33f*l.spec(95.f)+.13f*l.spec(28.f)));
 c+=V(.58,.74,.96)*G((l.ref.y-.21f)*15.f)*.24f*shine;
 c+=V(.46,.28,.36)*G((l.ref.y+.44f)*10.f)*.12f*shine;
 return {c};
}

