"""Compose the approved overlays and verify the full authoritative floor bake."""
from pathlib import Path
from zipfile import ZipFile
import argparse, hashlib, json, re, struct

EAST='white-house-upper-east-caldera.glb'
WEST='white-house-upper-west-caldera.glb'
DECK='white-house-balcony-deck-caldera.glb'
DIR='assets/models/white-house-interior/'
ORIGINAL=('4c4913a1db9be828f4a7fc2494b39c57713ed5fda03e6574e8610bea3ea6a857','bf0f61ba809afa13235cb1a76663ba0e8f94841118e28f5b7746b72ecf7a9872','608eb181b3e14131a37330c5e5f7714a90a3d5011abb67a9cc1b8a73e6c5295b')
SEAM=('7f8b5ad5b3004a00f335b85e6fc712077fe16ddf2b8f6d6561a2d3188b82a52a','7233280b7766d6ff8beafa02b7104a862b36e42aba7dc472f5756392a722cb74')
WALL=('221f96c0253e47b6e804013f66b493edd3dbb22f302864d7658f6146f78521ba','da2bba0e4d8444942bbd53ecbf564b997332b55a913e12b58006bb2598c193f7')
SEAM_ZIP='ab8cf273e34839f42632b3d0945973b9831a233c1bd6e57a499022ebd01b1841'
WALL_ZIP='acedcdf4e0b3736911ef16d30afe0ca4917b7d533565662ab3d77059e615f80b'
WIDTH,HEIGHT,STEP,X0,Z0=1250,800,.08,-50.,-46.04
XS=[X0+STEP*(i+.5) for i in range(WIDTH)]
ZS=[Z0+STEP*(i+.5) for i in range(HEIGHT)]
def sha(data):return hashlib.sha256(data).hexdigest()
def checked(z,name,digest):
    if z.namelist().count(name)!=1:raise ValueError('missing or duplicate '+name)
    b=z.read(name)
    if sha(b)!=digest:raise ValueError('unexpected SHA for '+name)
    return b
def parse(b):
    magic,ver,length,n,t=struct.unpack_from('<5I',b)
    if (magic,ver,length,t)!=(0x46546c67,2,len(b),0x4e4f534a):raise ValueError('invalid GLB header')
    bl,bt=struct.unpack_from('<2I',b,20+n)
    if bt!=0x004e4942 or bl!=len(b)-(28+n):raise ValueError('invalid GLB BIN chunk')
    j=json.loads(b[20:20+n]);payload=b[28+n:]
    if j['buffers']!=[{'byteLength':len(payload)}]:raise ValueError('unsupported GLB buffer')
    return j,payload
def encode(j,b):
    js=json.dumps(j,ensure_ascii=True,separators=(',',':'),allow_nan=False).encode('ascii')
    js+=b' '*((-len(js))%4)
    return struct.pack('<5I',0x46546c67,2,28+len(js)+len(b),len(js),0x4e4f534a)+js+struct.pack('<2I',len(b),0x004e4942)+b
def check(ok,message):
    if not ok:raise ValueError(message)
def compose(original,seam,wall):
    jo,bo=parse(original);js,bs=parse(seam);jw,bw=parse(wall)
    check(len(bo)==len(bs) and bw.startswith(bo),'wall edited baseline BIN before seam transplant')
    check(js.keys()==jo.keys() and all(jo[k]==js[k] for k in jo if k!='accessors'),'seam changed non-accessor JSON')
    for k in ('accessors','bufferViews','nodes'):
        check(jw[k][:len(jo[k])]==jo[k],'wall reordered baseline '+k)
    po=jo['meshes'][0]['primitives']
    pw=jw['meshes'][0]['primitives']
    check(pw[:len(po)]==po and len(pw)>len(po),'wall did not append primitives losslessly')
    allowed={a:key for p in po for key,a in p['attributes'].items() if key in ('POSITION','TEXCOORD_0')}
    changed_meta=[]
    for i,(a,b) in enumerate(zip(jo['accessors'],js['accessors'],strict=True)):
        if a==b:continue
        check(i in allowed and a.keys()==b.keys() and all(a[k]==b[k] for k in a if k not in ('min','max')),'unexpected seam accessor changes')
        jw['accessors'][i]=b
        changed_meta.append(i)
    dif=[i for i,(a,b) in enumerate(zip(bo,bs,strict=True)) if a!=b]
    owners={i:[off for off in dif if v.get('byteOffset',0)<=off<v.get('byteOffset',0)+v['byteLength']]
            for i,a in enumerate(jo['accessors']) for v in [jo['bufferViews'][a['bufferView']]]}
    changed={i for i,offsets in owners.items() if offsets}
    check(len(dif)==48 and len(changed)==3 and set(changed_meta)<=changed,'tail/metadata seam change mismatch')
    check(sorted(allowed.get(i) or '' for i in changed)==['POSITION','POSITION','TEXCOORD_0'] and
          all(len(owners[i])==16 for i in changed) and sum(map(len,owners.values()))==48,'unexpected seam BIN edit')
    composed=encode(jw,bs+bw[len(bo):])
    jr,br=parse(composed)
    check(jr==jw and br[:len(bs)]==bs and br[len(bs):]==bw[len(bo):],'composition did not preserve exact inputs')
    return composed, {'baseline_sha256':sha(original),'seam_sha256':sha(seam),'wall_sha256':sha(wall),
        'combined_sha256':sha(composed),'bytes':len(composed),'seam_changed_bin_bytes':len(dif),
        'seam_accessors':sorted(changed),'seam_accessor_bound_edits':changed_meta,
        'unchanged_appended_wall_bin_bytes':len(bw)-len(bo),'appended_wall_primitives':len(pw)-len(po)}

def triangles(blob):
    j,buf=parse(blob)
    check(len(j['nodes'])==len(j['meshes'])==1 and not set(j['nodes'][0])&{'matrix','translation','rotation','scale'},'unexpected transforms')
    def read(i):
        a=j['accessors'][i];v=j['bufferViews'][a['bufferView']]
        dim={'SCALAR':1,'VEC3':3}[a['type']]
        fmt='<'+{5126:'f',5123:'H',5125:'I'}[a['componentType']]*dim
        stride=struct.calcsize(fmt);offset=v.get('byteOffset',0)+a.get('byteOffset',0)
        check(v.get('byteStride',stride)==stride,'unexpected interleaved vertex')
        return list(struct.iter_unpack(fmt,buf[offset:offset+a['count']*stride]))
    for p in j['meshes'][0]['primitives']:
        check(p.get('mode',4)==4,'unexpected primitive mode')
        pos=read(p['attributes']['POSITION']);ind=read(p['indices'])
        for i in range(0,len(ind),3):
            a,b,c=(pos[q[0]] for q in ind[i:i+3])
            h=[a[1],b[1],c[1]]
            signed=(b[0]-a[0])*(c[2]-a[2])-(b[2]-a[2])*(c[0]-a[0])
            if max(h)-min(h)<.0001 and abs(sum(h)/3-5.44)<.001 and abs(signed)>1e-8:
                yield (a[0],a[2]),(b[0],b[2]),(c[0],c[2])
def bake(blobs,eps=8e-7):
    import math
    data=bytearray(WIDTH*HEIGHT)
    for blob in blobs:
        for a,b,c in triangles(blob):
            x0=max(0,math.floor((min(a[0],b[0],c[0])-X0)/STEP)-1)
            x1=min(WIDTH,math.floor((max(a[0],b[0],c[0])-X0)/STEP)+2)
            z0=max(0,math.floor((min(a[1],b[1],c[1])-Z0)/STEP)-1)
            z1=min(HEIGHT,math.floor((max(a[1],b[1],c[1])-Z0)/STEP)+2)
            ax,az=a;bx,bz=b;cx,cz=c
            u0,u1=bx-ax,bz-az;v0,v1=cx-bx,cz-bz;w0,w1=ax-cx,az-cz
            for row in range(z0,z1):
                z=ZS[row];f0=u0*(z-az);f1=v0*(z-bz);f2=w0*(z-cz)
                for col in range(x0,x1):
                    i=row*WIDTH+col
                    if data[i]:continue
                    x=XS[col]
                    t0=f0-u1*(x-ax);t1=f1-v1*(x-bx);t2=f2-w1*(x-cx)
                    if (t0>=-eps and t1>=-eps and t2>=-eps) or (t0<=eps and t1<=eps and t2<=eps):data[i]=1
    return data
def grid(source):
    rows=list(map(int,re.findall(r'\d+',re.search(r'deckRows\[\]=\{(.*?)\};',source,re.S)[1])))
    runs=[tuple(map(int,t)) for t in re.findall(r'\{(\d+),(\d+),(\d+)\}',re.search(r'deckRuns\[\]=\{(.*?)\};',source,re.S)[1])]
    check(len(rows)==HEIGHT+1,'wrong row count')
    out=bytearray(WIDTH*HEIGHT)
    for row in range(HEIGHT):
        for b,c,h in runs[rows[row]:rows[row+1]]:
            check(h==544 and 0<=b<c<=WIDTH,'invalid support row')
            out[row*WIDTH+b:row*WIDTH+c]=b'\x01'*(c-b)
    return out
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--released-baseline',type=Path,required=True)
    ap.add_argument('--seam-zip',type=Path,required=True)
    ap.add_argument('--wall-zip',type=Path,required=True)
    ap.add_argument('--old-grid',type=Path,required=True)
    ap.add_argument('--seam-grid',type=Path,required=True)
    ap.add_argument('--output',type=Path,required=True)
    a=ap.parse_args()
    check(sha(a.seam_zip.read_bytes())==SEAM_ZIP and sha(a.wall_zip.read_bytes())==WALL_ZIP,'approved overlay archive hash mismatch')
    with ZipFile(a.released_baseline) as base, ZipFile(a.seam_zip) as seams, ZipFile(a.wall_zip) as walls:
        paths=[DIR+n for n in (EAST,WEST)]
        original=[checked(base,'Poker3D/'+path,ORIGINAL[i]) for i,path in enumerate(paths+[DIR+DECK])]
        seam=[checked(seams,'caldera/'+path,SEAM[i]) for i,path in enumerate(paths)]
        wall=[checked(walls,path,WALL[i]) for i,path in enumerate(paths)]
    composed,proof=zip(*(compose(original[i],seam[i],wall[i]) for i in range(2)))
    old=grid(a.old_grid.read_text(encoding='utf-8'))
    new=grid(a.seam_grid.read_text(encoding='utf-8'))
    for eps in (5e-7,8e-7,1e-6):
        check(bake(original,eps)==old,'baseline raster did not reproduce')
    check(bake(seam+[original[2]])==new,'approved seam raster did not reproduce')
    check(bake(list(composed)+[original[2]])==new,'approved wall did not combine with existing seam grid')
    added=[divmod(i,WIDTH) for i,(x,y) in enumerate(zip(old,new)) if not x and y]
    gone=[divmod(i,WIDTH) for i,(x,y) in enumerate(zip(old,new)) if x and not y]
    check(set(added)=={(349,431),(349,818),(358,426),(358,823),(367,421),(367,828)} and not gone,'unexpected walkability delta')
    report={'baseline_cells':sum(old),'combined_cells':sum(new),'added_cells':added,'removed_cells':gone,
            'baseline_deck_sha256':ORIGINAL[2],'seam_archive_sha256':SEAM_ZIP,'wall_archive_sha256':WALL_ZIP,
            'wings':{path:item for path,item in zip(paths,proof)}}
    if a.output.exists():raise ValueError('output must be a new directory')
    for path,data in zip(paths,composed):
        dest=a.output/path
        dest.parent.mkdir(parents=True,exist_ok=True)
        dest.write_bytes(data)
    (a.output/'upper-wings-composition-receipt.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(report,indent=2))
if __name__=='__main__':main()
