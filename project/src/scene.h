#pragma once
#include "core.h"
// ===== materials =====
enum{WALL,WOOD,BRASS,ENAMEL,RUBBER,CABLE,PAPER,PAGEEDGE,CLOTHA,CLOTHB,PLAC,PWOOD,GRAPH,CERAM,FRAME,ROOM,DBRASS,COFFEE,PIN};
// ===== mesh builders =====
struct PP{float r,y,f;};            // radius, height, fillet
struct Prof{vector<float>r,y,nr,ny,s,c;};
static Prof prof(const vector<PP>&in,float maxseg=.0015f){
  Prof o;int n=in.size();
  struct P2{float x,y;};auto sub=[](P2 a,P2 b){return P2{a.x-b.x,a.y-b.y};};auto L=[](P2 a){return sqrtf(a.x*a.x+a.y*a.y);};
  float s=0;P2 last{in[0].r,in[0].y};vector<float>conc;  // arc-length positions of concave corners
  auto push=[&](P2 p,P2 nn){s+=L(sub(p,last));last=p;o.r.push_back(std::max(p.x,0.f));o.y.push_back(p.y);o.nr.push_back(nn.x);o.ny.push_back(nn.y);o.s.push_back(s);};
  auto line=[&](P2 a,P2 b){P2 d=sub(b,a);float l=L(d);if(l<1e-9f)return;P2 nn{-d.y/l,d.x/l};int k=std::max(1,(int)ceilf(l/maxseg));for(int i=0;i<=k;i++){float t=(float)i/k;push({a.x+d.x*t,a.y+d.y*t},nn);}};
  P2 cur{in[0].r,in[0].y};
  for(int i=1;i<n;i++){P2 b{in[i].r,in[i].y};
    if(i==n-1){line(cur,b);break;}
    P2 c{in[i+1].r,in[i+1].y},d1=sub(b,cur),d2=sub(c,b);float l1=L(d1),l2=L(d2);d1={d1.x/l1,d1.y/l1};d2={d2.x/l2,d2.y/l2};
    float cr=d1.x*d2.y-d1.y*d2.x,dt=clampf(d1.x*d2.x+d1.y*d2.y,-1,1),ang=acosf(dt);
    float tl=in[i].f*tanf(ang/2);tl=std::min(tl,std::min(l1,l2)*.49f);
    P2 p1{b.x-d1.x*tl,b.y-d1.y*tl},p2{b.x+d2.x*tl,b.y+d2.y*tl};line(cur,p1);
    if(tl>1e-7f&&ang>.02f){float R=tl/tanf(ang/2);float sg=cr>0?1:-1;P2 ce{p1.x-d1.y*R*sg,p1.y+d1.x*R*sg};int k=std::max(3,(int)(ang/.16f));
      for(int j=0;j<=k;j++){float a=ang*j/k*sg;float ca=cosf(a),sa=sinf(a);P2 v{p1.x-ce.x,p1.y-ce.y};P2 q{ce.x+v.x*ca-v.y*sa,ce.y+v.x*sa+v.y*ca};P2 n1{-d1.y,d1.x};push(q,{n1.x*ca-n1.y*sa,n1.x*sa+n1.y*ca});}}
    if(cr>0.05f)conc.push_back(s);
    cur=p2;}
  o.c.resize(o.r.size());for(size_t i=0;i<o.r.size();i++){float c=0;for(float q:conc)c=std::max(c,expf(-fabsf(o.s[i]-q)/.0011f));o.c[i]=c;}
  return o;}
// brush: 0 round the axis, 1 along the profile
static void lathe(Mesh&m,const Prof&p,int seg,const M&X,int mat,int obj,int brush=0,float seed=0,bool facet=false){
  int n=p.r.size();float R=0;for(float r:p.r)R=std::max(R,r);
  for(int j=0;j<seg;j++){float a0=2*PI*j/seg,a1=2*PI*(j+1)/seg;int prev[2]={-1,-1};
    for(int i=0;i<n;i++){int id[2];for(int k=0;k<2;k++){float a=k?a1:a0;float na=facet?(a0+a1)/2:a;float c=cosf(a),s=sinf(a),nc=cosf(na),ns=sinf(na);
        V P(p.r[i]*c,p.y[i],p.r[i]*s),N(p.nr[i]*nc,p.ny[i],p.nr[i]*ns);V tc(-ns,0,nc),tp(p.ny[i]*nc,-p.nr[i],p.ny[i]*ns);
        id[k]=brush==0?m.add(X.p(P),X.d(N),X.d(tc),p.s[i]+seed,a*R+seed*3,p.c[i]):m.add(X.p(P),X.d(N),X.d(tp),a*R+seed,p.s[i]+seed*3,p.c[i]);}
      if(i){m.tri(prev[0],id[0],id[1],mat,obj);m.tri(prev[0],id[1],prev[1],mat,obj);}prev[0]=id[0];prev[1]=id[1];}}}
// diamond-knurled band, axis = +y, from y0 to y1
static void knurl(Mesh&m,float R,float y0,float y1,float depth,int teeth,const M&X,int mat,int obj){
  int S=teeth*8,H=std::max(8,(int)((y1-y0)/(2*PI*R/teeth)*8));float pitch=2*PI*R/teeth;
  auto hgt=[&](float a,float y){float u=a*teeth/(2*PI),v=(y-y0)/pitch;float f=fabsf(u+v-roundf(u+v))*2,g=fabsf(u-v-roundf(u-v))*2;return std::min(f,g);};
  auto pos=[&](float a,float y){float e=sstep(0,pitch*.6f,std::min(y-y0,y1-y));float r=R-depth*(1-std::min(1.f,hgt(a,y)*1.5f))*e-depth*.6f*(1-e);return V(r*cosf(a),y,r*sinf(a));};
  int base=m.p.size();for(int j=0;j<=H;j++)for(int i=0;i<=S;i++){float a=2*PI*i/S,y=y0+(y1-y0)*j/H;float e=1e-4f/R*.5f,g=5e-5f;V dA=pos(a+e,y)-pos(a-e,y),dY=pos(a,std::min(y+g,y1))-pos(a,std::max(y-g,y0));V N=norm(cross(dY,dA));V P=pos(a,y);
    float low=1-std::min(1.f,hgt(a,y)*1.6f);m.add(X.p(P),X.d(N),X.d(V(-sinf(a),0,cosf(a))),y,a*R,low*.9f);}
  for(int j=0;j<H;j++)for(int i=0;i<S;i++){int a=base+j*(S+1)+i;m.tri(a,a+1,a+S+2,mat,obj);m.tri(a,a+S+2,a+S+1,mat,obj);}}
static void rbox(Mesh&m,const M&X,V h,float r,int mat,int obj,int sub=1){
  auto lst=[&](float hh){vector<float>v;for(int i=0;i<=5;i++)v.push_back(-hh+r*(1-cosf(PI/2*i/5))*1.f);for(int i=1;i<sub;i++)v.push_back(-(hh-r)+2*(hh-r)*i/sub);for(int i=5;i>=0;i--)v.push_back(hh-r*(1-cosf(PI/2*i/5)));return v;};
  for(int ax=0;ax<3;ax++)for(int sg=-1;sg<=1;sg+=2){int u=(ax+1)%3,v=(ax+2)%3;auto A=lst(h[u]),B=lst(h[v]);int base=m.p.size();
    for(float b:B)for(float a:A){V q;q[ax]=sg*h[ax];q[u]=a;q[v]=b;V in(clampf(q.x,-h.x+r,h.x-r),clampf(q.y,-h.y+r,h.y-r),clampf(q.z,-h.z+r,h.z-r));V d=norm(q-in);V P=in+d*r;V t;t[u]=1;float ua=a,vb=b;m.add(X.p(P),X.d(d),X.d(t),vb,ua,0);}
    int W=A.size();for(int j=0;j+1<(int)B.size();j++)for(int i=0;i+1<W;i++){int a=base+j*W+i;m.tri(a,a+1,a+W+1,mat,obj);m.tri(a,a+W+1,a+W,mat,obj);}}}
static void quad(Mesh&m,V o,V u,V v,int mat,int obj){V n=norm(cross(u,v));int a=m.add(o,n,norm(u),0,0,0),b=m.add(o+u,n,norm(u),0,len(u),0),c=m.add(o+u+v,n,norm(u),len(v),len(u),0),d=m.add(o+v,n,norm(u),len(v),0,0);m.tri(a,b,c,mat,obj);m.tri(a,c,d,mat,obj);}
static V cat(const vector<V>&P,float t){int n=P.size();int i=std::min((int)t,n-2);float f=t-i;V a=P[std::max(0,i-1)],b=P[i],c=P[i+1],d=P[std::min(n-1,i+2)];return(b*2+(c-a)*f+(a*2-b*5+c*4-d)*(f*f)+(b*3-a-c*3+d)*(f*f*f))*.5f;}
static void tube(Mesh&m,const vector<V>&P,float R,int ns,int seg,int mat,int obj,std::function<V(V)>post=nullptr){
  V up(0,1,0);float s=0;V last=cat(P,0);int base=m.p.size();V U(0,0,0);
  for(int i=0;i<=ns;i++){float t=(float)i/ns*(P.size()-1);V c=cat(P,t),c2=cat(P,std::min(t+.01f,(float)P.size()-1)),c1=cat(P,std::max(t-.01f,0.f));V d=norm(c2-c1);if(i==0){U=cross(d,up);if(len(U)<.1f)U=cross(d,V(1,0,0));}U=norm(U-d*dot(U,d));V W=cross(d,U);s+=len(c-last);last=c;
    for(int j=0;j<=seg;j++){float a=2*PI*j/seg;V n=U*cosf(a)+W*sinf(a);m.add(c+n*R,n,d,a*R,s,0);}}
  for(int i=0;i<ns;i++)for(int j=0;j<seg;j++){int a=base+i*(seg+1)+j;m.tri(a,a+1,a+seg+2,mat,obj);m.tri(a,a+seg+2,a+seg+1,mat,obj);}}

// ===== the lamp (own design) =====
struct Pose{float tilt=.33f,toggle=-1;};     // shade tilt (rad), switch position -1..1
const float ARM=38*PI/180;
const V J1(.030f,.315f,0),ADIR(-cosf(38*PI/180),sinf(38*PI/180),0);
const V J2=J1+ADIR*.215f;
const M LAMP=mul(T(V(.055f,0,-.03f)),rot(V(0,1,0),.60f));
inline M headM(float tilt){V d(-sinf(tilt),-cosf(tilt),0);return mul(LAMP,alongY(J2,d,V(0,0,1)));} // +y = down the shade axis
const float BULB_Y=.090f,BULB_R=.021f;
enum{O_STATIC=1,O_HEAD=2,O_TOG=3};
static Mesh buildHead(float tilt){
  Mesh m;M H=headM(tilt);auto A=[&](std::initializer_list<PP>l,int seg,int mat,int br=0,float sd=0,float ms=.0015f){lathe(m,prof(vector<PP>(l),ms),seg,H,mat,O_HEAD,br,sd);};
  // socket and stepped collar. profile order: from the axis at top, outwards, down (y grows downwards here so flip)
  auto flip=[&](vector<PP>l,int seg,int mat,int br,float sd,float ms=.0015f){M F=H;F.c1=H.c1*-1.f;for(auto&q:l)q.y=-q.y;lathe(m,prof(l,ms),seg,F,mat,O_HEAD,br,sd);};
  flip({{0,.0085f,0},{.0075f,.0085f,.0012f},{.0075f,.0125f,.0008f},{.0128f,.0125f,.0016f},{.0128f,.0175f,.0006f},{.0116f,.0175f,.0004f},{.0116f,.0190f,.0004f},{.0145f,.0190f,.0012f},{.0145f,.0435f,.0010f},{.0170f,.0435f,.0010f},{.0170f,.0485f,.0012f},{.0140f,.0485f,.0f},{.0140f,.0500f,0}},160,BRASS,0,3.1f);
  // dome: outside skin
  vector<PP>o;const int K=40;auto dome=[&](float f,float off){float a=f*1.40f;float n=.0660f;return PP{.0150f+n*sinf(a)/sinf(1.40f)-off*sinf(a),.0482f+.0700f*(1-cosf(a))/(1-cosf(1.40f))+off*cosf(a),.02f};};
  for(int i=0;i<=K;i++)o.push_back(dome((float)i/K,0));
  flip(o,320,BRASS,0,7.7f,.002f);
  PP e=dome(1,0);
  {vector<PP>b;for(int i=0;i<=14;i++){float a=-PI*.5f+PI*1.55f*i/14;float R=.0017f;b.push_back({e.r+R*.25f+R*cosf(a),e.y+.0004f+R*sinf(a),.0006f});}flip(b,320,BRASS,0,9.3f);}
  {vector<PP>in;for(int i=0;i<=K;i++)in.push_back(dome((float)i/K,.0013f));M F=H;F.c1=H.c1*-1.f;for(auto&q:in)q.y=-q.y;lathe(m,prof(in,.004f),200,F,ENAMEL,O_HEAD,0,1);}
  // lamp holder inside
  flip({{0,.049f,0},{.0125f,.049f,.001f},{.0125f,.060f,.001f},{0,.060f,0}},64,ENAMEL,0,1);
  // yoke: small barrel across the arm end, with a screw each side
  M Y=mul(LAMP,alongY(J2,V(0,0,1),V(0,1,0)));
  lathe(m,prof({{0,.0115f,0},{.0085f,.0115f,.0010f},{.0085f,-.0115f,.0010f},{0,-.0115f,0}}),120,Y,BRASS,O_HEAD,0,4.4f);
  return m;}
inline M togM(float tg){return mul(LAMP,mul(T(V(-.036f,.0245f,.034f)),rot(V(0,0,1),-tg*.33f)));}
static Mesh buildToggle(float tg){Mesh m;M X=togM(tg);   // bat lever
  lathe(m,prof({{0,.0175f,0},{.0030f,.0175f,.0014f},{.0027f,.0135f,.002f},{.0014f,.0020f,.002f},{.0014f,-.003f,0},{0,-.003f,0}},.0008f),64,X,DBRASS,O_TOG,0,2.2f);return m;}

static Mesh buildStatic(){
  Mesh m;const M&L=LAMP;
  // --- base
  lathe(m,prof({{0,.0220f,0},{.0850f,.0220f,.0022f},{.0850f,.0032f,.0012f},{.0815f,.0032f,.0006f},{.0815f,.0022f,0},{0,.0022f,0}},.002f),384,L,BRASS,O_STATIC,0,0);
  lathe(m,prof({{0,.0023f,0},{.0790f,.0023f,0},{.0790f,.0f,0}},.02f),128,L,RUBBER,O_STATIC);
  // --- switch: washer, knurled collar, dome nut
  {M X=mul(L,T(V(-.036f,.0220f,.034f)));lathe(m,prof({{0,.0010f,0},{.0092f,.0010f,.0004f},{.0092f,0,0}},.0006f),96,X,DBRASS,O_STATIC,0,.5f);knurl(m,.0072f,.0010f,.0040f,.00035f,44,X,DBRASS,O_STATIC);
   lathe(m,prof({{.0022f,.0050f,0},{.0058f,.0048f,.0006f},{.0071f,.0039f,.0003f}},.0006f),96,X,DBRASS,O_STATIC,0,.7f);
   lathe(m,prof({{0,.0036f,0},{.0024f,.0036f,0},{.0024f,.0050f,0}},.0006f),48,X,RUBBER,O_STATIC);}
  // --- stem with stepped foot and top
  {M X=mul(L,T(V(J1.x,.022f,0)));lathe(m,prof({{.0052f,.279f,0},{.0052f,.0140f,0}},.003f),160,X,BRASS,O_STATIC,0,1.3f);lathe(m,prof({{.0050f,.0156f,0},{.0085f,.0150f,.0012f},{.0085f,.0080f,.0008f},{.0125f,.0070f,.0012f},{.0125f,0,0}},.0015f),160,X,BRASS,O_STATIC,0,1.3f);
   lathe(m,prof({{.004f,.2835f,0},{.0074f,.2835f,.0010f},{.0074f,.2690f,.0010f},{.0050f,.2690f,0}},.002f),128,X,BRASS,O_STATIC,0,2.6f);}
  // --- main joint: barrel across, slot, front knurled thumb wheel, rear cap
  {M X=mul(L,alongY(J1,V(0,0,1),V(0,1,0)));
   lathe(m,prof({{0,.0150f,0},{.0122f,.0150f,.0012f},{.0122f,.0006f,.0005f},{.0108f,.0006f,.0003f},{.0108f,-.0006f,.0003f},{.0122f,-.0006f,.0005f},{.0122f,-.0150f,.0012f},{0,-.0150f,0}},.0012f),192,X,BRASS,O_STATIC,0,5.0f);
   lathe(m,prof({{0,.0172f,0},{.0060f,.0172f,.0004f},{.0060f,.0145f,0}},.001f),96,X,DBRASS,O_STATIC,0,.2f);
   knurl(m,.0108f,.0172f,.0262f,.00055f,60,X,DBRASS,O_STATIC);
   lathe(m,prof({{0,.0268f,0},{.0040f,.0268f,.0006f},{.0044f,.0274f,.0006f},{.0094f,.0274f,.0010f},{.0104f,.0261f,.0003f}},.0008f),160,X,BRASS,O_STATIC,0,.9f);
   lathe(m,prof({{.0104f,.0174f,0},{.0050f,.0172f,0}},.001f),96,X,DBRASS,O_STATIC,0,.9f);}
  // --- arm, brushed lengthwise, plus counterweight
  {M X=mul(L,alongY(J1,ADIR,V(0,0,1)));
   lathe(m,prof({{.0042f,.2075f,0},{.0042f,.0110f,0}},.004f),128,X,BRASS,O_STATIC,1,6.1f);
   lathe(m,prof({{.0040f,.2085f,0},{.0062f,.2085f,.0008f},{.0062f,.1960f,.0008f},{.0040f,.1960f,0}},.0015f),128,X,BRASS,O_STATIC,0,6.7f);
   lathe(m,prof({{.0062f,.0160f,.0f},{.0062f,.0105f,0}},.0015f),128,X,BRASS,O_STATIC,0,6.7f);
   lathe(m,prof({{.0036f,-.0110f,0},{.0036f,-.0640f,0}},.004f),128,X,BRASS,O_STATIC,1,6.3f);
   lathe(m,prof({{.0034f,-.0570f,0},{.0170f,-.0570f,.0016f},{.0170f,-.0660f,.0008f},{.0162f,-.0665f,.0003f},{.0162f,-.0680f,.0003f},{.0170f,-.0685f,.0008f},{.0170f,-.0960f,.0016f},{0,-.0960f,0}},.0015f),224,X,BRASS,O_STATIC,0,8.8f);}
  // --- fabric flex from the back of the base
  {vector<V>P;for(V q:{V(.095f,.0085f,-.098f),V(.108f,.0070f,-.118f),V(.132f,.0034f,-.160f),V(.158f,.0032f,-.225f),V(.150f,.0032f,-.300f),V(.138f,.0032f,-.362f),V(.137f,.0010f,-.386f),V(.137f,-.030f,-.391f),V(.137f,-.120f,-.391f)})P.push_back(q);
   tube(m,P,.0030f,420,24,CABLE,O_STATIC);
   lathe(m,prof({{.0031f,.022f,0},{.0044f,.021f,.001f},{.0056f,0,.0f}},.001f),48,alongY(V(.0925f,.0087f,-.0935f),V(.55f,-.05f,-.80f)),RUBBER,O_STATIC);}
  // --- desk, wall, window, room
  quad(m,V(-1.3f,0,.85f),V(2.7f,0,0),V(0,0,-1.232f),WOOD,O_STATIC);quad(m,V(-1.3f,0,-.382f),V(2.7f,0,0),V(0,-.04f,0),WOOD,O_STATIC);
  quad(m,V(-1.3f,-.04f,.85f),V(2.7f,0,0),V(0,.04f,0),WOOD,O_STATIC);
  const float Z=-.40f,WX0=-1.05f,WX1=.020f,WY0=.09f,WY1=1.60f;
  quad(m,V(WX1,-.8f,Z),V(1.75f,0,0),V(0,2.9f,0),WALL,O_STATIC);quad(m,V(-1.5f,-.8f,Z),V(1.5f+WX1,0,0),V(0,.8f+WY0,0),WALL,O_STATIC);
  quad(m,V(-1.5f,WY1,Z),V(1.5f+WX1,0,0),V(0,.5f,0),WALL,O_STATIC);quad(m,V(-1.5f,WY0,Z),V(1.5f+WX0,0,0),V(0,WY1-WY0,0),WALL,O_STATIC);
  quad(m,V(WX1,WY0,Z),V(0,0,-.12f),V(0,WY1-WY0,0),WALL,O_STATIC);quad(m,V(WX0,WY0,Z),V(0,0,-.12f),V(0,WY1-WY0,0),WALL,O_STATIC);quad(m,V(WX0,WY1,Z),V(1.075f,0,0),V(0,0,-.12f),WALL,O_STATIC);
  rbox(m,T(V((WX0+WX1)/2,WY0-.009f,Z-.03f)),V(.565f,.011f,.055f),.004f,FRAME,O_STATIC);  // sill
  auto bar=[&](float x0,float y0,float x1,float y1,float w,float d){rbox(m,T(V((x0+x1)/2,(y0+y1)/2,Z-.075f)),V((x1-x0)/2+w,(y1-y0)/2+w,d),.003f,FRAME,O_STATIC);};
  bar(WX0,WY0,WX0,WY1,.026f,.022f);bar(WX1,WY0,WX1,WY1,.026f,.022f);bar(WX0,WY0+.02f,WX1,WY0+.02f,.024f,.022f);bar(WX0,WY1,WX1,WY1,.026f,.022f);
  bar(-.515f,WY0,-.515f,WY1,.011f,.014f);bar(WX0,.78f,WX1,.78f,.011f,.014f);
  quad(m,V(1.7f,-.8f,2.2f),V(0,0,-2.62f),V(0,2.9f,0),ROOM,O_STATIC);quad(m,V(-1.5f,-.8f,2.2f),V(3.2f,0,0),V(0,2.9f,0),ROOM,O_STATIC);quad(m,V(-1.5f,2.1f,2.2f),V(3.2f,0,0),V(0,0,-2.62f),ROOM,O_STATIC);
  quad(m,V(-1.5f,-.8f,2.2f),V(3.2f,0,0),V(0,0,-2.62f),ROOM,O_STATIC);quad(m,V(-1.5f,-.8f,2.2f),V(0,0,-2.62f),V(0,2.9f,0),ROOM,O_STATIC);
  // --- open notebook under the light
  {M X=mul(T(V(-.150f,0,.118f)),rot(V(0,1,0),.16f));const float w=.105f,h=.148f;
   rbox(m,mul(X,T(V(0,.0014f,0))),V(w+.004f,.0014f,h/2+.004f),.0012f,CLOTHB,O_STATIC);
   for(int sd=-1;sd<=1;sd+=2){const int NX=60,NZ=24;float tk=sd<0?.0062f:.0048f;int base=m.p.size();
     auto Y=[&](float u,float v){float x=u*w;return .0028f+tk*(1-expf(-x/.011f))*(1-.25f*u*u)+.0010f*sinf(u*5+v*1.3f)*u*(sd<0?1.f:.6f)+(sd>0?.0035f*u*u*u*sstep(.4f,1,v):0);};
     for(int j=0;j<=NZ;j++)for(int i=0;i<=NX;i++){float u=(float)i/NX,v=(float)j/NZ;u=u*u*.4f+u*.6f;V P(sd*u*w,Y(u,v),(v-.5f)*h);float e=.004f;V du(sd*2*e*w,Y(u+e,v)-Y(u-e,v),0),dv(0,Y(u,v+e)-Y(u,v-e),2*e*h);V N=norm(cross(dv,du));if(N.y<0)N=-N;m.add(X.p(P),X.d(N),X.d(V(1,0,0)),P.x,P.z,0);}
     for(int j=0;j<NZ;j++)for(int i=0;i<NX;i++){int a=base+j*(NX+1)+i;m.tri(a,a+1,a+NX+2,PAPER,O_STATIC);m.tri(a,a+NX+2,a+NX+1,PAPER,O_STATIC);}
     auto skirt=[&](std::function<V(float)>f,V n,int K){int b=m.p.size();for(int i=0;i<=K;i++){V P=f((float)i/K);V Q=P;Q.y=.0026f;m.add(X.p(P),X.d(n),X.d(V(1,0,0)),P.y,P.x+P.z,0);m.add(X.p(Q),X.d(n),X.d(V(1,0,0)),Q.y,Q.x+Q.z,0);}for(int i=0;i<K;i++){int a=b+2*i;m.tri(a,a+1,a+3,PAGEEDGE,O_STATIC);m.tri(a,a+3,a+2,PAGEEDGE,O_STATIC);}};
     skirt([&](float t){return V(sd*t*w,Y(t,1),h/2);},V(0,0,1),60);skirt([&](float t){return V(sd*t*w,Y(t,0),-h/2);},V(0,0,-1),60);skirt([&](float t){return V(sd*w,Y(1,t),(t-.5f)*h);},V(sd,0,0),24);}
   // pencil resting on the right page
   {V a=X.p(V(.060f,.0112f,.060f)),b=X.p(V(.098f,.0112f,-.074f));M P=alongY(a,b-a);float R=.0036f,ln=len(b-a);
    lathe(m,prof({{0,ln,0},{R*.92f,ln,.0004f},{R,ln-.0006f,.0003f},{R,.020f,0}},.02f),6,P,PLAC,O_STATIC,1,0,true);
    lathe(m,prof({{R,.020f,0},{.0010f,.0045f,0}},.002f),40,P,PWOOD,O_STATIC,1);lathe(m,prof({{.0010f,.0045f,0},{.0003f,0,0},{0,-.0001f,0}},.002f),20,P,GRAPH,O_STATIC);}}
  // --- two cloth-bound books at the back right
  auto book=[&](M X,V h,int cl){float c=.0013f;rbox(m,mul(X,T(V(0,h.y*2-c,0))),V(h.x,c,h.z),.0010f,cl,O_STATIC);rbox(m,mul(X,T(V(0,c,0))),V(h.x,c,h.z),.0010f,cl,O_STATIC);rbox(m,mul(X,T(V(-h.x+c,h.y,0))),V(c*1.2f,h.y,h.z),.0012f,cl,O_STATIC);
    rbox(m,mul(X,T(V(.001f,h.y,0))),V(h.x-.0045f,h.y-2*c+.0002f,h.z-.004f),.0004f,PAGEEDGE,O_STATIC);};
  book(mul(T(V(-.225f,0,-.262f)),rot(V(0,1,0),PI/2+.10f)),V(.074f,.0140f,.112f),CLOTHA);book(mul(T(V(-.232f,.0281f,-.258f)),rot(V(0,1,0),PI/2-.07f)),V(.068f,.0095f,.100f),CLOTHB);
  return m;}
static void append(Mesh&a,const Mesh&b){uint32_t o=a.p.size();a.p.insert(a.p.end(),b.p.begin(),b.p.end());a.n.insert(a.n.end(),b.n.begin(),b.n.end());a.tg.insert(a.tg.end(),b.tg.begin(),b.tg.end());a.us.insert(a.us.end(),b.us.begin(),b.us.end());a.ut.insert(a.ut.end(),b.ut.begin(),b.ut.end());a.cr.insert(a.cr.end(),b.cr.begin(),b.cr.end());for(auto i:b.idx)a.idx.push_back(i+o);a.mat.insert(a.mat.end(),b.mat.begin(),b.mat.end());a.obj.insert(a.obj.end(),b.obj.begin(),b.obj.end());}

// ===== surface appearance =====
struct Surf{V N,T,kd,f0;float at,ab;bool metal;};   // at: roughness along the brushing, ab: across it
static vector<uint8_t>g_page;static int g_pw=0,g_ph=0;   // pencil drawing on the page
inline float fadeOct(float lam,float fp){return sstep(1.f,3.2f,lam/fp);}
static void shadeSurf(int mat,V P,float s,float t,float cr,float fp,bool hi,Surf&o){
  o.metal=false;o.f0=V(.04f);o.at=o.ab=.5f;o.kd=V(.5f);V B=cross(o.N,o.T);
  switch(mat){
  case BRASS:case DBRASS:{o.metal=true;V f(.93f,.745f,.385f);float A=.085f,C=.27f;if(mat==DBRASS){f=V(.88f,.690f,.345f);A=.095f;C=.24f;}
    float tint=1,sl=0;
    if(hi){static const float lam[5]={.00090f,.00044f,.00023f,.00012f,.00006f},am[5]={.030f,.135f,.240f,.22f,.18f},st[5]={60,90,130,170,200};float lost=0;
      for(int i=0;i<5;i++){float w=fadeOct(lam[i],fp);if(w<=0){lost+=am[i]*am[i];continue;}float q=n2(s/lam[i],t/(lam[i]*st[i]),11+i),q2=n2(s/lam[i]+.5f,t/(lam[i]*st[i]),11+i);float d=q<0?-q:0;tint-=w*am[i]*(d*1.15f+.10f-.18f*q);sl+=w*am[i]*(q2-q)*.30f;lost+=(1-w)*am[i]*am[i];}
      // the odd deeper scratch, and handling marks
      float w=fadeOct(.00035f,fp);if(w>0){float k=n2(s/.00035f+91,t/.022f,31);if(k>.70f)tint-=w*(k-.70f)*1.1f;}
      float sm=fbm3(P*38.f+V(4,1,7),3);A*=1+.28f*sm;C*=1+.16f*sm;tint*=1+.05f*sm;C+=lost*.35f;}
    tint*=mixf(1,.34f,cr);A+=.10f*cr;o.f0=f*V(tint,powf(tint,1.03f),powf(tint,1.10f));o.kd=V(0);o.at=A;o.ab=C;o.N=norm(o.N+B*sl);}break;
  case WOOD:{if(!hi){o.kd=V(.150f,.078f,.040f);o.ab=o.at=.42f;break;}
    float plank=floorf((P.z+.31f)/.152f);float pz=(P.z+.31f)-plank*.152f;float seam=std::min(pz,.152f-pz);float ox=hf((int)plank,3)*9;
    float X=P.x+ox;float wz=P.z+.013f*n3(V(X*1.9f,P.z*5,plank))+.0045f*n3(V(X*6,P.z*17,plank+3));
    float cen=.05f*(hf((int)plank,5)-.5f)+.076f;float dz=(wz+.31f-plank*.152f)-cen;float ring=sqrtf(dz*dz*1.0f+.0009f*(1.2f+1.1f*sinf(X*2.1f+hf((int)plank,8)*6)));
    float r=ring*120+1.5f*n3(V(X*1.6f,wz*21,plank+9))+.5f*n3(V(X*5,wz*70,plank+2));float fr=r*.62f-floorf(r*.62f);float am=.45f+.55f*(.5f+.5f*n3(V(X*1.1f,wz*13,plank+30)));float b=am*(sstep(0,.72f,fr)*(1-sstep(.80f,1.f,fr)));
    float fib=.7f*n2(X*16,wz*430,41)*fadeOct(.0023f,fp)+.9f*n2(X*42,wz*1150,44)*fadeOct(.00087f,fp)+1.f*n2(X*95,wz*2700,42)*fadeOct(.00037f,fp);
    float por=n2(X*170,wz*2400,43);float pw=fadeOct(.00042f,fp);por=sstep(.38f,.66f,por)*pw;float cloud=fbm3(V(X*2.2f,wz*9,plank),3);
    V dk(.070f,.036f,.019f),lt(.165f,.092f,.050f);V c=mix(lt,dk,clampf(.70f*b+.20f+.12f*fib,0,1));c=c*(1+.16f*fib+.35f*cloud)*(.88f+.26f*hf((int)plank,12));c=c*(1-.62f*por);
    if(seam<.0012f)c=c*mixf(.25f,1,sstep(.0002f,.0012f,seam));o.kd=c;o.at=o.ab=.185f+.05f*cloud+.12f*por+.02f*fib;o.f0=V(.05f);o.N=norm(o.N+V(0,0,1)*(.020f*fib-.05f*por));}break;
  case WALL:{o.kd=V(.40f,.365f,.325f);o.at=o.ab=.75f;o.f0=V(.03f);if(hi){float a=fbm3(P*26.f,4),e=1.2e-3f;auto h=[&](V q){return fbm3(q*V(110,110,110),4)*.00042f+fbm3(q*V(16,7,16),3)*.0011f;};float h0=h(P);V up(0,1,0);V tx(1,0,0);if(fabsf(o.N.x)>.7f)tx=V(0,0,1);o.N=norm(o.N-tx*((h(P+tx*e)-h0)/e)-up*((h(P+up*e)-h0)/e));o.kd=o.kd*(1+.10f*a);}}break;
  case ROOM:o.kd=V(.33f,.29f,.25f);o.at=o.ab=.9f;o.f0=V(0);break;
  case ENAMEL:o.kd=V(.80f,.77f,.71f);o.at=o.ab=.30f;break;
  case RUBBER:o.kd=V(.018f);o.at=o.ab=.45f;break;
  case CABLE:{o.kd=V(.075f,.060f,.045f);o.at=o.ab=.7f;if(hi){float u=s/(2*PI*.003f)*16,v=t/.00105f;float a=sinf((u+v)*PI*.5f),b=sinf((u-v)*PI*.5f);float h=std::max(a,b);bool pat=((int)floorf((u+v)*.25f)&3)==0;o.kd=(pat?V(.36f,.27f,.15f):V(.060f,.048f,.038f))*(.45f+.55f*fabsf(h));o.N=norm(o.N+B*(.35f*cosf((u+v)*PI*.5f))+o.T*(.35f*cosf((u-v)*PI*.5f)));}}break;
  case PAPER:{V c(.60f,.565f,.49f);if(hi){c=c*(1+.03f*fbm3(P*220.f,3));float u=(s+.105f)/.21f,v=(t+.074f)/.148f;if(g_pw&&u>0&&u<1&&v>0&&v<1){float x=u*(g_pw-1),y=v*(g_ph-1);int i=(int)x,j=(int)y;int i1=std::min(i+1,g_pw-1),j1=std::min(j+1,g_ph-1);x-=i;y-=j;auto g=[&](int a,int b){return g_page[b*g_pw+a]/255.f;};float k=mixf(mixf(g(i,j),g(i1,j),x),mixf(g(i,j1),g(i1,j1),x),y);c=c*mixf(.08f,1,k*k);}}o.kd=c;o.at=o.ab=.8f;o.f0=V(.03f);}break;
  case PAGEEDGE:{V c(.62f,.555f,.44f);if(hi){float w=fadeOct(.00022f,fp);c=c*(1+.32f*w*n2(P.y/.00016f,(P.x+P.z)*9,51)+.12f*n2(P.y/.0011f,(P.x-P.z)*5,52));}o.kd=c;o.at=o.ab=.8f;}break;
  case CLOTHA:case CLOTHB:{o.kd=mat==CLOTHA?V(.115f,.045f,.030f):V(.030f,.052f,.056f);o.at=o.ab=.75f;if(hi){float w=fadeOct(.0008f,fp);float a=sinf(s*2*PI/.0007f),b=sinf(t*2*PI/.0007f);float k=a*b;o.kd=o.kd*(1+.35f*w*k+.18f*fbm3(P*90.f,3));o.N=norm(o.N+(o.T*b+B*a)*.10f*w);}}break;
  case PLAC:o.kd=V(.022f,.040f,.036f);o.at=o.ab=.20f;o.f0=V(.05f);break;
  case PWOOD:o.kd=V(.52f,.34f,.19f)*(hi?1+.2f*n2(s*2500,t*60,61):1.f);o.at=o.ab=.7f;break;
  case GRAPH:o.kd=V(.05f);o.at=o.ab=.35f;o.f0=V(.10f);break;
  case CERAM:{o.kd=V(.085f,.092f,.090f);o.at=o.ab=.22f;if(hi){float q=n3(P*900.f);float w=fadeOct(.0011f,fp);if(q>.45f)o.kd=mix(o.kd,V(.02f),w*sstep(.45f,.6f,q));o.kd=o.kd*(1+.25f*fbm3(P*40.f,3));o.at=o.ab=.24f+.06f*fbm3(P*60.f,2);o.N=norm(o.N+V(n3(P*70.f),n3(P*70.f+V(5,5,5)),n3(P*70.f+V(9,1,2)))*.018f);}}break;
  case FRAME:o.kd=V(.105f,.100f,.092f);o.at=o.ab=.38f;if(hi)o.N=norm(o.N+V(n3(P*120.f),n3(P*V(120,30,120)+V(3,3,3)),0)*.03f);break;
  case COFFEE:o.kd=V(.012f,.006f,.003f);o.at=o.ab=.06f;break;
  default:break;}
  if(!hi){o.at=std::max(o.at,.25f);o.ab=std::max(o.ab,.3f);}
}
// ===== dusk outside the window =====
inline V sky(V d){float e=d.y/ sqrtf(d.x*d.x+d.z*d.z+1e-9f);V top(.055f,.100f,.235f),mid(.150f,.215f,.375f),hor(.52f,.335f,.265f);
  V c=e>0?mix(mix(hor,mid,sstep(0,.16f,e)),top,sstep(.12f,.95f,e)):hor*.35f;
  float az=atan2f(d.x,-d.z);   // three rows of rooftops, each nearer one darker
  static const V col[3]={V(.170f,.165f,.225f),V(.088f,.096f,.150f),V(.034f,.043f,.075f)};static const float base[3]={.022f,-.030f,-.095f},amp[3]={.050f,.055f,.070f},den[3]={11,7,4.5f};
  for(int l=0;l<3;l++){float k=az*den[l]+20+l*3.7f;int b=(int)floorf(k);float hh=base[l]+amp[l]*hf(b,77+l)*(.4f+.6f*hf(b,90+l))-.010f*l;float fr=k-b;if(hf(b,60+l)>.6f&&fr>.35f&&fr<.62f)hh+=amp[l]*.22f;float sk=1-sstep(hh-.0025f,hh+.0025f,e);c=mix(c,col[l],sk);}
  return c;}
