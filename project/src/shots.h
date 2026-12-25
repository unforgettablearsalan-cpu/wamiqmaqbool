#pragma once
#include "trace.h"
struct Shot{int a,b;const char*name;};
const Shot SH[5]={{0,108,"dusk to lit"},{108,186,"switch"},{186,264,"joint"},{264,402,"drawing"},{402,600,"end"}};
const int CLICK=66;
inline int shotOf(int f){for(int i=0;i<5;i++)if(f<SH[i].b)return i;return 4;}
inline float easeIO(float x){x=clampf(x,0,1);return x*x*x*(x*(x*6-15)+10);}
inline V vm(V a,V b,float t){return mix(a,b,t);}
inline Pose poseAt(float f){Pose p;p.toggle=f<CLICK?-1:1;return p;}
inline void lightFor(int s,Scene&S){S.kt=V(1.15f,1.0f,.80f);S.kd=.22f;if(s==0){S.kt=V(1,1,1);S.kd=.55f;}}
inline Cam camAt(float f){int s=shotOf((int)f);float u=(f-SH[s].a)/(SH[s].b-SH[s].a);Cam c;c.roll=0;
  switch(s){
  case 0:c.p=vm(V(.16f,.235f,1.44f),V(.125f,.235f,1.35f),u);c.t=vm(V(-.012f,.290f,0),V(-.014f,.293f,0),u);c.fov=31;c.ap=.0085f;c.foc=len(c.p-V(-.02f,.36f,.02f));break;
  case 1:c.p=vm(V(-.050f,.112f,.275f),V(-.018f,.100f,.262f),u);c.t=vm(V(.030f,.030f,.004f),V(.034f,.031f,.004f),u);c.fov=28;c.ap=.0042f;c.foc=len(c.p-V(.044f,.034f,.018f));break;
  case 2:c.p=vm(V(.150f,.372f,.215f),V(.205f,.350f,.190f),u);c.t=vm(V(.074f,.317f,-.040f),V(.082f,.315f,-.040f),u);c.fov=27;c.ap=.0036f;c.foc=len(c.p-V(.092f,.317f,-.027f));break;
  case 3:{float e=mixf(u,easeIO(u),.6f);c.p=vm(V(-.46f,.200f,.78f),V(-.35f,.400f,.80f),e);c.t=vm(V(-.045f,.268f,.02f),V(-.062f,.196f,.05f),e);c.fov=39;c.ap=.0060f;c.foc=mixf(len(c.p-V(-.07f,.36f,.06f)),len(c.p-V(-.10f,.12f,.10f)),e);}break;
  default:{float e=1-powf(1-clampf(u/.66f,0,1),2.4f);c.p=vm(V(-.02f,.190f,1.44f),V(-.05f,.190f,1.34f),e);c.t=vm(V(-.040f,.268f,0),V(-.044f,.270f,0),e);c.fov=34;c.ap=.0085f;c.foc=len(c.p-V(-.02f,.36f,.02f));}
  }return c;}
