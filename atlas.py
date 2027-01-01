from PIL import Image, ImageFont, ImageDraw
from pathlib import Path
import sys,os
D=Path(sys.argv[1]);text=sys.argv[2]
for i,name in enumerate(['plate.webp','map.webp','eyes.webp','word.png']):
 img=Image.open('art/'+name).convert('RGBA')
 if i==3 and text!='欢迎回来':
  draw=ImageDraw.Draw(img);draw.rectangle((0,0,480,120),fill='black');font=ImageFont.truetype(os.environ.get('SHIO_FONT','/system/fonts/NotoSansCJK-Regular.ttc'),94,index=int(os.environ.get('SHIO_FACE','2')))
  for j,ch in enumerate(text):
   x,y,u,v=draw.textbbox((0,0),ch,font=font);draw.text((60+j*120-(x+u)/2,60-(y+v)/2),ch,font=font,fill='white',stroke_width=1)
 (D/(str(i)+'.bin')).write_bytes(img.tobytes())
