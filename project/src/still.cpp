#include "shots.h"
// quick stills: still out.ppm w h spp frame wscale lscale [lamp]
int main(int c,char**v){int w=atoi(v[2]),h=atoi(v[3]),spp=atoi(v[4]);float f=atof(v[5]),ws=atof(v[6]),ls=atof(v[7]);
  if(FILE*q=fopen("page.raw","rb")){g_pw=1680;g_ph=1184;g_page.resize(g_pw*g_ph);if(fread(g_page.data(),1,g_page.size(),q)==0)g_pw=0;fclose(q);}
  double t0=omp_get_wtime();Scene S;S.st=buildStatic();S.lamp=ls>0;lightFor(shotOf((int)f),S);S.pose(poseAt(f));double t1=omp_get_wtime();Img I(w,h);Tracer(S).render(camAt(f),I,spp,1);double t2=omp_get_wtime();
  fprintf(stderr,"tris %zu build %.2f render %.2f  %.2f Mpaths/s\n",S.m.idx.size()/3,t1-t0,t2-t1,w*(double)h*spp/(t2-t1)/1e6);
  FILE*o=fopen(v[1],"wb");fprintf(o,"P6 %d %d 255\n",w,h);for(int y=0;y<h;y++)for(int x=0;x<w;x++){float*p=I.at(x,y);for(int k=0;k<3;k++){float q=(p[WD+k]+p[WS+k]+p[EW+k])*ws+(p[LD+k]+p[LS+k]+p[EL+k])*ls;q*=1.15f;q=(q*(2.51f*q+.03f))/(q*(2.43f*q+.59f)+.14f);fputc((int)(255*powf(clampf(q,0,1),1/2.2f)),o);}}fclose(o);}
