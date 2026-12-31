from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import re,math,json
ROOT=Path(__file__).resolve().parent
data=(ROOT/'src/sim_data.h').read_text()
def rows(a,b):
 t=data.split(a)[1].split(b)[0]
 return [[float(x) for x in re.findall(r'-?\d+(?:\.\d+)?',line)] for line in t.splitlines() if line.startswith('{{')]
rails=rows('Rail rails[]','Pad pads[]');pads=rows('Pad pads[]','Circle circles[]');circles=rows('Circle circles[]','Gate gate')
provision=json.loads((ROOT/"assets/skyline-render-provision.json").read_text())
W,H=provision["canvas"];S=provision["scale"];X,Y=provision["origin"]
def xy(x,s):return X+x*S,Y-s*S
def font(n):return ImageFont.truetype('DejaVuSans-Bold.ttf',n)
def circle(d,x,s,r,fill,outline=None,w=1):
 x,y=xy(x,s);rr=r*S;d.ellipse((x-rr,y-rr,x+rr,y+rr),fill=fill,outline=outline,width=w)
def base():
 im=Image.new('RGB',(W,H),'#18213a');d=ImageDraw.Draw(im)
 d.rounded_rectangle(tuple(provision["board_frame"]),radius=13,fill='#161a25',outline='#dba85d',width=5)
 art=Image.open(ROOT/'assets/playfield.png').convert('RGB').resize((int(provision["art_width"]*S),int(provision["art_length"]*S)),Image.Resampling.LANCZOS)
 im.paste(art,(int(X-provision["art_halfwidth"]*S),int(Y-provision["art_length"]*S)));d=ImageDraw.Draw(im)
 for x,y,u,v,r,side in rails:
  a,b=xy(x,y),xy(u,v);d.line((a,b),fill='#29343d',width=max(5,int(2*r*S)));d.line((a,b),fill='#d4ad6d' if side else '#a7c1cc',width=3)
 for j,(x,s,r,points) in enumerate(circles):circle(d,x,s,r,'#37566d' if j<3 else '#a66f43','#e8cc89',3);circle(d,x,s,r*.55,'#7de2c6' if j<3 else '#ffc77c','#ddf1e5',1)
 return im
BACKGROUND=base()
def frame(st):
 im=BACKGROUND.copy();d=ImageDraw.Draw(im)
 d.rectangle((0,0,W,42),fill='#16232f');d.text((14,7),'SKYLINE CIRCUIT • WHITE HOUSE',font=font(20),fill='#f4d8a3');d.text((665,15),st.get('best','BEST --'),font=font(13),fill='#8ae8d0',anchor='ra')
 for (x,s,L,r,_,__),a in zip(pads,st['angles']):
  p=xy(x,s);q=xy(x+math.cos(a)*L,s+math.sin(a)*L);d.line((p,q),fill='#533b29',width=int(2*r*S+4));d.line((p,q),fill='#e3bd83',width=max(10,int(2*r*S)));circle(d,x,s,r*.65,'#c6dcce')
 if st['id']:circle(d,st['x'],st['s'],provision['ball_radius'],'#f4f5ee','#202421',2);circle(d,st['x']-provision['ball_highlight_offset'],st['s']+provision['ball_highlight_offset'],provision['ball_highlight_offset'],'white')
 d.rectangle((0,1120,W,H),fill='#16232f');d.text((16,1127),f"SCORE {st['score']:,}   BALLS {st['remaining']}   CROWN {st['crown'].bit_count()}/3",font=font(22),fill='#f4d8a3')
 status={0:'ENTER START',1:'HOLD SPACE TO CHARGE',2:'LEFT / RIGHT SHIFT — FOUR FLIPPERS',3:'SAME BALL — HOLD SPACE TO RELAUNCH',4:'GAME OVER — R RESTART',5:'PHYSICAL FAULT — R RESTART'}.get(st['phase'],'')
 d.text((16,1160),status+'   H SCORES',font=font(16),fill='#8ae8d0')
 if st['phase'] in (1,3):
  d.rounded_rectangle((486,1185,660,1194),radius=4,outline='#b79b60',width=1);d.rectangle((487,1186,487+int(172*st.get('charge',0)),1193),fill='#e8c780')
 if st.get('entry'):
  d.rounded_rectangle((78,330,W-78,790),radius=12,fill='#14252e',outline='#e8c780',width=3);d.multiline_text((W//2,350),st['panel'],font=font(17),fill='#f8e0a0',anchor='ma',align='center',spacing=7)
 return im
