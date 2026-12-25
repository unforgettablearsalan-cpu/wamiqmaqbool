// comp bufdir w h f0 f1 step out(-|prefix)  : glow, tone, type, fine grain
#include "../../project/src/core.h"
#include "story.h"
static float ez(float a,float b,float t){float x=clampf((t-a)/(b-a),0,1);return x*x*(3-2*x);}
struct Tx{const char*f;float in,out;vector<uint8_t>a;};
int main(int c,char**v){std::string dir=v[1];int w=atoi(v[2]),h=atoi(v[3]),f0=atoi(v[4]),f1=atoi(v[5]),st=atoi(v[6]);std::string out=v[7];size_t N=(size_t)w*h;
  vector<Tx>tx={{"text/follow.raw",2.45f,5.3f},{"text/line1.raw",TITLE,99},{"text/line2.raw",TITLE+.3125f,99},{"text/name.raw",TITLE+.9f,99}};
  for(auto&t:tx){FILE*q=fopen(t.f,"rb");if(!q){fprintf(stderr,"no %s\n",t.f);return 1;}t.a.resize(1080*1920);if(fread(t.a.data(),1,t.a.size(),q)!=t.a.size())return 1;fclose(q);}
  vector<uint16_t>b(N*3);vector<V>I(N);vector<uint8_t>o(N*3);
  for(int f=f0;f<f1;f+=st){char nm[300];snprintf(nm,300,"%s/%04d.bin",dir.c_str(),f);FILE*q=fopen(nm,"rb");if(!q||fread(b.data(),2,b.size(),q)!=b.size()){fprintf(stderr,"missing %d\n",f);return 1;}fclose(q);float t=(float)f/FPS;
    #pragma omp parallel for
    for(size_t i=0;i<N;i++){alignas(16)uint16_t h4[8]={0};memcpy(h4,&b[i*3],6);alignas(16)float a[4];_mm_store_ps(a,_mm_cvtph_ps(_mm_load_si128((__m128i*)h4)));I[i]=V(a[0],a[1],a[2]);}
    {vector<vector<V>>py;vector<int>pw{w},ph{h};py.push_back(I);
     #pragma omp parallel for
     for(size_t i=0;i<N;i++){V&x=py[0][i];float l=maxc(x);float k=l>1.05f?(std::min(l,16.f)-1.05f)/l:0;x=x*k;}
     for(int l=0;l<7;l++){int W=pw[l],H=ph[l],W2=(W+1)/2,H2=(H+1)/2;vector<V>n((size_t)W2*H2);auto&p=py[l];
       #pragma omp parallel for
       for(int y=0;y<H2;y++)for(int x=0;x<W2;x++){V a(0);static const float k[4]={.125f,.375f,.375f,.125f};for(int j=0;j<4;j++)for(int i=0;i<4;i++){int X=std::min(W-1,std::max(0,2*x-1+i)),Y=std::min(H-1,std::max(0,2*y-1+j));a+=p[(size_t)Y*W+X]*(k[i]*k[j]);}n[(size_t)y*W2+x]=a;}
       py.push_back(n);pw.push_back(W2);ph.push_back(H2);}
     static const float gw[8]={0,.05f,.05f,.045f,.04f,.035f,.03f,.02f};int sh=h>1300?0:1;
     for(int l=7;l>0;l--){int W=pw[l-1],H=ph[l-1],W2=pw[l],H2=ph[l];auto&p=py[l];auto&d=py[l-1];float g0=l==7?gw[7]:1,g1=l-1?gw[std::min(7,l-1+sh)]:0;
       #pragma omp parallel for
       for(int y=0;y<H;y++)for(int x=0;x<W;x++){float X=(x+.5f)/2-.5f,Y=(y+.5f)/2-.5f;int i=(int)floorf(X),j=(int)floorf(Y);X-=i;Y-=j;auto g=[&](int a,int bb){a=std::min(W2-1,std::max(0,a));bb=std::min(H2-1,std::max(0,bb));return p[(size_t)bb*W2+a];};d[(size_t)y*W+x]=d[(size_t)y*W+x]*g1+mix(mix(g(i,j),g(i+1,j),X),mix(g(i,j+1),g(i+1,j+1),X),Y)*g0;}}
     #pragma omp parallel for
     for(size_t i=0;i<N;i++)I[i]+=py[0][i];}
    uint32_t sd=h32(f*7919+13);float gl=ez(TITLE+.4f,TITLE+2.6f,t);
    #pragma omp parallel for
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=(size_t)y*w+x;V p=I[i]*1.12f;
      // neutral tone curve: colours keep their hue until they are truly bright
      {float m=std::min(p.x,std::min(p.y,p.z));float of=m<.08f?m-6.25f*m*m:.04f;p=p-V(of);float pk=maxc(p);const float sc=.76f;if(pk>sc){float d=1-sc;float np=1-d*d/(pk+d-sc);p=p*(np/pk);float g=1-1/(.15f*(pk-np)+1);p=mix(p,V(np),g);}}
      for(int k=0;k<3;k++){float q=clampf(p[k],0,1);p[k]=q<=.0031308f?12.92f*q:1.055f*powf(q,1/2.4f)-.055f;}
      p=V(.013f,.014f,.017f)+p*.985f;
      float X=(x+.5f)*1080/w-.5f,Y=(y+.5f)*1920/h-.5f;
      for(auto&T_:tx){float al=ez(T_.in,T_.in+(T_.in<9?.25f:.6f),t)*(1-ez(T_.out-.45f,T_.out,t));if(al<=0)continue;int ix=(int)floorf(X),iy=(int)floorf(Y);float fx=X-ix,fy=Y-iy;auto g=[&](int a,int bb){return a<0||bb<0||a>=1080||bb>=1920?0.f:T_.a[(size_t)bb*1080+a]/255.f;};float m=mixf(mixf(g(ix,iy),g(ix+1,iy),fx),mixf(g(ix,iy+1),g(ix+1,iy+1),fx),fy);if(m<=0)continue;
        float gx=(X+Y*.35f-(-200+gl*1900))/90;float glint=&T_>&tx[0]?expf(-gx*gx)*.5f:0;p=mix(p,V(.93f,.93f,.94f)+V(1.f,.80f,.50f)*glint,m*al*.97f);}
      float L=lum(p);float gr=(hc(hc(x,y),sd)&0xffff)/65535.f+(hc(hc(x,y),sd+1)&0xffff)/65535.f-1;gr*=.0065f*(1-.5f*L);
      for(int k=0;k<3;k++)o[i*3+k]=(uint8_t)clampf((p[k]+gr)*255+.5f,0,255);}
    if(out=="-")fwrite(o.data(),1,o.size(),stdout);else{char on[300];snprintf(on,300,"%s%04d.ppm",out.c_str(),f);FILE*z=fopen(on,"wb");fprintf(z,"P6 %d %d 255\n",w,h);fwrite(o.data(),1,o.size(),z);fclose(z);}}
}
