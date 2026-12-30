"""Verify actual exact GLB leather cushion tops at all authored seat roots."""
from pathlib import Path
from zipfile import ZipFile
import hashlib,json,struct,sys
root=Path(__file__).resolve().parents[1]
archive=Path(sys.argv[1])
assert hashlib.sha256(archive.read_bytes()).hexdigest()=="50f0a049358f731122bc247e4a1f8b3a4b1f23e456bc1a1003c20bebb7f26393"
manifest=json.loads((root/"tools/BubbleMultiV003Manifest.json").read_text())
pins={v["path"]:v for v in manifest["required_files"]}
h=(root/"src/BubbleMultiSeatPose.h").read_text()
assert "cushionTop=.675f,sitRigHipBottom=.480f" in h and "*1.72f" in h and "-.95f" in h
n=0
with ZipFile(archive) as z:
 for name in ("crown","personal"):
  path=f"assets/models/bubble-multi-v001/wh-bubble-{name}-cabinet-caldera.glb"
  raw=z.read(path);assert hashlib.sha256(raw).hexdigest()==pins[path]["sha256"]
  size=struct.unpack_from("<I",raw,12)[0];d=json.loads(raw[20:20+size]);data=raw[28+size:]
  assert len(d["nodes"])==len(d["meshes"])==1 and "translation" not in d["nodes"][0] and "matrix" not in d["nodes"][0]
  def array(i):
   a=d["accessors"][i];v=d["bufferViews"][a["bufferView"]]
   code={5126:"f",5125:"I",5123:"H",5121:"B"}[a["componentType"]]
   count={"VEC3":3,"SCALAR":1}[a["type"]]
   fmt="<"+code*count;stride=v.get("byteStride",struct.calcsize(fmt));off=v.get("byteOffset",0)+a.get("byteOffset",0)
   return [struct.unpack_from(fmt,data,off+j*stride) for j in range(a["count"])]
  primitive=next(q for q in d["meshes"][0]["primitives"] if d["materials"][q["material"]]["name"].startswith("Oxblood leather"))
  vertices=array(primitive["attributes"]["POSITION"]);indices=array(primitive["indices"])
  def hits(x,z):
   out=[]
   for i in range(0,len(indices),3):
    a,b,c=[vertices[indices[j][0]] for j in (i,i+1,i+2)]
    dx,dz=b[0]-a[0],b[2]-a[2];ex,ez=c[0]-a[0],c[2]-a[2];det=dx*ez-dz*ex
    if abs(det)<1e-9:continue
    u=((x-a[0])*ez-(z-a[2])*ex)/det;v=(dx*(z-a[2])-dz*(x-a[0]))/det
    if u>=-1e-5 and v>=-1e-5 and u+v<=1.00001:out.append(round(a[1]+u*(b[1]-a[1])+v*(c[1]-a[1]),5))
   return sorted(set(out))
  centers=[(0,-1.72),(-1.72,0),(0,1.72),(1.72,0)] if name=="crown" else [(0,-.95)]
  for x,z0 in centers:
   for dx in (-.05,0,.05):
    for dz in (-.05,0,.05):
     assert hits(x+dx,z0+dz)==[.565,.675],(name,x,z0,dx,dz,hits(x+dx,z0+dz))
     n+=1
assert n==45
print("45 exact raw GLB leather cushion rays at five measured seats, top .675m, visual root .195m (existing Sit rig hip .480m) PASS")
