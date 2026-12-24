import bpy,sys,pathlib,math,json,struct,array,hashlib,numpy as np
from mathutils import Vector
p=pathlib.Path(sys.argv[-1])
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(p/'tuxedo-cat-game.glb'))
scene=bpy.context.scene; scene.render.fps=24
arm=next(o for o in scene.objects if o.type=='ARMATURE')
for t in list(arm.animation_data.nla_tracks): arm.animation_data.nla_tracks.remove(t)
arm.animation_data.use_nla = False
parts=sorted((o for o in scene.objects if o.type=='MESH' and len(o.data.materials)>0),key=lambda o:o.name)
for o in parts:
 if len(o.data.vertices)<220: continue
 bpy.context.view_layer.objects.active=o
 dec=o.modifiers.new('Poker3D Preview Geometry Budget','DECIMATE')
 dec.ratio=.45 if len(o.data.vertices)>2500 else .58
 bpy.ops.object.modifier_move_to_index(modifier=dec.name,index=0)
 bpy.ops.object.modifier_apply(modifier=dec.name)
def start(name):
 a=bpy.data.actions[name]; arm.animation_data.action=a; arm.animation_data.action_slot=a.slots[0]
start('Idle'); scene.frame_set(0)
side=1024
atlas=np.ones((side,side,4),dtype=np.float32); atlas[:,:,:3]=0.025
tiles={'Tuxedo coat':(4,4,512),'Olive iris L':(524,4,256),'Olive iris R':(524,268,256)}
for name,(x,y,s) in tiles.items():
 im=bpy.data.images[name].copy(); im.scale(s,s); a=np.empty(s*s*4,dtype=np.float32); im.pixels.foreach_get(a)
 a=a.reshape((s,s,4)); a[:,:,3]=.13
 atlas[y-2:y+s+2,x-2:x+s+2,:]=np.pad(a,((2,2),(2,2),(0,0)),mode='edge')
 bpy.data.images.remove(im)
def srgb(v): return 12.92*v if v<=.0031308 else 1.055*v**(1/2.4)-.055
for i,m in enumerate(sorted((m for m in bpy.data.materials if m.name not in tiles),key=lambda m:m.name)):
 node=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
 x,y=800+(i%4)*16,12+(i//4)*16
 c=node.inputs['Base Color'].default_value
 atlas[y-3:y+7,x-3:x+7,:]=(*[srgb(v) for v in c[:3]],.10)
 tiles[m.name]=(x,y,0)
im=bpy.data.images.new('Poker3D Cat Atlas',width=side,height=side,alpha=True)
im.alpha_mode='CHANNEL_PACKED'; im.pixels.foreach_set(atlas.reshape(-1))
im.filepath_raw=str(p/'poker-cat-atlas.png'); im.file_format='PNG'; im.save()
uvs=[]; indices=[]; layouts=[]
for o in parts:
 m=o.data; m.calc_loop_triangles(); unique={}; refs=[]
 for tri in m.loop_triangles:
  name=m.materials[tri.material_index].name; x,y,s=tiles[name]
  for j in tri.loops:
   pt=m.loops[j].vertex_index
   uv=m.uv_layers.active.data[j].uv if m.uv_layers.active else (.5,.5)
   uv=(max(0,min(1,uv[0])),max(0,min(1,uv[1])))
   uv=((x+.5+uv[0]*(s-1))/side,(y+.5+uv[1]*(s-1))/side) if s else ((x+1.5)/side,(y+1.5)/side)
   n=m.corner_normals[j].vector
   key=(pt,uv,tuple(round(v,5) for v in n))
   if key not in unique:
    unique[key]=len(uvs)//2; uvs.extend(uv); refs.append((pt,j))
   indices.append(unique[key])
 layouts.append(refs)

def span(a,b,n): return [a+(b-a)*i/(n-1) for i in range(n)]
cfg=[
 ('idle','Idle',10),('walk','Walk',28),('settle','Sit Lie Stand',15),('rise','Sit Lie Stand',19),
 ('hopUp','Jump High',25),('hopDown','Jump Low',25),('laugh','Laugh',21),('goofyWalk','Goofy Walk',28),
 ('startle','Jump',7),('hopMedium','Jump Medium',7),('floorNap','Lie Down',19),('rollOver','Roll Over',15),
 ('run','Run',37),('stretch','Forward Stretch',14),('sitDown','Sit Down',23),('seatedIdle','Seated Idle',13),
 ('standUp','Stand Up',23),('mousePlay','Mouse Play',18),('mouseSwat','Mouse Swat',22),
 ('mouseLoop','Mouse Play Loop',20),('eat','Eat',17),('drink','Drink',17),('squat','Squat',12)]
jobs=[]
for key,clip,rate in cfg:
 a,b=bpy.data.actions[clip].frame_range
 # Pause on the same authored loaf pose in both directions.
 if key=='settle': b=99.
 if key=='rise': a=99.
 jobs.append((key,clip,span(a,b,math.ceil((b-a)/24*rate)+1)))
assert set(clip for _,clip,_ in jobs)==set(a.name for a in bpy.data.actions)
count=len(uvs)//2; lim=sum(len(f) for _,_,f in jobs)
assert 0<count<=20000 and 0<len(indices)<=80000 and len(indices)%3==0
assert max(indices)<count
assert all(math.isfinite(v) and 0<=v<=1 for v in uvs)
layouts=[np.array(refs,dtype=np.int32) for refs in layouts]
meta={}; top=0
out=p/'poker-cat-poses.bin'
with out.open('wb') as f:
 f.write(struct.pack('<4I',0x31544143,count,len(indices),lim))
 array.array('f',uvs).tofile(f); array.array('I',indices).tofile(f)
 for key,clip,frames in jobs:
  start(clip)
  meta[key]=dict(start=top,count=len(frames),seconds=(frames[-1]-frames[0])/24,clip=clip,source_range=frames[::len(frames)-1])
  top+=len(frames)
  first=None; maxdelta=0; last=None
  for frame in frames:
   scene.frame_set(int(frame),subframe=frame%1); g=bpy.context.evaluated_depsgraph_get()
   slices=[]
   for o,refs in zip(parts,layouts):
    e=o.evaluated_get(g); m=e.data
    assert len(m.vertices)==len(o.data.vertices) and len(m.corners if hasattr(m,'corners') else m.loops)==len(o.data.loops)
    c=np.empty(len(m.vertices)*3,dtype=np.float32); m.vertices.foreach_get('co',c)
    n=np.empty(len(m.corner_normals)*3,dtype=np.float32); m.corner_normals.foreach_get('vector',n)
    M=np.array(e.matrix_world,dtype=np.float32); N=np.linalg.inv(M[:3,:3]).T
    xyz=c.reshape(-1,3)[refs[:,0]]@M[:3,:3].T+M[:3,3]
    normal=n.reshape(-1,3)[refs[:,1]]@N.T
    magnitudes=np.linalg.norm(normal,axis=1,keepdims=True)
    normal[magnitudes[:,0]<=1e-7]=[0,0,1]
    magnitudes[magnitudes<=1e-7]=1
    normal/=magnitudes
    slices.append(np.concatenate((xyz[:,[0,2,1]],normal[:,[0,2,1]]),axis=1))
   buf=np.concatenate(slices)
   buf[:,[2,5]] *= -1
   if key in ('hopUp','hopDown','startle','hopMedium'): buf[:,1]-=np.min(buf[:,1])
   assert np.all(np.isfinite(buf)) and np.max(np.abs(buf[:,:3])) < 2.04
   if first is None: first=buf[:,:3].copy()
   last=buf[:,:3]
   maxdelta=max(maxdelta,float(np.max(np.linalg.norm(last-first,axis=1))))
   np.rint(buf*np.array([16000]*3+[32767]*3)).astype('<i2').tofile(f)
  meta[key]['max_delta_m']=maxdelta
  meta[key]['end_delta_m']=float(np.max(np.linalg.norm(last-first,axis=1)))
  assert maxdelta>.002,(key,maxdelta)
  print('Baked',key,len(frames),round(maxdelta,4),flush=True)
assert out.stat().st_size==16+len(uvs)*4+len(indices)*4+lim*count*12
def digest(path):
 with path.open('rb') as f: return hashlib.file_digest(f,'sha256').hexdigest()
meta['facts']=dict(vertices=count,triangles=len(indices)//3,frames=lim,source='Tuxedo Cat v021 portable GLB',stand_at_imported_frame=99,atlas='poker-cat-atlas.png',pose_sha256=digest(out),atlas_sha256=digest(p/'poker-cat-atlas.png'),source_sha256=digest(p/'tuxedo-cat-game.glb'))
(p/'cat-pose-manifest.json').write_text(json.dumps(meta,indent=2),encoding='utf-8')
(p/'CatClips.inl').write_text('\n'.join('{'+str(v['start'])+','+str(v['count'])+','+format(v['seconds'],'.8f')+'f}, // '+key for key,v in meta.items() if key!='facts')+'\n',encoding='ascii')
print(json.dumps(meta['facts']),flush=True)
