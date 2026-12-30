from PIL import Image,ImageDraw,ImageFont
import random,math,os,subprocess
from pathlib import Path
P=Path(__file__).resolve().parent; W,H=960,540; FPS=24; N=108
G='#d2b276'; C='#f0e6d5'; B='#171310'; PANEL='#231e19'; LINE='#80623e'; RED='#a13c36'; MUTED='#ac9b85'
fonts={}
def font(s,serif=False,bold=True):
 k=(s,serif,bold)
 if k not in fonts: fonts[k]=ImageFont.truetype('/usr/share/fonts/truetype/artifacts/playfair-display/PlayfairDisplay_700Bold.ttf' if serif else '/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if bold else '')+'.ttf',s)
 return fonts[k]
def txt(d,xy,s,sz,col=C,serif=False,bold=True,anchor='mm'):d.text(xy,s,font=font(sz,serif,bold),fill=col,anchor=anchor)
def chip(d,x,y,r,rot=0):
 d.ellipse((x-r,y-r*.62,x+r,y+r*.62),fill='#654326',outline='#f0cd84',width=max(1,int(r*.14)));d.ellipse((x-r*.72,y-r*.43,x+r*.72,y+r*.43),outline='#d4ac5f',width=max(1,int(r*.07)))
 for k in range(6):
  a=k*math.pi/3+rot; xx=x+math.cos(a)*r*.87; yy=y+math.sin(a)*r*.55;d.line((xx,yy, x+math.cos(a)*r*.65,y+math.sin(a)*r*.4),fill='#fff0bd',width=max(1,int(r*.11)))
def base(k,headline,t):
 im=Image.new('RGB',(W,H),B);d=ImageDraw.Draw(im)
 d.rounded_rectangle((27,23,933,516),radius=18,fill=PANEL,outline=LINE,width=2)
 d.line((56,79,904,79),fill=LINE,width=2);txt(d,(57,47),'WHITE HOUSE CASINO  /  IMPOSSIBLE',19,G,anchor='lm');txt(d,(904,47),'PERFECT SETTLEMENT',15,G,anchor='rm')
 txt(d,(480,113),headline,28,C,True)
 # static award strip stays visible for all frames; no animation-dependent credit.
 d.rounded_rectangle((220,424,740,481),radius=10,fill='#31271b',outline=G,width=2);txt(d,(480,453),'+5,000 CHIPS',38,G)
 txt(d,(56,500),'SOURCE RECEIPT PREVIEW',12,MUTED,bold=False,anchor='lm');txt(d,(904,500),'E / ENTER  SKIP',14,G,anchor='rm')
 return im,d
def stamp(im,x,y,angle,scale,word='APPROVED'):
 sw,sh=int(210*scale),int(66*scale); s=Image.new('RGBA',(sw+16,sh+16),(0,0,0,0));sd=ImageDraw.Draw(s);sd.rounded_rectangle((5,5,sw+7,sh+7),radius=5,outline='#a13c36',width=max(2,int(4*scale)));sd.rounded_rectangle((11,11,sw+1,sh+1),radius=3,outline='#a13c36',width=1);txt(sd,((sw+16)//2,(sh+16)//2),word,max(10,int(25*scale)),RED);s=s.rotate(angle,expand=True,resample=Image.Resampling.BICUBIC);im.paste(s,(int(x-s.width/2),int(y-s.height/2)),s)
def clip_scene(im,scene):
    # Crop moving animation art so title, award and skip never get obscured.
    im.paste(scene.crop((56,145,904,418)),(56,145));return im

def v1(t):
 im,d=base(1,'THE HOUSE HAS MADE A MISTAKE',t); scene=im.copy(); d=ImageDraw.Draw(scene)
 rng=random.Random(42)
 # Paper storm pours out of filing cabinet, fills folio with stamps.
 for i in range(26):
  born=.06+i*.055; age=t-born; px=480+rng.uniform(-430,430)*max(0,age); y=180+95*age+65*age**2; angle=rng.uniform(-28,28)+age*17
  if 0<age<2 and 100<px<880 and 115<y<430:
   card=Image.new('RGBA',(91,59));cd=ImageDraw.Draw(card);cd.polygon([(5,5),(86,3),(87,54),(3,56)],fill='#e7d6b4',outline='#987748');cd.line((14,18,74,18),fill='#826b4c',width=2);cd.line((14,29,69,29),fill='#b3a080',width=1);cd.line((14,39,74,39),fill='#b3a080',width=1);card=card.rotate(angle,expand=True);scene.paste(card,(int(px-card.width/2),int(y-card.height/2)),card)
 d.rounded_rectangle((270,156,690,404),radius=9,fill='#6e4d33',outline=G,width=4);d.polygon([(283,169),(676,162),(680,391),(286,396)],fill='#e5d2aa');d.rectangle((298,177,663,383),outline='#917343',width=2);txt(d,(480,187),'EMERGENCY AUDIT',20,'#6c5433',True)
 for y in range(214,370,18):d.line((313,y,648,y),fill='#b3a17c',width=1)
 for j in range(24):
  born=.13+j*.095; x=323+rng.random()*310;y=215+rng.random()*155;ang=rng.uniform(-39,39)
  if t>=born:
   k=min(1,(t-born)/.10);stamp(scene,x,y,ang,.66+.55*(1-k),['APPROVED','PANIC','RECHECK','OH NO'][j%4])
 if t>=2.65:
  stamp(scene,480,292,-6,1.75,'HOUSE LOSS')
  # oversized, clear type on official yellow caution tape
  d.rounded_rectangle((285,354,675,394),radius=4,fill='#302118',outline=G,width=2);txt(d,(480,373),'FILE UNDER: NEVER AGAIN',20,G)
 return clip_scene(im,scene)

def v2(t):
 im,d=base(2,'WE WOULD RATHER NOT DISCUSS THIS',t);scene=im.copy();d=ImageDraw.Draw(scene)
 shake=math.sin(t*54)*min(11,2+9*t)*max(0,1-abs(t-1.4)/1.45); x=480+shake
 d.rounded_rectangle((x-168,185,x+168,399),radius=14,fill='#53372a',outline=G,width=3);d.rounded_rectangle((x-151,199,x+151,287),radius=8,fill='#2d221b',outline='#987748',width=4);d.rectangle((x-130,213,x+130,260),fill='#151511',outline='#9c8052',width=2)
 label=['ERROR: GUEST PROFITED','OVERPAYMENT PANIC','MANAGER REQUIRED','PLEASE DO NOT LOOK','ERROR: GUEST PROFITED'][min(4,int(t*1.65))];txt(d,(x,236),label,15,'#c6e6ad');
 for i in range(9):d.rounded_rectangle((x-129+i*29,299,x-106+i*29,322),radius=4,fill='#be9c60',outline='#efd49c')
 d.rounded_rectangle((x-83,335,x+83,364),radius=5,fill='#15100e',outline='#a67f4b',width=2);txt(d,(x,385),'WH REGISTER No. 01',12,G)
 # Ridiculously large chip cannon, sparks represented as abstract gold stars, more receipts.
 rng=random.Random(8)
 for i in range(105):
  born=.16+i*.027;age=t-born; vx=rng.uniform(-435,435);vy=rng.uniform(250,500);r=rng.uniform(7,20)
  if 0<age<1.7:
   px=x+vx*age;py=343-vy*age+255*age*age
   if 129<py<423 and 47<px<912:chip(d,px,py,r,t*5+i)
 for i in range(8):
  age=t-(.7+i*.23);px=x+math.sin(i*15)*age*220;py=333-200*age+200*age*age
  if 0<age<1.3:
   card=Image.new('RGBA',(85,40));cd=ImageDraw.Draw(card);cd.rectangle((2,2,83,38),fill='#e8d5b0',outline='#997344');txt(cd,(42,12),'VOID?',10,'#7a382e');txt(cd,(42,27),'OH DEAR',10,'#7a382e');card=card.rotate(age*65+i*8,expand=True);scene.paste(card,(int(px-card.width/2),int(py-card.height/2)),card)
 if t>1.65:
  yy=335-min(145,(t-1.65)*170);d.polygon([(x-93,335),(x-77,yy),(x+76,yy),(x+93,335)],fill='#e9d7b5',outline='#9d8058');txt(d,(x,yy+18),'EMERGENCY RECEIPT',13,'#77572f');txt(d,(x,yy+38),'ONE VERY BAD DAY',12,'#77572f');
  if t>2.35:txt(d,(x,yy+65),'TELL NO ONE.',16,'#914a37');txt(d,(x,yy+88),'VERY CONFIDENTIAL',10,'#77572f')
 return clip_scene(im,scene)

def portrait(t):
 size=(320,270);p=Image.new('RGBA',size);d=ImageDraw.Draw(p)
 # Ornate frame with vintage painted fictional founder portrait, original shapes.
 d.rounded_rectangle((9,5,311,262),radius=25,fill='#644924',outline='#f3ce85',width=6);d.rounded_rectangle((20,15,300,251),radius=19,fill='#ba8e42',outline='#6c4b22',width=5);d.rounded_rectangle((33,28,287,238),radius=12,fill='#3f302b',outline='#f1cf83',width=3)
 for x in [31,289]:
  for y in [22,249]:
   d.ellipse((x-9,y-9,x+9,y+9),fill='#e3bd71',outline='#6c4b22',width=2)
 # Old-world portrait vignette: formal suit, bald pate, silver hair, pince-nez/moustache.
 d.ellipse((52,39,268,224),fill='#5b4938',outline='#8d6d49',width=1)
 d.polygon([(77,231),(78,186),(126,155),(194,154),(243,185),(244,231)],fill='#26221f',outline='#b59564',width=2);d.polygon([(131,158),(160,193),(187,158),(181,228),(137,228)],fill='#e6d5b3');d.polygon([(141,185),(160,194),(179,185),(179,199),(160,195),(141,199)],fill='#781e2b')
 d.ellipse((113,55,207,163),fill='#ccaa87',outline='#9e7955',width=2);d.ellipse((103,97,119,122),fill='#b38d70');d.ellipse((201,97,217,122),fill='#b38d70');d.arc((112,50,209,117),175,345,fill='#ddd7bf',width=10);d.line((116,78,112,103),fill='#ddd7bf',width=7);d.line((202,78,207,103),fill='#ddd7bf',width=7)
 shock=max(0,min(1,(t-.55)/.2));eye=7+shock*6;d.ellipse((132-eye,99-eye,132+eye,99+eye),fill='#f2e5cb');d.ellipse((188-eye,99-eye,188+eye,99+eye),fill='#f2e5cb');d.ellipse((129,95,136,103),fill='#241e19');d.ellipse((184,95,191,103),fill='#241e19');d.line((123,82-shock*6,141,79-shock*7),fill='#ddd7bf',width=4);d.line((178,79-shock*7,199,82-shock*6),fill='#ddd7bf',width=4)
 d.polygon([(160,101),(151,122),(163,125)],fill='#b58d6e');d.ellipse((137,127,160,139),fill='#e1d7bb');d.ellipse((159,127,183,139),fill='#e1d7bb')
 if t<.55:d.arc((149,137,173,146),0,170,fill='#714b3b',width=2)
 else:d.ellipse((149,137,173,137+int(shock*17)+3),fill='#442c27')
 if t<.85:d.ellipse((174,85,202,113),outline='#d9b25d',width=3);d.line((201,111,213,157),fill='#d9b25d',width=1)
 txt(d,(160,246),'THE FOUNDER',10,'#322516');return p

def v3(t):
 im,d=base(3,'THE FOUNDER NEVER BUDGETED FOR THIS',t);scene=im.copy();d=ImageDraw.Draw(scene)
 # violent but comic frame tilt; fall and monocle swing, no real person's face.
 tilt=0 if t<.6 else 16*math.sin((t-.6)*9)*math.exp(-(t-.6)/2.1)
 if 1.9<t<2.7:tilt+=360*min(1,(t-1.9)/.8)
 picture=portrait(t).rotate(tilt,expand=True,resample=Image.Resampling.BICUBIC);scene.paste(picture,(480-picture.width//2,280-picture.height//2),picture)
 # monocle falls once and bounces as founder's costly error dawns on him.
 if t>.85:
  age=t-.85; xx=520+min(age,1.3)*64;yy=236+min(156,125*age**2);yy-=18*max(0,math.sin((age-1.1)*8)) if age>1.1 else 0; d.ellipse((xx-15,yy-15,xx+15,yy+15),outline='#f0cf80',width=4);d.line((xx+13,yy+10,xx+23,yy+30),fill=G,width=2)
 rng=random.Random(23)
 for k in range(84):
  born=.72+k*.028;age=t-born;px=rng.uniform(75,885)+math.sin(age*2+k)*17;py=139+age*rng.uniform(110,250);r=rng.uniform(8,19)
  if 0<age<2.1 and 142<py<419:chip(d,px,py,r,k+age*5)
 if t>2.95:
  d.rounded_rectangle((224,367,736,404),radius=5,fill='#31251e',outline=G,width=2);txt(d,(480,385),'NOT IN THE ANNUAL REPORT.',19,G)
 return clip_scene(im,scene)
rows=[]
for line in (P/'receipt-presentation.psv').read_text().splitlines():
 style,frame,ms,stage,headline,subtitle,amount,skip=line.split('|');rows.append((int(style),int(frame),int(ms),int(stage),headline,subtitle,amount,skip))
assert len(rows)==300
frames=[];sheet=Image.new('RGB',(960,540*3),B)
for style in range(3):
 group=[r for r in rows if r[0]==style];assert len(group)==100
 for _,frame,ms,stage,headline,subtitle,amount,skip in group:
  assert amount=='+5,000 CHIPS' and skip=='E / ENTER  SKIP'
  # Actual receipt-driven timeline selects the approved art variant. Native engine still needs artwork integration.
  f=[v1,v2,v3][style](ms/1000);frames.append(f)
  if frame==84:sheet.paste(f,(0,style*540))
sheet.save(P/'Impossible-V005-VERIFIED-RECEIPT-PRESENTATION.png')
proc=subprocess.Popen(['ffmpeg','-hide_banner','-loglevel','error','-y','-f','rawvideo','-pixel_format','rgb24','-video_size',f'{W}x{H}','-framerate',str(FPS),'-i','-','-an','-c:v','libx264','-crf','22','-threads','2','-pix_fmt','yuv420p','-movflags','+faststart',str(P/'Impossible-V005-VERIFIED-RECEIPT-PRESENTATION.mp4')],stdin=subprocess.PIPE)
for f in frames:proc.stdin.write(f.tobytes())
proc.stdin.close();assert proc.wait()==0
print(len(frames),'actual source presentation frames, three synthetic perfect settlements')
