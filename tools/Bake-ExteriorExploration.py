"""Bake a conservative 2D surface/clearance map from a baked, static GLB scene."""
import sys,struct,json,hashlib,math,array
from pathlib import Path
src,dst=map(Path,sys.argv[1:])
glb=src.read_bytes()
n,k=struct.unpack_from('<I4s',glb,12);assert k==b'JSON'
m,k=struct.unpack_from('<I4s',glb,20+n);assert k==b'BIN\0'
doc=json.loads(glb[20:20+n]);raw=glb[28+n:28+n+m]
assert all(not {'matrix','translation','rotation','scale'}&x.keys() for x in doc['nodes'] if 'mesh' in x)
S=.40
X=-452.
Z=-116.
W,H=2260,805 # +452x,+206z, past all authored ground edges.
R=.30 # physical player .20m plus conservative grid margin.
NONE=-32768
ground=array.array('h',[NONE])*(W*H)
solid=bytearray(W*H)
# The backdrop/building/cars are not candidate support surfaces. Their
# genuine ground-intersecting solid geometry is processed separately.
FLOORS={0,1,18,20,29,30,35,38,41,49,50,51,58}
# Pure decorative/semitransparent overlays do not become new obstacles.
GHOST={1,14,39,40,41,42,44,45,46,47,48,54,55,59,62,63}
# Retain physical cover incl. stone/podium, center fountain, trees, car
# body, building façades and actual new railway support structure.
def acc(i,fmt):
 a=doc['accessors'][i];v=doc['bufferViews'][a['bufferView']]
 o=v.get('byteOffset',0)+a.get('byteOffset',0); stride=v.get('byteStride',struct.calcsize(fmt))
 return [struct.unpack_from(fmt,raw,o+q*stride) for q in range(a['count'])]
def triangles():
 for node in doc['nodes']:
  if 'mesh' not in node: continue
  for p in doc['meshes'][node['mesh']]['primitives']:
   v=acc(p['attributes']['POSITION'],'<fff')
   k=p['indices']; ix=[a[0] for a in acc(k,{5121:'<B',5123:'<H',5125:'<I'}[doc['accessors'][k]['componentType']])]
   yield from ((p['material'],(v[ix[j]],v[ix[j+1]],v[ix[j+2]])) for j in range(0,len(ix),3))
def cells(x0,x1,z0,z1):
 for j in range(max(0,int(math.floor((z0-Z)/S))),min(H,1+int(math.floor((z1-Z)/S)))):
  z=Z+(j+.5)*S;base=j*W
  for i in range(max(0,int(math.floor((x0-X)/S))),min(W,1+int(math.floor((x1-X)/S)))):
   yield base+i,X+(i+.5)*S,z
def segmentDist2(x,z,ax,az,bx,bz):
 dx,dz=bx-ax,bz-az; r=dx*dx+dz*dz
 t=max(0.,min(1.,((x-ax)*dx+(z-az)*dz)/r)) if r>1e-10 else 0.
 return (x-ax-t*dx)**2+(z-az-t*dz)**2
all_tris=list(triangles())
for mat,tri in all_tris:
 if mat not in FLOORS: continue
 (ax,ay,az),(bx,by,bz),(cx,cy,cz)=tri
 lo,hi=min(ay,by,cy),max(ay,by,cy)
 if hi<-.35 or lo>2.55: continue
 det=(bz-cz)*(ax-cx)+(cx-bx)*(az-cz)
 # A projected upward surface. Do not accidentally use fascia, underside,
 # roofs, vehicle bodies, or non-walkable steep triangles.
 if det>=-1.e-9: continue
 dx=((by-ay)*(cz-az)-(bz-az)*(cy-ay))
 dz=((bx-ax)*(cy-ay)-(by-ay)*(cx-ax))
 if math.hypot(dx,dz)>.67*(-det): continue
 for i,x,z in cells(min(ax,bx,cx),max(ax,bx,cx),min(az,bz,cz),max(az,bz,cz)):
  a=((bz-cz)*(x-cx)+(cx-bx)*(z-cz))/det
  b=((cz-az)*(x-cx)+(ax-cx)*(z-cz))/det
  if a>=-1e-8 and b>=-1e-8 and a+b<=1.00000001:
   h=a*ay+b*by+(1-a-b)*cy
   if -.15<=h<=2.55: ground[i]=max(ground[i],round(h*100))
for mat,tri in all_tris:
 if mat in GHOST: continue
 xs,ys,zs=zip(*tri)
 ylo,yhi=min(ys),max(ys)
 if yhi<.16 or ylo>4.10 or yhi-ylo<.05:continue
 (ax,ay,az),(bx,by,bz),(cx,cy,cz)=tri
 n=abs((bz-az)*(cx-ax)-(bx-ax)*(cz-az))
 dx=((by-ay)*(cz-az)-(bz-az)*(cy-ay))
 dz=((bx-ax)*(cy-ay)-(by-ay)*(cx-ax))
 if mat in FLOORS and math.hypot(dx,dz)<=.67*n: continue
 edges=list(zip(tri,(tri[1],tri[2],tri[0])))
 for i,x,z in cells(min(xs)-R,max(xs)+R,min(zs)-R,max(zs)+R):
  if solid[i] or ground[i]==NONE:continue
  floor=ground[i]*.01
  # Low transition faces of ordinary ground (e.g. the 34cm plaza/
  # boulevard seam) are curb risers, not torso-height solid walls.
  toe=.39 if mat in FLOORS else .23
  for y in (floor+toe,floor+.72,floor+1.26,floor+1.53):
   if not ylo<y<yhi: continue
   points=[]
   for a,b in edges:
    if a[1]<=y<b[1] or b[1]<=y<a[1]:
      f=(y-a[1])/(b[1]-a[1]); points.append((a[0]+f*(b[0]-a[0]),a[2]+f*(b[2]-a[2])))
   if len(points)==2 and segmentDist2(x,z,*points[0],*points[1])<=R*R:
    solid[i]=1;break
def index(x,z):
 i=int(math.floor((x-X)/S));j=int(math.floor((z-Z)/S));return (j*W+i if 0<=i<W and 0<=j<H else None)
riser=[(x,z,ground[index(x,z)],bool(solid[index(x,z)])) for x,z in ((0,22),(0,25),(0,27),(0,50),(0,70),(-10,22),(10,22),(-20,22),(20,22),(-42,100),(46,120),(0,200),(0,-50),(0,-80),(-9,25),(9,25),(0,7.36))]
print('Fixture coordinates',riser)
rows=[0];runs=[]
for r in range(H):
 c=0
 while c<W:
  i=r*W+c
  h=ground[i]; state=solid[i]; end=c+1
  if h==NONE:c=end;continue
  while end<W and ground[r*W+end]==h and solid[r*W+end]==state:end+=1
  runs.append((c,end,h,int(state)))
  c=end
 rows.append(len(runs))
assert len(runs)<65535 and sum(x!=NONE for x in ground)>150000
text=f'''// Ground/solid bake for corrected OmniCare exterior SHA256 {hashlib.sha256(glb).hexdigest()}.
inline constexpr float atlasMinX={X:.2f}f,atlasMinZ={Z:.2f}f,atlasStep={S:.2f}f;
inline constexpr unsigned atlasWidth={W},atlasHeight={H};
inline constexpr unsigned short atlasRows[]={{{",".join(map(str,rows))}}};
struct ExteriorRun {{unsigned short begin,end; short heightCm; bool solid;}};
inline constexpr ExteriorRun atlasRuns[]={{
'''
text+='\n'.join(','.join('{%d,%d,%d,%s}'%(a,b,h,'true' if v else 'false') for a,b,h,v in runs[i:i+12])+',' for i in range(0,len(runs),12))+'\n};\n'
dst.write_text(text,encoding='utf8',newline='\n')
print('Baked',len(all_tris),'triangles;',sum(x!=NONE for x in ground),'support cells;',sum(solid),'blocked cells;',len(runs),'runs.')
