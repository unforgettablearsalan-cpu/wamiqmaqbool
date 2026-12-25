#include "shots.h"
#include <memory>
#include <deque>
// film outdir w h spp f0 f1 [R]  -> denoised light-separated frames, half floats: W rgb, L rgb, sky mask
struct Proj{V p,f,r,u;float k;int w,h;Proj(const Cam&c,int W,int H):w(W),h(H){p=c.p;f=norm(c.t-c.p);r=norm(cross(f,V(0,1,0)));u=cross(r,f);k=tanf(c.fov*PI/360);}
  bool go(V P,float&x,float&y,float&z)const{V d=P-p;z=dot(d,f);if(z<1e-3f)return false;x=(dot(d,r)/(z*k*w/h)+1)*.5f*w-.5f;y=(1-dot(d,u)/(z*k))*.5f*h-.5f;return x>-1&&y>-1&&x<w&&y<h;}};
static inline float fexp(float x){x=std::max(x,-80.f);union{float f;int32_t i;}u;float y=x*12102203.f+1064866805.f;u.i=(int32_t)y;return u.f;}
struct Fr{int f;Cam c;Pose p;Img I;};
static void sig(Img&I){ // radiance -> light with the surface colour divided out: channels WD,WS,LD,LS ; sky and bulb folded into the specular pair
  int N=I.w*I.h;
  #pragma omp parallel for
  for(int i=0;i<N;i++){float*p=&I.d[(size_t)i*NC];for(int k=0;k<3;k++){float a=p[AD+k]+.004f,s=p[AS+k]+.004f;p[WS+k]=(p[WS+k]+p[EW+k])/s;p[LS+k]=(p[LS+k]+p[EL+k])/s;p[WD+k]/=a;p[LD+k]/=a;}}
  // isolated sparks
  vector<float>l((size_t)N*4);
  #pragma omp parallel for
  for(int i=0;i<N;i++)for(int c=0;c<4;c++){float*p=&I.d[(size_t)i*NC+c*3];l[(size_t)i*4+c]=lum(V(p[0],p[1],p[2]));}
  #pragma omp parallel for
  for(int y=0;y<I.h;y++)for(int x=0;x<I.w;x++)for(int c=0;c<4;c++){float a=0,b=0;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if(i||j){int X=x+i,Y=y+j;if(X<0||Y<0||X>=I.w||Y>=I.h)continue;float q=l[((size_t)Y*I.w+X)*4+c];if(q>a){b=a;a=q;}else if(q>b)b=q;}
    float v=l[((size_t)y*I.w+x)*4+c],m=b*1.25f+.002f;if(v>m){float*p=I.at(x,y)+c*3;float k=m/v;p[0]*=k;p[1]*=k;p[2]*=k;}}}
static inline float coc(const Cam&c,float z,float pixa){return c.ap*fabsf(z-c.foc)/(std::max(z,.02f)*c.foc)/pixa;}
static void denoise(const Fr&F,const vector<const Fr*>&nb,int Rl,vector<uint16_t>&out){
  int w=F.I.w,h=F.I.h;size_t N=(size_t)w*h;float pixa=2*tanf(F.c.fov*PI/360)/h;
  enum{G=26};vector<float>A(N*G),B(N*12);  // 12 signal, 4 var, AD3 AS3 N3 ENV
  vector<Proj>pr;vector<M>mv,mt;for(auto*q:nb){{M a=togM(F.p.toggle),b=togM(q->p.toggle);M inv;inv.c0=V(a.c0.x,a.c1.x,a.c2.x);inv.c1=V(a.c0.y,a.c1.y,a.c2.y);inv.c2=V(a.c0.z,a.c1.z,a.c2.z);inv.t=-inv.d(a.t);mt.push_back(mul(b,inv));}pr.emplace_back(q->c,w,h);M a=headM(F.p.tilt),b=headM(q->p.tilt);M inv;inv.c0=V(a.c0.x,a.c1.x,a.c2.x);inv.c1=V(a.c0.y,a.c1.y,a.c2.y);inv.c2=V(a.c0.z,a.c1.z,a.c2.z);inv.t=-inv.d(a.t);mv.push_back(mul(b,inv));}
  #pragma omp parallel for schedule(dynamic,8)
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){const float*p=F.I.at(x,y);float*o=&A[((size_t)y*w+x)*G];V P(p[PP3],p[PP3+1],p[PP3+2]),Nn(p[NN],p[NN+1],p[NN+2]);float z=std::max(p[ZZ],.02f),cc=coc(F.c,z,pixa),fp=z*pixa;int ob=(int)p[OBJ];
    float W[4]={1,1,1,1},s1[4],s2[4];float S[12],T[10];for(int k=0;k<12;k++)S[k]=p[k];for(int c=0;c<4;c++){float l=lum(V(p[c*3],p[c*3+1],p[c*3+2]));s1[c]=l;s2[c]=l*l;}
    for(int k=0;k<3;k++){T[k]=p[AD+k];T[3+k]=p[AS+k];T[6+k]=p[NN+k];}T[9]=p[ENV];float wt=1;float soft=sstep(1.f,4.f,cc);
    for(size_t q=0;q<nb.size();q++){const Fr&Q=*nb[q];if(&Q==&F)continue;int dt=abs(Q.f-F.f);V P2=P;if(ob==O_HEAD)P2=mv[q].p(P);if(ob==O_TOG){P2=mt[q].p(P);}float fx,fy,fz;if(!pr[q].go(P2,fx,fy,fz))continue;int ix=(int)floorf(fx),iy=(int)floorf(fy);fx-=ix;fy-=iy;
      float b[NC];float bw=0;memset(b,0,sizeof b);float tol=fp*(1.5f+cc*2.5f)+.0004f*soft;
      for(int j=0;j<2;j++)for(int i=0;i<2;i++){int X=ix+i,Y=iy+j;if(X<0||Y<0||X>=w||Y>=h)continue;const float*r=Q.I.at(X,Y);float k=(i?fx:1-fx)*(j?fy:1-fy);if((int)r[OBJ]!=ob&&soft<.5f)continue;V dP=V(r[PP3],r[PP3+1],r[PP3+2])-P2;float e=fabsf(dot(dP,Nn))*(1-soft)+len(dP)*soft*.5f;if(ob!=9&&e>tol)continue;
        V n2_(r[NN],r[NN+1],r[NN+2]);float nd=dot(n2_,Nn)/(len(n2_)*len(Nn)+1e-6f);if(ob!=O_HEAD&&ob!=O_TOG&&nd<mixf(.90f,.2f,soft))continue;bw+=k;for(int c=0;c<12;c++)b[c]+=k*r[c];for(int c=0;c<3;c++){b[AD+c]+=k*r[AD+c];b[AS+c]+=k*r[AS+c];b[NN+c]+=k*r[NN+c];}b[ENV]+=k*r[ENV];}
      if(bw<.05f)continue;float iw=1/bw;float cf=std::min(1.f,bw*1.5f);
      float gd=expf(-.5f*dt*dt/(18.f)),gs=expf(-.5f*dt*dt/(8.0f));float kk[4]={gd,gs,dt<=Rl?gd:0.f,dt<=Rl?gs:0.f};
      for(int c=0;c<4;c++){float k=kk[c]*cf;if(k<=0)continue;V v(b[c*3]*iw,b[c*3+1]*iw,b[c*3+2]*iw);float l=lum(v);W[c]+=k;s1[c]+=k*l;s2[c]+=k*l*l;S[c*3]+=k*v.x;S[c*3+1]+=k*v.y;S[c*3+2]+=k*v.z;}
      float kt=gs*cf*mixf(.55f,1,soft);wt+=kt;for(int c=0;c<3;c++){T[c]+=kt*b[AD+c]*iw;T[3+c]+=kt*b[AS+c]*iw;T[6+c]+=kt*b[NN+c]*iw;}T[9]+=kt*b[ENV]*iw;}
    for(int c=0;c<4;c++){float i=1/W[c];for(int k=0;k<3;k++)o[c*3+k]=S[c*3+k]*i;float m=s1[c]*i;float vv=std::max(0.f,s2[c]*i-m*m);if(W[c]<1.8f)vv=std::max(vv,m*m*.35f);o[12+c]=vv/std::max(1.f,W[c]-.6f)+1e-7f;}
    for(int k=0;k<10;k++)o[16+k]=T[k]/wt;}
  // smooth variance
  {vector<float>vv(N*4);
  #pragma omp parallel for
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<4;c++){float s=0,n=0;for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){int X=x+i,Y=y+j;if(X<0||Y<0||X>=w||Y>=h)continue;s+=A[((size_t)Y*w+X)*G+12+c];n++;}vv[((size_t)y*w+x)*4+c]=s/n;}
  #pragma omp parallel for
  for(size_t i=0;i<N;i++)for(int c=0;c<4;c++)A[i*G+12+c]=vv[i*4+c];}
  vector<float>z(N),cc(N),met(N);
  #pragma omp parallel for
  for(size_t i=0;i<N;i++){const float*p=&F.I.d[i*NC];z[i]=std::max(p[ZZ],.02f);cc[i]=coc(F.c,z[i],pixa);met[i]=p[GR]>0;}
  static const float K[3]={.375f,.25f,.0625f};
  for(int lv=0;lv<5;lv++){int st=1<<lv;
    #pragma omp parallel for schedule(dynamic,8)
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t I=(size_t)y*w+x;const float*a=&A[I*G];const float*p=F.I.at(x,y);V P(p[PP3],p[PP3+1],p[PP3+2]);V n(a[22],a[23],a[24]);float nl=len(n)+1e-6f;n=n/nl;float c0=cc[I];float soft=sstep(1.2f,5.f,c0);float fp=z[I]*pixa;
      float ne=mixf((int)p[OBJ]==O_TOG?40.f:met[I]?420.f:90.f,6.f,soft);float zt=1/(fp*st*(1.2f+c0*1.5f)+1e-6f);int ob=(int)p[OBJ];float S[16]={0},W[4]={0};float l0[4],si[4];for(int c=0;c<4;c++){l0[c]=lum(V(a[c*3],a[c*3+1],a[c*3+2]));si[c]=1/(2.6f*sqrtf(a[12+c])+.0015f+.012f*l0[c]);}
      for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){int X=x+i*st,Y=y+j*st;if(X<0||Y<0||X>=w||Y>=h)continue;size_t J=(size_t)Y*w+X;const float*b=&A[J*G];const float*q=F.I.at(X,Y);float k=K[abs(i)]*K[abs(j)];
        if((i||j)){if((int)q[OBJ]!=ob&&soft<.6f)continue;V n2_(b[22],b[23],b[24]);float nd=clampf(dot(n2_,n)/(len(n2_)+1e-6f),0,1);k*=fexp(-ne*(1-nd));if(ob!=9){V dP=V(q[PP3],q[PP3+1],q[PP3+2])-P;k*=fexp(-fabsf(dot(dP,n))*zt);}
          float da=0;for(int c=16;c<22;c++)da+=fabsf(a[c]-b[c])/(a[c]+b[c]+.05f);k*=fexp(-da*mixf(.5f,1.2f,soft));if((met[I]>0)!=(met[J]>0)&&soft<.6f)continue;}
        if(k<1e-6f)continue;for(int c=0;c<4;c++){float l=lum(V(b[c*3],b[c*3+1],b[c*3+2]));float g=k*fexp(-fabsf(l-l0[c])*si[c]);if((c&1)&&lv>3)g=(i||j)?0:g;W[c]+=g;for(int e=0;e<3;e++)S[c*3+e]+=g*b[c*3+e];S[12+c]+=g*g*b[12+c];}}
      float*o=&B[I*12];for(int c=0;c<4;c++){float i=1/std::max(W[c],1e-9f);for(int e=0;e<3;e++)o[c*3+e]=S[c*3+e]*i;met[I]=met[I];const_cast<float*>(a)[25]=a[25];const_cast<float&>(F.I.at(x,y)[EW])=0;}
      float*vo=const_cast<float*>(F.I.at(x,y))+MW-0;(void)vo;for(int c=0;c<4;c++)const_cast<float*>(F.I.at(x,y))[EW+c]=S[12+c]/std::max(W[c]*W[c],1e-12f);}
    #pragma omp parallel for
    for(size_t i=0;i<N;i++){memcpy(&A[i*G],&B[i*12],48);for(int c=0;c<4;c++)A[i*G+12+c]=F.I.d[i*NC+EW+c];}}
  // defocused areas: surface colour itself is noisy, smooth it gently
  vector<float>Q(N*7);
  #pragma omp parallel for schedule(dynamic,8)
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t I=(size_t)y*w+x;const float*a=&A[I*G];float c0=cc[I];float cm=c0;for(int j=-2;j<=2;j+=2)for(int i=-2;i<=2;i+=2){int X=x+i*2,Y=y+j*2;if(X>=0&&Y>=0&&X<w&&Y<h)cm=std::max(cm,cc[(size_t)Y*w+X]*.8f);}
    float*o=&Q[I*7];float s[7]={0},W=0;int R=cm<1.5f?0:cm<4?1:cm<9?3:5;float g=1.f/(2*(R*.55f)*(R*.55f)+.01f);for(int j=-R;j<=R;j++)for(int i=-R;i<=R;i++){int X=x+i,Y=y+j;if(X<0||Y<0||X>=w||Y>=h)continue;size_t J=(size_t)Y*w+X;if(R&&cc[J]<1.2f&&J!=I)continue;const float*b=&A[J*G];float k=expf(-(i*i+j*j)*g);W+=k;for(int c=0;c<6;c++)s[c]+=k*b[16+c];s[6]+=k*b[25];}
    for(int c=0;c<7;c++)o[c]=s[c]/W;}
  out.resize(N*7);
  #pragma omp parallel for
  for(size_t i=0;i<N;i++){const float*a=&A[i*G],*q=&Q[i*7];alignas(32)float v[8];for(int k=0;k<3;k++){v[k]=a[k]*(q[k]+.004f)+a[3+k]*(q[3+k]+.004f);v[3+k]=a[6+k]*(q[k]+.004f)+a[9+k]*(q[3+k]+.004f);}v[6]=q[6];v[7]=0;alignas(16)uint16_t hv[8];_mm_store_si128((__m128i*)hv,_mm256_cvtps_ph(_mm256_load_ps(v),0));memcpy(&out[i*7],hv,14);}
}
int main(int c,char**v){std::string dir=v[1];int w=atoi(v[2]),h=atoi(v[3]),spp=atoi(v[4]),f0=atoi(v[5]),f1=atoi(v[6]),R=c>7?atoi(v[7]):4;int only=c>8?atoi(v[8]):0; // only=n : write every n-th frame's neighbourhood
  if(FILE*q=fopen("page.raw","rb")){g_pw=1680;g_ph=1184;g_page.resize(g_pw*g_ph);if(fread(g_page.data(),1,g_page.size(),q)==0)g_pw=0;fclose(q);}
  Scene S;S.st=buildStatic();std::deque<std::shared_ptr<Fr>>ring;float lt=-9,lg=-9;(void)only;
  auto still=[&](int){return false;};auto glide=[&](int){return false;};
  auto get=[&](int f){for(auto&r:ring)if(r->f==f)return r;auto r=std::make_shared<Fr>();r->f=f;r->c=camAt(f);r->p=poseAt(f);r->I=Img(w,h);S.lamp=f>=CLICK;lightFor(shotOf(f),S);
    double t=omp_get_wtime();bool mov=false;int n=mov?5:1;int sp=f>=CLICK&&f<=CLICK+3?spp*2:glide(f)?spp*3/2:spp;if(mov)sp=spp+2;
    for(int k=0;k<n;k++){Pose p=poseAt(mov?f+(k+.5f)/n*.5f:f);if(p.tilt!=lt||p.toggle!=lg){S.pose(p);lt=p.tilt;lg=p.toggle;}if(n==1)Tracer(S).render(r->c,r->I,sp,f,sp*3);else{Img J(w,h);Tracer(S).render(r->c,J,sp,f*31+k,sp*2);for(size_t i=0;i<J.d.size();i++){if(i%NC==OBJ)r->I.d[i]=J.d[i];else r->I.d[i]+=J.d[i]/n;}}}
    sig(r->I);fprintf(stderr,"f%d %.1fs ",f,omp_get_wtime()-t);ring.push_back(r);return r;};
  for(int f=f0;f<f1;f++){char nm[256];snprintf(nm,256,"%s/%04d.bin",dir.c_str(),f);if(FILE*q=fopen(nm,"rb")){fseek(q,0,SEEK_END);long s=ftell(q);fclose(q);if(s==(long)w*h*14)continue;}
    int s=shotOf(f);int r=R,Rl=99;if(glide(f)){Rl=2;}
    vector<const Fr*>nb;vector<std::shared_ptr<Fr>>keep;for(int k=f-r;k<=f+r;k++){if(k<SH[s].a||k>=SH[s].b)continue;if((k<CLICK)!=(f<CLICK))continue;auto q=get(k);keep.push_back(q);nb.push_back(q.get());}
    Fr cur=*get(f);double t=omp_get_wtime();vector<uint16_t>o;denoise(cur,nb,Rl,o);std::string tp=std::string(nm)+".t";FILE*q=fopen(tp.c_str(),"wb");fwrite(o.data(),2,o.size(),q);fclose(q);rename(tp.c_str(),nm);fprintf(stderr,"| wrote %d dn %.1fs\n",f,omp_get_wtime()-t);
    while(!ring.empty()&&ring.front()->f<f+1-R)ring.pop_front();}
}
