# On-screen words. "The new desk lamp" is where the real product name goes.
import os
from PIL import Image,ImageDraw,ImageFont
D='/usr/share/fonts/opentype/inter/'
def F(n,s): return ImageFont.truetype(D+n+'.otf',s)
def line(name,rows):
  i=Image.new('L',(2160,3840),0);d=ImageDraw.Draw(i)
  for s,f,tr,y in rows:
    W=sum(f.getlength(ch) for ch in s)+tr*(len(s)-1);x=1080-W/2;assert W<2160-2*110,(s,W/2)
    for ch in s: d.text((x,y*2),ch,font=f,fill=255,anchor='ls');x+=f.getlength(ch)+tr
  open(f'text/{name}.raw','wb').write(i.resize((1080,1920),Image.LANCZOS).tobytes())
os.makedirs('text',exist_ok=True)
big=F('InterDisplay-ExtraLight',208)
def left(name,rows):
  i=Image.new('L',(2160,3840),0);d=ImageDraw.Draw(i)
  for s,f,tr,y in rows:
    x=2*88
    for ch in s: d.text((x,y*2),ch,font=f,fill=255,anchor='ls');x+=f.getlength(ch)+tr
  open(f'text/{name}.raw','wb').write(i.resize((1080,1920),Image.LANCZOS).tobytes())
left('follow',[('Follow',F('InterDisplay-ExtraLight',188),10,360),('the light',F('InterDisplay-ExtraLight',188),10,472)])
line('line1',[('Light for',big,14,318)]);line('line2',[('the rest of it.',big,14,440)])
line('name',[('The new desk lamp',F('Inter-Regular',62),7,528)])
