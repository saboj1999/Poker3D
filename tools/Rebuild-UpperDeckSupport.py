"""Rebuild the sole v031 upper-deck support bake from the exact physical floor meshes.

Usage: python tools/Rebuild-UpperDeckSupport.py BASE_DIR REPAIRED_DIR [--write]
BASE_DIR must contain original exact upper-east/west and balcony-deck GLBs.
REPAIRED_DIR contains the composed v032 wall + physical seam wing GLBs.
Requires numpy. No new collision layer. Baseline must regenerate bit-for-bit in
cell contents; fail closed if the actual repaired bake changes unrelated cells.
Treads, grade, rails, walls and ground data all remain byte-identical.
"""
import argparse, hashlib, json, re, struct
from pathlib import Path
import numpy as np
WIDTH,HEIGHT,STEP,X0,Z0=1250,800,.08,-50.,-46.04
# Calibrated point-in-triangle cross tolerance compensates source float32
# edge roundoff (not a distance expansion). 5e-7 through 1e-6 reproduce the
# original full deck bake exactly; use the midpoint 8e-7 consistently.
EPS=8e-7
NAMES=('white-house-upper-east-caldera.glb','white-house-upper-west-caldera.glb','white-house-balcony-deck-caldera.glb')
ORIGINAL_SHA=('4c4913a1db9be828f4a7fc2494b39c57713ed5fda03e6574e8610bea3ea6a857','bf0f61ba809afa13235cb1a76663ba0e8f94841118e28f5b7746b72ecf7a9872','608eb181b3e14131a37330c5e5f7714a90a3d5011abb67a9cc1b8a73e6c5295b')
REPAIRED_SHA=('8c21d59a83335beffe8878f136f49f2f67e579bfd50cb21e189547566588932a','005091aa4b7dc834be9467ff6633c5063b60baddf4d917f5698bfc27ca0a0cb8',ORIGINAL_SHA[2])
REPAIRED_FINISH_SHA=('24b7f1794eb4fc49fd1f34777e60e8e3dc28cb148bbc196bcff3291f140771d9','605e1e6d6de63bb232c219c1b367e8eb8457dbef20f68f617ea8954318ea3bb9',ORIGINAL_SHA[2])
def tris(b):
    n=struct.unpack_from('<I',b,12)[0];j=json.loads(b[20:20+n]);data=b[28+n:]
    assert len(j['nodes'])==1 and len(j['meshes'])==1
    assert not set(j['nodes'][0])&{'matrix','translation','rotation','scale'}
    def ac(i):
        a=j['accessors'][i];v=j['bufferViews'][a['bufferView']]
        dim={'SCALAR':1,'VEC3':3}[a['type']]
        typ=np.dtype({5126:'<f4',5123:'<u2',5125:'<u4'}[a['componentType']])
        assert v.get('byteStride',dim*typ.itemsize)==dim*typ.itemsize
        return np.frombuffer(data,dtype=typ,count=a['count']*dim,offset=v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,dim)
    for p in j['meshes'][0]['primitives']:
        assert p.get('mode',4)==4
        t=ac(p['attributes']['POSITION'])[ac(p['indices']).reshape(-1,3)]
        h=t[:,:,1];normal=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
        good=(np.ptp(h,axis=1)<.0001)&(abs(h.mean(1)-5.44)<.001)&(abs(normal[:,1])>1e-8)
        yield from t[good][:,:,[0,2]].astype(float)
def bake(blobs,eps=EPS):
    v=np.zeros((HEIGHT,WIDTH),bool)
    for blob in blobs:
        for a,b,c in tris(blob):
            mn=np.minimum(np.minimum(a,b),c);mx=np.maximum(np.maximum(a,b),c)
            x0,x1=np.clip(np.floor((np.array([mn[0],mx[0]])-X0)/STEP).astype(int)+np.array([-1,2]),0,WIDTH)
            z0,z1=np.clip(np.floor((np.array([mn[1],mx[1]])-Z0)/STEP).astype(int)+np.array([-1,2]),0,HEIGHT)
            X,Z=np.meshgrid(X0+STEP*(np.arange(x0,x1)+.5),Z0+STEP*(np.arange(z0,z1)+.5))
            p=np.stack((X,Z),axis=-1)
            cross=lambda u,v:u[0]*v[...,1]-u[1]*v[...,0]
            t1,t2,t3=cross(b-a,p-a),cross(c-b,p-b),cross(a-c,p-c)
            v[z0:z1,x0:x1]|=((t1>=-eps)&(t2>=-eps)&(t3>=-eps))|((t1<=eps)&(t2<=eps)&(t3<=eps))
    return v
def old_grid(text):
    rows=list(map(int,re.findall(r'\d+',re.search(r'deckRows\[\]=\{(.*?)\};',text,re.S)[1])))
    runs=[tuple(map(int,t)) for t in re.findall(r'\{(\d+),(\d+),(\d+)\}',re.search(r'deckRuns\[\]=\{(.*?)\};',text,re.S)[1])]
    g=np.zeros((HEIGHT,WIDTH),bool)
    for r in range(HEIGHT):
        for b,c,h in runs[rows[r]:rows[r+1]]:
            assert h==544;g[r,b:c]=True
    return g
def encode(g):
    rows=[0];runs=[]
    for row in g:
        transitions=np.flatnonzero(np.diff(np.r_[False,row,False]))
        for first,last in zip(transitions[::2],transitions[1::2]):runs.append(f'{{{first},{last},544}}')
        rows.append(len(runs))
    return 'inline constexpr unsigned deckRows[]={'+','.join(map(str,rows))+'};\ninline constexpr StairRun deckRuns[]={\n'+''.join(','.join(runs[i:i+16])+',\n' for i in range(0,len(runs),16))+'};'
def main():
    ap=argparse.ArgumentParser();ap.add_argument('base',type=Path);ap.add_argument('repaired',type=Path);ap.add_argument('--write',action='store_true');ap.add_argument('--grid',type=Path,default=Path('src/CasinoStairGrid.inl'));a=ap.parse_args()
    orig=[(a.base/n).read_bytes() for n in NAMES];updated=[(a.repaired/n).read_bytes() for n in NAMES[:2]]+[orig[2]]
    assert tuple(hashlib.sha256(b).hexdigest() for b in orig)==ORIGINAL_SHA
    assert tuple(hashlib.sha256(b).hexdigest() for b in updated) in (REPAIRED_SHA, REPAIRED_FINISH_SHA)
    source=a.grid.read_text();before=old_grid(source)
    for eps in [5e-7,EPS,1e-6]:
        assert np.array_equal(bake(orig,eps),before),f'original geometry bake mismatch at tolerance {eps}'
    after=bake(updated)
    removed=np.argwhere(before&~after);added=np.argwhere(after&~before)
    # This assertion is a regression gate, not input to the physical bake.
    assert not len(removed) and len(added)==6
    expected={(349,431),(349,818),(358,426),(358,823),(367,421),(367,828)}
    assert {tuple(x) for x in added}==expected
    print(f'Exact original full grid: {before.sum()} cells; corrected geometry: {after.sum()} cells, removed={len(removed)}, added={added.tolist()}')
    if a.write:
        m=re.search(r'inline constexpr unsigned deckRows\[\]=\{.*?\};\s*inline constexpr StairRun deckRuns\[\]=\{.*?\};',source,re.S)
        assert m
        new=source[:m.start()]+encode(after)+source[m.end():]
        assert np.array_equal(old_grid(new),after)
        a.grid.write_text(new)
if __name__=='__main__':main()
