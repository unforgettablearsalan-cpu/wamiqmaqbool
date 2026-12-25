#pragma once
// The lamp twice: a glass copy in parts that can float apart, and the real brass one from ../project
#include "../../project/src/trace.h"
#include <memory>
#include <map>
enum{GLASS=100,CORE,FIL,GLOBE};
struct Part{Mesh m;BVH b;V lo,hi,cen;M X,Xi;bool on=true;V dir;V ax;float spin=0;
  void done(){b.build(m);lo=V(1e30f);hi=V(-1e30f);for(auto&p:m.p)for(int k=0;k<3;k++){lo[k]=std::min(lo[k],p[k]);hi[k]=std::max(hi[k],p[k]);}cen=(lo+hi)*.5f;lo=lo-V(1e-5f);hi=hi+V(1e-5f);}
  void set(const M&m_){X=m_;Xi.c0=V(X.c0.x,X.c1.x,X.c2.x);Xi.c1=V(X.c0.y,X.c1.y,X.c2.y);Xi.c2=V(X.c0.z,X.c1.z,X.c2.z);Xi.t=-Xi.d(X.t);}};
struct Lamp{std::vector<std::unique_ptr<Part>>P;std::vector<int>glassSet,brassSet;int toggle=-1;float pathEnd=0;V filC;
  Part&add(bool glass,bool brass,V dir=V(0),V ax=V(0,1,0),float spin=0){P.emplace_back(new Part);int i=P.size()-1;if(glass)glassSet.push_back(i);if(brass)brassSet.push_back(i);P[i]->dir=dir;P[i]->ax=ax;P[i]->spin=spin;return*P[i];}};
static float plen(const vector<V>&P){float s=0;V l=cat(P,0);for(int i=1;i<=400;i++){V q=cat(P,i/400.f*(P.size()-1));s+=len(q-l);l=q;}return s;}
// a light guide: path coordinate runs on from part to part (stored in ut)
static vector<float>MK{0};   // where each guide ends: base, stem, joint, arm, collar
static void guide(Mesh&m,vector<V>P,float R,float&u,int ns=160,int mat=CORE){size_t a=m.p.size();tube(m,P,R,ns,20,mat,1);for(size_t i=a;i<m.p.size();i++)m.ut[i]+=u;u+=plen(P);MK.push_back(u);}
static Mesh only(const Mesh&s,std::initializer_list<int>ms){Mesh o;o.p=s.p;o.n=s.n;o.tg=s.tg;o.us=s.us;o.ut=s.ut;o.cr=s.cr;for(size_t i=0;i<s.mat.size();i++)for(int k:ms)if(s.mat[i]==k){for(int j=0;j<3;j++)o.idx.push_back(s.idx[i*3+j]);o.mat.push_back(k);o.obj.push_back(s.obj[i]);}return o;}
// closed smooth outline (points run top, outside, down, inside): normals from the curve itself, creases where it turns hard
static void smoothLathe(Mesh&m,const vector<PP>&l,int seg,const M&X,int mat){int n=l.size();vector<V>q;for(auto&p:l)q.push_back(V(p.r,p.y,0));struct R2{V p,n;};vector<R2>o;auto nn=[](V d){return norm(V(-d.y,d.x,0));};
  for(int i=0;i+1<n;i++){if(len(q[i+1]-q[i])<1e-7f)continue;V d=norm(q[i+1]-q[i]);V a=d,b=d;if(i>0){V e=q[i]-q[i-1];if(len(e)>1e-7f&&dot(norm(e),d)>.80f)a=norm(norm(e)*len(q[i+1]-q[i])+d*len(e));}if(i+2<n){V e=q[i+2]-q[i+1];if(len(e)>1e-7f&&dot(norm(e),d)>.80f)b=norm(norm(e)*len(q[i+1]-q[i])+d*len(e));}
    int base=m.p.size();for(int j=0;j<=seg;j++){float t=2*PI*j/seg,c=cosf(t),s=sinf(t);for(int k=0;k<2;k++){V p=k?q[i+1]:q[i],w=nn(k?b:a);if(p.x<1e-6f)w=V(0,w.y>0?1:-1,0);m.add(X.p(V(p.x*c,p.y,p.x*s)),X.d(V(w.x*c,w.y,w.x*s)),X.d(V(-s,0,c)),0,0,0);}}
    for(int j=0;j<seg;j++){int a_=base+2*j;m.tri(a_,a_+1,a_+3,mat,1);m.tri(a_,a_+3,a_+2,mat,1);}}}
static Lamp buildLamp(){Lamp A;const M&L=LAMP;const float tilt=.33f;float u=0;
  auto LA=[&](Mesh&m,vector<PP>l,int seg,const M&X,int mat,int br=0,float sd=0,float ms=.002f){lathe(m,prof(l,ms),seg,X,mat,1,br,sd);};
  Mesh st=buildStatic(),hd=buildHead(tilt);
  V up(0,1,0),ad=L.d(ADIR),zz=L.d(V(0,0,1));M H=headM(tilt);V sd=H.d(V(0,1,0));M F=H;F.c1=H.c1*-1.f;auto fl=[](vector<PP>l){for(auto&q:l)q.y=-q.y;return l;};
  // shared by both: rubber foot and cord
  {Part&p=A.add(true,true);p.m=only(st,{RUBBER,CABLE});p.done();}
  // glass base with a brass weight ring and the first length of guide
  {Part&p=A.add(true,false);LA(p.m,{{0,.0220f,0},{.0850f,.0220f,.0040f},{.0850f,.0034f,.0025f},{0,.0034f,0}},384,L,GLASS);
   LA(p.m,{{.046f,.0088f,0},{.071f,.0088f,.0008f},{.071f,.0052f,.0008f},{.046f,.0052f,.0008f},{.046f,.0088f,0}},256,L,BRASS,0,2.f,.001f);
   vector<V>g;for(V q:{V(-.036f,.0205f,.034f),V(-.034f,.0150f,.034f),V(-.020f,.0138f,.036f),V(.002f,.0138f,.031f),V(.021f,.0138f,.015f),V(.029f,.0150f,.003f),V(.030f,.0208f,0)})g.push_back(L.p(q));guide(p.m,g,.0011f,u,260);p.done();}
  // switch collar (brass) and lever
  {Part&p=A.add(true,false,up*.045f+zz*.02f,up,.5f);M X=mul(L,T(V(-.036f,.0222f,.034f)));LA(p.m,{{0,.0010f,0},{.0092f,.0010f,.0004f},{.0092f,0,0}},96,X,DBRASS,0,.5f,.0006f);knurl(p.m,.0072f,.0010f,.0040f,.00035f,44,X,DBRASS,1);
   LA(p.m,{{.0022f,.0050f,0},{.0058f,.0048f,.0006f},{.0071f,.0039f,.0003f}},96,X,DBRASS,0,.7f,.0006f);LA(p.m,{{0,.0036f,0},{.0024f,.0036f,0},{.0024f,.0050f,0}},48,X,RUBBER,0,0,.0006f);p.done();}
  {Part&p=A.add(true,true,up*.045f+zz*.02f);M I;LA(p.m,{{0,.0175f,0},{.0030f,.0175f,.0014f},{.0027f,.0135f,.002f},{.0014f,.0020f,.002f},{.0014f,-.003f,0},{0,-.003f,0}},64,I,DBRASS,0,2.2f,.0008f);p.done();A.toggle=A.P.size()-1;}
  // stem foot, stem, its top ring
  {Part&p=A.add(true,false,up*.030f,up,.4f);M X=mul(L,T(V(J1.x,.0222f,0)));LA(p.m,{{.0054f,.0150f,0},{.0085f,.0150f,.0012f},{.0085f,.0080f,.0008f},{.0125f,.0070f,.0012f},{.0125f,0,0}},160,X,BRASS,0,1.3f,.0015f);p.done();}
  {Part&p=A.add(true,false,up*.075f,up,.3f);M X=mul(L,T(V(J1.x,.0222f,0)));LA(p.m,{{0,.2790f,0},{.0056f,.2790f,.0008f},{.0056f,.0010f,.0008f},{0,.0010f,0}},128,X,GLASS,0,0,.004f);
   LA(p.m,{{.0050f,.2700f,0},{.0074f,.2700f,.0010f},{.0074f,.2570f,.0010f},{.0050f,.2570f,0}},128,X,BRASS,0,2.6f);
   guide(p.m,{X.p(V(0,.0020f,0)),X.p(V(0,.1f,0)),X.p(V(0,.19f,0)),X.p(V(0,.2782f,0))},.0012f,u,400);p.done();}
  // joint: glass barrel, brass pivot, coil of guide wound round it
  {Part&p=A.add(true,false,up*.125f,zz,.5f);M X=mul(L,alongY(J1,V(0,0,1),V(0,1,0)));LA(p.m,{{0,.0150f,0},{.0122f,.0150f,.0022f},{.0122f,-.0150f,.0022f},{0,-.0150f,0}},256,X,GLASS,0,0,.0015f);
   LA(p.m,{{0,.0142f,0},{.0034f,.0142f,.0004f},{.0034f,-.0142f,.0004f},{0,-.0142f,0}},96,X,BRASS,0,5.f,.001f);
   vector<V>g;const int n=46;for(int i=0;i<=n;i++){float q=(float)i/n;float a=mixf(-PI/2,PI-ARM+2*PI,q);float r=.0080f+.0036f*powf(fabsf(2*q-1),10);g.push_back(L.p(J1+V(r*cosf(a),r*sinf(a),mixf(-.0095f,.0095f,sstep(.02f,.98f,q))*(1-powf(fabsf(2*q-1),8)))));}guide(p.m,g,.0010f,u,520);p.done();}
  {Part&p=A.add(true,false,up*.125f+zz*.060f,zz,1.5f);M X=mul(L,alongY(J1,V(0,0,1),V(0,1,0)));LA(p.m,{{0,.0174f,0},{.0060f,.0174f,.0004f},{.0060f,.0153f,0}},96,X,DBRASS,0,.2f,.001f);knurl(p.m,.0108f,.0172f,.0262f,.00055f,60,X,DBRASS,1);
   LA(p.m,{{0,.0268f,0},{.0040f,.0268f,.0006f},{.0044f,.0274f,.0006f},{.0094f,.0274f,.0010f},{.0104f,.0261f,.0003f}},160,X,BRASS,0,.9f,.0008f);LA(p.m,{{.0104f,.0174f,0},{.0050f,.0172f,0}},96,X,DBRASS,0,.9f,.001f);p.done();}
  // arm
  {Part&p=A.add(true,false,up*.125f+ad*.045f,ad,.4f);M X=mul(L,alongY(J1,ADIR,V(0,0,1)));LA(p.m,{{0,.2060f,0},{.0048f,.2060f,.0008f},{.0048f,.0132f,.0008f},{0,.0132f,0}},128,X,GLASS,0,0,.004f);
   LA(p.m,{{.0044f,.2065f,0},{.0066f,.2065f,.0008f},{.0066f,.1950f,.0008f},{.0044f,.1950f,0}},128,X,BRASS,0,6.7f,.0015f);LA(p.m,{{.0044f,.0190f,0},{.0066f,.0190f,.0006f},{.0066f,.0130f,.0006f},{.0044f,.0130f,0}},128,X,BRASS,0,6.7f,.0015f);
   guide(p.m,{X.p(V(0,.0140f,0)),X.p(V(0,.08f,0)),X.p(V(0,.14f,0)),X.p(V(0,.2052f,0))},.0011f,u,300);p.done();}
  // counterweight: glass round a brass slug
  {Part&p=A.add(true,false,up*.125f+ad*-.055f,ad,.9f);M X=mul(L,alongY(J1,ADIR,V(0,0,1)));LA(p.m,{{0,-.0128f,0},{.0036f,-.0128f,.0004f},{.0036f,-.0566f,0}},96,X,BRASS,1,6.3f,.003f);
   LA(p.m,{{0,-.0570f,0},{.0170f,-.0570f,.0026f},{.0170f,-.0960f,.0026f},{0,-.0960f,0}},256,X,GLASS);LA(p.m,{{0,-.0610f,0},{.0085f,-.0610f,.0010f},{.0085f,-.0920f,.0010f},{0,-.0920f,0}},160,X,BRASS,0,8.8f,.001f);p.done();}
  // yoke and collar
  V hb=up*.125f+ad*.085f;
  {Part&p=A.add(true,false,hb-sd*.005f,sd,.3f);M Y=mul(L,alongY(J2,V(0,0,1),V(0,1,0)));LA(p.m,{{0,.0115f,0},{.0085f,.0115f,.0010f},{.0085f,-.0115f,.0010f},{0,-.0115f,0}},120,Y,BRASS,0,4.4f,.0015f);
   LA(p.m,fl({{0,.0085f,0},{.0075f,.0085f,.0012f},{.0075f,.0125f,.0008f},{.0128f,.0125f,.0016f},{.0128f,.0180f,.0006f},{0,.0180f,0}}),160,F,BRASS,0,3.1f,.0015f);
   LA(p.m,fl({{0,.0184f,0},{.0145f,.0184f,.0020f},{.0145f,.0436f,.0020f},{0,.0436f,0}}),256,F,GLASS,0,0,.0015f);
   vector<V>g;const int n=60;for(int i=0;i<=n;i++){float q=(float)i/n,a=q*3*2*PI;float r=.0078f*sstep(0,.10f,q)*sstep(0,.10f,1-q);g.push_back(H.p(V(r*cosf(a),mixf(.0192f,.0430f,q),r*sinf(a))));}guide(p.m,g,.0010f,u,600);p.done();}
  // shade ring and glass dome
  {Part&p=A.add(true,false,hb+sd*.045f,sd,.20f);LA(p.m,fl({{.0128f,.0440f,0},{.0170f,.0440f,.0010f},{.0170f,.0484f,.0010f},{.0128f,.0484f,0}}),160,F,BRASS,0,3.1f,.001f);
   vector<PP>o;const int K=120;auto dome=[&](float f,float off){float a=f*1.40f,n=.0660f;return PP{.0150f+n*sinf(a)/sinf(1.40f)-off*sinf(a),.0488f+.0694f*(1-cosf(a))/(1-cosf(1.40f))+off*cosf(a),.02f};};const float TH=.0024f;
   for(int i=0;i<=K;i++)o.push_back(dome((float)i/K,0));PP e0=dome(1,0),e1=dome(1,TH);
   {float cx=(e0.r+e1.r)/2,cy=(e0.y+e1.y)/2,R=TH/2,a0=atan2f(e0.y-cy,e0.r-cx);for(int i=1;i<10;i++){float a=a0+PI*i/10;o.push_back({cx+R*cosf(a),cy+R*sinf(a),.0004f});}}
   for(int i=K;i>=0;i--)o.push_back(dome((float)i/K,TH));o.push_back({.0150f,.0488f,0});smoothLathe(p.m,fl(o),512,F,GLASS);p.done();}
  // bulb: holder, thin clear envelope, filament
  {Part&p=A.add(true,false,hb+sd*.135f,sd,.6f);LA(p.m,fl({{0,.0492f,0},{.0120f,.0492f,.001f},{.0120f,.0600f,.001f},{0,.0600f,0}}),128,F,BRASS,0,1.f,.001f);
   vector<PP>o;auto env=[&](float q,float off){float a=mixf(.42f,PI,q);return PP{std::max(0.f,(.0215f-off)*sinf(a)),.0885f-(.0215f-off)*cosf(a),.01f};};o.push_back({.0088f,.0604f,0});o.push_back({.0088f,.0650f,.006f});for(int i=0;i<=90;i++)o.push_back(env(i/90.f,0));for(int i=90;i>=0;i--)o.push_back(env(i/90.f,.0007f));o.push_back({.0081f,.0650f,.006f});o.push_back({.0081f,.0604f,0});o.push_back({.0088f,.0604f,0});smoothLathe(p.m,fl(o),320,F,GLASS);
   LA(p.m,fl({{0,.0601f,0},{.0032f,.0601f,.001f},{.0016f,.0720f,.001f},{0,.0725f,0}}),64,F,DBRASS,0,1.f,.001f);
   vector<V>g;const int n=10;for(int i=0;i<=n;i++){float a=2*PI*i/n;float r=(i&1)?.0062f:.0100f;g.push_back(H.p(V(r*cosf(a),(i&1)?.0775f:.0985f,r*sinf(a))));}tube(p.m,g,.00042f,500,12,FIL,1);A.filC=H.p(V(0,.088f,0));p.done();}
  A.pathEnd=u;
  // ---- the real one
  {Part&p=A.add(false,true);p.m=only(st,{BRASS,DBRASS});append(p.m,hd);p.done();}
  {Part&p=A.add(false,true);vector<PP>o;for(int i=0;i<=40;i++){float a=PI*i/40;o.push_back({std::max(0.f,BULB_R*sinf(a)),BULB_Y-BULB_R*cosf(a),.01f});}LA(p.m,fl(o),160,F,GLOBE,0,0,.002f);p.done();}
  return A;}
