from PIL import Image,ImageDraw,ImageFont
import sys, pathlib, base64,json,math
root=pathlib.Path(sys.argv[1]); font=root/'fonts/Montserrat.ttf'
def f(n):
 a=ImageFont.truetype(str(font),n)
 try:a.set_variation_by_name('SemiBold')
 except:pass
 return a
def preview(name,pose):
 im=Image.new('RGB',(1600,900),'#171513');d=ImageDraw.Draw(im)
 def box(r,fill='#24211e',outline='#9b815a',rad=10):d.rounded_rectangle(r,rad,fill,outline,width=2)
 def text(x,y,s,n=22,c='#e9dbc3',anc='la'):d.text((x,y),s,font=f(n),fill=c,anchor=anc)
 box((35,31,1565,869),'#27211c')
 text(65,64,'WHITE HOUSE / MAP',31,'#e8c990')
 for i,n in enumerate(('Ground floor','Reserve','Exterior')):
  x=515+192*i;box((x,55,x+180,108),'#51402e' if i==('ground','reserve','exterior').index(name) else '#302820');text(x+90,81,n,20,anc='mm')
 box((1410,55,1520,108),'#302820');text(1465,81,'ESC Close',16,anc='mm')
 im.paste(Image.open(root/'assets/textures'/f'hud-map-{name}-v004.png'),(64,145))
 if name!='exterior':
  layer=Image.open(root/'assets/textures'/f'hud-map-{name}-slots-v004.png');im.paste(layer,(64,145),layer)
 x,z,angle=pose
 if name=='exterior':px=64+575+1.18*x;py=145+287+1.18*(z-4000)
 else:px=64+575+10.4*(x-4);py=145+490+10.4*(z-8)
 a=math.radians(angle);vx=math.sin(a);vy=-math.cos(a)
 d.line((px,py,px+vx*22,py+vy*22),fill='#65c4e8',width=6);d.polygon([(px+vx*25,py+vy*25),(px+vx*12-vy*6,py+vy*12+vx*6),(px+vx*12+vy*6,py+vy*12-vx*6)],fill='#65c4e8')
 d.ellipse((px-7,py-7,px+7,py+7),fill='#4dbde9',outline='#f4f9ff',width=2)
 text(1258,160,'YOU ARE HERE',25,'#e8c990');text(1258,208,{'ground':'Ground floor','reserve':'Reserve','exterior':'Exterior'}[name],23);text(1258,252,f'Facing {angle} deg',18,'#baa993')
 text(1258,366,'LEGEND',25,'#e8c990');leg=['Blue: you / heading','Warm: floor support','Bronze: stairs / services','Cyan number: jukebox','Rose: upstairs preview']
 for i,q in enumerate(leg):text(1258,411+44*i,q,16)
 if name!='exterior':text(1258,625,'Purple: slots enabled example',14,'#bda0d5')
 text(1258,647,'M / ESC  Close map',19,'#e8c990');text(1258,680,'LEFT / RIGHT  Floors',15)
 if name=='exterior':box((1290,715,1520,760));text(1405,738,'Plaza detail (P)',17,anc='mm')
 text(1258,793,'Source atlas / current layout',15,'#baa993')
 for w,h in ((1920,1080),(1280,720)):im.resize((w,h),Image.Resampling.LANCZOS).save(root/f'Map-v004-{name}-{h}p.png',optimize=True)
for n,p in [('ground',(5,3,35)),('reserve',(-24,-3,110)),('exterior',(0,4022,0))]:preview(n,p)
imgs={n:'data:image/png;base64,'+base64.b64encode((root/'assets/textures'/f'hud-map-{n}-v004.png').read_bytes()).decode() for n in ('ground','reserve','exterior','plaza','ground-slots','reserve-slots')}
fontdata=base64.b64encode(font.read_bytes()).decode()
html='''<!doctype html><html><head><meta charset=utf-8><title>White House Map v004 rehearsal</title><style>
@font-face{font-family:Mont;src:url(data:font/ttf;base64,FONT)} *{box-sizing:border-box}body{background:#161310;color:#eadcc3;font-family:Mont,Arial;margin:0}#outer{position:relative;width:min(100vw,1600px);aspect-ratio:16/9;margin:0 auto}#canvas{position:absolute;width:100%;height:100%;transform-origin:0 0;background:#181514}.panel{position:absolute;inset:3.45% 2.18%;background:#29221c;border:2px solid #927a54;border-radius:13px}h1{position:absolute;left:4.1%;top:5.9%;margin:0;font-size:clamp(11px,2vw,31px);color:#e5c792}.tabs{position:absolute;left:32.2%;top:6.1%;display:flex;gap:.7vw}.tabs button{width:11.25vw;max-width:180px}button{border:1px solid #9c8054;color:#eadcc3;background:#302820;border-radius:8px;padding:.6em;font-family:inherit;font-size:clamp(10px,1.25vw,20px)}button.selected{background:#59432f;color:#f7dca3;border-color:#e2bf86}#close{position:absolute;top:6.1%;right:5%;}#map{position:absolute;left:4%;top:16.11%;width:71.875%;height:75.556%;overflow:hidden}#map img{width:100%;height:100%}#slotsAtlas{position:absolute;inset:0;pointer-events:none}#marker{position:absolute;width:2.1%;height:3.5%;transform-origin:50% 50%;pointer-events:none}#side{position:absolute;left:78.6%;top:17.6%;width:17%;font-size:clamp(10px,1.25vw,20px)}#side h2{font-size:clamp(11px,1.6vw,25px);color:#e9c891;margin:0 0 12px}#side p{margin:9px 0}.gap{height:5vw;max-height:80px}#demo{max-width:1600px;margin:auto;display:flex;flex-wrap:wrap;gap:12px;padding:9px 16px;align-items:center;font-size:14px;color:#c5b8a1}#closed{position:absolute;inset:0;display:grid;place-content:center;text-align:center}input{width:95px}
</style></head><body><div id=outer><div id=canvas><div class=panel></div><h1>WHITE HOUSE / MAP</h1><div class=tabs><button data-floor=ground>Ground floor</button><button data-floor=reserve>Reserve</button><button data-floor=exterior>Exterior</button></div><button id=close>ESC Close</button><div id=map><img alt="Source-derived map" id=atlas><img alt="" id=slotsAtlas><svg id=marker viewBox="-20 -20 40 40"><path d="M0 -18 L6 -7 L1 -9 L1 0 L-1 0 L-1 -9 L-6 -7 Z" fill="#64c5e8"/><circle r="5" fill="#49b6e8" stroke="white" stroke-width="1.3"/></svg></div><div id=side><h2>YOU ARE HERE</h2><p id=here></p><p id=facing></p><p id=other style="color:#e9c891"></p><div class=gap></div><h2>LEGEND</h2><p>Blue: you / heading</p><p>Warm: floor support</p><p>Bronze: stairs / services</p><p>Cyan number: jukebox</p><p>Rose: upstairs preview</p><p id=slotLabel></p><div class=gap></div><p>M / ESC Close map</p><p>LEFT / RIGHT Floors</p><button id=detail>Plaza detail (P)</button><p>Rev03 source atlas</p></div></div><div id=closed hidden><h2>Map closed</h2><button id=open>M Open</button></div></div>
<div id=demo>Offline rehearsal only (not native runtime). Simulate the player: <select id=where><option value=ground>Ground</option><option value=reserve>Reserve</option><option value=exterior>Exterior</option></select> <label><input id=slotExample type=checkbox checked> Slots enabled example</label> Heading <input id=yaw type=range min=0 max=359 value=35> X offset <input id=dx type=range min=-10 max=10 value=0> Z offset <input id=dz type=range min=-10 max=10 value=0></div>
<script>const images=IMAGES,L=['ground','reserve','exterior'],poses={ground:[5,3],reserve:[-24,-3],exterior:[0,4022]};let cur='ground',view=cur,open=true;const $=x=>document.getElementById(x);const isExt=f=>f==='exterior'||f==='plaza';function render(){ $('canvas').style.display=open?'block':'none';$('closed').style.display=open?'none':'grid';$('atlas').src=images[view];const withSlots=$('slotExample').checked&&!isExt(view);$('slotsAtlas').style.display=withSlots?'block':'none';if(withSlots)$('slotsAtlas').src=images[view+'-slots'];$('slotLabel').textContent=withSlots?'Purple: optional slots enabled':'Slots hidden / unavailable';const [x0,z0]=poses[cur],x=x0+ +$('dx').value,z=z0+ +$('dz').value,a=+$('yaw').value;let [u,v]=view==='exterior'?[575+1.18*x,287+1.18*(z-4000)]:view==='plaza'?[575+25*x,-20+25*(z-4000)]:[575+10.4*(x-4),490+10.4*(z-8)];let same=cur===view||(cur==='exterior'&&isExt(view));let m=$('marker');m.style.display=same&&u>=24&&u<1126&&v>=24&&v<656?'block':'none';m.style.left=(u/1150*100)+'%';m.style.top=(v/680*100)+'%';m.style.transform='translate(-50%,-50%) rotate('+a+'deg)';$('here').textContent=cur==='ground'?'Ground floor':cur==='reserve'?'Reserve':'Exterior';$('facing').textContent='Facing '+a+' deg';$('other').textContent=same?'':'Viewing another floor';$('detail').style.display=isExt(view)?'block':'none';$('detail').textContent=view==='plaza'?'City overview (P)':'Plaza detail (P)';document.querySelectorAll('[data-floor]').forEach(b=>b.classList.toggle('selected',b.dataset.floor===(isExt(view)?'exterior':view)));}
function toggle(){open=!open;if(open)view=cur;render()}function change(d){view=L[(L.indexOf(isExt(view)?'exterior':view)+d+3)%3];render()}function detail(){if(isExt(view))view=view==='plaza'?'exterior':'plaza';render()}
document.querySelectorAll('[data-floor]').forEach(b=>b.onclick=()=>{view=b.dataset.floor;render()});$('open').onclick=toggle;$('close').onclick=toggle;$('detail').onclick=detail;$('where').onchange=()=>{cur=$('where').value;render()};$('slotExample').onchange=render;for(const n of ['yaw','dx','dz'])$(n).oninput=render;window.addEventListener('keydown',e=>{if(e.repeat||e.target.tagName==='INPUT'||e.target.tagName==='SELECT')return;if(e.key.toLowerCase()==='m'||(e.key==='Escape'&&open))toggle();if(open&&e.key==='ArrowLeft')change(-1);if(open&&e.key==='ArrowRight')change(1);if(open&&e.key.toLowerCase()==='p')detail()});render()</script></body></html>'''
license=(root/'fonts/Montserrat-OFL.txt').read_text() if (root/'fonts/Montserrat-OFL.txt').exists() else ''
(root/'White-House-Map-v004-Rehearsal.html').write_text(html.replace('FONT',fontdata).replace('IMAGES',json.dumps(imgs))+'<!-- '+license+' -->')
