#pragma once
#include "scene.h"
struct Cam{V p,t;float fov,ap,foc;float roll=0;};   // position, target, vertical fov (deg), lens radius, focus distance
enum{WD=0,WS=3,LD=6,LS=9,EW=12,EL=15,AD=18,AS=21,NN=24,PP3=27,ZZ=30,ENV=31,OBJ=32,MW=33,ML=34,GR=35,NC=36};
struct Img{int w,h;vector<float>d;Img(){}Img(int W,int H):w(W),h(H),d((size_t)W*H*NC,0.f){}float*at(int x,int y){return &d[((size_t)y*w+x)*NC];}const float*at(int x,int y)const{return &d[((size_t)y*w+x)*NC];}};
const float MOUTH_Y=.1190f,MOUTH_R=.0800f;const V LM(36.f,25.5f,15.2f);
struct Scene{Mesh st,m;BVH b;V bulb,mc,mn;bool lamp=true;V kt{1,1,1};float kd=1;void pose(const Pose&p){m=st;append(m,buildHead(p.tilt));append(m,buildToggle(p.toggle));b.build(m);bulb=headM(p.tilt).p(V(0,BULB_Y,0));mc=headM(p.tilt).p(V(0,MOUTH_Y,0));mn=headM(p.tilt).d(V(0,1,0));}};
const V LE(300.f,216.f,135.f);

// window behind (portal to the sky) and a tall window out of shot on the left
const float PX0=-1.05f,PX1=.020f,PY0=.09f,PY1=1.60f,PZ=-.51f, SX=-1.45f,SY0=.10f,SY1=1.75f,SZ0=-.25f,SZ1=.95f;
inline V sideL(float y,float z){float v=(y-SY0)/(SY1-SY0),u=(z-SZ0)/(SZ1-SZ0);float bars=1;if(fabsf(u-.5f)<.022f||fabsf(v-.42f)<.016f)bars=.05f;float edge=sstep(0,.10f,u)*sstep(0,.10f,1-u)*sstep(0,.06f,v)*sstep(0,.12f,1-v);return mix(V(.46f,.38f,.40f),V(.38f,.52f,.92f),sstep(0,.7f,v))*(2.6f*bars*edge);}
inline bool hitMouth(const Scene&S,V o,V d,float&t){float c=dot(d,S.mn);if(c>=-1e-4f)return false;t=dot(S.mc-o,S.mn)/c;if(t<=1e-5f)return false;V q=o+d*t-S.mc;return dot(q,q)<MOUTH_R*MOUTH_R;}
const float BX0=-1.05f,BX1=-.35f,BY0=.35f,BY1=2.0f,BZ=2.12f;
const float BSH=2.02f;   // the pair of rear windows is this far apart
inline V backL(float x,float y){float dim=1;if(x>BX1){x-=BSH;dim=.75f;}float u=(x-BX0)/(BX1-BX0),v=(y-BY0)/(BY1-BY0);float e=sstep(0,.18f,u)*sstep(0,.18f,1-u)*sstep(0,.12f,v)*sstep(0,.12f,1-v);float bar=fabsf(v-.45f)<.014f?.1f:1;return mix(V(.70f,.60f,.57f),V(.60f,.66f,.88f),v)*(4.2f*e*bar*dim);}
inline bool hitBack(V o,V d,float&t,V&q){if(d.z<=0)return false;t=(BZ-o.z)/d.z;if(t<=0)return false;q=o+d*t;return ((q.x>BX0&&q.x<BX1)||(q.x>BX0+BSH&&q.x<BX1+BSH))&&q.y>BY0&&q.y<BY1;}
const float RX=1.62f,RY0=.05f,RY1=1.70f,RZ0=-.05f,RZ1=1.15f;
inline V rightL(float y,float z){float v=(y-RY0)/(RY1-RY0),u=(z-RZ0)/(RZ1-RZ0);return V(.80f,.80f,.84f)*(4.2f*sstep(0,.2f,u)*sstep(0,.2f,1-u)*sstep(0,.12f,v)*sstep(0,.15f,1-v));}
inline bool hitRight(V o,V d,float&t,V&q){if(d.x<=0)return false;t=(RX-o.x)/d.x;if(t<=0)return false;q=o+d*t;return q.y>RY0&&q.y<RY1&&q.z>RZ0&&q.z<RZ1;}
struct LSm{bool card=false;V wi,L;float pdf,dist;};
inline bool sampW(V P,float a,float b,LSm&s){float A;V q;float cs;
  const float PK=.25f;s.card=false;if(a<PK){a*=4;A=(PX1-PX0)*(PY1-PY0);q=V(PX0+a*(PX1-PX0),PY0+b*(PY1-PY0),PZ);V d=q-P;s.dist=len(d);s.wi=d/s.dist;cs=-s.wi.z;if(cs<=1e-4f)return false;s.L=sky(s.wi)*.9f;}
  else if(a>=3*PK){a=a*4-3;s.card=true;A=(RY1-RY0)*(RZ1-RZ0);q=V(RX,RY0+b*(RY1-RY0),RZ0+a*(RZ1-RZ0));V d=q-P;s.dist=len(d);s.wi=d/s.dist;cs=s.wi.x;if(cs<=1e-4f)return false;s.L=rightL(q.y,q.z);}
  else if(a>=2*PK){a=a*4-2;s.card=true;A=2*(BX1-BX0)*(BY1-BY0);float xx=a*2*(BX1-BX0);if(xx>BX1-BX0)xx+=BSH-(BX1-BX0);q=V(BX0+xx,BY0+b*(BY1-BY0),BZ);V d=q-P;s.dist=len(d);s.wi=d/s.dist;cs=s.wi.z;if(cs<=1e-4f)return false;s.L=backL(q.x,q.y);}
  else{a=a*4-1;A=(SY1-SY0)*(SZ1-SZ0);q=V(SX,SY0+b*(SY1-SY0),SZ0+a*(SZ1-SZ0));V d=q-P;s.dist=len(d);s.wi=d/s.dist;cs=-s.wi.x;if(cs<=1e-4f)return false;s.L=sideL(q.y,q.z);}
  s.pdf=PK*s.dist*s.dist/(cs*A);return true;}
inline bool hitPortal(V o,V d,float&t){if(d.z>=0)return false;t=(PZ-o.z)/d.z;if(t<=0)return false;V q=o+d*t;return q.x>PX0&&q.x<PX1&&q.y>PY0&&q.y<PY1;}
inline bool hitSide(V o,V d,float&t,V&q){if(d.x>=0)return false;t=(SX-o.x)/d.x;if(t<=0)return false;q=o+d*t;return q.y>SY0&&q.y<SY1&&q.z>SZ0&&q.z<SZ1;}
inline bool hitSph(V o,V d,V c,float r,float&t){V k=o-c;float b=dot(k,d),q=dot(k,k)-r*r,D=b*b-q;if(D<0)return false;t=-b-sqrtf(D);return t>1e-5f;}
struct BR{Surf s;V B,wo;float woz,wox,woy,L1,ps;
  void init(const Surf&q,V w){s=q;B=cross(s.N,s.T);wo=w;woz=std::max(dot(w,s.N),1e-4f);wox=dot(w,s.T);woy=dot(w,B);L1=lam(wox,woy,woz);if(s.metal)ps=1;else{float F=fre(woz).y;ps=clampf(F/(F+lum(s.kd)+1e-4f),.15f,.85f);}}
  float lam(float x,float y,float z)const{float a=s.at*x,b=s.ab*y;return .5f*(sqrtf(1+(a*a+b*b)/(z*z))-1);}
  V fre(float c)const{float k=1-clampf(c,0,1);float k2=k*k;k=k2*k2*k;return s.f0+(V(1)-s.f0)*k;}
  // returns cos-weighted diffuse and specular, pdf of the mixture
  float eval(V wi,V&fd,V&fs)const{float iz=dot(wi,s.N);if(iz<=1e-5f){fd=fs=V(0);return 0;}float ix=dot(wi,s.T),iy=dot(wi,B);V h=wo+wi;h=norm(h);float hx=dot(h,s.T),hy=dot(h,B),hz=dot(h,s.N);
    float k=hx*hx/(s.at*s.at)+hy*hy/(s.ab*s.ab)+hz*hz;float D=1/(PI*s.at*s.ab*k*k);float G1=1/(1+L1),G2=1/(1+L1+lam(ix,iy,iz));V F=fre(dot(wi,h));fs=F*(D*G2/(4*woz));float pd=D*G1/(4*woz);
    if(s.metal){fd=V(0);return pd;}fd=s.kd*((1-F.y)*iz/PI);return ps*pd+(1-ps)*iz/PI;}
  V sample(float a,float b,float c)const{if(c<ps){V v=norm(V(s.at*wox,s.ab*woy,woz));float l=v.x*v.x+v.y*v.y;V t1=l>1e-9f?V(-v.y,v.x,0)/sqrtf(l):V(1,0,0),t2=cross(v,t1);float r=sqrtf(a),ph=2*PI*b;float x=r*cosf(ph),y=r*sinf(ph);float q=.5f*(1+v.z);y=(1-q)*sqrtf(std::max(0.f,1-x*x))+q*y;V n=t1*x+t2*y+v*sqrtf(std::max(0.f,1-x*x-y*y));V h=norm(V(s.at*n.x,s.ab*n.y,std::max(1e-6f,n.z)));V H=s.T*h.x+B*h.y+s.N*h.z;return H*(2*dot(wo,H))-wo;}
    float r=sqrtf(a),ph=2*PI*b;return s.T*(r*cosf(ph))+B*(r*sinf(ph))+s.N*sqrtf(std::max(0.f,1-a));}};
inline V clampL(V c,float m){float k=maxc(c);return k>m?c*(m/k):c;}
struct Tracer{const Scene&S;Tracer(const Scene&s):S(s){}
  static void lens(const Cam&c,int w,int h,float px,float py,float a,float b,V&o,V&d){V f=norm(c.t-c.p),r=norm(cross(f,V(sinf(c.roll),cosf(c.roll),0))),u=cross(r,f);float k=tanf(c.fov*PI/360);V dir=f+r*((2*px/w-1)*k*w/h)+u*((1-2*py/h)*k);V fp=c.p+dir*c.foc;
    // nine-bladed iris, softened
    float R=sqrtf(a),th=2*PI*b;float seg=2*PI/9;float q=fmodf(th,seg)-seg/2;R*=mixf(1,cosf(seg/2)/cosf(q),.6f);o=c.p+(r*(R*cosf(th))+u*(R*sinf(th)))*c.ap;d=norm(fp-o);}
  void path(V o,V d,Rng&g,float pixa,float*out)const{
    V bd(1),bs(0);V beta(1);bool first=true;float pdfB=0;V prevP=o;bool splitDone=false;float dist=0;float hold=1;
    for(int dep=0;dep<4;dep++){Hit h;S.b.trace<false>(o,d,1e30f,h);float te;V q;float T=h.t;
      auto add=[&](int c,V L){if(c==LD)L=L*hold;V a=L*bd,b=L*bs;for(int k=0;k<3;k++){out[c+k]+=a[k];out[c+3+k]+=b[k];}};
      // emitters on the way
      if(S.lamp&&hitSph(o,d,S.bulb,BULB_R,te)&&te<T){if(first){{V nb=norm(o+d*te-S.bulb);float mu=clampf(-dot(nb,d),0,1);for(int k=0;k<3;k++)out[EL+k]+=LE[k]*(.012f+.034f*mu*mu);}out[AS]+=1;out[AS+1]+=1;out[AS+2]+=1;out[OBJ]=O_HEAD;out[ZZ]+=te;for(int k=0;k<3;k++)out[PP3+k]+=(o+d*te)[k];return;}
        V k=S.bulb-prevP;float s2=BULB_R*BULB_R/dot(k,k);float pl=1/(2*PI*(1-sqrtf(std::max(0.f,1-s2))));float w=pdfB*pdfB/(pdfB*pdfB+pl*pl);add(LD,clampL(beta*LE*w,dep>1?5.f:60.f));return;}
      if(S.lamp&&!first&&hitMouth(S,o,d,te)&&te<T){float pl=te*te/(-dot(d,S.mn)*PI*MOUTH_R*MOUTH_R);float w=pdfB*pdfB/(pdfB*pdfB+pl*pl);add(LD,clampL(beta*LM*w,dep>1?4.f:40.f));return;}
      if(hitSide(o,d,te,q)&&te<T){V L=sideL(q.y,q.z);if(first){for(int k=0;k<3;k++)out[EW+k]+=L[k];return;}float pl=te*te/4/(-d.x*(SY1-SY0)*(SZ1-SZ0));float w=pdfB*pdfB/(pdfB*pdfB+pl*pl);add(WD,clampL(beta*L*w,3));return;}
      if(!first&&hitBack(o,d,te,q)&&te<T){float pl=te*te/4/(d.z*2*(BX1-BX0)*(BY1-BY0));float w=pdfB*pdfB/(pdfB*pdfB+pl*pl);{V sv=bd;if(dep==1)bd=bd*S.kd;add(WD,clampL(beta*backL(q.x,q.y)*S.kt*(w*(splitDone&&dep==1?.05f:dep>1?S.kd:1.f)),4));bd=sv;}return;}
      if(!first&&hitRight(o,d,te,q)&&te<T){float pl=te*te/4/(d.x*(RY1-RY0)*(RZ1-RZ0));float w=pdfB*pdfB/(pdfB*pdfB+pl*pl);V sv=bd;if(dep==1)bd=bd*S.kd;add(WD,clampL(beta*rightL(q.y,q.z)*S.kt*(w*(dep>1?S.kd:1.f)),4));bd=sv;return;}
      if(h.id==~0u){if(!hitPortal(o,d,te))return;V L=sky(d)*.9f;
        if(first){V Lk=L;float F=.045f+.955f*powf(1-fabsf(d.z),5);Lk=Lk*(1-F);for(int k=0;k<3;k++)out[AS+k]+=1;out[ENV]+=1-F;out[ZZ]+=te;V P=o+d*te;for(int k=0;k<3;k++)out[PP3+k]+=P[k];out[NN+2]+=1;out[OBJ]=9;
          o=P;d.z=-d.z;prevP=o;bd=V(0);bs=V(1);beta=V(F);pdfB=1e6f;first=false;splitDone=true;dist=te;continue;}
        float pl=te*te/4/(-d.z*(PX1-PX0)*(PY1-PY0));float w=pdfB*pdfB/(pdfB*pdfB+pl*pl);add(WD,clampL(beta*L*w,3));return;}
      const Mesh&m=S.m;uint32_t a=m.idx[h.id*3],b=m.idx[h.id*3+1],c=m.idx[h.id*3+2];float u=h.u,v=h.v,w0=1-u-v;V P=m.p[a]*w0+m.p[b]*u+m.p[c]*v;V ng=norm(cross(m.p[b]-m.p[a],m.p[c]-m.p[a]));if(dot(ng,d)>0)ng=-ng;
      Surf s;s.N=norm(m.n[a]*w0+m.n[b]*u+m.n[c]*v);if(dot(s.N,ng)<0)s.N=-s.N;V tg=m.tg[a]*w0+m.tg[b]*u+m.tg[c]*v;s.T=norm(tg-s.N*dot(tg,s.N));dist+=h.t;V N0=s.N;
      float fp=dist*pixa;shadeSurf(m.mat[h.id],P,m.us[a]*w0+m.us[b]*u+m.us[c]*v,m.ut[a]*w0+m.ut[b]*u+m.ut[c]*v,m.cr[a]*w0+m.cr[b]*u+m.cr[c]*v,fp,first||splitDone&&dep==1,s);
      V wo=-d;if(dot(s.N,wo)<.02f)s.N=norm(s.N+wo*(.02f-dot(s.N,wo)+.02f));s.T=norm(s.T-s.N*dot(s.T,s.N));
      if(first&&m.mat[h.id]==ENAMEL)hold=.075f;
      BR R;R.init(s,wo);bool wasFirst=first;
      if(first){for(int k=0;k<3;k++){out[AD+k]+=s.kd[k];out[AS+k]+=s.metal?s.f0[k]:1.f;out[NN+k]+=s.N[k];out[PP3+k]+=P[k];}out[ZZ]+=h.t;out[OBJ]=m.obj[h.id];out[GR]+=s.metal?.5f*(s.at+s.ab):.0f;}
      auto dir=[&](int c,V fd,V fs,V L){if(c==LD)L=L*hold;if(wasFirst){for(int k=0;k<3;k++){out[c+k]+=fd[k]*L[k];out[c+3+k]+=fs[k]*L[k];}}else{V x=clampL((fd+fs)*L*beta,c==LD?3.f:2.f);add(c,x);}};
      V O=P+ng*std::max(2e-6f,h.t*3e-6f);float r1,r2;LSm l;V fd,fs;
      g.get(r1,r2);if(sampW(P,r1,r2,l)&&dot(l.wi,ng)>0){float pb=R.eval(l.wi,fd,fs);if(pb>0&&maxc(l.L)>1e-5f){Hit sh;if(!S.b.trace<true>(O,l.wi,l.dist*.9995f,sh)){float w=l.pdf*l.pdf/(l.pdf*l.pdf+pb*pb);{if(l.card){l.L=l.L*S.kt;fd=fd*S.kd;if(!wasFirst)fs=fs*S.kd;}dir(WD,fd,fs,l.L*(w/l.pdf));}}}}
      g.get(r1,r2);if(S.lamp){V k=S.bulb-P;float dd=len(k);float s2=BULB_R*BULB_R/(dd*dd);if(s2<.98f){float cm=sqrtf(1-s2);float ct=1-r1*(1-cm),st=sqrtf(std::max(0.f,1-ct*ct));M f=alongY(V(0),k/dd,V(.3f,.2f,.9f));V wi=f.c0*(st*cosf(2*PI*r2))+f.c2*(st*sinf(2*PI*r2))+f.c1*ct;if(dot(wi,ng)>0){float pl=1/(2*PI*(1-cm));float pb=R.eval(wi,fd,fs);if(pb>0){float tb;if(hitSph(P,wi,S.bulb,BULB_R,tb)){Hit sh;if(!S.b.trace<true>(O,wi,tb*.9995f,sh)){float w=pl*pl/(pl*pl+pb*pb);dir(LD,fd,fs,LE*(w/pl));}}}}}}
      g.get(r1,r2);if(S.lamp){M f=alongY(S.mc,S.mn,V(.3f,.2f,.9f));float rr=MOUTH_R*sqrtf(r1);V q=f.p(V(rr*cosf(2*PI*r2),0,rr*sinf(2*PI*r2)));V wi=q-P;float dd=len(wi);wi=wi/dd;float cs=-dot(wi,S.mn);if(cs>1e-4f&&dot(wi,ng)>0){float tb;float pl=dd*dd/(cs*PI*MOUTH_R*MOUTH_R);float pb=R.eval(wi,fd,fs);if(pb>0&&!hitSph(P,wi,S.bulb,BULB_R,tb)){Hit sh;if(!S.b.trace<true>(O,wi,dd*.9995f,sh)){float w=pl*pl/(pl*pl+pb*pb);dir(LD,fd,fs,LM*(w/pl));}}}}
      float r3=g.g1();g.get(r1,r2);if(dep==3)return;V wi=R.sample(r1,r2,r3);if(dot(wi,ng)<=0||dot(wi,s.N)<=0)return;float pb=R.eval(wi,fd,fs);if(pb<1e-7f)return;
      if(wasFirst){bd=fd/pb;bs=fs/pb;first=false;}else beta*=(fd+fs)/pb;pdfB=pb;
      if(dep>=1){float pr=clampf(maxc(beta)*maxc(bd+bs)*1.2f,.05f,.95f);if(g.g1()>pr)return;beta=beta/pr;}
      prevP=P;o=O;d=wi;}
  }
  void render(const Cam&c,Img&I,int spp,uint32_t frame,int extra=0)const{pass(c,I,spp,frame,nullptr,0);if(!extra)return;int w=I.w,h=I.h;vector<uint8_t>m((size_t)w*h,0);
    #pragma omp parallel for
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){const float*p=I.at(x,y);bool e=false;for(int j=-1;j<=1&&!e;j++)for(int i=-1;i<=1&&!e;i++){int X=x+i,Y=y+j;if(X<0||Y<0||X>=w||Y>=h)continue;const float*q=I.at(X,Y);if(q[OBJ]!=p[OBJ]||fabsf(q[ZZ]-p[ZZ])>.012f*std::min(p[ZZ],q[ZZ])+.0006f||fabsf(q[ENV]-p[ENV])>.1f)e=true;float d=0;for(int k=0;k<3;k++)d+=fabsf(q[AS+k]-p[AS+k])+fabsf(q[AD+k]-p[AD+k]);if(d>.55f)e=true;V a(p[NN],p[NN+1],p[NN+2]),b(q[NN],q[NN+1],q[NN+2]);if(dot(a,b)<.80f*len(a)*len(b))e=true;}m[(size_t)y*w+x]=e;}
    pass(c,I,extra,frame+500000,m.data(),spp);}
  void pass(const Cam&c,Img&I,int spp,uint32_t frame,const uint8_t*mask,int have)const{int w=I.w,h=I.h;static const int YM=getenv("YMIN")?atoi(getenv("YMIN")):0;int y0=YM,y1=h;float pixa=2*tanf(c.fov*PI/360)/h;
    #pragma omp parallel for schedule(dynamic,4)
    for(int y=y0;y<y1;y++)for(int x=0;x<w;x++){if(mask&&!mask[(size_t)y*w+x])continue;float*o=I.at(x,y);float ac[NC]={0};double mw=0,mw2=0,ml=0,ml2=0;
      for(int i=0;i<spp;i++){float t[NC]={0};Rng g{(uint32_t)i,hc(hc(x,y),frame)};float a,b,e,f;g.get(a,b);g.get(e,f);
        // tent-ish pixel filter
        a=a<.5f?sqrtf(2*a)*.75f-.25f:1.25f-.75f*sqrtf(2-2*a);b=b<.5f?sqrtf(2*b)*.75f-.25f:1.25f-.75f*sqrtf(2-2*b);
        V O,D;lens(c,w,h,x+a,y+b,e,f,O,D);path(O,D,g,pixa,t);{bool bad=false;for(int k=0;k<NC;k++){uint32_t u;memcpy(&u,&t[k],4);if((u&0x7f800000u)==0x7f800000u)bad=true;}if(bad){Rng g2{(uint32_t)i+7777u,hc(hc(x,y),frame+99991u)};memset(t,0,sizeof t);V O2,D2;lens(c,w,h,x+.5f,y+.5f,.3f,.4f,O2,D2);path(O2,D2,g2,pixa,t);for(int k=0;k<NC;k++){uint32_t u;memcpy(&u,&t[k],4);if((u&0x7f800000u)==0x7f800000u)t[k]=k==ZZ?1.f:0.f;}}}float lw=lum(V(t[WD]+t[WS],t[WD+1]+t[WS+1],t[WD+2]+t[WS+2])),ll=lum(V(t[LD]+t[LS],t[LD+1]+t[LS+1],t[LD+2]+t[LS+2]));mw+=lw;mw2+=lw*lw;ml+=ll;ml2+=ll*ll;for(int k=0;k<NC;k++)if(k!=OBJ)ac[k]+=t[k];if(t[OBJ]>0)ac[OBJ]=t[OBJ];}
      float n=1.f/spp;if(have){float A=(float)have/(have+spp),B=1-A;for(int k=0;k<NC;k++)if(k!=OBJ)o[k]=o[k]*A+ac[k]*n*B;continue;}for(int k=0;k<NC;k++)o[k]=k==OBJ?ac[k]:ac[k]*n;o[MW]=std::max(0.,(mw2*n-mw*n*mw*n)*n);o[ML]=std::max(0.,(ml2*n-ml*n*ml*n)*n);}
  }};
