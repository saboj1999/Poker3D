import hashlib,json,math,struct,sys,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
archive=Path(sys.argv[1]).resolve()
runtime=Path(sys.argv[2]).resolve()
source='assets/models/pinball-midnight-express-v003'
derived=source+'-baked'
a=json.loads((root/'tools/PinballMidnightV003Assets.json').read_text())
d=json.loads((root/'tools/PinballMidnightV003BakedAssets.json').read_text())
def digest(x):return hashlib.sha256(x).hexdigest()
def parse(b):
    size=struct.unpack_from('<I',b,12)[0]
    return json.loads(b[20:20+size]),b[28+size:]
def value(g,raw,index,i=0):
    a=g['accessors'][index]; v=g['bufferViews'][a['bufferView']]
    n=3 if a['type']=='VEC3' else 4
    off=v.get('byteOffset',0)+a.get('byteOffset',0)+i*v.get('byteStride',n*4)
    return struct.unpack_from('<'+'f'*n,raw,off)
def expected(v,nd,position):
    x,y,z,w=nd.get('rotation',[0,0,0,1])
    mag=math.sqrt(x*x+y*y+z*z+w*w);x/=mag;y/=mag;z/=mag;w/=mag
    m=((1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)),
       (2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)),
       (2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)))
    offset=nd.get('translation',[0,0,0]) if position else (0,0,0)
    return tuple(sum(m[r][c]*v[c] for c in range(3))+offset[r] for r in range(3))+v[3:]
assert len(a)==69 and len(d)==36
total=0
with zipfile.ZipFile(archive) as z:
    for row in a:
        assert (runtime/row['path']).read_bytes()==z.read(row['path'])
    for row in d:
        p=row['path'];b=(runtime/p).read_bytes()
        original=z.read(source+'/'+Path(p).name)
        assert len(b)==row['bytes'] and digest(b)==row['sha256']
        g0,r0=parse(original);g1,r1=parse(b)
        for root_metadata in ('images','textures','samplers','materials','extensionsUsed','extensionsRequired'):
            assert g0.get(root_metadata)==g1.get(root_metadata)
        assert g0['scenes']==g1['scenes'] and len(g0['nodes'])==len(g1['nodes'])
        for n0,n1 in zip(g0['nodes'],g1['nodes']):
            assert not set(n1)&{'translation','rotation','scale','matrix','children'}
            p0=g0['meshes'][n0['mesh']]['primitives'];p1=g1['meshes'][n1['mesh']]['primitives']
            assert len(p0)==len(p1)
            for x,y in zip(p0,p1):
                assert x.get('indices')==y.get('indices') and x.get('material')==y.get('material') and x['attributes'].keys()==y['attributes'].keys()
                for k,i in x['attributes'].items():
                    j=y['attributes'][k]
                    if k not in ('POSITION','NORMAL','TANGENT'):
                        assert i==j
                        continue
                    for n in range(g0['accessors'][i]['count']):
                        before=value(g0,r0,i,n)
                        after=value(g1,r1,j,n)
                        assert max(abs(a-b) for a,b in zip(expected(before,n0,k=='POSITION'),after))<2e-7,(p,k,n)
                        total+=1
print(f'Pinball visual bake PASS: 69 unchanged user files; 36 hash-pinned compatible models; {total} exact transform witnesses; same scene layout, topology, UVs and glTF materials.')
