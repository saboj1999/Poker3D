"""Generate Poker3D's original stick avatar rig and four animation clips.
Run Blender in background with --python tools/Generate-StickAvatarRig.py.
Sculta source model is preserved; only rig/ outputs are overwritten.
"""
import bpy, math, json, struct
from pathlib import Path
from mathutils import Vector, Matrix, Quaternion
from math import pi, sin, cos, radians
ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / 'assets/models/avatar'
OUT = BASE / 'rig'
OUT.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(BASE/'avatar.glb'))
parts = {o.name: o for o in bpy.context.scene.objects if o.type == 'MESH'}
expected={'head','neck','spine','shoulders','hips','arm_l','arm_r','hand_l','hand_r','leg_l','leg_r','foot_l','foot_r'}
assert parts.keys()==expected,parts.keys()
# Bake every imported node translation/scale; the Sculta source geometry stays unchanged.
for o in parts.values():
    o.data=o.data.copy()
    o.data.transform(o.matrix_world)
    o.matrix_world=Matrix.Identity(4)
    for poly in o.data.polygons: poly.use_smooth=True
assert abs(sum(v.co.z for v in parts['head'].data.vertices)/len(parts['head'].data.vertices)-1.445)<.03
bpy.ops.object.select_all(action='DESELECT')
arm=bpy.data.armatures.new('Poker3D Skeleton')
rig=bpy.data.objects.new('Poker3D Skeleton',arm)
bpy.context.collection.objects.link(rig)
bpy.context.view_layer.objects.active=rig
rig.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
BONES={}
def bone(name,head,tail,parent=None,deform=True):
    b=arm.edit_bones.new(name)
    b.head=head;b.tail=tail;b.use_deform=deform
    if parent: b.parent=arm.edit_bones[parent]
    BONES[name]=(head,tail,parent)
bone('root',(0,0,0),(0,0,.16),deform=False)
bone('hips',(0,0,.704),(0,0,.82),'root')
bone('spine',(0,0,.704),(0,0,1.217),'hips')
bone('neck',(0,0,1.217),(0,0,1.36),'spine')
bone('head',(0,0,1.36),(0,0,1.56),'neck')
for side,sign in [('l',-1),('r',1)]:
    bone('upper_arm_'+side,(sign*.10,0,1.217),(sign*.365,0,1.217),'spine')
    bone('forearm_'+side,(sign*.365,0,1.217),(sign*.625,0,1.217),'upper_arm_'+side)
    bone('hand_'+side,(sign*.625,0,1.217),(sign*.705,0,1.217),'forearm_'+side)
    bone('thigh_'+side,(sign*.083,0,.704),(sign*.083,0,.373),'hips')
    bone('shin_'+side,(sign*.083,0,.373),(sign*.083,0,.074),'thigh_'+side)
    bone('foot_'+side,(sign*.083,0,.074),(sign*.083,-.10,.044),'shin_'+side)
# Non-deforming sockets: independent eye models use head pose.
for side,s in [('l',-1),('r',1)]:
    bone('eye_'+side,(s*.072,-.127,1.464),(s*.072,-.17,1.464),'head',False)
bpy.ops.object.mode_set(mode='OBJECT')
# Exact original mesh, smooth elbow & knee transitions.
single={'head':'head','neck':'neck','spine':'spine','shoulders':'spine','hips':'hips'}
def smoothstep(a,b,x):
    t=max(0.,min(1.,(x-a)/(b-a)))
    return t*t*(3-2*t)
for name,o in parts.items():
    groups={}
    def assign(v,n,w):
        if w<=1e-7: return
        if n not in groups:groups[n]=o.vertex_groups.new(name=n)
        groups[n].add([v.index],w,'REPLACE')
    for v in o.data.vertices:
        if name in single: assign(v,single[name],1.)
        else:
            side=name[-1]
            if name.startswith('arm'):
                t=smoothstep(.30,.43,abs(v.co.x))
                assign(v,'upper_arm_'+side,1-t);assign(v,'forearm_'+side,t)
            elif name.startswith('leg'):
                t=smoothstep(.31,.43,v.co.z)
                assign(v,'thigh_'+side,t);assign(v,'shin_'+side,1-t)
            else:assign(v,name,1.)
    mod=o.modifiers.new('Skeleton','ARMATURE')
    mod.object=rig;mod.use_deform_preserve_volume=True;o.parent=rig
# Show color as a shared material. Existing eye mesh remains separate for swapping.
material=bpy.data.materials.new('PlayerColor')
material.diffuse_color=(.90,.18,.21,1)
material.use_nodes=True
material.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.90,.18,.21,1)
material.node_tree.nodes.get('Principled BSDF').inputs['Roughness'].default_value=.75
for o in parts.values(): o.data.materials.clear();o.data.materials.append(material)
rest={n:rig.data.bones[n].matrix_local.copy() for n in BONES}
R={n:m.to_quaternion() for n,m in rest.items()}
I=Quaternion()
def Q(axis,deg):return Quaternion(axis,radians(deg))
def qx(deg):return Q((1,0,0),deg)
def qy(deg):return Q((0,1,0),deg)
def qz(deg):return Q((0,0,1),deg)
scene=bpy.context.scene;scene.render.fps=30
# All global pose rotations are relative to the T-pose's world orientation.
# A moving bone's parent still supplies the translation at the joint.
def make_pose(clip,t):
    D={n:I.copy() for n in BONES}
    a=2*pi*t
    dz=0.
    if clip=='idle':
        dz=.004*(1-cos(a))
        D['spine']=qy(1.2*sin(a))
        D['neck']=D['spine']
        D['head']=qz(2*sin(a)) @ D['spine']
    elif clip=='walk':
        dz=.008-.014*cos(a*2)
        D['spine']=qx(-4)@qz(3*sin(a));D['neck']=D['spine'];D['head']=qx(-2)@qz(-1.5*sin(a))
    elif clip=='run':
        dz=.06-.032*cos(2*a)
        D['spine']=qx(-15)@qz(5*sin(a));D['neck']=qx(-10)@qz(3*sin(a));D['head']=qx(-6)
    elif clip=='sit':
        # A seated, relaxed loop (not a sit-down transition). Hip anchor .55m above floor.
        dz=-.155+.003*(1-cos(a))
        D['spine']=qx(-4)@qy(1*sin(a));D['neck']=D['spine'];D['head']=qx(2)@qz(2*sin(a))
    if clip in ('takeoff','fall','land'):
        # Shared phase boundaries; sample the same pose at takeoff-to-fall and
        # fall-to-land seams. Root translation is visual only (pelvis compression).
        # Columns: root Y offset, torso pitch, arm swing, elbow bend,
        # left thigh/knee, right thigh/knee.
        ground=(0,0,0,7,0,3,0,3)
        coil=(-.135,16,32,29,-25,53,-25,53)
        push=(0,-8,-35,30,14,15,24,24)
        tuck=(-.025,5,-29,49,-52,92,-38,75)
        descent=(0,0,-10,23,-18,36,12,29)
        contact=(-.135,19,-22,39,-34,68,-27,57)
        phases={
            'takeoff':[(0,ground),(.33,coil),(.67,push),(1,tuck)],
            'fall':[(0,tuck),(.35,tuck),(1,descent)],
            'land':[(0,descent),(.32,contact),(1,ground)]
        }[clip]
        for (t0,p0),(t1,p1) in zip(phases,phases[1:]):
            if t<=t1:
                k=smoothstep(t0,t1,t)
                dz,pitch,swing,bend,tL,kL,tR,kR=(a+(b-a)*k for a,b in zip(p0,p1))
                break
        D['spine']=qx(pitch)
        D['neck']=qx(pitch*.7)
        D['head']=qx(pitch*.35)

    for side,sign,phase in [('l',-1,0),('r',1,pi)]:
        w=sin(a+phase);c=cos(a+phase)
        if clip=='idle':
            swing=2*w; bend=7; thigh=1.5*w; knee=3; foot=0
            lower=75
        elif clip=='walk':
            swing=26*w; bend=14+6*w; thigh=-29*w;knee=8+40*max(0,c);foot=5*max(0,w)
            lower=79
        elif clip=='run':
            swing=52*w; bend=80+12*w; thigh=-55*w;knee=20+68*max(0,c);foot=-12+20*max(0,-w)
            lower=82
        elif clip=='sit':
            swing=-25+2*w; bend=54; thigh=-90;knee=90;foot=0
            lower=78
        else:
            thigh,knee=(tL,kL) if side=='l' else (tR,kR)
            foot=0
            lower=75-12*sin(pi*t)
        # Bend toward the front (-Y); a positive X turn on downward segments swings back.
        D['upper_arm_'+side]=qx(swing)@qy(sign*lower)
        D['forearm_'+side]=qx(swing-bend)@qy(sign*lower)
        D['hand_'+side]=D['forearm_'+side]
        D['thigh_'+side]=qx(thigh)
        D['shin_'+side]=qx(thigh+knee)
        D['foot_'+side]=qx(foot)
        D['eye_'+side]=D['head']
    for n,(_,_,parent) in BONES.items():
        b=rig.pose.bones[n];b.rotation_mode='QUATERNION'
        # Transform parent-relative global rotation into this bone's rest basis.
        b.rotation_quaternion=R[n].inverted()@(D[parent].inverted() if parent else I)@D[n]@R[n]
        b.location=(R[n].inverted()@Vector((0,0,dz))) if n=='root' else (0,0,0)
        b.scale=(1,1,1)
    bpy.context.view_layer.update()

lengths={'idle':90,'walk':30,'run':20,'sit':90,'takeoff':9,'fall':14,'land':7}
# Basis conversion Blender XY/Z-up -> glTF/Caldera X, Z, -Y.
C=Matrix(((1,0,0,0),(0,0,1,0),(0,-1,0,0),(0,0,0,1)))
Ci=C.inverted()
names=list(BONES)
loops={'idle','walk','run','sit'}
samples={}
for clip,N in lengths.items():
    rig.animation_data_clear()
    frames=[]
    # Dense linear channel samples; match the runtime fallback exactly at every frame.
    for i in range(N+1):
        scene.frame_set(i)
        make_pose(clip,i/N)
        for b in rig.pose.bones:
            b.keyframe_insert('rotation_quaternion',frame=i,group=b.name)
            if b.name=='root':b.keyframe_insert('location',frame=i,group=b.name)
        current=[]
        for n in names:
            delta=C@rig.pose.bones[n].matrix@rest[n].inverted()@Ci
            p,q,_=delta.decompose()
            # Avoid quaternion sign discontinuities even when angles wrap.
            if frames and sum(x*y for x,y in zip(q,frames[-1][len(current)][3:]))<0:q.negate()
            current.append([*p,*q])
        frames.append(current)
    action=rig.animation_data.action;action.name=clip;action.use_fake_user=True
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for fcurve in bag.fcurves:
                    for key in fcurve.keyframe_points:key.interpolation='LINEAR'
    samples[clip]=frames
    # Stash as non-overlapping actions to include each named animation.
    # ACTIONS exporter picks up actions attached to this armature's slot.
    action.use_frame_range=True;action.frame_start=0;action.frame_end=N
    rig.animation_data.action=None
    print('CLIP',clip,'frames',N+1,flush=True)

# Assign idle as active and export all actions on the rig.
scene.frame_start=0;scene.frame_end=90
rig.animation_data_create()
rig.animation_data.action=bpy.data.actions['idle']
scene.frame_set(0)
bpy.ops.object.select_all(action='DESELECT')
rig.select_set(True)
for o in parts.values():o.select_set(True)
bpy.context.view_layer.objects.active=rig
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'stick-avatar.blend'))
bpy.ops.export_scene.gltf(filepath=str(OUT/'stick-avatar.glb'),export_format='GLB',
    use_selection=True,export_animations=True,export_animation_mode='ACTIONS',
    export_frame_range=False,export_force_sampling=True,export_yup=True,export_skins=True)

# Portable rigid preview data: no engine skinning needed. One bone per part,
# per-frame translation + quaternion, all in Caldera world axes.
# Mesh shape definitions are in bind/world coordinates, which the delta maps.
rigid=[('head','head',(0,0,1.445),(.170,.139,.170)),
       ('neck','neck',(0,0,1.292),(.045,.044,.147)),
       ('spine','spine',(0,0,.988),(.099,.066,.356)),
       ('shoulders','spine',(0,0,1.217),(.175,.056,.068)),
       ('hips','hips',(0,0,.704),(.128,.064,.072))]
for side,s in [('l',-1),('r',1)]:
    rigid += [('upper_arm_'+side,'upper_arm_'+side,(s*.2325,0,1.217),(.170,.037,.041)),
              ('forearm_'+side,'forearm_'+side,(s*.4945,0,1.217),(.160,.034,.037)),
              ('hand_'+side,'hand_'+side,(s*.646,0,1.217),(.066,.046,.052)),
              ('thigh_'+side,'thigh_'+side,(s*.083,0,.5385),(.043,.045,.203)),
              ('shin_'+side,'shin_'+side,(s*.083,0,.224),(.040,.043,.182)),
              ('foot_'+side,'foot_'+side,(s*.083,-.042,.045),(.056,.104,.045))]
def world(p):return (p[0],p[2],-p[1])
def size(p):return(p[0],p[2],p[1])
def vec(a):return '{'+','.join((f'{v:.7f}f') for v in a)+'}'
# Compact native C++ data for direct use by Poker3D; sampled poses interpolate with slerp.
with (OUT/'PreviewRigData.h').open('w') as f:
    f.write('// Generated by tools/Generate-StickAvatarRig.py; do not hand-edit.\n#pragma once\n#include <array>\n#include <cstddef>\nnamespace Poker3D::StickRig {\n')
    f.write('struct Part {const char* name; unsigned bone; float center[3]; float radius[3];};\n')
    f.write(f'inline constexpr unsigned BoneCount={len(names)}, PartCount={len(rigid)}, HeadBone={names.index("head")};\n')
    f.write('inline constexpr Part Parts[PartCount]={\n')
    for name,bn,p,radius in rigid:f.write(f'{{"{name}",{names.index(bn)},{vec(world(p))},{vec(size(radius))}}},\n')
    f.write('};\nstruct Pose {float position[3]; float quaternionWXYZ[4];};\n')
    for clip,frames in samples.items():
        f.write(f'inline constexpr Pose {clip}[{len(frames)}][BoneCount]={{\n')
        for frame in frames:f.write('{'+','.join('{'+vec(p[:3])+','+vec(p[3:])+'}' for p in frame)+'},\n')
        f.write('};\n')
    f.write('struct Clip {const char* name; const Pose (*frames)[BoneCount]; unsigned frameCount;};\n')
    f.write('inline constexpr Clip Clips[]={'+','.join(f'{{"{n}",{n},{len(v)}}}' for n,v in samples.items())+'};\n')
    f.write('inline constexpr float SampleRate=30.0f;\n}\n')
# Small metadata independent of C++, with eye sockets numerically identical to preview.
(OUT/'rig.json').write_text(json.dumps({'source':'../avatar.glb','coordinate_system':'Y-up, facing +Z; meters','joint_names':names,
    'joint_hierarchy':{n:parent for n,(_,_,parent) in BONES.items()},
    'joint_bind_positions':{n:world(head) for n,(head,_,_) in BONES.items()},
    'eye_mounts':{'left':[-.072,1.464,.127],'right':[.072,1.464,.127]},'clips':{k:{'duration':v/30,'loop':k in loops,'in_place':True,'frames':v+1} for k,v in lengths.items()}},indent=2))
# Verify actual exported GLB, not merely source count.
data=(OUT/'stick-avatar.glb').read_bytes()
magic,version,total=struct.unpack_from('<4sII',data)
assert (magic,version,total)==(b'glTF',2,len(data))
js_len,kind=struct.unpack_from('<I4s',data,12);assert kind==b'JSON'
g=json.loads(data[20:20+js_len])
actual={a['name']:a for a in g['animations']}
assert set(actual)==set(lengths),actual.keys()
assert len(g['skins'])==1 and len(g['skins'][0]['joints'])>=17
for mesh in g['meshes']:
    for primitive in mesh['primitives']:
        assert 'JOINTS_0' in primitive['attributes'] and 'WEIGHTS_0' in primitive['attributes']
# Blender emits STEP for channels optimized to two identical constants.
# Caldera currently supports LINEAR/default only. Relabel *only* numerically
# identical source samples, preserving each encoded key value and timestamp.
bin_start=20+js_len
bin_len,bin_kind=struct.unpack_from('<I4s',data,bin_start)
assert bin_kind==b'BIN\x00'
binary=data[bin_start+8:bin_start+8+bin_len]
constant_steps=0
def getfloats(i):
    a=g['accessors'][i];v=g['bufferViews'][a['bufferView']]
    assert a['componentType']==5126 and 'sparse' not in a
    width={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}[a['type']]
    stride=v.get('byteStride',4*width)
    start=v.get('byteOffset',0)+a.get('byteOffset',0)
    return [struct.unpack_from('<'+'f'*width,binary,start+n*stride) for n in range(a['count'])]
for a in actual.values():
    for sampler in a['samplers']:
        if sampler.get('interpolation')=='STEP':
            values=getfloats(sampler['output'])
            assert values and all(max(abs(x-y) for x,y in zip(values[0],v))<1e-6 for v in values), (a['name'],values[:3])
            sampler['interpolation']='LINEAR'
            constant_steps+=1
new_json=json.dumps(g,separators=(',',':')).encode('utf-8')
new_json+=b' '*((-len(new_json))%4)
new_bytes=struct.pack('<4sII',b'glTF',2,28+len(new_json)+len(binary))+struct.pack('<I4s',len(new_json),b'JSON')+new_json+struct.pack('<I4s',len(binary),b'BIN\x00')+binary
(OUT/'stick-avatar.glb').write_bytes(new_bytes)
print('Verified and normalized constant-only STEP channels:',constant_steps)

checked={}
for name,a in actual.items():
    assert a['channels']
    assert all(s.get('interpolation','LINEAR')=='LINEAR' for s in a['samplers'])
    dt=max(g['accessors'][s['input']]['max'][0] for s in a['samplers'])
    assert abs(dt-lengths[name]/30)<.001,(name,dt)
    checked[name]={'seconds':dt,'channels':len(a['channels'])}
    if name not in loops: continue
    for first,last in zip(samples[name][0],samples[name][-1]):
        assert max(abs(x-y) for x,y in zip(first,last))<1e-4,(name,first,last)
for a,b in [('idle','takeoff'),('takeoff','fall'),('fall','land'),('land','idle')]:
    for first,last in zip(samples[a][-1],samples[b][0]):
        assert max(abs(x-y) for x,y in zip(first[:3],last[:3]))<1e-4,(a,b,first,last)
        assert abs(sum(x*y for x,y in zip(first[3:],last[3:])))>.99999,(a,b,first,last)
report={'skin_count':len(g['skins']),'joint_count':len(g['skins'][0]['joints']),'clips':checked,'rigid_preview_parts':len(rigid),'loop_samples_match':True,'jump_phase_endpoints_match':True,'constant_channels_normalized_to_linear':constant_steps,'caldera_gpu_playback':'not tested'}
(OUT/'verification.json').write_text(json.dumps(report,indent=2))
print('VERIFIED',report,flush=True)
