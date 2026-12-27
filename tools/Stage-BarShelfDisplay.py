
import hashlib,io,json,posixpath,struct,sys,zipfile
from pathlib import Path
bundle=Path(sys.argv[1]); root=Path(sys.argv[2])
select={
 "White-House-Guest-Beers-v003-REVIEW.zip":("red-heavy","coarse-light"),
 "White-House-Bottles-v006-CLOSURES-REVIEW.zip":("wh-beer-amber","gilded-ember"),
}
def digest(p):return hashlib.sha256(p).hexdigest()
files={}; models={}
with zipfile.ZipFile(bundle) as outer:
 for name, ids in select.items():
  z=zipfile.ZipFile(io.BytesIO(outer.read(name)))
  for id in ids:
   filename="caldera/assets/models/bottles/"+id+"-caldera-frosted.glb"
   data=z.read(filename)
   assert data[:4]==b'glTF' and len(data)==struct.unpack_from('<I',data,8)[0]
   j=json.loads(data[20:20+struct.unpack_from('<I',data,12)[0]])
   assert all(m.get('alphaMode','OPAQUE')=='OPAQUE' for m in j['materials'])
   assert not any(k in filename for k in ('-open-','-cap-','-stopper-','-wire-','-cork-','-foil-'))
   deps=[posixpath.normpath(posixpath.join(posixpath.dirname(filename),i['uri'])) for i in j['images']]
   models[id]={"model":filename.removeprefix("caldera/"),"bundle":name,"material_mode":"OPAQUE",
               "textures":[p.removeprefix("caldera/") for p in deps]}
   for f in [filename,*deps]:
    assert f.startswith('caldera/assets/') and '..' not in f.split('/')
    path=f.removeprefix('caldera/'); b=z.read(f)
    result={"bytes":len(b),"sha256":digest(b)}
    if path in files:
     assert files[path]==result
    else:
     files[path]=result
     out=root/path
     if out.exists():assert out.read_bytes()==b
     else:out.parent.mkdir(parents=True,exist_ok=True);out.write_bytes(b)
report={"bundle_sha256":digest(bundle.read_bytes()),"models":models,"files":files}
print(json.dumps(report,indent=2,sort_keys=True))
