"""Build original map atlases from the same source masks and anchor export. No private assets."""
from PIL import Image,ImageDraw,ImageFont,ImageFilter
from pathlib import Path
import sys,zipfile
root=Path(sys.argv[1]); fonts=Path(sys.argv[2])
font=fonts/'Montserrat.ttf'
def f(n):
 a=ImageFont.truetype(str(font),n)
 try:a.set_variation_by_name("SemiBold")
 except Exception:pass
 return a
def pt(x,z):return round(575+10.4*x),round(490+10.4*z)
rows=[]
for l in (root/'anchors.tsv').read_text().splitlines():
 a,x,z,k,n=l.split('\t');rows.append((int(a),float(x),float(z),k,n))
j_indices={n:i+1 for i,(_,_,_,_,n) in enumerate(r for r in rows if r[3]=='jukebox')}
for fi,name in enumerate(('ground','reserve','exterior','plaza')):
 im=Image.open(root/f'{name}.ppm').convert('RGB');d=ImageDraw.Draw(im)
 # Map uses original muted walnut, brass edge and warm floor from approved v003.
 mask=im.convert('L').point(lambda p:255 if p>65 else 0)
 edge=mask.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.FIND_EDGES)
 im.paste('#a08a65',mask=edge);d=ImageDraw.Draw(im)
 if fi<2:
  taken=[]; candidates=[]
  for fl,x,z,k,n in rows:
   if fl==fi and k=="slot":
    px,py=pt(x,z);taken.append((px-7,py-7,px+7,py+7))
  def label(text,x,y,color,sz=15):
   w=d.textlength(text,font=f(sz))+12;h=sz+9
   options=[(x-w/2,y-29),(x-w/2,y+15),(x+12,y-h/2),(x-w-12,y-h/2),(x-w/2,y-49),(x-w/2,y+35)]
   for a,b in options:
    r=(round(a),round(b),round(a+w),round(b+h))
    if r[0]<8 or r[1]<8 or r[2]>1142 or r[3]>672 or any(not(r[2]+2<c[0] or r[0]-2>c[2] or r[3]+2<c[1] or r[1]-2>c[3]) for c in taken):continue
    taken.append(r);d.line((x,y,(r[0]+r[2])/2,(r[1]+r[3])/2),fill=color,width=1);d.rounded_rectangle(r,3,fill='#24211d',outline='#675740',width=1);d.text((r[0]+6,r[1]+3),text,font=f(sz),fill=color);return
   # never drop a label: fallback minimal numbered glyph placed in bounds
   d.text((max(8,min(1120,x)),max(8,min(650,y))),text,font=f(12),fill=color)
  seen=set();j=0
  for fl,x,z,k,n in rows:
   if fl!=fi or k=="slot":continue
   px,py=pt(x,z)
   if k=='jukebox':
    j+=1;idx=j_indices[n];taken.append((px-10,py-10,px+10,py+10));d.rounded_rectangle((px-9,py-9,px+9,py+9),3,fill='#22282a',outline='#a6d2d1',width=2);d.text((px,py),str(idx),font=f(11),fill='#c8e8e7',anchor='mm')
    if n in ('Quiet Lounge','East Social Room','East South Room','West Amenities','Reserve Social Nook','Reserve East South Room','East Amenities'):candidates.append((n,px,py,'#b4d8d4',))
    continue
   if k in ('table','preview'):
    c='#637a65' if k=='table' else '#7d5262';d.ellipse((px-13,py-6,px+13,py+6),fill=c,outline='#d8c59f',width=1)
   else:d.rectangle((px-7,py-5,px+7,py+5),fill='#c6a66d',outline='#3a3025')
   if n in seen:continue
   seen.add(n);c='#ead8ad' if k!='preview' else '#e1b9c8';candidates.append((n,px,py,c))
  for a in candidates:label(*a)
  for n,x,z in [('Grand stair',0,4),('Rear stair',-43,-10)]:
   px,py=pt(x,z);label(n,px,py,'#e1c28f',14)
  if fi==1:d.text(pt(0,-12),'OPEN TO GRAND HALL',font=f(22),fill='#a99678',anchor='mm')
  else:d.text(pt(0,0),'GRAND HALL',font=f(22),fill='#e6d4ae',anchor='mm')
  d.text((20,20),'N  -Z',font=f(17),fill='#e6d4ae')
  d.line((23,52,127,52),fill='#d5b781',width=3);d.text((23,58),'10 m',font=f(13),fill='#d5b781')
 else:
  y=round((287+6.53*1.18) if fi==2 else (-20+6.53*25))
  d.rectangle((565,y-8,585,y+8),fill='#bca173',outline='#ead8ad');d.text((575,y-24),'WHITE HOUSE ENTRANCE',font=f(18),fill='#ead8ad',anchor='ms')
  d.text((20,20),'N  -Z',font=f(17),fill='#e6d4ae')
 im.save(root/'assets'/'textures'/f'hud-map-{name}-v004.png',optimize=True)
 if fi<2:
  slot=Image.new('RGBA',(1150,680),(0,0,0,0));sd=ImageDraw.Draw(slot)
  for fl,x,z,k,n in rows:
   if fl!=fi or k!='slot':continue
   px,py=pt(x,z);sd.rounded_rectangle((px-5,py-5,px+5,py+5),2,fill='#b583bf',outline='#ebcdf4',width=1)
  slot.save(root/'assets'/'textures'/f'hud-map-{name}-slots-v004.png',optimize=True)

marker=Image.new("RGBA",(32,32),(0,0,0,0));md=ImageDraw.Draw(marker);md.ellipse((2,2,29,29),outline=(240,245,255,255),fill=(65,169,222,255),width=3);marker.save(root/"assets/textures/hud-map-marker-v004.png")
