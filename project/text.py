from PIL import Image,ImageDraw,ImageFont
D='/usr/share/fonts/opentype/inter/InterDisplay-'
def F(w,s): return ImageFont.truetype(D+w+'.otf',s)
def new(): i=Image.new('L',(2160,3840),0); return i,ImageDraw.Draw(i)
def track(d,xy,s,f,tr,fill=255):
  x,y=xy
  for a,ch in enumerate(s):
    d.text((x,y),ch,font=f,fill=fill,anchor='ls')
    x+=f.getlength(s[a:a+2])-f.getlength(s[a+1:a+2])+tr if a+1<len(s) else f.getlength(ch)
  return x
def width(s,f,tr): return f.getlength(s)+tr*(len(s)-1)
def save(i,n): i.resize((1080,1920),Image.LANCZOS).tofile if 0 else open(f'text/{n}.raw','wb').write(i.resize((1080,1920),Image.LANCZOS).tobytes())
X=2*84
f=F('Medium',228);i,d=new();track(d,(X,2*262),'The day',f,-5);track(d,(X,2*384),'is done.',f,-5);save(i,'t1')
i,d=new();track(d,(X,2*262),'You’re not.',f,-5);save(i,'t2')
f=F('Medium',186);i,d=new();track(d,(X,2*250),'Light for',f,-5);track(d,(X,2*354),'the rest of it.',f,-5);save(i,'t3')
# swap this line for the real product name when there is one
i,d=new();f=F('Medium',92);track(d,(X,2*432),'The new desk lamp',f,-.5);save(i,'t4')
i,d=new();f=F('SemiBold',124);s='Order now';w=width(s,f,-.5);W=w+4*76;H=2*156;y0=2*1694
d.rounded_rectangle([X,y0,X+W,y0+H],radius=H/2,fill=252);save(i,'t5');i,d=new();track(d,(X+2*76,y0+H/2+44),s,f,-.5);save(i,'t6')
