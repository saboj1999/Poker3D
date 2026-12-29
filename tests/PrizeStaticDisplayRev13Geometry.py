import numpy as np,struct,json,zipfile,hashlib,sys
from pathlib import Path
archive=Path(sys.argv[1]);root=Path(__file__).resolve().parents[1]; manifest=json.loads((root/'tools/PrizeStaticDisplayV001Runtime.json').read_text())
with zipfile.ZipFile(archive) as z: b=z.read('Poker3D/assets/models/white-house-interior/white-house-lower-shell-bar-niche-v004-caldera.glb')
baseline=manifest['required_baseline'][1];assert len(b)==baseline['bytes'] and hashlib.sha256(b).hexdigest()==baseline['sha256']; print('shell',len(b),hashlib.sha256(b).hexdigest());n=struct.unpack_from('<I',b,12)[0];s=json.loads(b[20:20+n]);raw=b[28+n:]
def acc(i):
 a=s['accessors'][i];v=s['bufferViews'][a['bufferView']];dim={'VEC3':3,'VEC2':2,'VEC4':4,'SCALAR':1}[a['type']];dt=np.dtype({5126:'<f4',5125:'<u4',5123:'<u2',5121:'u1'}[a['componentType']]);return np.ndarray((a['count'],dim),dtype=dt,buffer=raw,offset=v.get('byteOffset',0)+a.get('byteOffset',0),strides=(v.get('byteStride',dim*dt.itemsize),dt.itemsize)).copy()
assert len(s['nodes'])==len(s['meshes'])==1 and not set(s['nodes'][0])&{'matrix','translation','scale','rotation'}
tri=np.concatenate([acc(p['attributes']['POSITION'])[acc(p['indices']).reshape(-1,3)] for p in s['meshes'][0]['primitives']])+np.array([4,0,8])
origin=np.array([-14.2730326,0,2.1198959]); normal=np.array([.8741572761,0,-.4856429312]); tangent=np.array([.4856429312,0,.8741572761]); direction=-normal
v0=tri[:,0];e1=tri[:,1]-v0;e2=tri[:,2]-v0;h=np.cross(direction,e2);a=np.einsum('ij,ij->i',e1,h);f=np.divide(1,a,out=np.zeros_like(a),where=np.abs(a)>1e-8)
for label,p in [('left',[-13.1641312,1.89,6.2512907]),('right',[-12.3871021,1.89,7.6499423])]:
 p=np.array(p); depths=[]
 for x in np.linspace(-.70,.70,7):
  for y in np.linspace(-.48,.48,7):
   q=p+tangent*x+np.array([0,y,0])+.06*normal
   v=q-v0;u=f*np.einsum('ij,ij->i',v,h);cross=np.cross(v,e1);t=f*np.einsum('ij,ij->i',e2,cross);w=f*np.dot(cross,direction)
   ok=(np.abs(a)>1e-8)&(u>=-1e-6)&(w>=-1e-6)&(u+w<=1.000001)&(t>=0)&(t<.2)
   assert np.any(ok),(label,x,y)
   hit=q+min(t[ok])*direction;depths.append(np.dot(hit-origin,normal))
 print(label,'49 panel wall support rays',min(depths),max(depths),'center local',np.dot(p-origin,tangent),np.dot(p-origin,normal),'max abs original plane drift',max(abs(d+1.040054) for d in depths))
 assert max(abs(d+1.040054) for d in depths)<.0001
print('Current Rev13 wall plane validated at both exact approved mounts')
