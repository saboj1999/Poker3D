"""Audit fixed, owner-approved wall mounts against exact loaded release geometry.
No placement search, shell editing, or changed runtime art.
"""
import argparse,zipfile,json,struct,hashlib,numpy as np,math,posixpath
from pathlib import Path
ROOT=Path(__file__).resolve().parent
arg=argparse.ArgumentParser()
arg.add_argument('--shell-fixture',type=Path,required=True)
arg.add_argument('--asset-kit',type=Path,required=True,help='exact runtime overlay or original approved review kit')
arg.add_argument('--out',type=Path,required=True)
arg.add_argument('--expanded-decor',type=Path,required=True)
arg.add_argument('--shared-frame-fixture',type=Path,help='exact existing shared textures if not in asset kit')
args=arg.parse_args()
manifest=json.loads((ROOT/'CampaignAdsV007Manifest.json').read_text())
shell=zipfile.ZipFile(args.shell_fixture)
kit=zipfile.ZipFile(args.asset_kit)
current=json.loads((ROOT/'LocalCasinoAssets-v0.1.0.json').read_text())
pins={x['path']:x['sha256'].lower() for x in current}
pins.update({p:v.lower() for p,v in json.loads((ROOT/'BplusRuntimeAssets.json').read_text())['required_assets'].items()})
modules={
 'lower-shell':'white-house-lower-shell-bar-niche-v004-caldera.glb',
 'upper-west':'white-house-upper-west-caldera.glb',
 'upper-east':'white-house-upper-east-caldera.glb',
}
def sha(b):return hashlib.sha256(b).hexdigest()
def glb(data):
 assert data[:4]==b'glTF';n,t=struct.unpack_from('<II',data,12);assert t==0x4e4f534a
 d=json.loads(data[20:20+n]);binary=data[28+n:]
 def access(i):
  a=d['accessors'][i];v=d['bufferViews'][a['bufferView']];count=a['count'];shape={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]
  ty=np.dtype({5126:'<f4',5125:'<u4',5123:'<u2',5121:'u1'}[a['componentType']])
  pos=v.get('byteOffset',0)+a.get('byteOffset',0)
  return np.ndarray((count,shape),dtype=ty,buffer=binary,offset=pos,strides=(v.get('byteStride',shape*ty.itemsize),ty.itemsize))
 tris=[]
 for node in d['nodes']:
  if 'mesh' not in node:continue
  assert not any(k in node for k in ('matrix','rotation','scale','translation'))
  for p in d['meshes'][node['mesh']]['primitives']:
   V=access(p['attributes']['POSITION']);I=access(p['indices']).ravel()
   tris.append((p['material'],V[I].reshape(-1,3,3).astype(float)))
 return d,tris
def ray_hits(t,o,d):
  a=t[:,0];u=t[:,1]-a;v=t[:,2]-a;h=np.cross(d,v);f=np.sum(u*h,axis=1);valid=np.abs(f)>1e-12;inv=np.divide(1.,f,out=np.zeros_like(f),where=valid)
  s=o-a;aa=np.sum(s*h,axis=1)*inv;q=np.cross(s,u);bb=q@d*inv;dist=np.sum(v*q,axis=1)*inv
  return np.where(valid&(aa>=-1e-7)&(bb>=-1e-7)&(aa+bb<=1+1e-7)&(dist>1e-8),dist,np.inf)
def corners(lo,hi):return np.array([[x,y,z]for x in [lo[0],hi[0]]for y in [lo[1],hi[1]]for z in [lo[2],hi[2]]])
def transformed(p,yaw,lo,hi):
 c,s=np.cos(yaw),np.sin(yaw);m=np.array([[c,0,s],[0,1,0],[-s,0,c]])
 a=corners(lo,hi)@m.T+p
 return a.min(0).tolist(),a.max(0).tolist()
def gap(a,b,c,d):a,b,c,d=map(np.asarray,(a,b,c,d));return float(np.linalg.norm(np.maximum(0,np.maximum(c-b,a-d))))

def read_kit(z,row):
    for name in (row['path'],'caldera/'+row['path'],'Poker3D/'+row['path']):
        if name in z.namelist():
            data=z.read(name)
            assert len(data)==row['bytes'] and sha(data)==row['sha256'],(name,'asset mismatch')
            return data
    raise KeyError(row['path'])
by_path={row['path']:row for row in manifest['required_assets']}
data_by_path={p:read_kit(kit,row) for p,row in by_path.items()}
base_meshes={}
for row in manifest['required_shells']:
    file=Path(row['path']).name;k=next(k for k,v in modules.items() if v==file)
    data=shell.read('base/'+file)
    assert sha(data)==row['sha256']==pins[row['path']] and len(data)==row['bytes']
    j,parts=glb(data)
    assert j['materials'][2]['name']=='WH warm ivory Deco wall'
    base_meshes[k]=(np.concatenate([t for _,t in parts]),np.concatenate([np.repeat(m,len(t)) for m,t in parts]))
existing=json.loads((ROOT/'WallDecorAssetManifest.json').read_text())
old_boxes=[(p['id'],*transformed(p['shell_xyz'],p['yaw'],*p['bounds'])) for p in existing['placements']]

shared=manifest['required_shared_frame_textures']
extra=zipfile.ZipFile(args.shared_frame_fixture) if args.shared_frame_fixture else kit
for row in shared:
    assert row['sha256']==pins[row['path']]
    data_by_path[row['path']]=read_kit(extra,row)
expanded=json.loads(args.expanded_decor.read_text())
assert expanded['release_base']==manifest['release_base'] and len(expanded['mounts'])==21
old_boxes += [(p['label'],*p['world_aabb_shell']) for p in expanded['mounts']]

results=[];refs=set()
for s in manifest['mounts']:
    n=np.array(s['wall_normal']);center=np.array(s['shell_xyz']);yaw=s['yaw_rad'];tangent=np.cross([0,1,0],n)
    j,parts=glb(data_by_path[s['asset']]);mt=np.concatenate([t for _,t in parts]);lo,hi=mt.min((0,1)),mt.max((0,1))
    assert np.allclose([lo,hi],s['local_bounds'],atol=1e-7) and len(mt)==s['triangles']
    for im in j['images']:
        uri=posixpath.normpath(posixpath.join(posixpath.dirname(s['asset']),im['uri']))
        assert uri in data_by_path,uri;refs.add(uri)
    tri,mats=base_meshes[s['module']];hits=[]
    for sx in np.linspace(lo[0],hi[0],15):
        for sy in np.linspace(lo[1],hi[1],17):
            ori=center+sx*tangent+[0,sy,0]+n*.4
            d=ray_hits(tri,ori,-n);i=np.argmin(d)
            assert np.isfinite(d[i]) and mats[i]==2,(s['label'],sx,sy)
            g=tri[i];normal=np.cross(g[1]-g[0],g[2]-g[0]);normal/=np.linalg.norm(normal)
            assert normal@n>.999,(s['label'],'wall normal mismatch')
            hits.append(float((ori-d[i]*n)@n))
    off=float(center@n)-float(np.mean(hits));variance=float(np.ptp(hits))
    assert abs(off-.002)<.0001 and variance<.0001,(s['label'],off,variance)
    box=transformed(center,yaw,lo,hi)
    distance,label=min((gap(*box,*b),name) for name,*b in old_boxes)
    assert distance>.32 and off+hi[2]<.07,(s['label'],label,distance)
    results.append((s['label'],*box))
    print(s['label'],len(hits),'rays; offset',round(off,6),'gap',round(distance,4))
for i,(name,*box) in enumerate(results):
    for other,*box2 in results[i+1:]:assert gap(*box,*box2)>.32,(name,other)
assert refs=={p for p in data_by_path if p.endswith('.png')}
args.out.write_text(json.dumps(manifest,indent=2)+'\n')
print('PASS',len(results),'unchanged mounts;',255*len(results),'full footprint rays; exact loaded shells, textures, normal, rear offset and spacing')
