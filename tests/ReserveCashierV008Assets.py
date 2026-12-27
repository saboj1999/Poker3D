"""Verify exact external runtime asset set and glTF texture URI closure.
Run with approved full archive or combined authorized runtime root.
"""
import hashlib,json,math,struct,sys,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
rows=json.loads((root/'tools/ReserveCashierV008Runtime.json').read_text())
manifest={r['path']:r for r in rows}
assert len(rows)==len(manifest)==49
source=Path(sys.argv[1])
if source.is_file():
    z=zipfile.ZipFile(source);assert z.testzip() is None
    def read(p):return z.read('caldera/'+p)
else:
    def read(p):return (source/p).read_bytes()
for p,r in manifest.items():
    data=read(p);assert len(data)==r['bytes'] and hashlib.sha256(data).hexdigest()==r['sha256'],p
models=[p for p in manifest if p.endswith('.glb')]
assert len(models)==2
refs=set()
for model in models:
    data=read(model);size=struct.unpack_from('<I',data,12)[0];doc=json.loads(data[20:20+size])
    for image in doc.get('images',[]):
        import posixpath
        refs.add(posixpath.normpath(posixpath.join(posixpath.dirname(model),image['uri'])))
assert refs==set(manifest)-set(models),(refs-set(manifest),set(manifest)-set(models)-refs)
install=json.loads((root/'tools/LocalCasinoAssets-v0.1.0.json').read_text())
install={r['path']:r['sha256'] for r in install}
assert all(install[p]==r['sha256'] for p,r in manifest.items())
old='assets/models/reserve-cashier-upstairs/WH-reserve-cashier-upstairs-combined-v002-caldera.glb'
assert old not in install and old not in (root/'tools/PlaytestRuntimeAssets.ps1').read_text()
ps=(root/'tools/New-PlaytestZip.ps1').read_text()
assert 'POKER3D_RESERVE_CASHIER_V008' in ps and '$ReserveCashierV008' in ps and 'ReserveCashierV008Runtime.json' in ps and 'Reserve cashier ZIP entry hash mismatch' in ps
if len(sys.argv)>2:
    overlay=Path(sys.argv[2]); assert hashlib.sha256(overlay.read_bytes()).hexdigest()=="d139c3d6e8b67f262a71ce1ad725a3c8960b68b1b0f25d29e510d0699b77ac16"
    with zipfile.ZipFile(overlay) as delta:
        assert delta.testzip() is None
        new={p for p in delta.namelist() if p.startswith('assets/')}
        assert len(new)==13 and new.issubset(manifest)
        assert all(delta.read(p)==read(p) for p in new)
        assert len(set(manifest)-new)==36
# Verify actual door POSITION data with exact runtime transform, including
# non-origin vertices. Its world footprint remains within old closed guard.
door=next(p for p in models if 'staff-door' in p)
data=read(door);size=struct.unpack_from('<I',data,12)[0];doc=json.loads(data[20:20+size]);bin0=20+size+8
assert len(doc['nodes'])==1 and set(doc['nodes'][0])<={'mesh','name'}
world=[];c=math.cos(math.radians(170));s=math.sin(math.radians(170))
for prim in doc['meshes'][0]['primitives']:
    acc=doc['accessors'][prim['attributes']['POSITION']];view=doc['bufferViews'][acc['bufferView']]
    assert acc['componentType']==5126 and acc['type']=='VEC3'
    start=bin0+view.get('byteOffset',0)+acc.get('byteOffset',0)
    for i in range(acc['count']):
        x,y,z=struct.unpack_from('<fff',data,start+i*view.get('byteStride',12))
        world.append((-43.020+c*x+s*z,5.44+y,-15.480-s*x+c*z))
for low,high,index in [(-43.151,-42.905,0),(-15.473,-14.633,2)]:
    assert low<=min(v[index] for v in world) and max(v[index] for v in world)<=high
print('PASS exact 49 runtime paths/bytes/hashes, both GLB external image closures, installer and package pre/post guards')
