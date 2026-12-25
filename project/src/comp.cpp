#include "shots.h"
// comp bufdir w h f0 f1 step out(- = rgb24 stdout | prefix for ppm)   : light mix, city lights, glow, grade, text, grain
struct TextL{std::string file;float in0,in1,out0,out1;vector<uint8_t>a;};
static float ramp(float a,float b,float x){return sstep(a,b,x);}
int main(int c,char**v){std::string dir=v[1];int w=atoi(v[2]),h=atoi(v[3]),f0=atoi(v[4]),f1=atoi(v[5]),st=atoi(v[6]);std::string out=v[7];size_t N=(size_t)w*h;
  vector<TextL>tx={{"text/t1.raw",-9,-2,41,47},{"text/t2.raw",45,51,101,107},{"text/t3.raw",411,425,9999,9999},{"text/t4.raw",424,438,9999,9999},{"text/t5.raw",434,448,9999,9999},{"text/t6.raw",434,448,9999,9999}};
  int BW=0,BH=0;float BA=0,BE=0,BS=1;if(FILE*q=fopen("text/bg.txt","r")){if(fscanf(q,"%d %d %f %f %f",&BW,&BH,&BA,&BE,&BS)!=5)return 1;fclose(q);}vector<float>bg;int bgs=-1;
  for(auto&t:tx){FILE*q=fopen(t.file.c_str(),"rb");if(!q)continue;t.a.resize(1080*1920);if(fread(t.a.data(),1,t.a.size(),q)==0)t.a.clear();fclose(q);}
  vector<uint16_t>b(N*7);vector<V>I(N),G(N);vector<float>env(N);vector<uint8_t>o(N*3);
  for(int f=f0;f<f1;f+=st){char nm[256];snprintf(nm,256,"%s/%04d.bin",dir.c_str(),f);FILE*q=fopen(nm,"rb");if(!q){fprintf(stderr,"missing %d\n",f);return 1;}if(fread(b.data(),2,b.size(),q)!=b.size())return 1;fclose(q);
    int s=shotOf(f);float t=f;Cam cam=camAt(t);
    // dusk, then the eye settles to the lamp
    float k=t<CLICK?0:1-expf(-(t-CLICK)/7.f);static const float WS[5]={.42f,.58f,.84f,.60f,.52f},SK[5]={.62f,.60f,.85f,.60f,.52f},LSs[5]={1.22f,.96f,1.22f,.92f,1.26f};
    float ws=s?WS[s]:mixf(1.25f,WS[0],k),sky_=s?SK[s]:mixf(1.45f,SK[0],k),ls=t<CLICK?0:(1-expf(-(t-CLICK+.4f)/1.6f))*LSs[s];if(s==0&&t>=CLICK)ls*=1+.16f*expf(-(t-CLICK)/4.f);
    if(s!=bgs){char bn[64];snprintf(bn,64,"text/bg%d.f32",s);FILE*z=fopen(bn,"rb");bg.resize((size_t)BW*BH*3);if(!z||fread(bg.data(),4,bg.size(),z)!=bg.size())return 1;fclose(z);bgs=s;}
    V wt(.95f,1.0f,1.06f);
    #pragma omp parallel for
    for(size_t i=0;i<N;i++){alignas(32)float a[8];alignas(16)uint16_t hv[8]={0};memcpy(hv,&b[i*7],14);_mm256_store_ps(a,_mm256_cvtph_ps(_mm_load_si128((__m128i*)hv)));I[i]=V(a[0],a[1],a[2])*wt*ws+V(a[3],a[4],a[5])*ls;env[i]=a[6];}
    {V F=norm(cam.t-cam.p),r=norm(cross(F,V(0,1,0))),u=cross(r,F);float kk=tanf(cam.fov*PI/360);
     #pragma omp parallel for
     for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=(size_t)y*w+x;if(env[i]<.002f)continue;V d=F+r*((2*(x+.5f)/w-1)*kk*w/h)+u*((1-2*(y+.5f)/h)*kk);float A=atan2f(d.x,-d.z),E=d.y/sqrtf(d.x*d.x+d.z*d.z);float X=clampf((A-BA)/BS-.5f,0,BW-1.01f),Y=clampf((BE-E)/BS-.5f,0,BH-1.01f);int a=(int)X,b_=(int)Y;X-=a;Y-=b_;const float*p=&bg[((size_t)b_*BW+a)*3];V v0=mix(V(p[0],p[1],p[2]),V(p[3],p[4],p[5]),X);p+=BW*3;V v1=mix(V(p[0],p[1],p[2]),V(p[3],p[4],p[5]),X);I[i]+=mix(v0,v1,Y)*(sky_*env[i]);}}
    // glow: a wide, faint halo built from a stack of blurred half sizes
    {vector<vector<V>>py;vector<int>pw{w},ph{h};py.push_back(I);for(auto&x:py[0]){float l=maxc(x);if(l>14)x=x*(14/l);}
     for(int l=0;l<7;l++){int W=pw[l],H=ph[l],W2=(W+1)/2,H2=(H+1)/2;if(W2<4)break;vector<V>n((size_t)W2*H2);auto&p=py[l];
       #pragma omp parallel for
       for(int y=0;y<H2;y++)for(int x=0;x<W2;x++){V a(0);float ww=0;static const float k[4]={.125f,.375f,.375f,.125f};for(int j=0;j<4;j++)for(int i=0;i<4;i++){int X=std::min(W-1,std::max(0,2*x-1+i)),Y=std::min(H-1,std::max(0,2*y-1+j));a+=p[(size_t)Y*W+X]*(k[i]*k[j]);ww+=k[i]*k[j];}n[(size_t)y*W2+x]=a/ww;}
       py.push_back(n);pw.push_back(W2);ph.push_back(H2);}
     static const float gw[8]={0,.0f,.010f,.012f,.014f,.016f,.018f,.012f};
     for(int l=py.size()-1;l>0;l--){int W=pw[l-1],H=ph[l-1],W2=pw[l],H2=ph[l];auto&p=py[l];auto&d=py[l-1];float g0=l==(int)py.size()-1?gw[std::min(l,7)]:1;float g1=(l-1)?gw[l-1]:0;
       #pragma omp parallel for
       for(int y=0;y<H;y++)for(int x=0;x<W;x++){float X=(x+.5f)/2-.5f,Y=(y+.5f)/2-.5f;int i=(int)floorf(X),j=(int)floorf(Y);X-=i;Y-=j;auto g=[&](int a,int bb){a=std::min(W2-1,std::max(0,a));bb=std::min(H2-1,std::max(0,bb));return p[(size_t)bb*W2+a];};V z=mix(mix(g(i,j),g(i+1,j),X),mix(g(i,j+1),g(i+1,j+1),X),Y)*g0;d[(size_t)y*W+x]=d[(size_t)y*W+x]*g1+z;}}
     #pragma omp parallel for
     for(size_t i=0;i<N;i++)I[i]=I[i]*.93f+py[0][i];}
    uint32_t sd=h32(f*7919+13);vector<V>TM(N);float gm=(float)h/1920;
    #pragma omp parallel for
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=(size_t)y*w+x;V p=I[i];float nx=(x+.5f)/w-.5f,ny=((y+.5f)/h-.5f);p=p*(1-.42f*sstep(.18f,.95f,(nx*nx*1.1f+ny*ny*1.3f)*2.2f));p=p*1.28f;
      // filmic curve (ACES fit, Hill), eased contrast
      V a(.59719f*p.x+.35458f*p.y+.04823f*p.z,.07600f*p.x+.90834f*p.y+.01566f*p.z,.02840f*p.x+.13383f*p.y+.83777f*p.z);auto R=[](float q){return (q*(q+.0245786f)-.000090537f)/(q*(.983729f*q+.4329510f)+.238081f);};a=V(R(a.x),R(a.y),R(a.z));
      p=V(1.60475f*a.x-.53108f*a.y-.07367f*a.z,-.10208f*a.x+1.10813f*a.y-.00605f*a.z,-.00327f*a.x-.07276f*a.y+1.07602f*a.z);
      for(int k=0;k<3;k++){float q=clampf(p[k],0,1);q=q<=.0031308f?12.92f*q:1.055f*powf(q,1/2.4f)-.055f;p[k]=q;}
      TM[i]=p;}
    vector<float>lm(N);
    #pragma omp parallel for
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){float s_=0,n_=0;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){int X=std::min(w-1,std::max(0,x+i)),Y=std::min(h-1,std::max(0,y+j));float q=(i?1:2)*(j?1:2);s_+=q*lum(TM[(size_t)Y*w+X]);n_+=q;}lm[(size_t)y*w+x]=s_/n_;}
    #pragma omp parallel for
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=(size_t)y*w+x;V p=TM[i];float nx=0;(void)nx;
      if(x>3&&y>3&&x<w-4&&y<h-4){float gx=0,gy=0;for(int j=-2;j<=2;j++){gx+=lm[i+j*w+2]-lm[i+j*w-2];gy+=lm[i+2*w+j]-lm[i-2*w+j];}float g=sqrtf(gx*gx+gy*gy);float a=sstep(.16f,.45f,g);if(a>0){V d(-gy/g,gx/g,0);V sum=p;float wn=1;for(int k=1;k<=4;k++)for(int sg=-1;sg<=1;sg+=2){float X=clampf(x+sg*k*.8f*d.x,0,w-1.01f),Y=clampf(y+sg*k*.8f*d.y,0,h-1.01f);int ax=(int)X,ay=(int)Y;X-=ax;Y-=ay;size_t q=(size_t)ay*w+ax;float kw=expf(-k*k*.11f);sum+=mix(mix(TM[q],TM[q+1],X),mix(TM[q+w],TM[q+w+1],X),Y)*kw;wn+=kw;}p=mix(p,sum/wn,a);}}
      // blacks never quite reach zero, and lean blue
      p=V(.012f,.014f,.021f)+p*V(.988f,.986f,.979f);
      // text
      for(auto&T_:tx){if(T_.a.empty())continue;float al=easeIO((t-T_.in0)/(T_.in1-T_.in0))*(1-easeIO((t-T_.out0)/(T_.out1-T_.out0)));if(al<=0)continue;float up=(1-easeIO((t-T_.in0)/(T_.in1-T_.in0)))*16;float X=(x+.5f)*1080/w-.5f,Y=(y+.5f)*1920/h-.5f-up;int ix=(int)floorf(X),iy=(int)floorf(Y);X-=ix;Y-=iy;auto g=[&](int a,int bb){return a<0||bb<0||a>=1080||bb>=1920?0.f:T_.a[(size_t)bb*1080+a]/255.f;};float m=mixf(mixf(g(ix,iy),g(ix+1,iy),X),mixf(g(ix,iy+1),g(ix+1,iy+1),X),Y)*al;p=mix(p,&T_==&tx.back()?V(.105f,.075f,.055f):V(.975f,.945f,.895f),m);}
      float L=lum(p);float gr=(hc(hc(x,y),sd)&0xffff)/65535.f+(hc(hc(x,y),sd+1)&0xffff)/65535.f-1;gr*=.0135f*(1-.75f*L)*gm+.0045f;
      for(int k=0;k<3;k++)o[i*3+k]=(uint8_t)clampf((p[k]+gr)*255+.5f,0,255);}
    if(out=="-"){fwrite(o.data(),1,o.size(),stdout);}else{char on[300];snprintf(on,300,"%s%04d.ppm",out.c_str(),f);FILE*z=fopen(on,"wb");fprintf(z,"P6 %d %d 255\n",w,h);fwrite(o.data(),1,o.size(),z);fclose(z);}
  }}
