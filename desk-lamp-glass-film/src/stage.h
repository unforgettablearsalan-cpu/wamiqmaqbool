#pragma once
// Staging: camera, light cards, where the spark is, how far the parts have floated.
static V lp(V a){return LAMP.p(a);}
static float craneY(float u){return mixf(.060f,.286f,ez(0,1,powf(clampf(u,0,1),1.4f)));}
static float pathS(float t){auto k=[&](float a,float b,float u,float v,float e=0){float x=clampf((t-a)/(b-a),0,1);x=mixf(x,x*x*(3-2*x),e);return mixf(u,v,x);};
  if(t<CLICK_T)return -1;if(t<2.5f){float x=(t-CLICK_T)/1.25f;return mixf(0,MK[1]+.012f,powf(x,1.25f));}
  if(t<6.25f)return MK[1]+craneY((t-2.5f)/3.75f)-.0242f+mixf(-.032f,.020f,clampf((t-2.5f)/3.75f,0,1));
  if(t<8.125f)return k(6.25f,8.05f,MK[2]-.004f,MK[3]+.012f,.2f);
  if(t<LIT)return k(8.125f,9.375f,MK[4]-.060f,MK[5]+.004f,.1f);
  float p=fmodf(t-LIT,1.25f)/1.25f;return mixf(-.1f,MK[5]+.25f,p);}
static float apart(float t){if(t<PART||t>=SNAP)return 0;float a=eo(PART,PART+1.9f,t);a=a*.94f+.06f*clampf((t-PART)/(SNAP-PART),0,1);float s=clampf((t-(SNAP-.30f))/.30f,0,1);return a*(1-s*s*s);}
static int blurSteps(int f){float t=(float)f/FPS;if(t>=SNAP-.27f&&t<SNAP)return 10;return 1;}
static Cam orbit(V tgt,float az,float el,float r,float fov){Cam c;c.t=tgt;c.p=tgt+V(sinf(az)*cosf(el),sinf(el),cosf(az)*cosf(el))*r;c.fov=fov;c.ap=0;c.foc=r;return c;}
static State stage(World&W,float t,float asp){State S;S.t=t;S.shot=shotAt(t);S.brass=t>=SNAP-1e-4f;S.set=S.brass?&W.A.brassSet:&W.A.glassSet;const ShotT&s=ST[S.shot];float u=(t-s.a)/(s.b-s.a);(void)asp;const float D=PI/180;
  S.pulse=pathS(t);S.idle=0;S.lit=0;S.bulb=W.A.filC;S.rb=.0105f;S.bgw=.16f;S.bgl=.020f;V look;
  switch(S.shot){
  case 0:{V f=lp(V(-.036f,.030f,.034f));S.cam=orbit(f+V(-.004f,-.004f,-.008f),mixf(-34,-24,u)*D,mixf(24,20,u)*D,mixf(.215f,.180f,ez(0,1,u)),28);S.cam.ap=.0020f;S.cam.foc=len(S.cam.p-f)-.002f;S.bgl=.012f;}break;
  case 1:{float y=craneY(u);V f=lp(V(J1.x,y,0));float az=mixf(146,184,u)*D,sh=-.0135f*(1-ez(.62f,1,u));V side(cosf(az),0,-sinf(az));S.cam=orbit(f+V(-.002f,.012f,0)+side*sh,az,mixf(14,-4,u)*D,mixf(.24f,.27f,u),24);S.cam.ap=.0030f;S.cam.foc=len(S.cam.p-f);}break;
  case 2:{V f=lp(J1);S.cam=orbit(f+V(0,.002f,0),mixf(186,238,u)*D,mixf(-8,16,u)*D,mixf(.170f,.140f,u),23);S.cam.ap=.0012f;S.cam.foc=len(S.cam.p-f)-.008f;}break;
  case 3:{M H=headM(.33f);V f=H.p(V(0,.066f,0));S.cam=orbit(f+V(0,-.004f,0),mixf(-46,-30,u)*D,mixf(-15,-20,u)*D,mixf(.42f,.335f,ez(0,1,u)),26);S.cam.ap=.0034f;V g=H.p(V(0,.031f,0));S.cam.foc=mixf(len(S.cam.p-g)-.01f,len(S.cam.p-W.A.filC),ez(.3f,.85f,u));}break;
  default:{float e=ez(SNAP-.4f,TITLE+2.6f,t);float x=apart(t);float w=clampf((t-10)/10,0,1);float pull=ez(PART-.9f,PART+1.6f,t);float back=1-ez(SNAP-.4f,TITLE+2.6f,t);
     V f=mix(V(-.004f,.245f,.01f),V(-.006f,.322f,.01f),e);f=f+V(-.045f*pull*back,.080f*pull*back,0);S.cam=orbit(f,mixf(-26,10,1-powf(1-w,1.5f))*D,mixf(mixf(3,7,pull),-3.2f,ez(SNAP-.4f,TITLE+2.6f,t))*D,mixf(mixf(1.50f,2.06f,pull),1.93f,ez(SNAP-.4f,20.f,t)),mixf(22.5f,22.5f,e));S.cam.ap=.0035f;S.cam.foc=len(S.cam.p-lp(V(-.04f,.36f,0)));(void)x;
     if(t>=SNAP&&t<SNAP+.20f){float q=(t-SNAP)*FPS;float a=.0018f*expf(-q*.7f);S.cam.p=S.cam.p+V(a*sinf(q*2.6f),a*cosf(q*3.1f),0);S.cam.t=S.cam.t+V(a*sinf(q*2.6f),a*cosf(q*3.1f),0);}
     S.bgw=.24f;float g=t-LIT;S.bgl=.034f+.05f*expf(-g/.35f)+(t>=SNAP?.05f*expf(-(t-SNAP)/.3f):0);S.lit=(1-expf(-(g+.02f)/.05f))*(1+.45f*expf(-g/.22f));if(t>=SNAP)S.lit=1+.55f*expf(-(t-SNAP)/.16f);else if(t>=LIT)S.lit*=1-.50f*ez(PART,PART+.8f,t)+.30f*ez(SNAP-.3f,SNAP,t);S.idle=.30f;if(S.brass){S.bulb=headM(.33f).p(V(0,BULB_Y,0));S.rb=BULB_R;}}
  }
  S.bgd=norm(S.cam.t-S.cam.p);
  // parts
  float x=apart(t);S.x=x;for(auto&p:W.A.P){V c=p->cen;M m=mul(T(p->dir*x+c),mul(rot(p->ax,p->spin*x),T(-c)));p->set(m);}
  {float tg=t<CLICK_T-.0625f?-1:t<CLICK_T?mixf(-1,-.72f,(t-CLICK_T+.0625f)/.0625f):1;Part&p=*W.A.P[W.A.toggle];M g=togM(tg);p.set(mul(T(p.dir*x),g));}
  if(!S.brass){V k=V(0);for(auto&p:W.A.P)if(p->dir.y>.12f&&len(p->dir)>len(k))k=p->dir;S.bulb=W.A.filC+W.A.P[W.A.glassSet.back()]->dir*x;}
  // light cards, placed round the subject relative to the camera
  V c=S.cam.t;float sc=S.shot==4?1.f:.42f;V F=S.cam.t-S.cam.p;F.y=0;F=norm(F);V R=norm(cross(F,V(0,1,0))),U(0,1,0);
  auto card=[&](float az,float dist,float y,float hw,float hh,V L,float soft){V dir=F*cosf(az*D)+R*sinf(az*D);Rect r;r.c=c+dir*(dist*sc)+U*(y*sc);r.n=norm(c+U*(y*.4f*sc)-r.c);r.u=norm(cross(r.n,U))*(hw*sc);r.v=norm(cross(r.u,r.n))*(hh*sc);r.L=L;r.soft=soft;S.li.push_back(r);};
  float st=S.shot==4?1.f:.85f;V cool(1.f,.985f,.965f);float tall=S.shot==4?1.f:2.4f;
  card(-40,1.5f,.12f,.13f,1.05f*tall,cool*(9*st),.35f);card(42,1.5f,.12f,.10f,1.05f*tall,cool*(8*st),.35f);   // tall strips behind: the outline
  card(-96,1.35f,.2f,.07f,.9f*tall,cool*(7*st),.4f);card(104,1.35f,.2f,.09f,.9f*tall,cool*(5*st),.4f);
  {Rect r;r.c=c+U*(1.35f*sc)+F*(.2f*sc);r.n=V(0,-1,0);r.u=R*(.55f*sc);r.v=F*(.38f*sc);r.L=cool*(S.brass?2.0f:1.3f)*st;r.soft=.8f;S.li.push_back(r);}
  card(180-34,1.7f,.35f,S.brass?.34f:.20f,.60f,cool*(S.brass?.85f:.16f),.9f);
  // sweep: a strip on an arc behind the camera
  auto sweep=[&](float a,float b,float az0,float az1,float L){float q=(t-a)/(b-a);if(q<=0||q>=1)return;card(mixf(az0,az1,q),1.45f,.1f,.055f,1.1f,cool*(L*sstep(0,.15f,q)*sstep(1,.85f,q)),.5f);};
  sweep(-.4f,1.5f,240,100,10);sweep(3.1f,5.3f,110,250,7);sweep(6.25f,8.1f,250,110,8);sweep(8.1f,9.4f,100,245,7);sweep(11.2f,13.4f,245,115,8);sweep(13.75f,15.6f,110,250,9);sweep(16.6f,19.2f,250,110,6);
  if(t>=HUSH&&t<LIT){float k=1-.86f*ez(HUSH,HUSH+.35f,t);for(auto&r:S.li)r.L=r.L*k;S.bgl*=k;}
  return S;}
static std::string photonKey(const State&S,const World&){char b[64];if(S.brass)return "s-brass";if(apart(S.t)==0)return "s-glass";snprintf(b,64,"f%.4f",S.t);return b;}
