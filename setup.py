from pathlib import Path as P
from PIL import Image, ImageFont, ImageDraw
import os,subprocess as sp
D=P(os.environ['TMPDIR'])/'fswork';D.mkdir(exist_ok=True);os.environ['TMPDIR']=str(D)
Image.open('media/river.png').convert('RGB').save(D/'01.png')
sp.run(['python','eyes.py'],check=True);sp.run(['clang++','-O3','-std=c++17','prep.cpp','-o',str(D/'prep')],check=True);sp.run([str(D/'prep')],check=True)
A=P('art')
for name,w,h in [('plate',1664,936),('map',1664,936)]:
 pic=Image.frombytes('RGB',(w,h),(D/(name+'.raw')).read_bytes());pic.save(A/(name+'.webp'),lossless=name=='map',quality=96,method=5)
eyes=Image.frombytes('RGB',(118,4100),(D/'hana.eyes').read_bytes());our=Image.new('RGB',(118*7,300));
for i in range(21):our.paste(eyes.crop((0,i*200,118,i*200+100)),(i%7*118,i//7*100))
our.save('art/eyes.webp',quality=96)
img=Image.new('L',(480,120));draw=ImageDraw.Draw(img);font=ImageFont.truetype(os.environ.get('SHIO_FONT','/system/fonts/NotoSansCJK-Regular.ttc'),95,index=int(os.environ.get('SHIO_FACE','2')))
for i,ch in enumerate('欢迎回来'):
 x,y,w,h=draw.textbbox((0,0),ch,font=font);draw.text((60+i*120-(x+w)/2,60-(y+h)/2),ch,font=font,fill=255,stroke_width=1)
img.save('art/word.png');
