import numpy as np,wave
sr=48000;N=sr*20;t=np.arange(N)/sr;r=np.random.default_rng(4);out=np.zeros((N,2))
def noise(n,lo,hi,s=None):
  X=np.fft.rfft(r.standard_normal(n));f=np.fft.rfftfreq(n,1/sr);X*=1/np.sqrt(np.maximum(f,20));X*=1/(1+(lo/np.maximum(f,1))**4)/(1+(f/hi)**4);y=np.fft.irfft(X,n);return y/np.abs(y).max()
dry=np.zeros((N,2))
def put(b,at,sig,g=1,pan=0):
  i=int(at*sr);m=min(len(sig),N-i)
  if m>0: b[i:i+m,0]+=sig[:m]*g*np.cos((pan+1)*np.pi/4);b[i:i+m,1]+=sig[:m]*g*np.sin((pan+1)*np.pi/4)
# felt-piano-like notes: soft attack, partials that die at different speeds
def note(hz,d=5,v=1):
  n=int(d*sr);x=np.arange(n)/sr;y=np.zeros(n)
  for k in range(1,9):
    fk=hz*k*np.sqrt(1+.0004*k*k)
    if fk>7000:break
    for det in(-.6,.5): y+=np.sin(2*np.pi*fk*2**(det/1200)*x+r.random()*6)*np.exp(-x*(.55+.42*k))*(v**(k*.25))/(k**1.75)
  y*=1-np.exp(-x/.006);h=noise(n,90,900)*np.exp(-x/.018);return (y*.5+h*.05)*np.minimum(1,(d-x)/.3)
hz=lambda m:440*2**((m-69)/12)
for at,m,v,p in[(.05,57,.5,-.2),(.06,45,.45,0),(1.45,64,.42,.2)]: put(dry,at,note(hz(m),5,v),v*.55,p)
C=66/30
for d,m,v,p in[(.08,48,.6,0),(.10,55,.45,-.2),(.30,64,.5,.2),(.62,67,.45,-.3),(1.42,72,.5,.25),(1.44,45,.45,0),(2.3,71,.4,-.2),(4.0,53,.5,0),(4.02,69,.46,.2),(4.7,72,.4,-.25),(6.6,43,.5,0),(6.62,67,.46,-.2),(7.3,71,.4,.2),(8.4,74,.42,.1),(9.6,62,.34,-.1),(11.2,48,.6,0),(11.22,60,.5,-.15),(11.24,67,.48,.15),(12.4,76,.5,.1),(12.42,72,.45,-.2),(14.6,79,.36,.2),(14.62,48,.5,0),(16.2,76,.3,-.1)]: put(dry,C+d,note(hz(m),6,v),v*.6,p)
def bell(m,d,v):   # small, clear, up where a phone speaker can play it
  n=int(d*sr);x=np.arange(n)/sr;f=hz(m);y=sum(a*np.sin(2*np.pi*f*k*x+r.random()*6)*np.exp(-x*q) for k,a,q in[(1,1,1.3),(2.0,.42,2.2),(3.01,.26,3.4),(4.17,.12,5)]);return y*(1-np.exp(-x/.0015))*np.minimum(1,(d-x)/.2)*v
for d,m,v,p in[(.02,91,.55,.2),(.30,88,.4,-.3),(.62,84,.45,.3),(1.42,96,.32,-.2),(2.3,95,.3,.3),(4.0,93,.36,-.3),(4.7,96,.3,.3),(6.6,91,.36,.2),(7.3,95,.3,-.2),(8.4,98,.3,.3),(11.22,91,.42,-.2),(11.6,96,.34,.25),(12.4,100,.55,.1),(12.52,96,.42,-.15),(14.6,103,.22,.2),(16.2,100,.2,-.2)]: put(dry,C+d,bell(m,3.2,v),.34,p)
# warm pad that swells with the light
def pad(ms,a,b,g,att,rel):
  n=int((b-a)*sr);x=np.arange(n)/sr;L=np.zeros(n);R=np.zeros(n)
  for m in ms:
    for q in range(3):
      ph=r.random()*6;f=hz(m)*2**((q-1)*5/1200)
      s=sum(np.sin(2*np.pi*f*k*x+ph*k+.3*np.sin(2*np.pi*(.11+.05*q)*x))/k**2.3 for k in range(1,7));L+=s*(.5+.25*(q-1));R+=s*(.5-.25*(q-1))
  e=np.minimum(1,x/att)**1.5*np.minimum(1,(b-a-x)/rel);return np.stack([L*e,R*e],1)*g/len(ms)
for a,b,ms in[(C,C+4.6,[48,55,60,64,67,72]),(C+3.8,C+7.1,[41,53,57,60,64,69]),(C+6.3,C+11.7,[43,55,59,62,67,71]),(C+10.8,20,[48,55,60,64,67,76])]:
  y=pad(ms,a,b,.15,.7,1.2 if b<20 else .8);i=int(a*sr);m=min(len(y),N-i);dry[i:i+m]+=y[:m]
n=int(2.6*sr);x=np.arange(n)/sr;ir=np.stack([noise(n,150,3800)*np.exp(-x/.55) for _ in range(2)],1);ir[:int(.012*sr)]=0
def conv(a,b): m=len(a)+len(b);return np.fft.irfft(np.fft.rfft(a,m)*np.fft.rfft(b,m),m)[:len(a)]
wet=np.stack([conv(dry[:,k],ir[:,k]) for k in(0,1)],1);wet/=np.abs(wet).max();mus=dry/np.abs(dry).max()*.62+wet*.34
# the switch: spring takes up, contact snaps, base answers
def click():
  n=int(.35*sr);x=np.arange(n)/sr;y=np.zeros(n)
  def hit(at,g,fs,dec,nz):
    i=int(at*sr);m=n-i;z=np.arange(m)/sr;s=sum(np.sin(2*np.pi*f*z)*np.exp(-z/(dec*(700/f)**.5))*a for f,a in fs);s=s+nz*noise(m,1500,9000)*np.exp(-z/.0016);y[i:]+=g*s
  hit(.000,.16,[(3100,.5),(5200,.3)],.004,.8);hit(.062,1,[(2350,.45),(3870,.32),(6100,.2),(910,.35),(205,.75)],.016,1.0);hit(.071,.35,[(2900,.4),(4700,.3)],.008,.6);return y/np.abs(y).max()
fx=np.zeros((N,2));k=click();put(fx,C-.062,k,.66,-.1)
w=np.stack([conv(fx[:,q],ir[:,q]*(x<.5)) for q in(0,1)],1);fx+=w/np.abs(w).max()*.05
air=np.stack([noise(N,1200,6500),noise(N,1200,6500)],1)*(np.clip((t-C)/.8,0,1)*.0035)[:,None]
room=np.stack([noise(N,60,420),noise(N,60,420)],1)*.040+np.stack([noise(N,30,120)]*2,1)*.030+air
out=mus*.52+fx+room;env=np.minimum(1,t/.03)*np.clip((20-t)/.55,0,1)**.7;out*=env[:,None];out=np.tanh(out*1.25)/1.25;out*=.84/np.abs(out).max()
w=wave.open('tmp/sound.wav','wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(sr);w.writeframes((out*32767).astype('<i2').tobytes());w.close()
