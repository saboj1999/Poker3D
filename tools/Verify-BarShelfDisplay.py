import hashlib,json,math,re,struct,sys
from pathlib import Path
asset_root=Path(sys.argv[1])
bar_root=Path(sys.argv[2])
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def decode(path):
 d=path.read_bytes()
 n=struct.unpack_from('<I',d,12)[0]
 j=json.loads(d[20:20+n]);b=memoryview(d)[28+n:]
 assert all(not any(k in n for k in ('translation','matrix','rotation','scale')) for n in j['nodes']),path
 def data(index):
  a=j['accessors'][index];v=j['bufferViews'][a['bufferView']]
  f={'SCALAR':1,'VEC3':3}[a['type']];c={5126:'f',5125:'I',5123:'H'}[a['componentType']]
  t=struct.Struct('<'+c*f);off=v.get('byteOffset',0)+a.get('byteOffset',0)
  return [t.unpack_from(b,off+i*v.get('byteStride',t.size)) for i in range(a['count'])]
 tris=[]
 for m in j['meshes']:
  for p in m['primitives']:
   v=data(p['attributes']['POSITION']);ids=[q[0] for q in data(p['indices'])]
   assert p.get('mode',4)==4
   tris+= [(v[i],v[k],v[m]) for i,k,m in zip(ids[::3],ids[1::3],ids[2::3])]
 return tris,j
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def hit(tri,origin,d):
 a,b,c=tri;u=sub(b,a);v=sub(c,a);p=cross(d,v);det=dot(u,p)
 if abs(det)<1e-10:return None
 h=sub(origin,a);x=dot(h,p)/det
 q=cross(h,u);y=dot(d,q)/det
 t=dot(v,q)/det
 return t if -.00001<=x and -.00001<=y and x+y<=1.00001 and t>=0 else None
def nearest(tris,o,d):
 return min((t for tri in tris if (t:=hit(tri,o,d)) is not None),default=math.inf)
paths={
 'backbar':('grand-bar-backbar-functional-caldera.glb',(0.,0.,0.)),
 'counter':('grand-bar-counter-functional-caldera.glb',(0.,0.,2.15)),
 'working':('grand-bar-workstation-caldera.glb',(0.,0.,2.15)),
}
arch=[];back=[]; hashes={}
for tag,(name,delta) in paths.items():
 f=bar_root/name; hashes[name]=sha(f)
 tris,_=decode(f)
 transformed=[tuple(add(v,delta) for v in t) for t in tris]
 arch+=transformed
 if tag=='backbar':back=transformed
# Distinct from High Roller, which is upstairs and outside this fixture.
# Main guest taps at their existing original x/z offsets.
taps=bar_root/'grand-bar-tap-bank-caldera.glb'
hashes[taps.name]=sha(taps)
t,_=decode(taps)
for delta in ((-2.25,1.066,1.425),(2.25,1.066,1.425)):
 arch += [tuple(add(v,delta) for v in tri) for tri in t]

receipt=Path('shelf-source.json') if Path('shelf-source.json').is_file() else asset_root/'docs/p3d190-shelf-evidence.json'
source=json.loads(receipt.read_text(encoding='utf-8-sig'))
m={name:source[name] for name in ('bundle_sha256','models','files')}
h=(asset_root/'src/BarShelfDisplay.h').read_text(encoding='utf-8-sig')
floor=float(re.search(r'displayShelfY=([.\d]+)f',h)[1])
gap=float(re.search(r'displayClearance=([.\d]+)f',h)[1])
rows=re.findall(r'\{"(assets/models/bottles/[^"]+)",\{(-?[.\d]+)f,displayShelfY\+displayClearance,([.\d]+)f\}\}',h)
assert len(rows)==4 and floor==1.3835 and gap==.0006
rects=[]; proofs=[]
for name,x,z in rows:
 x,z=float(x),float(z)
 tris,j=decode(asset_root/name)
 assert all(p.get('alphaMode','OPAQUE')=='OPAQUE' for p in j['materials'])
 v=[q for tri in tris for q in tri]
 bounds=[[fn(p[i] for p in v) for i in range(3)] for fn in (min,max)]
 assert abs(bounds[0][1])<.00001
 lo,hi=add(bounds[0],(x,floor+gap,z)),add(bounds[1],(x,floor+gap,z))
 assert lo[0]>-.792 and hi[0]<.792 and lo[2]>-.198 and hi[2]<.186
 for a,b in rects:assert hi[0]+.015<=a or lo[0]>=b+.015
 rects.append((lo[0],hi[0]))
 # All nine XZ samples including the bounding feet corners are supported;
 # ray starts just above the expected shelf and avoids the upper shelf.
 for xx in (lo[0],x,hi[0]):
  for zz in (lo[2],z,hi[2]):
   y=floor+.008
   assert abs((y-nearest(back,(xx,y,zz),(0.,-1.,0.)))-floor)<.00002
 y0=floor+.002
 ceiling=nearest(back,(x,y0,z),(0.,1.,0.))+y0
 assert ceiling-hi[1]>.115
 # The adjacent lower fascia, counter, prep modules and taps must not hide
 # the visible front label when viewed from three reachable guest angles.
 look=(x,lo[1]+(hi[1]-lo[1])*.55,hi[2])
 for offset in (-.27,0.,.27):
  guest=(x+offset,1.60,4.25)
  assert nearest(arch,guest,sub(look,guest))>1.0001
 proofs.append({"model":name,"mesh_sha256":sha(asset_root/name),"triangles":len(tris),"shelf_local_origin":[x,floor+gap,z],
                "bounds_on_shelf": [[round(a,6) for a in lo],[round(a,6) for a in hi]],
                "headroom_m":round(ceiling-hi[1],6),"surface_rays":9,"clear_guest_rays":3})

for item,d in m['files'].items():
 assert sha(asset_root/item)==d['sha256']
report={"note":"Exact shipped CPU geometry proof; no visible or native GPU frame in this proof.",
        "fixture_geometry_sha256":hashes,"positions":proofs,**m}
print(json.dumps(report,indent=2,sort_keys=True))
