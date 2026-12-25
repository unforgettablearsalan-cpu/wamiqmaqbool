#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <functional>
#include <string>
#include <immintrin.h>
#include <omp.h>
using std::vector;
struct V{float x,y,z;V(){x=y=z=0;}V(float a){x=y=z=a;}V(float a,float b,float c):x(a),y(b),z(c){}
 float&operator[](int i){return (&x)[i];}float operator[](int i)const{return (&x)[i];}};
inline V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};}inline V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
inline V operator*(V a,V b){return{a.x*b.x,a.y*b.y,a.z*b.z};}inline V operator*(V a,float s){return{a.x*s,a.y*s,a.z*s};}inline V operator*(float s,V a){return a*s;}
inline V operator/(V a,float s){return a*(1/s);}inline V operator-(V a){return{-a.x,-a.y,-a.z};}
inline V&operator+=(V&a,V b){a=a+b;return a;}inline V&operator*=(V&a,V b){a=a*b;return a;}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len(V a){return sqrtf(dot(a,a));}inline V norm(V a){float l=len(a);return l>0?a/l:V(0,1,0);}
inline V mix(V a,V b,float t){return a*(1-t)+b*t;}inline float mixf(float a,float b,float t){return a*(1-t)+b*t;}
inline float clampf(float x,float a,float b){return x<a?a:x>b?b:x;}
inline float sstep(float a,float b,float x){x=clampf((x-a)/(b-a),0,1);return x*x*(3-2*x);}
inline float lum(V a){return .2126f*a.x+.7152f*a.y+.0722f*a.z;}
inline float maxc(V a){return std::max(a.x,std::max(a.y,a.z));}
const float PI=3.14159265f;
struct M{V c0{1,0,0},c1{0,1,0},c2{0,0,1},t{0,0,0};
 V p(V a)const{return c0*a.x+c1*a.y+c2*a.z+t;}V d(V a)const{return c0*a.x+c1*a.y+c2*a.z;}
 V ip(V a)const{a=a-t;return{dot(a,c0),dot(a,c1),dot(a,c2)};}};
inline M mul(const M&a,const M&b){M r;r.c0=a.d(b.c0);r.c1=a.d(b.c1);r.c2=a.d(b.c2);r.t=a.p(b.t);return r;}
inline M T(V t){M m;m.t=t;return m;}
inline M rot(V ax,float ang){ax=norm(ax);float c=cosf(ang),s=sinf(ang);M m;auto f=[&](V v){return v*c+cross(ax,v)*s+ax*(dot(ax,v)*(1-c));};m.c0=f({1,0,0});m.c1=f({0,1,0});m.c2=f({0,0,1});return m;}
// frame whose +y goes along d
inline M alongY(V p,V d,V hint=V(0,0,1)){M m;m.c1=norm(d);V x=cross(m.c1,hint);if(len(x)<1e-3)x=cross(m.c1,V(1,0,0));m.c0=norm(x);m.c2=cross(m.c0,m.c1);m.t=p;return m;}

// ---------- hash / noise ----------
inline uint32_t h32(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x;}
inline uint32_t hc(uint32_t a,uint32_t b){return h32(a*0x9E3779B9u+b+0x7f4a7c15u);}
inline float hf(int x,int y,uint32_t s=0){return (hc(hc((uint32_t)x,(uint32_t)y),s)>>8)*(1.f/16777216.f);}
inline float hf3(int x,int y,int z){return (hc(hc(hc((uint32_t)x,(uint32_t)y),(uint32_t)z),7)>>8)*(1.f/16777216.f);}
inline float fade5(float t){return t*t*t*(t*(t*6-15)+10);}
inline float n2(float x,float y,uint32_t s=0){float fx=floorf(x),fy=floorf(y);int i=(int)fx,j=(int)fy;x=fade5(x-fx);y=fade5(y-fy);
 return 2*mixf(mixf(hf(i,j,s),hf(i+1,j,s),x),mixf(hf(i,j+1,s),hf(i+1,j+1,s),x),y)-1;}
inline float n3(V p){float fx=floorf(p.x),fy=floorf(p.y),fz=floorf(p.z);int i=(int)fx,j=(int)fy,k=(int)fz;float x=fade5(p.x-fx),y=fade5(p.y-fy),z=fade5(p.z-fz);
 auto l=[&](int kk){return mixf(mixf(hf3(i,j,kk),hf3(i+1,j,kk),x),mixf(hf3(i,j+1,kk),hf3(i+1,j+1,kk),x),y);};return 2*mixf(l(k),l(k+1),z)-1;}
inline float fbm3(V p,int o){float a=.5f,r=0;for(int i=0;i<o;i++){r+=a*n3(p);p=p*2.03f+V(1.7f,9.2f,3.1f);a*=.5f;}return r;}

// ---------- Owen-scrambled Sobol (Burley 2020) ----------
inline uint32_t rev(uint32_t x){x=__builtin_bswap32(x);x=((x&0x0f0f0f0f)<<4)|((x>>4)&0x0f0f0f0f);x=((x&0x33333333)<<2)|((x>>2)&0x33333333);return((x&0x55555555)<<1)|((x>>1)&0x55555555);}
inline uint32_t lk(uint32_t x,uint32_t s){x+=s;x^=x*0x6c50b47cu;x^=x*0xb82f1e52u;x^=x*0xc7afe638u;x^=x*0x8d22f6e6u;return x;}
inline uint32_t owen(uint32_t x,uint32_t s){return rev(lk(rev(x),s));}
inline uint32_t sob1(uint32_t n){uint32_t r=0,v=1u<<31;for(;n;n>>=1,v^=v>>1)if(n&1)r^=v;return r;}
struct Rng{uint32_t idx,seed;uint32_t dim=0;
 void get(float&a,float&b){uint32_t s=hc(seed,dim++);uint32_t i=owen(idx,s);uint32_t x=rev(i),y=sob1(i);
  a=std::min((owen(x,hc(s,1))>>8)*(1.f/16777216.f),.9999999f);b=std::min((owen(y,hc(s,2))>>8)*(1.f/16777216.f),.9999999f);}
 float g1(){float a,b;get(a,b);return a;}};

// ---------- mesh ----------
struct Mesh{vector<V>p,n,tg;vector<float>us,ut,cr;vector<uint32_t>idx;vector<uint8_t>mat,obj;
 int add(V a,V nn,V t,float s,float tt,float c){p.push_back(a);n.push_back(nn);tg.push_back(t);us.push_back(s);ut.push_back(tt);cr.push_back(c);return p.size()-1;}
 void tri(int a,int b,int c,int m,int o){V g=cross(p[b]-p[a],p[c]-p[a]);if(len(g)<1e-14f)return;idx.push_back(a);idx.push_back(b);idx.push_back(c);mat.push_back(m);obj.push_back(o);}
};
// ---------- BVH8 ----------
struct alignas(64) Node8{__m256 lo[3],hi[3];uint32_t ch[8];uint8_t cnt[8];};
struct alignas(64) Tri8{__m256 v[3],e1[3],e2[3];uint32_t id[8];};
struct Hit{float t=1e30f,u=0,v=0;uint32_t id=~0u;};
struct BVH{vector<Node8>nodes;vector<Tri8>tris;
 struct B2{V lo,hi;int l=-1,r=-1,s=0,n=0;};vector<B2>b2;vector<uint32_t>ord;vector<V>cen,tlo,thi;const Mesh*m;
 int rec(int s,int e){int me=b2.size();b2.push_back({});V lo(1e30f),hi(-1e30f),cl(1e30f),ch(-1e30f);
  for(int i=s;i<e;i++){uint32_t t=ord[i];for(int k=0;k<3;k++){lo[k]=std::min(lo[k],tlo[t][k]);hi[k]=std::max(hi[k],thi[t][k]);cl[k]=std::min(cl[k],cen[t][k]);ch[k]=std::max(ch[k],cen[t][k]);}}
  b2[me].lo=lo;b2[me].hi=hi;int n=e-s;if(n<=4){b2[me].s=s;b2[me].n=n;return me;}
  auto area=[](V d){return d.x*d.y+d.y*d.z+d.z*d.x;};float best=1e30f;int ba=-1,bb=0;const int K=16;
  for(int a=0;a<3;a++){float ex=ch[a]-cl[a];if(ex<1e-9f)continue;V L[K],H[K];int c[K]={0};for(int k=0;k<K;k++){L[k]=V(1e30f);H[k]=V(-1e30f);}
   float sc=K*.9999f/ex;for(int i=s;i<e;i++){uint32_t t=ord[i];int k=(int)((cen[t][a]-cl[a])*sc);c[k]++;for(int j=0;j<3;j++){L[k][j]=std::min(L[k][j],tlo[t][j]);H[k][j]=std::max(H[k][j],thi[t][j]);}}
   float ra[K];int rc[K];V l(1e30f),h(-1e30f);int q=0;for(int k=K-1;k>0;k--){q+=c[k];for(int j=0;j<3;j++){l[j]=std::min(l[j],L[k][j]);h[j]=std::max(h[j],H[k][j]);}rc[k]=q;ra[k]=q?area(h-l):0;}
   l=V(1e30f);h=V(-1e30f);q=0;for(int k=0;k<K-1;k++){q+=c[k];for(int j=0;j<3;j++){l[j]=std::min(l[j],L[k][j]);h[j]=std::max(h[j],H[k][j]);}if(!q||!rc[k+1])continue;float cost=q*area(h-l)+rc[k+1]*ra[k+1];if(cost<best){best=cost;ba=a;bb=k;}}}
  int mid;if(ba<0){mid=(s+e)/2;}else{float sc=K*.9999f/(ch[ba]-cl[ba]);mid=std::partition(ord.begin()+s,ord.begin()+e,[&](uint32_t t){return (int)((cen[t][ba]-cl[ba])*sc)<=bb;})-ord.begin();if(mid==s||mid==e)mid=(s+e)/2;}
  int l=rec(s,mid),r=rec(mid,e);b2[me].l=l;b2[me].r=r;return me;}
 uint32_t leaf(int s,int n){Tri8 q;memset(&q,0,sizeof q);for(int i=0;i<8;i++){q.id[i]=~0u;if(i<n){uint32_t t=ord[s+i];q.id[i]=t;V a=m->p[m->idx[t*3]],b=m->p[m->idx[t*3+1]]-a,c=m->p[m->idx[t*3+2]]-a;for(int k=0;k<3;k++){((float*)&q.v[k])[i]=a[k];((float*)&q.e1[k])[i]=b[k];((float*)&q.e2[k])[i]=c[k];}}}tris.push_back(q);return tris.size()-1;}
 uint32_t coll(int b){uint32_t me=nodes.size();nodes.push_back({});vector<int>c{b};if(b2[b].l>=0)c={b2[b].l,b2[b].r};
  while(c.size()<8){int bi=-1;float ba=-1;for(int i=0;i<(int)c.size();i++)if(b2[c[i]].l>=0){V d=b2[c[i]].hi-b2[c[i]].lo;float a=d.x*d.y+d.y*d.z+d.z*d.x;if(a>ba){ba=a;bi=i;}}if(bi<0)break;int q=c[bi];c[bi]=b2[q].l;c.push_back(b2[q].r);}
  Node8 nd;for(int i=0;i<8;i++){nd.ch[i]=0;nd.cnt[i]=0;for(int k=0;k<3;k++){((float*)&nd.lo[k])[i]=1e30f;((float*)&nd.hi[k])[i]=-1e30f;}}
  for(int i=0;i<(int)c.size();i++){for(int k=0;k<3;k++){((float*)&nd.lo[k])[i]=b2[c[i]].lo[k]-1e-7f;((float*)&nd.hi[k])[i]=b2[c[i]].hi[k]+1e-7f;}
   if(b2[c[i]].l<0){nd.ch[i]=leaf(b2[c[i]].s,b2[c[i]].n);nd.cnt[i]=1;}else nd.ch[i]=coll(c[i]);}
  nodes[me]=nd;return me;}
 void build(const Mesh&me){m=&me;int n=me.idx.size()/3;nodes.clear();tris.clear();b2.clear();ord.resize(n);cen.resize(n);tlo.resize(n);thi.resize(n);
  for(int i=0;i<n;i++){ord[i]=i;V a=me.p[me.idx[i*3]],b=me.p[me.idx[i*3+1]],c=me.p[me.idx[i*3+2]];for(int k=0;k<3;k++){tlo[i][k]=std::min(a[k],std::min(b[k],c[k]));thi[i][k]=std::max(a[k],std::max(b[k],c[k]));}cen[i]=(tlo[i]+thi[i])*.5f;}
  rec(0,n);coll(0);}
 template<bool ANY> bool trace(V o,V d,float tmax,Hit&h)const{
  h.t=tmax;h.id=~0u;V iv(1/(fabsf(d.x)<1e-12f?1e-12f:d.x),1/(fabsf(d.y)<1e-12f?1e-12f:d.y),1/(fabsf(d.z)<1e-12f?1e-12f:d.z));
  __m256 O[3],I[3],D[3];for(int k=0;k<3;k++){O[k]=_mm256_set1_ps(o[k]);I[k]=_mm256_set1_ps(iv[k]);D[k]=_mm256_set1_ps(d[k]);}
  struct S{uint32_t n;float t;uint8_t leaf;}st[128];int sp=0;st[sp++]={0,0,0};
  while(sp){S s=st[--sp];if(s.t>h.t)continue;
   if(s.leaf){const Tri8&q=tris[s.n];
    __m256 px=_mm256_fmsub_ps(D[1],q.e2[2],_mm256_mul_ps(D[2],q.e2[1])),py=_mm256_fmsub_ps(D[2],q.e2[0],_mm256_mul_ps(D[0],q.e2[2])),pz=_mm256_fmsub_ps(D[0],q.e2[1],_mm256_mul_ps(D[1],q.e2[0]));
    __m256 det=_mm256_fmadd_ps(q.e1[0],px,_mm256_fmadd_ps(q.e1[1],py,_mm256_mul_ps(q.e1[2],pz)));__m256 id=_mm256_div_ps(_mm256_set1_ps(1),det);
    __m256 tx=_mm256_sub_ps(O[0],q.v[0]),ty=_mm256_sub_ps(O[1],q.v[1]),tz=_mm256_sub_ps(O[2],q.v[2]);
    __m256 u=_mm256_mul_ps(id,_mm256_fmadd_ps(tx,px,_mm256_fmadd_ps(ty,py,_mm256_mul_ps(tz,pz))));
    __m256 qx=_mm256_fmsub_ps(ty,q.e1[2],_mm256_mul_ps(tz,q.e1[1])),qy=_mm256_fmsub_ps(tz,q.e1[0],_mm256_mul_ps(tx,q.e1[2])),qz=_mm256_fmsub_ps(tx,q.e1[1],_mm256_mul_ps(ty,q.e1[0]));
    __m256 v=_mm256_mul_ps(id,_mm256_fmadd_ps(D[0],qx,_mm256_fmadd_ps(D[1],qy,_mm256_mul_ps(D[2],qz))));
    __m256 t=_mm256_mul_ps(id,_mm256_fmadd_ps(q.e2[0],qx,_mm256_fmadd_ps(q.e2[1],qy,_mm256_mul_ps(q.e2[2],qz))));
    __m256 z=_mm256_setzero_ps();__m256 mk=_mm256_and_ps(_mm256_cmp_ps(u,z,_CMP_GE_OQ),_mm256_and_ps(_mm256_cmp_ps(v,z,_CMP_GE_OQ),_mm256_cmp_ps(_mm256_add_ps(u,v),_mm256_set1_ps(1),_CMP_LE_OQ)));
    mk=_mm256_and_ps(mk,_mm256_and_ps(_mm256_cmp_ps(t,_mm256_set1_ps(1e-6f),_CMP_GT_OQ),_mm256_cmp_ps(t,_mm256_set1_ps(h.t),_CMP_LT_OQ)));
    int b=_mm256_movemask_ps(mk);if(b){alignas(32)float T_[8],U[8],W[8];_mm256_store_ps(T_,t);_mm256_store_ps(U,u);_mm256_store_ps(W,v);while(b){int i=__builtin_ctz(b);b&=b-1;if(q.id[i]!=~0u&&T_[i]<h.t){h.t=T_[i];h.u=U[i];h.v=W[i];h.id=q.id[i];if(ANY)return true;}}}
    continue;}
   const Node8&n=nodes[s.n];__m256 a0=_mm256_mul_ps(_mm256_sub_ps(n.lo[0],O[0]),I[0]),a1=_mm256_mul_ps(_mm256_sub_ps(n.hi[0],O[0]),I[0]),b0=_mm256_mul_ps(_mm256_sub_ps(n.lo[1],O[1]),I[1]),b1=_mm256_mul_ps(_mm256_sub_ps(n.hi[1],O[1]),I[1]),c0=_mm256_mul_ps(_mm256_sub_ps(n.lo[2],O[2]),I[2]),c1=_mm256_mul_ps(_mm256_sub_ps(n.hi[2],O[2]),I[2]);
   __m256 tn=_mm256_max_ps(_mm256_max_ps(_mm256_min_ps(a0,a1),_mm256_min_ps(b0,b1)),_mm256_max_ps(_mm256_min_ps(c0,c1),_mm256_setzero_ps()));
   __m256 tf=_mm256_min_ps(_mm256_min_ps(_mm256_max_ps(a0,a1),_mm256_max_ps(b0,b1)),_mm256_min_ps(_mm256_max_ps(c0,c1),_mm256_set1_ps(h.t)));
   int b=_mm256_movemask_ps(_mm256_and_ps(_mm256_cmp_ps(tn,tf,_CMP_LE_OQ),_mm256_cmp_ps(n.lo[0],n.hi[0],_CMP_LE_OQ)));if(!b)continue;
   alignas(32)float tt[8];_mm256_store_ps(tt,tn);int st0=sp;while(b){int i=__builtin_ctz(b);b&=b-1;S x{n.ch[i],tt[i],n.cnt[i]};int j=sp++;while(j>st0&&st[j-1].t<x.t){st[j]=st[j-1];j--;}st[j]=x;}
  }return h.id!=~0u;}
};
