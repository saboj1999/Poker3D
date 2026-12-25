import copy, hashlib, json, pathlib, struct, sys
src,out=map(pathlib.Path,sys.argv[1:])
rel=pathlib.Path('assets/models/white-house-interior')
oldcarpet='../../textures/wh-bordeaux-bordeaux-carpet.png'
carpet='../../textures/wh-v021-wh-bordeaux-woven-carpet.png'
runner='../../textures/wh-v021-wh-burgundy-stair-runner.png'
targets={
 'white-house-interior-caldera.glb':(7,'WH Bordeaux woven carpet',oldcarpet),
 'white-house-lower-shell-caldera.glb':(6,'WH Bordeaux woven carpet',carpet),
 'white-house-upper-east-caldera.glb':(5,'WH Bordeaux woven carpet',carpet),
 'white-house-upper-west-caldera.glb':(5,'WH Bordeaux woven carpet',carpet),
 'white-house-grand-stair-caldera.glb':(5,'WH burgundy stair runner',runner),
}
ext='KHR_materials_specular'
records=[]
for name,(slot,expected,uri) in targets.items():
 rp=rel/name;a=(src/rp).read_bytes()
 mg,v,total,n,tag=struct.unpack_from('<4sIII4s',a)
 assert (mg,v,total,tag)==(b'glTF',2,len(a),b'JSON')
 old=json.loads(a[20:20+n]); j=copy.deepcopy(old)
 m=j['materials'][slot]
 assert m['name']==expected
 tex=m['pbrMetallicRoughness']['baseColorTexture']['index']
 assert j['images'][j['textures'][tex]['source']]['uri']==uri
 count=sum(x.get('material')==slot for mesh in j['meshes'] for x in mesh['primitives'])
 assert count==1
 assert ext not in m.get('extensions',{})
 m.setdefault('extensions',{})[ext]={'specularFactor':0.0,'specularColorFactor':[0.0,0.0,0.0]}
 used=j.setdefault('extensionsUsed',[])
 assert ext not in used
 used.append(ext)
 data=json.dumps(j,ensure_ascii=False,separators=(',',':')).encode()
 data+=b' '*((-len(data))%4)
 body=a[20+n:]
 b=struct.pack('<4sIII4s',b'glTF',2,20+len(data)+len(body),len(data),b'JSON')+data+body
 assert b[20+len(data):]==body
 undo=copy.deepcopy(j); undo['materials'][slot]['extensions'].pop(ext)
 if 'extensions' not in old['materials'][slot]:undo['materials'][slot].pop('extensions')
 undo['extensionsUsed'].remove(ext)
 if 'extensionsUsed' not in old:undo.pop('extensionsUsed')
 assert undo==old
 p=out/'overlay'/rp;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
 records.append(dict(asset=rp.as_posix(),material_index=slot,name=expected,diffuse_uri=uri,primitive_count=count,before_sha256=hashlib.sha256(a).hexdigest(),after_sha256=hashlib.sha256(b).hexdigest(),binary_chunk_sha256=hashlib.sha256(body).hexdigest()))
(out/'manifest.json').write_text(json.dumps(records,indent=2)+'\n')
print('5 exact named carpet IDs; only KHR_materials_specular metadata changed; binary chunks untouched.')
