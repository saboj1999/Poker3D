from PIL import Image,ImageDraw,ImageFont
import pathlib
p=pathlib.Path(__file__).parent;lines=(p/'public-screen.txt').read_text().splitlines();assert len(lines)==90
im=Image.new('RGB',(1680,1530),'#15120f');d=ImageDraw.Draw(im)
font=lambda n,b=False:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if b else '')+'.ttf',n)
cream='#eee4d4';gold='#d3b479';muted='#b9a68b';dark='#211b18';border='#7f6542'
def tx(x,y,t,n=24,c=cream,b=False):d.text((x,y),t,font=font(n,b),fill=c)
def box(x,y,w,h,fill=dark):d.rounded_rectangle((x,y,x+w,y+h),14,fill=fill,outline=border,width=2)
def wrap(x,y,t,width,n=25):
 words=t.split();line='';dy=0
 for w in words:
  nxt=(line+' '+w).strip()
  if d.textlength(nxt,font=font(n))>width and line:tx(x,y+dy,line,n);dy+=n+9;line=w
  else:line=nxt
 if line:tx(x,y+dy,line,n)
 return dy+n+10
tx(38,15,'IMPOSSIBLE V006 | ACTUAL PUBLIC UI CONTROLLER',30,gold,True)
tx(38,51,'Synthetic prompts only • no real bank or answer key • source proof, not native render',18,muted)
for i,label in enumerate(['MULTIPLE CHOICE','TYPED RESPONSE','READY / NO FOOTER','FAILED RETRY LOCK','READING ROOM / ANY BANKROLL','FINAL FAILURE RECEIPT']):
 x=38+(i%2)*818;y=86+(i//2)*470
 z=lines[i*15:(i+1)*15];title,headline,clock,field,submit,promptLabel,*rest=z;opts=rest[:4];typed,enabled,selected,notes,notesOpen=rest[4:]
 box(x,y,786,447,'#241f1b');tx(x+24,y+18,label,16,gold,True);tx(x+24,y+50,title,28,cream,True);d.line((x+24,y+94,x+762,y+94),fill=border,width=2)
 if promptLabel:tx(x+24,y+106,promptLabel,17,gold,True)
 if clock:tx(x+644,y+102,clock,30,gold,True)
 wrap(x+24,y+132,headline,680,24)
 if i==0:
  for k,o in enumerate(opts):
   oy=y+197+k*39;box(x+24,oy,738,35,'#705430' if selected==str(k) else '#302722');tx(x+39,oy+5,o,19)
 elif typed=='1':
  box(x+24,y+216,738,57,'#362e25');tx(x+39,y+231,field,23)
 elif field:tx(x+24,y+220,field,26,gold,True)
 if notes=='1' and notesOpen!='1':box(x+24,y+353,222,57,'#3a3026');tx(x+39,y+370,'STUDY NOTES',19,gold,True)
 if notesOpen=='1':tx(x+24,y+205,'Public study-note pages only.',21,muted);tx(x+24,y+239,'Actual notes renderer remains integration gate.',17,muted)
 bx=x+546;by=y+353;box(bx,by,216,57,'#7b5d33' if enabled=='1' else '#342f29');tx(bx+30,by+17,submit,21,cream if enabled=='1' else muted,True)
im.save(p/'Impossible-V006-UI-PRIVATE-REVIEW.png')
