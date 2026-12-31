from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import importlib.util,math
ROOT=Path(__file__).resolve().parents[2]/".private-sink-ball-v009"
spec=importlib.util.spec_from_file_location("layout",ROOT/'assets/layout.py');layout=importlib.util.module_from_spec(spec);spec.loader.exec_module(layout)
W,H=620,1020;S=730;X=310;Y=910
def xy(x,s):return X+x*S,Y-s*S
def font(n):
 for name in ('DejaVuSans-Bold.ttf','segoeuib.ttf','arialbd.ttf'):
  try:return ImageFont.truetype(name,n)
  except OSError:pass
 try:return ImageFont.load_default(size=n)
 except TypeError:return ImageFont.load_default()

def circle(d,p,r,fill,outline=None,w=1):x,y=xy(*p);rr=r*S;d.ellipse((x-rr,y-rr,x+rr,y+rr),fill=fill,outline=outline,width=w)
def base():
 im=Image.new('RGB',(W,H),'#261a13');d=ImageDraw.Draw(im);d.rounded_rectangle((48,24,572,944),radius=14,outline='#c8a46b',width=5,fill='#4c3020')
 art=Image.open(ROOT/'assets/playfield.png').convert('RGB').resize((int(.6*S),int(1.2*S)),Image.Resampling.LANCZOS);im.paste(art,(int(X-.3*S),int(Y-1.2*S)));d=ImageDraw.Draw(im)
 for rail in layout.rails.values():
  points=[xy(*p) for p in rail['pts']];d.line(points,fill='#4d3a23',width=max(5,int(2*rail['half']*S)),joint='curve');d.line(points,fill='#d5bd86',width=3,joint='curve')
 for x in (-.196,.196):
  circle(d,(x,.242),.014,'#712823','#492520',2);circle(d,(x,.242),.0115,'#d7b56c','#e7d3a2',2);circle(d,(x,.242),.004,'#77766d')
 for p in layout.slings.values():d.polygon([xy(*x) for x in p],fill='#72412e',outline='#edd89a',width=3)
 for j,p in enumerate(layout.pops):circle(d,p,.045,['#385d83','#c09a52','#984132'][j],'#e7d3a2',3);circle(d,p,.016,'#e3d8a9','#8b7956',2)
 for j,p in enumerate(layout.banks):circle(d,p,.014,'#904a38','#fff0b4',2)
 for p in layout.pockets:circle(d,p['center'],p['rim_radius'],'#b9a075','#5b3920',2);circle(d,p['center'],p['hole_radius'],'#101a18')
 for p in layout.lanes:circle(d,p,.013,'#ac9761','#f8e4a9',2)
 circle(d,layout.spinner,.015,'#c7ad7c','#6e563a')
 return im
BACKGROUND=base()
def frame(s):
 im=BACKGROUND.copy();d=ImageDraw.Draw(im)
 d.rectangle((0,0,W,40),fill='#14251e');d.text((16,9),'SINK-A-BALL • WHITE HOUSE BILLIARD CLUB',font=font(18),fill='#e7c686')
 for i,(p,a) in enumerate(zip(layout.flippers,[s['left'],s['right']])):
  x,y=xy(*p);q=xy(p[0]+math.cos(a)*.096,p[1]+math.sin(a)*.096/math.hypot(1,.13/1.2));d.line((x,y,*q),fill='#3c1f16',width=23);d.line((x,y,*q),fill='#e7cf9a',width=18);d.ellipse((x-9,y-9,x+9,y+9),fill='#f1cf82')
 for i,p in enumerate(layout.banks):
  if s['rack']&(1<<i):circle(d,p,.018,'#fff2a8','#fff9df',2)
 if s['activeBody']:
  x,y=xy(s['x'],s['s']);r=.0135*S;d.ellipse((x-r,y-r,x+r,y+r),fill='#e1e1d9',outline='#202421',width=2);d.ellipse((x-r/2,y-r/2,x-r/5,y-r/5),fill='#fff')
 d.rectangle((0,944,W,H),fill='#14251e');d.text((20,952),f"SCORE {s['score']:,}    BALLS {s['remaining']}    RACK {s['rack'].bit_count()}/5",font=font(20),fill='#efdb99')
 status={0:'ENTER START',1:'HOLD SPACE TO CHARGE',2:'LEFT / RIGHT SHIFT FLIPPERS',3:'POCKET CAPTURE',4:'EJECTING',5:'SAME BALL — HOLD SPACE',6:'FAULT — R RESTART',7:'GAME OVER — R RESTART'}.get(s['phase'],'')
 d.text((20,983),status+'   H SCORES   ESC LEAVE',font=font(15),fill='#c3d0b3')
 if s.get('entry'):
  d.rounded_rectangle((45,300,W-45,710),radius=12,fill='#172925',outline='#e8c780',width=3);d.multiline_text((W//2,322),s['panel'],font=font(17),fill='#f8e0a0',anchor='ma',align='center',spacing=7)
 return im
