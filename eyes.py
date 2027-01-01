from PIL import Image,ImageFilter,ImageDraw
import os,math,random
D=os.environ['TMPDIR']+'/'
im=Image.open(D+'01.png').convert('RGB');assert im.size==(1664,936)
open(D+'hana.rgb','wb').write(im.tobytes())
# Small local eyelid paint pass. Leave the illustration outside the eye unchanged.
x0,y0=1050,298;W,H=118,100;S=4
src=im.crop((x0,y0,x0+W,y0+H)); skin=src.copy();rd=random.Random(23)
def ease(t): t=min(1,max(0,t));return t*t*(3-2*t)
def mix(a,b,u):return tuple(round(x*(1-u)+y*u) for x,y in zip(a,b))
for j in range(H):
 for i in range(W):
  x,y=i+x0,j+y0
  warm=1087+0.085*(y-335)+1.7*math.sin((y-337)*.085)
  sh=(1-ease((y-311)/37))*ease((x-1059)/16)*(1-ease((x-1075)/10))
  tone=mix((204,152,119),(161,111,97),sh);tone=mix(tone,(136,106+(y-330)*.05,112),ease((x-warm+2)/4));grain=rd.gauss(0,1.4)+.9*math.sin(y*.55+x*.23)
  skin.putpixel((i,j),tuple(round(k+grain) for k in tone))
def mask(pts,r=0):
 a=Image.new('L',(W*S,H*S)); ImageDraw.Draw(a).polygon([((x-x0)*S,(y-y0)*S) for x,y in pts],255)
 if r:a=a.filter(ImageFilter.GaussianBlur(radius=r*S))
 return a.resize((W,H),Image.Resampling.LANCZOS)
base=mask([(1054,331),(1065,316),(1074,303),(1089,303),(1098,304),(1113,309),(1132,315),(1156,324),(1162,337),(1140,359),(1116,379),(1096,389),(1074,390),(1060,367)],1.65)
clear=Image.composite(skin,src,base)
# Corresponding control points for curved upper lid, with two tapered lashes.
def spline(a,b,t):
 pts=[(x*(1-t)+u*t,y*(1-t)+v*t) for (x,y),(u,v) in zip(a,b)]
 q=[]
 for j in range(0,len(pts)-1,3):
  for n in range(20):
   w=n/20;coef=[(1-w)**3,3*w*(1-w)**2,3*w*w*(1-w),w**3];q.append(tuple(sum(c*p[k] for c,p in zip(coef,pts[j:j+4])) for k in (0,1)))
 return q+[pts[-1]]
up=[(1060,333),(1073,334),(1069,313),(1098,316.7),(1125,319),(1138,332),(1157,332),(1147,335),(1141,336),(1136,345),(1132,331),(1094,323),(1081,331),(1074,334),(1065,336),(1060,333)]
dn=[(1061,372),(1071,375),(1078,375),(1093,372),(1118,369),(1137,352),(1157,347),(1146,352),(1147,355),(1138,359),(1123,372),(1099,381),(1083,380),(1073,380),(1066,377),(1061,372)]
fold1=[(1074,314),(1077,299),(1113,309),(1133,319),(1106,310),(1080,302),(1074,314)]
fold2=[(1074,334),(1081,330),(1113,334),(1130,340),(1113,335),(1081,332),(1074,334)]
result=Image.new('RGB',(W*5,H*2));out=open(D+'hana.eyes','wb')
for step in range(41):
 t=step/40
 lash=spline(up,dn,t); top=lash[:41]
 # Occlusion: lower lid rises a little, the iris is covered rather than scaled.
 cutoff=[(x,y+(4 if x>1078 else 3)) for x,y in top]; bottom=spline([(1143,348),(1131,367),(1100,387),(1072,387)],[(1143,349),(1121,367),(1100,377),(1072,376)],t)
 iris=mask(cutoff+bottom+[(1075,360),(1076,340)] if step==0 else cutoff+bottom+[(1075,358+19*t),(1076,333+44*t)],.36)
 # Keep lower lid's original fine ink where the source aperture is visible.
 patch=Image.composite(src,clear,iris)
 def paint(pts,col,a,r=.35):
  m=mask(pts,r).point(lambda x:x*a);patch.paste(col,(0,0,W,H),m)
 paint(spline(fold1,fold2,t),(70,38,43),.72*(1-t*.54),.66)
 paint(lash,(35,31,41),.99,.56)
 for j in (0,1):
  u=[(1130,328),(1136,327),(1142,325),(1147,323),(1142,329),(1137,330),(1134,331)] if j==0 else [(1070,325),(1075,325),(1076,322),(1082,321),(1073,322),(1070,323),(1066,327)]
  v=[(1122,365),(1131,360),(1141,351),(1143,344),(1143,353),(1139,357),(1133,362)] if j==0 else [(1068,376),(1070,378),(1074,379),(1078,379),(1074,377),(1069,373),(1067,370)]
  paint(spline(u,v,t),(33,28,38),.91,.43)
 patch=Image.blend(src,patch,ease(t/.085));out.write(patch.tobytes());
 if step%5==0:result.paste(patch,(step//5%5*W,step//25*H))
result.resize((W*15,H*6)).save(D+'hanatest.png')
# Rebuild a neutral plate of the sky underneath luminous trails. Already supplied colors only.
sky=im.crop((0,0,800,630));low=sky.resize((400,315),Image.Resampling.BILINEAR).filter(ImageFilter.MinFilter(5)).filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(3.5)).resize(sky.size,Image.Resampling.BICUBIC)
open(D+'hana.sky','wb').write(low.tobytes())
