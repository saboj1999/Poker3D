"""Caldera v003 pinball compatibility bake; exact artist GLBs remain unmodified."""
import copy
import json
import math
import struct
from pathlib import PurePosixPath

SOURCE="assets/models/pinball-midnight-express-v003"
DERIVED="assets/models/pinball-midnight-express-v003-baked"
MANIFEST="PinballMidnightV003BakedAssets.json"

def transform_file(blob):
    def need(ok,message):
        if not ok: raise ValueError("Unsupported v003 GLB: "+message)
    need(len(blob)>=28 and struct.unpack_from("<4sII",blob)==(b"glTF",2,len(blob)),"header")
    ns,t=struct.unpack_from("<I4s",blob,12)
    need(t==b"JSON" and ns%4==0 and 28+ns<=len(blob),"JSON chunk")
    nb,t=struct.unpack_from("<I4s",blob,20+ns)
    need(t==b"BIN\0" and 28+ns+nb==len(blob),"BIN chunk")
    doc=json.loads(blob[20:20+ns])
    data=bytearray(blob[28+ns:])
    need(len(doc["buffers"])==1 and "uri" not in doc["buffers"][0] and
         doc["buffers"][0]["byteLength"]<=len(data),"embedded buffer")
    nodes=doc["nodes"]; access=doc["accessors"]; views=doc["bufferViews"]; meshes=doc["meshes"]
    default=doc.get("scene",0)
    need(len(doc["scenes"])==1 and default==0 and sorted(doc["scenes"][0]["nodes"])==list(range(len(nodes)))
         and not doc.get("animations") and not doc.get("skins"),"non-static scene")
    changed=False
    for n in nodes:
        need("mesh" in n and not any(k in n for k in ("matrix","children","skin","weights"))
             and n.get("scale",[1,1,1])==[1,1,1],"non-flat/rigged/matrix/scale node")
        q=n.pop("rotation",[0.,0.,0.,1.]); t=n.pop("translation",[0.,0.,0.]); n.pop("scale",None)
        need(len(q)==4 and len(t)==3 and all(math.isfinite(x) for x in q+t),"bad transform")
        if q==[0.,0.,0.,1.] and t==[0.,0.,0.]:continue
        length=math.sqrt(sum(x*x for x in q))
        need(abs(length-1.)<1e-4,"rotation magnitude")
        q=[x/length for x in q]; qx,qy,qz,qw=q
        mesh=copy.deepcopy(meshes[n["mesh"]])
        need(not mesh.get("weights"),"weighted mesh")
        for p in mesh["primitives"]:
            need(not p.get("targets") and p.get("mode",4)==4 and "POSITION" in p["attributes"],"non-triangle/morph mesh")
            for semantic in ("POSITION","NORMAL","TANGENT"):
                attrs=p["attributes"]
                if semantic not in attrs:continue
                old=access[attrs[semantic]]; old_view=views[old["bufferView"]]
                count=4 if semantic=="TANGENT" else 3
                need(old["componentType"]==5126 and old["type"]==f"VEC{count}" and not old.get("normalized")
                     and "sparse" not in old and old_view["buffer"]==0,"attribute storage")
                stride=old_view.get("byteStride",4*count)
                off=old_view.get("byteOffset",0)+old.get("byteOffset",0)
                limit=old_view.get("byteOffset",0)+old_view["byteLength"]
                need(old["count"]>0 and stride>=4*count and off>=0 and
                     off+(old["count"]-1)*stride+4*count<=min(limit,len(data)),"attribute bounds")
                dst=len(data)
                values=[]
                for i in range(old["count"]):
                    vals=struct.unpack_from(f"<{count}f",data,off+i*stride)
                    x,y,z=vals[:3]
                    ax=2*(qy*z-qz*y); ay=2*(qz*x-qx*z); az=2*(qx*y-qy*x)
                    v=(x+qw*ax+qy*az-qz*ay,y+qw*ay+qz*ax-qx*az,z+qw*az+qx*ay-qy*ax)
                    if semantic=="POSITION":v=tuple(v[i]+t[i] for i in range(3))
                    packed=struct.pack(f"<{count}f",*(v+vals[3:]))
                    data.extend(packed)
                    values.append(struct.unpack(f"<{count}f",packed))
                new={k:v for k,v in old.items() if k not in ("bufferView","byteOffset","min","max")}
                new.update(bufferView=len(views),byteOffset=0)
                if semantic=="POSITION" or "min" in old:
                    new["min"]=[min(v[i] for v in values) for i in range(count)]
                if semantic=="POSITION" or "max" in old:
                    new["max"]=[max(v[i] for v in values) for i in range(count)]
                views.append(dict(buffer=0,byteOffset=dst,byteLength=len(data)-dst,target=34962))
                attrs[semantic]=len(access);access.append(new)
        n["mesh"]=len(meshes);meshes.append(mesh)
        changed=True
    if not changed:return blob
    # Compact only JSON mesh references; retain source index/UV/material data unchanged.
    selected=sorted({n["mesh"] for n in nodes})
    mapping={old:new for new,old in enumerate(selected)}
    doc["meshes"]=[meshes[i] for i in selected]
    for n in nodes:n["mesh"]=mapping[n["mesh"]]
    doc["buffers"][0]["byteLength"]=len(data)
    raw=json.dumps(doc,separators=(",",":"),ensure_ascii=True,allow_nan=False).encode("ascii")
    raw+=b" "*((-len(raw))%4)
    return (struct.pack("<4sII",b"glTF",2,28+len(raw)+len(data))+
            struct.pack("<I4s",len(raw),b"JSON")+raw+struct.pack("<I4s",len(data),b"BIN\0")+data)

def derive(payload):
    matching={path:blob for path,blob in payload.items()
              if path.startswith(SOURCE+"/") and path.endswith(".glb")}
    if len(matching)!=36:raise ValueError("Exact v003 geometry set required")
    return {DERIVED+"/"+PurePosixPath(p).name:transform_file(b) for p,b in sorted(matching.items())}
