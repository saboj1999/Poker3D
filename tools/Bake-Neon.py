import bpy,json,sys,struct,pathlib,zipfile,hashlib,array,math
p=pathlib.Path(sys.argv[-2]); downloads=pathlib.Path(sys.argv[-1])
p.mkdir(parents=True,exist_ok=True)
inputs=[
 ('love','For-the-Love-of-the-Game-Neon-v002-Developer.zip','for-love-of-game-neon.glb'),
 ('jackpot','Jackpot-Neon-v002-Developer.zip','jackpot-neon.glb'),
 ('white-house','White-House-Neon-v003-Developer.zip','white-house-neon.glb')]
reports=[]
for key,archive,model in inputs:
 raw=zipfile.ZipFile(downloads/archive).read('exports/'+model)
 glb=p/model;glb.write_bytes(raw)
 n=struct.unpack_from('<I',raw,12)[0]; data=json.loads(raw[20:20+n]); mat_src={m['name']:m for m in data['materials']}
 bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=str(glb))
 ps=[]; ns=[]; cols=[]; fs=[]; names={}; luminous={}
 for o in bpy.context.scene.objects:
  if o.type!='MESH':continue
  m=o.data; m.calc_loop_triangles()
  normalmat=o.matrix_world.to_3x3().inverted().transposed()
  flip=o.matrix_world.to_3x3().determinant()<0
  def local(v):return (float(v.x),float(v.z),float(-v.y))
  bycorner={}
  for t in m.loop_triangles:
   label=m.materials[t.material_index].name
   material=mat_src[label]
   src=material.get('emissiveFactor',(0,0,0))
   if max(src)>0:
    strength=material.get('extensions',{}).get('KHR_materials_emissive_strength',{}).get('emissiveStrength',1.)
    # Preserve each tube's linear hue and stay below near-white clipping.
    c=tuple(2.5*math.sqrt(strength/4.4)*v/max(src) for v in src)
    luminous[label]=list(src)
   else:
    src=material.get('pbrMetallicRoughness',{}).get('baseColorFactor',(1,1,1,1))
    c=tuple(max(.008,min(1.,float(v))) for v in src[:3])
   loops=list(t.loops)
   if not flip: loops[1],loops[2]=loops[2],loops[1] # Poker3D procedural meshes are clockwise
   for i in loops:
    pos=local(o.matrix_world@m.vertices[m.loops[i].vertex_index].co)
    normal=local((normalmat@m.corner_normals[i].vector).normalized())
    assert all(math.isfinite(v) for v in pos+normal+c)
    k=(pos,normal,c)
    if k not in bycorner:
     bycorner[k]=len(ps);ps.append(pos);ns.append(normal);cols.append(c)
    fs.append(bycorner[k])
   names[label]=names.get(label,0)+1
 lo=[min(v[i] for v in ps) for i in range(3)]; hi=[max(v[i] for v in ps) for i in range(3)]
 center=((hi[0]+lo[0])/2,(hi[1]+lo[1])/2,lo[2])
 assert 1.5<hi[0]-lo[0]<2.5 and .3<hi[1]-lo[1]<1.2 and luminous
 assert 2<=len(luminous)<=7
 b=p/(key+'.neon')
 with b.open('wb') as f:
  f.write(struct.pack('<III',0x314e454e,len(ps),len(fs)))
  for v,c,n in zip(ps,cols,ns): f.write(struct.pack('<9f',*(tuple(v[j]-center[j] for j in range(3))+c+n)))
  array.array('I',fs).tofile(f)
 reports.append(dict(key=key,input=archive,vertices=len(ps),triangles=len(fs)//3,size=[hi[j]-lo[j] for j in range(3)],emissive=luminous,material_triangles=names,sha256=hashlib.sha256(b.read_bytes()).hexdigest()))
(p/'neon-report.json').write_text(json.dumps(reports,indent=2),encoding='utf8')
print(json.dumps(reports))
