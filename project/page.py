# half-finished pencil drawing for the open notebook (illegible notes, a chair sketch)
import random,math
from PIL import Image,ImageDraw,ImageFilter
random.seed(7);S=2;W,H=1680*S,1184*S;px=lambda mm:mm*W/210
im=Image.new('L',(W,H),255);d=ImageDraw.Draw(im)
for i in range(1,42):
  for j in range(1,30):
    x,y=px(i*5+.6),px(j*5);
    if abs(x-W/2)>px(5): d.ellipse([x-3,y-3,x+3,y+3],fill=196)
def stroke(p,w=.34,dark=70,j=.16):
  q=[]
  for a,b in zip(p,p[1:]):
    n=max(2,int(math.dist(a,b)/1.2))
    for k in range(n): t=k/n;q.append((a[0]+(b[0]-a[0])*t+random.gauss(0,j*.35),a[1]+(b[1]-a[1])*t+random.gauss(0,j*.35)))
  q.append(p[-1])
  for a,b in zip(q,q[1:]):
    c=int(dark+random.uniform(-18,28));d.line([px(a[0]),px(a[1]),px(b[0]),px(b[1])],fill=c,width=max(2,int(px(w)*random.uniform(.75,1.15))))
def line(a,b,**k):   # drawn twice, overshooting, as a hand does
  for r in range(2):
    e=.03+random.random()*.03;dx,dy=b[0]-a[0],b[1]-a[1];m=((a[0]+b[0])/2+random.gauss(0,.25),(a[1]+b[1])/2+random.gauss(0,.25))
    stroke([(a[0]-dx*e,a[1]-dy*e),m,(b[0]+dx*e,b[1]+dy*e)],**k)
def scrib(x,y,L,h=1.5):  # handwriting rhythm with no words in it
  p=[];t=0;cx=x
  while cx<x+L:
    w=random.uniform(5,13);n=int(w*5);ph=random.random()*6;p=[]
    for i in range(n):
      u=i/n*w;amp=h*(.55+.45*math.sin(u*1.7+ph));p.append((cx+u+.35*math.sin(u*4.4+ph),y-abs(math.sin(u*2.2+ph))*amp+(.9 if random.random()<.03 else 0)))
    stroke(p,w=.28,dark=88,j=.05);cx+=w+random.uniform(1.6,2.6)
# left page: notes and a small detail
y=20
for L in (46,70,62,74,38): scrib(16,y,L);y+=8.2
line((18,72),(52,72));line((52,72),(52,98));line((52,98),(18,98));line((18,98),(18,72));line((18,72),(52,98),dark=120);scrib(60,80,28);scrib(60,88,22)
for k in range(9): line((20+k*3.4,104),(24+k*3.4,110),dark=130,w=.26)
scrib(16,124,52);scrib(16,132,30)
# right page: a chair, drawn as far as the front legs
o=(122,0);P=lambda x,y:(o[0]+x,o[1]+y)
line(P(8,30),P(38,24));line(P(8,30),P(11,72));line(P(38,24),P(41,64));line(P(9,40),P(39,34));line(P(10,51),P(40,44),dark=95)
line(P(11,72),P(41,64));line(P(11,72),P(25,86));line(P(41,64),P(57,76));line(P(25,86),P(57,76));line(P(25,89),P(57,79),dark=100)
line(P(25,86),P(26,122));line(P(57,76),P(58,110));line(P(12,74),P(13,104),dark=125)
line(P(41,68),P(42,82),dark=160,w=.24)
for k in range(12): line(P(14+k*2.7,72-k*.7),P(21+k*2.7,79-k*.7),dark=150,w=.22)
im=im.filter(ImageFilter.GaussianBlur(1.6)).resize((1680,1184),Image.LANCZOS)
open('page.raw','wb').write(im.tobytes());im.save('tmp/page.png')
