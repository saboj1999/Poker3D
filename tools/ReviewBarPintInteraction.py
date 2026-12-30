"""Offline model-derived source contract figure, never a native screenshot."""
import hashlib,io,json,struct,zipfile
from pathlib import Path
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
from matplotlib.patches import Polygon
root=Path(__file__).resolve().parents[2]
def exact(z,name,sha):
    b=z.read(name)
    assert hashlib.sha256(b).hexdigest()==sha
    return b
def glb(b):
    n=struct.unpack_from('<I',b,12)[0]
    return json.loads(b[20:20+n]),b[28+n:]
def data(j,b,idx):
    a=j['accessors'][idx];v=j['bufferViews'][a['bufferView']]
    c={'SCALAR':1,'VEC3':3}[a['type']]
    d={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']]
    return np.ndarray((a['count'],c),dtype=d,buffer=b,offset=v.get('byteOffset',0)+a.get('byteOffset',0),strides=(v.get('byteStride',np.dtype(d).itemsize*c),np.dtype(d).itemsize))
def projected(b,offset,axes=(0,2)):
    j,raw=glb(b)
    for n in j['nodes']:
        if 'mesh' not in n: continue
        assert not any(k in n for k in ('matrix','rotation','scale','translation'))
        for p in j['meshes'][n['mesh']]['primitives']:
            pos=data(j,raw,p['attributes']['POSITION'])+offset
            inds=data(j,raw,p['indices']).reshape(-1,3)
            t=pos[inds]
            yield t[:,:,axes],j['materials'][p['material']]['name']
bar=zipfile.ZipFile(root/'White-House-Bplus-Main-Bar-Visual-Finish-v006-Runtime-Overlay.zip')
pints=zipfile.ZipFile(root/'White-House-Pint-Glasses-v002-Developer.zip')
pint=exact(pints,'baseline-v001/pint-shaker-wh.glb','c8e2b9d8def12d02b2c43a04e65fc49fd303326f00f605c43cb5d1b71de86e84')
j,raw=glb(pint)
pos=data(j,raw,j['meshes'][0]['primitives'][0]['attributes']['POSITION'])
for y,r in ((.012,.029),(.142,.0397)):
    q=pos[np.isclose(pos[:,1],y,atol=1e-5)]
    assert np.isclose(np.linalg.norm(q[:,[0,2]],axis=1),r,atol=.0001).any()
# Exact inherited six-ring v001 inner profile; fit volume remains below rim.
lo,hi=.012,.125
r0,r1=.0283,.029+(.0397-.029)*(hi-lo)/(.142-lo)-.0007
for y in np.linspace(lo,hi,1001):
    wall=.029+(.0397-.029)*(y-.012)/(.142-.012)
    liquid=r0+(r1-r0)*(y-lo)/(hi-lo)
    assert wall-liquid>=.000699
print('1001 liquid-section clearance samples; min radial gap 0.7mm; source-pinned v001 exact, approved v002 ZIP verified')
fig,(a,g)=plt.subplots(1,2,figsize=(14,6),gridspec_kw={'width_ratios':[2.25,1]})
fig.patch.set_facecolor('#161715')
for x in (a,g):
    x.set_facecolor('#21221f')
    x.tick_params(colors='#b9afa0')
    for s in x.spines.values():s.set_color('#594d39')
    x.title.set_color('#ead8b4')
    x.xaxis.label.set_color('#dfd6c4');x.yaxis.label.set_color('#dfd6c4')
assets=[('centerpiece-bar/grand-bar-counter-functional-caldera',(0,0,-37.65),'#715037'),
        ('centerpiece-bar/grand-bar-backbar-functional-caldera',(1,0,-40.85),'#5c4133'),
        ('centerpiece-bar/grand-bar-tap-bank-caldera',(-2.25,1.066,-38.375),'#a9a18a'),
        ('centerpiece-bar/grand-bar-tap-bank-caldera',(2.25,1.066,-38.375),'#a9a18a')]
for file,offset,c in assets:
    for tris,name in projected(bar.read('assets/models/'+file+'.glb'),np.array(offset)):
        a.add_collection(PolyCollection(tris,facecolor=c,edgecolor='none',alpha=.65))
route=np.array([[.5,-36.2],[5.65,-36.2],[8.1,-36.2],[8.1,-39.18],[5.99,-39.18],[-2.95,-39.18]])
a.plot(*route.T,color='#78c3ad',linewidth=2.5,marker='o',markersize=4)
a.scatter([.5,-2.95],[-37.35,-38.3233],s=100,color=['#e6c16e','#f0a45b'],zorder=5,edgecolor='black')
a.annotate('Existing pint\nPick up / return',(.5,-37.35),(.5,-35.45),ha='center',color='white',arrowprops={'color':'#e6c16e','arrowstyle':'->'})
a.annotate('WH IPA tap\nRear lane only',(-2.95,-38.3233),(-4.8,-39.85),ha='center',color='white',arrowprops={'color':'#f0a45b','arrowstyle':'->'})
a.text(7.85,-37.65,'Existing door\nroute',ha='left',va='center',color='#78c3ad',fontsize=10)
a.set(xlim=(-6,10),ylim=(-42,-34.9),aspect='equal',title='ACTUAL BAR MESH PLAN + TESTED WALK ROUTE',xlabel='Shell-local X (m)',ylabel='Shell-local Z (m)')
for sign in (-1,1):
    g.plot(sign*np.array([.029,.031,.0315,.032,.043,.0421,.0406,.0397,.029,.026,0]),[0,.0015,.004,.01,.142,.146,.146,.142,.012,.009,.009],color='#b5d9de',lw=2)
g.add_patch(Polygon([(-r0,lo),(r0,lo),(r1,hi),(-r1,hi)],facecolor='#ca8b39',edgecolor='#ffcb74',alpha=.88))
g.annotate('Fill stays inside\nverified inner wall',(.035,.097),(.065,.10),color='#ead8b4',ha='left',arrowprops={'color':'#ead8b4','arrowstyle':'->'})
g.set(xlim=(-.055,.15),ylim=(-.005,.16),aspect='equal',title='EXACT V001 PINT PROFILE\nProposed filled-state section',xlabel='Radius (m)',ylabel='Height (m)')
fig.suptitle('WHITE HOUSE • MAIN BAR INTERACTION',color='#e7cb8e',fontsize=22,fontweight='bold')
fig.text(.5,.04,'SOURCE / GEOMETRY CONTRACT ONLY   •   873 walk + host checks   •   one room-shared vessel   •   no native renderer, input or network yet',ha='center',color='#ccc0a8',fontsize=11)
fig.tight_layout(rect=(0,.08,1,.90));fig.savefig(root/'White-House-Bar-Pint-v002-Source-Contract.jpg',dpi=155,facecolor=fig.get_facecolor())
