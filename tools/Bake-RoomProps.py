import bpy, sys, struct, json, math, zlib, binascii
from pathlib import Path
from mathutils import Vector

root=Path(sys.argv[sys.argv.index('--')+1])
source=Path(sys.argv[sys.argv.index('--')+2])
def pad(a,padchar=b'\0'):
    return a+padchar*((-len(a))%4)
def srgb(f):
    f=max(0,min(1,f))
    return round(255*(12.92*f if f<=.0031308 else 1.055*f**(1/2.4)-.055))
def png(path,rgb,alpha):
    def chunk(t,b): return struct.pack('>I',len(b))+t+b+struct.pack('>I',binascii.crc32(t+b)&0xffffffff)
    raw=b''.join(b'\0'+bytes((*rgb,alpha))*4 for _ in range(4))
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',4,4,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b''))
def palette(m):
    if not m: return (180,175,160),30
    node=next((n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None) if m.node_tree else None
    col=node.inputs['Base Color'].default_value if node else m.diffuse_color
    metal=node.inputs['Metallic'].default_value if node else 0
    rough=node.inputs['Roughness'].default_value if node else .5
    return tuple(srgb(v) for v in col[:3]),round(220*(1-rough)*(.2+.8*metal))
def bake(model,name,side_wall=False):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(source/model))
    bins={}
    pts=[]
    for ob in bpy.context.scene.objects:
        if ob.type!='MESH':continue
        m=ob.data; m.calc_loop_triangles()
        normal_mat=ob.matrix_world.to_3x3().inverted().transposed()
        flip=ob.matrix_world.to_3x3().determinant()<0
        for tri in m.loop_triangles:
            material=m.materials[tri.material_index] if tri.material_index<len(m.materials) else None
            key=material.name if material else 'Fallback'
            out=bins.setdefault(key,(palette(material),[]))[1]
            loops=list(tri.loops)
            if flip: loops[1],loops[2]=loops[2],loops[1]
            for i in loops:
                b=ob.matrix_world @ m.vertices[m.loops[i].vertex_index].co
                n=(normal_mat @ m.corner_normals[i].vector).normalized()
                # Blender Z up/-Y front to glTF Y up/+Z front.
                pos=(b.x,b.z,-b.y); normal=(n.x,n.z,-n.y)
                assert all(math.isfinite(v) for v in pos+normal)
                if side_wall: pos=(-pos[2],pos[1],pos[0]); normal=(-normal[2],normal[1],normal[0])
                pts.append(pos);out.append((pos,normal))
    lo=[min(p[i] for p in pts) for i in range(3)]
    hi=[max(p[i] for p in pts) for i in range(3)]
    offset=((hi[0]+lo[0])/2,lo[1],(hi[2]+lo[2])/2)
    size=[hi[i]-lo[i] for i in range(3)]
    assert all(0.1<d<2.2 for d in size),size
    data=bytearray();doc={'asset':{'version':'2.0'},'scene':0,'scenes':[{'nodes':[0]}],
        'nodes':[{'name':name,'mesh':0}],'meshes':[{'primitives':[]}],
        'accessors':[],'bufferViews':[],'buffers':[{}],'images':[],'textures':[],'materials':[]}
    def accessor(values,width,fmt,mode,bb=False):
        raw=struct.pack('<'+fmt*len(values),*values)
        off=len(data); data.extend(pad(raw))
        vi=len(doc['bufferViews'])
        doc['bufferViews'].append({'buffer':0,'byteOffset':off,'byteLength':len(raw),'target':34963 if width==1 else 34962})
        ac={'bufferView':vi,'componentType':mode,'count':len(values)//width,'type':{1:'SCALAR',2:'VEC2',3:'VEC3'}[width]}
        if bb:
            ac['min']=[min(values[i::width]) for i in range(width)]
            ac['max']=[max(values[i::width]) for i in range(width)]
        doc['accessors'].append(ac);return len(doc['accessors'])-1
    for i,(label,((rgb,alpha),vertices)) in enumerate(bins.items()):
        filename=f'{name}-swatch-{i:02d}.png'
        png(root/'assets/textures'/filename,rgb,alpha)
        doc['images'].append({'uri':'../../textures/'+filename})
        doc['textures'].append({'source':i})
        doc['materials'].append({'name':label,'pbrMetallicRoughness':{'baseColorTexture':{'index':i},'metallicFactor':0}})
        # Deduplicate positions and split normals; the swatch UV is constant.
        unique={}; ps=[];ns=[];ix=[]
        for p,n in vertices:
            row=tuple(round(p[j]-offset[j],7) for j in range(3))+tuple(round(v,7) for v in n)
            if row not in unique:
                unique[row]=len(unique);ps.extend(row[:3]);ns.extend(row[3:])
            ix.append(unique[row])
        uv=[.5,.5]*len(unique)
        doc['meshes'][0]['primitives'].append({'attributes':{
            'POSITION':accessor(ps,3,'f',5126,True),'NORMAL':accessor(ns,3,'f',5126),
            'TEXCOORD_0':accessor(uv,2,'f',5126)},
            'indices':accessor(ix,1,'I',5125),'material':i,'mode':4})
    doc['buffers'][0]['byteLength']=len(data)
    j=pad(json.dumps(doc,separators=(',',':')).encode(),b' ')
    out=root/'assets/models'/name;out.mkdir(parents=True,exist_ok=True)
    (out/(name+'-caldera.glb')).write_bytes(struct.pack('<4sII',b'glTF',2,28+len(j)+len(data))+
        struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(data),b'BIN\0')+data)
    return size,len(bins),len(pts)//3

jobs=[('Cashier-Counter.glb','cashier-counter',False),('Night-Shift-Jukebox.glb','night-shift-jukebox',False)]
if (source/'Prize-Booth.glb').exists():
    jobs.append(('Prize-Booth.glb','prize-booth',True))
if '--prize-only' in sys.argv[sys.argv.index('--')+3:]:
    jobs=[job for job in jobs if job[1]=='prize-booth']
    if not jobs: raise FileNotFoundError(source/'Prize-Booth.glb')
for model,name,side_wall in jobs:
    size,materials,triangles=bake(model,name,side_wall)
    print(name,'dimensions (width, height, depth)',size,'materials',materials,'triangles',triangles)
