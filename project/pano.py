# a detailed dusk city, then blurred with the real lens blur of each shot
import numpy as np
r=np.random.default_rng(12);S=.0008;A0,A1,E0,E1=-1.05,.85,-.62,1.15
W=int((A1-A0)/S);H=int((E1-E0)/S);az=A0+(np.arange(W)+.5)*S;el=E1-(np.arange(H)+.5)*S
def noise(h,w,ch,cw,seed):
  g=np.random.default_rng(seed).random((int(h/ch)+3,int(w/cw)+3));y=np.arange(h)/ch;x=np.arange(w)/cw;i=y.astype(int);j=x.astype(int);fy=(y-i);fx=(x-j);fy=(fy*fy*(3-2*fy))[:,None];fx=(fx*fx*(3-2*fx))[None]
  return (g[i][:,j]*(1-fx)+g[i][:,j+1]*fx)*(1-fy)+(g[i+1][:,j]*(1-fx)+g[i+1][:,j+1]*fx)*fy
def sm(a,b,x): t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
e=el[:,None];hor=np.array([.56,.33,.235]);mid=np.array([.185,.225,.375]);top=np.array([.040,.085,.215])
k1=sm(0,.17,e)[...,None];k2=sm(.08,.85,e)[...,None];img=np.broadcast_to((hor*(1-k1)+mid*k1)*(1-k2)+top*k2,(H,W,3)).astype(np.float32).copy()
cl=sum(noise(H,W,34/2**o,620/2**o,40+o)/2**o for o in range(5))/1.9;c=sm(.52,.80,cl)*sm(.015,.10,e)*(1-sm(.30,.65,e))
warm=np.array([.60,.30,.245]);cool=np.array([.13,.15,.24]);m=(1-sm(.05,.22,e))[...,None];img=img*(1-.55*c[...,None])+(warm*m+cool*(1-m))*.55*c[...,None]
# rows of buildings, hazier with distance, with lit windows floor by floor
layers=[(.030,.060,.010,.030,(.128,.124,.182),.10,.35),(.004,.062,.016,.045,(.076,.080,.128),.15,.7),(-.030,.050,.028,.070,(.050,.058,.096),.16,1.15),(-.105,.045,.045,.11,(.024,.031,.056),.13,1.5)]
pal=np.array([[1,.60,.27],[1,.70,.40],[1,.80,.56],[.80,.88,1],[1,.52,.20]])
for li,(base,amp,w0,w1,col,plit,gain) in enumerate(layers):
  x=A0-.02
  while x<A1:
    w=r.uniform(w0,w1);t=base+amp*r.random()**1.7;i0,i1=max(0,int((x-A0)/S)),min(W,int((x+w-A0)/S));j0=int((E1-t)/S)
    if i1>i0:
      shade=.86+.28*r.random();fade=np.linspace(1.18,.8,max(1,H-j0))[:,None,None][:H-j0];img[j0:,i0:i1]=np.array(col)*shade*fade
      if r.random()<.4:   # stepped top, plant room or mast
        a=int(i0+(i1-i0)*r.uniform(.15,.4));b=int(a+(i1-i0)*r.uniform(.2,.45));q=int(r.uniform(.004,.012)/S);img[max(0,j0-q):j0,a:b]=np.array(col)*shade*1.1
      fl=[.0052,.0066,.0085,.0115][li];cw=fl*r.uniform(.7,1.15);wh=max(1,int(fl*.42/S));ww=max(1,int(cw*.50/S));busy=plit*r.uniform(.3,1.9);tone=pal[r.integers(0,4)]
      y=j0+int(fl*.8/S)
      while y<min(H-wh,j0+int(.34/S)):
        fb=busy*(2.6 if r.random()<.12 else 1)
        X=i0+int(cw*.4/S)
        while X+ww<i1-1:
          if r.random()<fb: img[y:y+wh,X:X+ww]=(tone*.7+pal[r.integers(0,5)]*.3)*gain*r.uniform(.25,1.0)**1.6*2.2
          X+=max(ww+1,int(cw/S))
        y+=max(wh+1,int(fl/S))
    x+=w+(r.uniform(0,.008) if r.random()<.25 else 0)
# streets: chains of lamps running away from us, some traffic
for _ in range(9):
  a,b=r.uniform(A0,A1),r.uniform(-.20,-.055);da=r.uniform(-.16,.16);n=r.integers(5,9);red=r.random()<.2
  for q in range(n):
    u=(q/n)**.6;aa=a+da*u;ee=b+(-.012-b)*u*.8;s=max(1,int(2.6*(1-u*.7)));x=int((aa-A0)/S);y=int((E1-ee)/S)
    if 3<x<W-4: img[y:y+s,x:x+s]=(np.array([1,.16,.08]) if red else np.array([1,.58,.24]))*r.uniform(4,9)
haze=np.exp(-((e+.015)/.055)**2)[...,None]*np.array([.085,.055,.045]);img=img+haze
def kern(R):
  n=int(np.ceil(R))+2;y,x=np.mgrid[-n:n+1,-n:n+1]*1.;th=np.arctan2(y,x);sg=2*np.pi/9;q=np.mod(th+4*np.pi,sg)-sg/2;rr=np.hypot(x,y)/(R*(.4+.6*np.cos(sg/2)/np.cos(q)));k=np.clip((1.06-rr)/.16,0,1)*(.80+.20*rr**2);return k/k.sum()
import sys
shots=[(.0085,1.42),(.0042,.2875),(.0036,.225),(.0060,.80),(.0085,1.41)]
for i,(ap,foc) in enumerate(shots):
  R=ap/foc/S;k=kern(R);n=k.shape[0];P=n;pad=np.pad(img,((P,P),(P,P),(0,0)),mode='edge');sh=pad.shape[:2];K=np.fft.rfft2(k,sh)
  o=np.stack([np.fft.irfft2(np.fft.rfft2(pad[...,c])*K,sh) for c in range(3)],-1);h=n//2;o=o[P+h:P+h+H,P+h:P+h+W]
  o.astype('<f4').tofile(f'text/bg{i}.f32')
open('text/bg.txt','w').write(f'{W} {H} {A0} {E1} {S}')
from PIL import Image
z=np.fromfile('text/bg4.f32','<f4').reshape(H,W,3);v=np.clip(z*1.5,0,None);v=(v*(2.51*v+.03))/(v*(2.43*v+.59)+.14);Image.fromarray((np.clip(v,0,1)**(1/2.2)*255).astype('u1')[900:1600,700:1700]).save('tmp/pano.png')
