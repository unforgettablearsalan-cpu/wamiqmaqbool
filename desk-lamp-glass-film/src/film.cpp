// Glass lamp film: path tracer. film outdir w h spp f0 f1 [step]   writes denoised half-float frames
#include "lamp.h"
#include "story.h"
#include <memory>
extern "C"{typedef struct OIDNDeviceImpl*OD;typedef struct OIDNFilterImpl*OF;OD oidnNewDevice(int);void oidnCommitDevice(OD);OF oidnNewFilter(OD,const char*);void oidnSetSharedFilterImage(OF,const char*,void*,int,size_t,size_t,size_t,size_t,size_t);void oidnSetFilterBool(OF,const char*,bool);void oidnCommitFilter(OF);void oidnExecuteFilter(OF);int oidnGetDeviceError(OD,const char**);void oidnReleaseFilter(OF);}
static float ez(float a,float b,float t){float x=clampf((t-a)/(b-a),0,1);return x*x*x*(x*(x*6-15)+10);}
static float eo(float a,float b,float t){float x=clampf((t-a)/(b-a),0,1);return 1-powf(1-x,3.2f);}
struct Rect{V c,u,v,n;V L;float soft;};           // light card: centre, half sides, facing n
struct State{float t;int shot;bool brass;Cam cam;vector<Rect>li;V bgd;float bgw,bgl;float pulse;float idle;float lit;V bulb,sdir;float rb;float x;const vector<int>*set;};
const V WARM(1.f,.47f,.13f),WHITE(1.f,.78f,.52f);
// ===== floor light: photons from the bulb through glass, landing on y=0 =====
const int CG=1100;const float CS=1.7f;const V CC(-.03f,0,.03f);
struct World{Lamp A;V bal{1,1,1};vector<V>ca;std::string key;
  struct H2{float t;int p;uint32_t id;float u,v;};
  bool trace(const State&S,V o,V d,H2&h,float tmax=1e30f)const{h.t=tmax;h.p=-1;V iv(1/(fabsf(d.x)<1e-9f?1e-9f:d.x),1/(fabsf(d.y)<1e-9f?1e-9f:d.y),1/(fabsf(d.z)<1e-9f?1e-9f:d.z));(void)iv;
    struct O{float t;int i;}od[20];int n=0;for(int i:*S.set){const Part&p=*A.P[i];V lo=p.Xi.p(o),ld=p.Xi.d(d);float a=0,b=h.t;for(int k=0;k<3;k++){float q=1/(fabsf(ld[k])<1e-9f?1e-9f:ld[k]);float x=(p.lo[k]-lo[k])*q,y=(p.hi[k]-lo[k])*q;if(x>y)std::swap(x,y);a=std::max(a,x);b=std::min(b,y);}if(a>b)continue;int j=n++;while(j>0&&od[j-1].t>a){od[j]=od[j-1];j--;}od[j]={a,i};}
    for(int k=0;k<n;k++){if(od[k].t>h.t)break;const Part&p=*A.P[od[k].i];Hit q;if(p.b.trace<false>(p.Xi.p(o),p.Xi.d(d),h.t,q)&&q.id!=~0u){h.t=q.t;h.p=od[k].i;h.id=q.id;h.u=q.u;h.v=q.v;}}return h.p>=0;}
  struct SP{V P,N,ng,T;float s,tt,cr;int mat;};
  void surf(const H2&h,V o,V d,SP&s)const{const Part&p=*A.P[h.p];const Mesh&m=p.m;uint32_t a=m.idx[h.id*3],b=m.idx[h.id*3+1],c=m.idx[h.id*3+2];float u=h.u,v=h.v,w=1-u-v;
    s.N=norm(p.X.d(m.n[a]*w+m.n[b]*u+m.n[c]*v));s.ng=norm(p.X.d(cross(m.p[b]-m.p[a],m.p[c]-m.p[a])));if(dot(s.ng,s.N)<0)s.ng=-s.ng;V t=p.X.d(m.tg[a]*w+m.tg[b]*u+m.tg[c]*v);s.T=norm(t-s.N*dot(t,s.N));s.s=m.us[a]*w+m.us[b]*u+m.us[c]*v;s.tt=m.ut[a]*w+m.ut[b]*u+m.ut[c]*v;s.cr=m.cr[a]*w+m.cr[b]*u+m.cr[c]*v;s.mat=m.mat[h.id];s.P=o+d*h.t;}
  V local(const H2&h,V P)const{return A.P[h.p]->Xi.p(P);}
  // shadow ray: glass and guides let light by, metal does not
  float vis(const State&S,V o,V d,float dist)const{float k=1;for(int i=0;i<14;i++){H2 h;if(!trace(S,o,d,h,dist))return k;int m=A.P[h.p]->m.mat[h.id];if(m!=GLASS&&m!=FIL&&m!=GLOBE&&m!=CORE)return 0;k*=.93f;float s=h.t+3e-6f;o=o+d*s;dist-=s;if(dist<=0)return k;}return k;}
  static float fres(float c,float n){float s2=n*n*(1-c*c);if(s2>=1)return 1;float ct=sqrtf(1-s2);float a=(n*c-ct)/(n*c+ct),b=(c-n*ct)/(c+n*ct);return .5f*(a*a+b*b);}
  static float ior(float l){return 1.492f+.042f*l*l+.008f*l;}         // l 0 red .. 1 blue, a little stronger than real glass
  static V spec(float l){V c(std::max(0.f,1-fabsf(l-.10f)/.42f)+std::max(0.f,1-fabsf(l-1.f)/.12f)*.25f,std::max(0.f,1-fabsf(l-.48f)/.34f),std::max(0.f,1-fabsf(l-.86f)/.36f));return (c+V(.03f))*NORM();}
  static V NORM(){static V n=[]{V s(0);for(int i=0;i<4096;i++){float l=(i+.5f)/4096;s+=V(std::max(0.f,1-fabsf(l-.10f)/.42f)+std::max(0.f,1-fabsf(l-1.f)/.12f)*.25f,std::max(0.f,1-fabsf(l-.48f)/.34f),std::max(0.f,1-fabsf(l-.86f)/.36f))+V(.03f);}s=s/4096;return V(1/s.x,1/s.y,1/s.z);}();return n;}
  void photons(const State&S,size_t N,uint32_t seed){ca.assign((size_t)CG*CG,V(0));int nt=omp_get_max_threads();vector<vector<V>>loc(nt);
    #pragma omp parallel
    {auto&L=loc[omp_get_thread_num()];L.assign((size_t)CG*CG,V(0));
     #pragma omp for schedule(dynamic,4096)
     for(size_t i=0;i<N;i++){Rng g{(uint32_t)i,seed};float a,b,e,f;g.get(a,b);g.get(e,f);float z=1-2*a,r=sqrtf(std::max(0.f,1-z*z));V n(r*cosf(2*PI*b),z,r*sinf(2*PI*b));M fr=alongY(V(0),n,V(.31f,.2f,.9f));float q=sqrtf(e);V d=norm(fr.c0*(q*cosf(2*PI*f))+fr.c2*(q*sinf(2*PI*f))+n*sqrtf(1-e));V o=S.bulb+n*S.rb;double ld=(i+.5)*.6180339887498949;float l=(float)(ld-floor(ld));V be=S.brass?V(1):spec(l);float io=ior(l);
       for(int k=0;k<16;k++){H2 h;bool hit=trace(S,o,d,h);float tf=d.y<-1e-5f?-o.y/d.y:1e30f;
         if(tf<(hit?h.t:1e30f)){V P=o+d*tf-CC;float x=(P.x/CS+.5f)*CG,y=(P.z/CS+.5f)*CG;if(x>=0&&y>=0&&x<CG&&y<CG)L[(size_t)((int)y)*CG+(int)x]+=be;break;}
         if(!hit)break;SP s;surf(h,o,d,s);if(s.mat==FIL||s.mat==GLOBE||s.mat==CORE){o=s.P+d*3e-6f;continue;}
         if(s.mat==ENAMEL){be=be*V(.80f,.77f,.71f);float e1,f1;g.get(e1,f1);V n=dot(s.N,d)<0?s.N:-s.N;M fq=alongY(V(0),n,V(.3f,.2f,.9f));float qq=sqrtf(e1);d=norm(fq.c0*(qq*cosf(2*PI*f1))+fq.c2*(qq*sinf(2*PI*f1))+n*sqrtf(1-e1));o=s.P+n*4e-6f;continue;}
         if(s.mat!=GLASS)break;
         bool in=dot(d,s.ng)<0;V nn=in?s.N:-s.N,gg=in?s.ng:-s.ng;float c=-dot(d,nn);if(c<1e-3f){nn=gg;c=-dot(d,nn);}float eta=in?1/io:io;float F=fres(c,eta);if(g.g1()<F){d=norm(d+nn*(2*c));if(dot(d,gg)<0)break;o=s.P+gg*4e-6f;}else{float ct=sqrtf(std::max(0.f,1-eta*eta*(1-c*c)));d=norm(d*eta+nn*(eta*c-ct));o=s.P-gg*4e-6f;}}}
    }
    float cell=CS/CG;V k=V(1.f,.70f,.45f)*(4*PI*S.rb*S.rb*PI/(float)N/(cell*cell));   // irradiance for unit radiance
    #pragma omp parallel for
    for(int i=0;i<CG*CG;i++){V s(0);for(auto&l:loc)s+=l[i];ca[i]=s*k;}
    // gentle blur, wider where there are few photons
    for(int ps=0;ps<(S.brass?4:8);ps++){int ax=ps&1,sp=1<<(ps/2);vector<V>t(ca.size());
      #pragma omp parallel for
      for(int y=0;y<CG;y++)for(int x=0;x<CG;x++){V s(0);float w=0;for(int j=-3;j<=3;j++){int X=ax?x:x+j*sp,Y=ax?y+j*sp:y;if(X<0||Y<0||X>=CG||Y>=CG)continue;float q=expf(-j*j*.32f);s+=ca[(size_t)Y*CG+X]*q;w+=q;}t[(size_t)y*CG+x]=s/w;}ca.swap(t);}}
  V floorE(V P)const{if(ca.empty())return V(0);V q=P-CC;float x=(q.x/CS+.5f)*CG-.5f,y=(q.z/CS+.5f)*CG-.5f;if(x<1||y<1||x>=CG-2||y>=CG-2)return V(0);int i=(int)x,j=(int)y;x-=i;y-=j;const V*c=&ca[(size_t)j*CG+i];return mix(mix(c[0],c[1],x),mix(c[CG],c[CG+1],x),y);}
  static V bg(const State&S,V d){float c=dot(d,S.bgd);float a=acosf(clampf(c,-1,1))/S.bgw;return V(.97f,.99f,1.05f)*(S.bgl*expf(-a*a));}
  static V env(const State&S,V o,V d,float pb=0){return bg(S,d)+cards(S,o,d,1e30f,pb);}
  static V cards(const State&S,V o,V d,float tm,float pb=0){V L(0);for(auto&r:S.li){float c=dot(d,r.n);if(c>=-1e-4f)continue;float t=dot(r.c-o,r.n)/c;if(t<=0||t>=tm)continue;V q=o+d*t-r.c;float a=fabsf(dot(q,r.u))/dot(r.u,r.u),b=fabsf(dot(q,r.v))/dot(r.v,r.v);if(a>=1||b>=1)continue;float w=1;if(pb>0){float pl=t*t/(-c*4*len(r.u)*len(r.v));w=pb*pb/(pb*pb+pl*pl);}L+=r.L*(w*sstep(1,1-r.soft,a)*sstep(1,1-r.soft*.6f,b));}return L;}
  V core(const State&S,float u)const{float x=u-S.pulse;V L=WARM*(.012f+S.idle);if(x<0)L+=WARM*(3.4f*expf(x/.030f)+.62f*expf(x/.35f));L+=WHITE*(34.f*expf(-x*x/(2*.0032f*.0032f)));return L;}
  // one camera path. al/no: guide images for the denoiser
  void path(const State&S,V o,V d,Rng&g,float lam,float pixa,V&out,V&al,V&no)const{
    struct B{V o,d,be;bool sp=false;float np=0;bool rough;float pdf;int dep,rb;float dist;bool in,main;}st[8];int sp=0;{B z;z.o=o;z.d=d;z.be=V(1);z.rough=false;z.pdf=0;z.dep=0;z.rb=0;z.dist=0;z.in=false;z.main=true;st[sp++]=z;}float io=ior(lam);V sw=spec(lam)*bal,sw_=sw;bool first=true;out=V(0);al=V(0);no=V(0);bool gotN=false;
    const float LEB=S.brass?95.f:70.f;
    while(sp){B b=st[--sp];bool isFirst=first;first=false;
      for(;b.dep<13;b.dep++){H2 h;bool hit=trace(S,b.o,b.d,h);float th=hit?h.t:1e30f;float tf=(b.d.y<-1e-5f&&b.o.y>0)?-b.o.y/b.d.y:1e30f;
        if(b.rough&&S.lit>0){float te;if(hitSph(b.o,b.d,S.bulb,S.rb,te)&&te<std::min(th,tf)+.004f){V k=S.bulb-b.o;float s2=S.rb*S.rb/dot(k,k);float pl=1/(2*PI*(1-sqrtf(std::max(0.f,1-s2))));float w=b.pdf*b.pdf/(b.pdf*b.pdf+pl*pl);out+=clampL(b.be*V(1.f,.72f,.45f)*(LEB*S.lit*w),7.f);break;}}
        if(tf<th){if(b.dep||b.rough){V L=cards(S,b.o,b.d,tf,b.np);if(maxc(L)>.02f){out+=clampL(b.be*L,b.rough?9.f:30.f);if(b.main&&maxc(al)==0)al=V(.5f);break;}}if(b.sp){b.be=b.be*V(1/sw_.x,1/sw_.y,1/sw_.z);b.sp=false;}V P=b.o+b.d*tf;float rr=len(P-V(CC.x,0,CC.z));float fade=sstep(.28f,.95f,rr);V B0=bg(S,b.d);b.dist+=tf;
          V E=floorE(P)*(S.lit*(S.brass?95.f*3.4f:70.f*10.f));V kd(.040f,.039f,.038f);V Lf=E*kd/PI;out+=clampL(b.be*(Lf*(1-sstep(.45f,.84f,rr))+B0*fade),20.f);if(isFirst&&!gotN){no=V(0,1,0);al=V(.5f);gotN=true;}
          if(b.rb>=2)break;float c=-b.d.y;float F=.035f+.75f*powf(1-c,5);b.be=b.be*(F*(1-fade)*1.6f);if(maxc(b.be)<.004f)break;float r1,r2;g.get(r1,r2);float ro=.055f;float ph=2*PI*r2,tt=ro*sqrtf(r1/(1-r1+1e-4f));V hn=norm(V(tt*cosf(ph),1,tt*sinf(ph)));V r=b.d-hn*(2*dot(b.d,hn));if(r.y<=1e-3f)break;b.o=P+V(0,3e-6f,0);b.d=norm(r);b.np=0;b.rb++;isFirst=false;b.main=false;continue;}
        if(!hit){V L=b.dep==0&&!b.rough?bg(S,b.d):env(S,b.o,b.d,b.np);out+=clampL(b.be*L,b.rough?9.f:30.f);if(b.main&&maxc(al)==0)al=V(1)*.5f;break;}
        SP s;surf(h,b.o,b.d,s);b.dist+=h.t;if(isFirst&&!gotN&&b.dep==0){no=s.N;gotN=true;}
        if(b.in&&s.mat!=GLASS)b.be=b.be*V(expf(-h.t*1.5f),expf(-h.t*1.0f),expf(-h.t*1.2f));
        if(s.mat==CORE){V L=core(S,s.tt);float c=fabsf(dot(b.d,s.N));L=L*(.55f+.45f*c)+V(.004f);if(b.main&&maxc(al)==0)al=V(std::min(1.f,maxc(L)));out+=clampL(b.be*L,b.rough?6.f:40.f);break;}
        if(s.mat==FIL){float k=S.lit>0?S.lit*1.f:0;float pre=S.shot==3?.18f*sstep(9.1f,9.9f,S.t):0;out+=clampL(b.be*(WHITE*(46.f*k)+V(1,.42f,.10f)*(pre*14)+V(.01f)),b.rough?0.f:46.f);if(b.main&&maxc(al)==0)al=V(1);break;}
        if(s.mat==GLOBE){float c=fabsf(dot(b.d,s.N));if(!b.rough)out+=b.be*V(1.f,.84f,.62f)*(S.lit*(3.2f+3.4f*c*c));if(b.main&&maxc(al)==0)al=V(1);break;}
        if(s.mat==GLASS){bool in=dot(b.d,s.ng)<0;V nn=in?s.N:-s.N,gg=in?s.ng:-s.ng;float c=-dot(b.d,nn);if(c<2e-3f){nn=norm(nn+gg*.05f);c=-dot(b.d,nn);if(c<2e-3f){nn=gg;c=std::max(1e-3f,-dot(b.d,nn));}}
          if(!in)b.be=b.be*V(expf(-h.t*1.5f),expf(-h.t*1.0f),expf(-h.t*1.2f));
          float eta=in?1/io:io;float F=fres(c,eta);V rd=norm(b.d+nn*(2*c));float ct=sqrtf(std::max(0.f,1-eta*eta*(1-c*c)));V td=norm(b.d*eta+nn*(eta*c-ct));bool rok=dot(rd,gg)>0;
          if(b.dep<2&&!b.rough&&F<1&&F>.0f&&sp<7){if(rok){B r=b;r.be=b.be*F;r.o=s.P+gg*4e-6f;r.d=rd;r.dep++;r.main=false;r.in=!in;if(maxc(r.be)>.002f)st[sp++]=r;}
            b.be=b.be*(1-F)*(b.dep==0||!b.in?V(1):V(1));b.o=s.P-gg*4e-6f;b.d=td;b.in=in;if(b.dep==0){b.be=b.be*sw;b.sp=true;}}
          else if(F>=1||g.g1()<F){if(!rok)break;b.d=rd;b.o=s.P+gg*4e-6f;b.in=!in;}else{b.d=td;b.o=s.P-gg*4e-6f;b.in=in;}
          if(b.dep>4){float pr=std::min(.95f,maxc(b.be)*1.5f);if(g.g1()>pr)break;b.be=b.be/pr;}isFirst=false;continue;}
        // metal, rubber, enamel, cloth. colour split only matters along clean glass paths
        if(b.sp){b.be=b.be*V(1/sw_.x,1/sw_.y,1/sw_.z);b.sp=false;}
        V wo=-b.d;if(dot(s.N,wo)<0&&dot(s.ng,wo)<0){s.N=-s.N;s.ng=-s.ng;}else if(dot(s.ng,wo)<0)s.ng=-s.ng;
        Surf q;q.N=s.N;q.T=s.T;V LP=local(h,s.P);shadeSurf(s.mat,LP,s.s,s.tt,s.cr,b.dist*pixa*(S.brass?2.6f:1.f),b.rb==0,q); /* from afar the brushing melts into a satin sheen */ if(dot(q.N,wo)<.02f)q.N=norm(q.N+wo*(.04f-dot(q.N,wo)));q.T=norm(q.T-q.N*dot(q.T,q.N));if(q.metal)q.f0=q.f0*V(1.06f,.885f,.71f);
        if(b.main&&maxc(al)==0)al=q.metal?q.f0:q.kd;float hold=s.mat==ENAMEL&&b.rb==0?.055f:1;BR R;R.init(q,wo);V O=s.P+s.ng*4e-6f;V fd,fs;float r1,r2;
        if(S.lit>0){g.get(r1,r2);V k=S.bulb-s.P;float dd=len(k);float s2=S.rb*S.rb/(dd*dd);if(s2<.95f){float cm=sqrtf(1-s2),cth=1-r1*(1-cm),sth=sqrtf(std::max(0.f,1-cth*cth));M f=alongY(V(0),k/dd,V(.3f,.2f,.9f));V wi=f.c0*(sth*cosf(2*PI*r2))+f.c2*(sth*sinf(2*PI*r2))+f.c1*cth;float tb;if(dot(wi,s.ng)>0&&hitSph(s.P,wi,S.bulb,S.rb,tb)){float pb=R.eval(wi,fd,fs);if(pb>0){float vv=vis(S,O,wi,tb*.998f);if(vv>0){float pl=1/(2*PI*(1-cm));float w=pl*pl/(pl*pl+pb*pb);out+=clampL(b.be*(fd+fs)*V(1.f,.72f,.45f)*(LEB*S.lit*vv*w/pl*hold),b.rb?4.f:16.f);}}}}}
        b.np=0;bool aim=S.brass&&b.rb==0;
        if(aim)for(auto&r:S.li){g.get(r1,r2);float x=2*r1-1,y=2*r2-1;V k=r.c+r.u*x+r.v*y-s.P;float d2=dot(k,k),dd=sqrtf(d2);V wi=k/dd;float cl=-dot(wi,r.n);if(cl<=1e-4f||dot(wi,s.ng)<=0||(wi.y<0&&s.P.y+wi.y*dd<0))continue;float pb=R.eval(wi,fd,fs);if(pb<=0)continue;float pl=d2/(cl*4*len(r.u)*len(r.v));float w=pl*pl/(pl*pl+pb*pb);V L=r.L*(w/pl*sstep(1,1-r.soft,fabsf(x))*sstep(1,1-r.soft*.6f,fabsf(y))*hold);V c=b.be*(fd+fs)*L;if(maxc(c)<1e-5f)continue;c=c*vis(S,O,wi,dd*.999f);out+=clampL(c,20.f);}
        if(b.rb>=2)break;float r3=g.g1();g.get(r1,r2);V wi=R.sample(r1,r2,r3);if(dot(wi,s.ng)<=0||dot(wi,q.N)<=0)break;float pb=R.eval(wi,fd,fs);if(pb<1e-7f)break;b.be=b.be*(fd+fs)*(hold/pb);if(maxc(b.be)<.003f)break;b.o=O;b.d=wi;b.rough=true;b.pdf=pb;b.np=aim?pb:0;b.rb++;b.main=false;b.in=false;isFirst=false;
      }}
    }
};
#include "stage.h"
int main(int c,char**v){std::string dir=v[1];int w=atoi(v[2]),h=atoi(v[3]),spp=atoi(v[4]),f0=atoi(v[5]),f1=atoi(v[6]),step=c>7?atoi(v[7]):1;World W;W.A=buildLamp();
  if(getenv("INFO")){size_t n=0;for(auto&p:W.A.P)n+=p->m.idx.size()/3;fprintf(stderr,"parts %zu tris %zu guide",W.A.P.size(),n);for(float x:MK)fprintf(stderr," %.3f",x);fprintf(stderr,"\n");}
  OD dv=oidnNewDevice(1);oidnCommitDevice(dv);size_t N=(size_t)w*h;vector<V>I(N),AL(N),NO(N),O(N);
  for(int f=f0;f<f1;f+=step){char nm[300];snprintf(nm,300,"%s/%04d.bin",dir.c_str(),f);if(!getenv("FORCE"))if(FILE*q=fopen(nm,"rb")){fseek(q,0,SEEK_END);long s=ftell(q);fclose(q);if(s==(long)N*6)continue;}
    double t0=omp_get_wtime();int nb=blurSteps(f);std::fill(I.begin(),I.end(),V(0));std::fill(AL.begin(),AL.end(),V(0));std::fill(NO.begin(),NO.end(),V(0));vector<float>cnt(N,0);double tp=0;
    for(int sb=0;sb<nb;sb++){State S=stage(W,(f+(nb>1?(sb+.5f)/nb*.5f:0.f))/FPS,(float)w/h);double ta=omp_get_wtime();if(S.lit>0){std::string k=photonKey(S,W);if(k!=W.key){W.photons(S,(size_t)((k[0]=='s'?14000000:2600000/nb)*(getenv("PH")?atof(getenv("PH")):1.)),4242u);W.key=k;}}else{W.ca.clear();W.key="";}tp+=omp_get_wtime()-ta;
      float pixa=2*tanf(S.cam.fov*PI/360)/h;int n=std::max(4,(S.brass?spp*3:spp)/nb);
      {V m(0);for(int s2=0;s2<nb;s2++)for(int k=0;k<n;k++)m+=World::spec((k+(s2+.5f)/nb)/n);m=m/(float)(n*nb);W.bal=V(1/m.x,1/m.y,1/m.z);}   // samples add up to exactly white
      #pragma omp parallel for schedule(dynamic,1) collapse(2)
      for(int by=0;by<(h+15)/16;by++)for(int bx=0;bx<(w+15)/16;bx++)for(int y=by*16;y<std::min(h,by*16+16);y++)for(int x=bx*16;x<std::min(w,bx*16+16);x++){size_t p=(size_t)y*w+x;V a(0),b(0),cc(0);int k=0;float ws=0;uint32_t sd=hc(hc(x,y),f*64+sb);
        for(;k<n;k++){Rng g{(uint32_t)k,sd};float r1,r2,r3,r4;g.get(r1,r2);g.get(r3,r4);r1=r1<.5f?sqrtf(2*r1)*.75f-.25f:1.25f-.75f*sqrtf(2-2*r1);r2=r2<.5f?sqrtf(2*r2)*.75f-.25f:1.25f-.75f*sqrtf(2-2*r2);V o,d;Tracer::lens(S.cam,w,h,x+r1,y+r2,r3,r4,o,d);float lam=((((k*7)%n)+(sb+.5f)/nb)/n);V L,al,no;W.path(S,o,d,g,lam,pixa,L,al,no);if(!(L.x+L.y+L.z<1e6f))L=V(0);{float wt=S.brass?1/(1+.25f*maxc(L)):1.f;a+=L*wt;ws+=wt;}b+=al;cc+=no;if(k==(S.brass?11:3)&&cc.x==0&&cc.y==0&&cc.z==0){k++;break;}}
        I[p]+=a/ws;AL[p]+=b/k;NO[p]+=cc/k;}}
    for(size_t i=0;i<N;i++){I[i]=I[i]/nb;AL[i]=AL[i]/nb;NO[i]=NO[i]/nb;}double t1=omp_get_wtime();
    OF fl=oidnNewFilter(dv,"RT");oidnSetSharedFilterImage(fl,"color",I.data(),3,w,h,0,0,0);oidnSetSharedFilterImage(fl,"albedo",AL.data(),3,w,h,0,0,0);oidnSetSharedFilterImage(fl,"normal",NO.data(),3,w,h,0,0,0);oidnSetSharedFilterImage(fl,"output",O.data(),3,w,h,0,0,0);oidnSetFilterBool(fl,"hdr",true);oidnCommitFilter(fl);oidnExecuteFilter(fl);const char*er=nullptr;if(oidnGetDeviceError(dv,&er)){fprintf(stderr,"oidn: %s\n",er);return 1;}oidnReleaseFilter(fl);
    vector<uint16_t>hv(N*3);for(size_t i=0;i<N;i++){alignas(16)uint16_t q[8];V p=O[i]*.97f+I[i]*.03f;_mm_store_si128((__m128i*)q,_mm_cvtps_ph(_mm_set_ps(0,p.z,p.y,p.x),0));memcpy(&hv[i*3],q,6);}
    std::string tn=std::string(nm)+".t";FILE*q=fopen(tn.c_str(),"wb");if(!q||fwrite(hv.data(),2,hv.size(),q)!=hv.size()){fprintf(stderr,"write failed\n");return 1;}fclose(q);rename(tn.c_str(),nm);
    fprintf(stderr,"f%d photons %.1f trace %.1f denoise %.1f\n",f,tp,t1-t0-tp,omp_get_wtime()-t1);}
}
