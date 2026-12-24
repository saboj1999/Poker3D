import argparse
import pathlib
import sys

import bpy
from mathutils import Vector

parser = argparse.ArgumentParser()
parser.add_argument("model", type=pathlib.Path)
parser.add_argument("image", type=pathlib.Path)
args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
assert bpy.ops.import_scene.gltf(filepath=str(args.model.resolve())) == {"FINISHED"}
meshes = [o for o in scene.objects if o.type == "MESH"]
assert len(meshes) == 20, len(meshes)
assert len(bpy.data.actions) == 0
world_points = [o.matrix_world @ Vector(v) for o in meshes for v in o.bound_box]
dims = [max(p[i] for p in world_points)-min(p[i] for p in world_points) for i in range(3)]
assert all(abs(a-b) < .015 for a,b in zip(dims, [2.5, 1.16, .807])), dims

# Each ray meets the floor of a modeled recess, below its surrounding rim.
deps = bpy.context.evaluated_depsgraph_get()
cups = [(-1.048,-.317),(-.38,-.517),(.38,-.517),(1.048,-.317)]
decks = [(.117,.406),(.211,.406),(.305,.406)]
for x,y in cups+decks+[(-.175,.405)]:
    hit, point, *_ = scene.ray_cast(deps, Vector((x,y,1.2)), Vector((0,0,-1)))
    assert hit and .728 < point.z < .768, (x,y,tuple(point))
for x,y in [(-.38,-.56),(.36,.49)]:
    hit, point, *_ = scene.ray_cast(deps, Vector((x,y,1.2)), Vector((0,0,-1)))
    assert hit and point.z > .774, (x,y,tuple(point))
print("PASS: 20 static meshes, meter-scale bounds, four cup recesses, four dealer recesses.")

def look(obj, target):
    obj.rotation_euler = (Vector(target) - obj.location).to_track_quat("-Z","Y").to_euler()

bpy.ops.mesh.primitive_plane_add(size=100)
plane = bpy.context.object
mat = bpy.data.materials.new("Preview backdrop")
mat.use_nodes = True
mat.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value = (.07,.082,.09,1)
plane.data.materials.append(mat)
bpy.ops.object.camera_add(location=(2.25,-3.6,3.0))
cam = bpy.context.object
look(cam,(0,0,.42))
cam.data.type = "ORTHO"
cam.data.ortho_scale = 3.08
scene.camera = cam
for loc,power,color,size in [((-2,-2.4,4),420,(1,.86,.70),3),((2.1,1.2,4),450,(.73,.88,1),3),((-.5,3.1,2.4),260,(1,.79,.47),2)]:
    bpy.ops.object.light_add(type="AREA",location=loc)
    light = bpy.context.object
    light.data.energy = power
    light.data.color = color
    light.data.size = size
    look(light,(0,0,.55))
scene.world = bpy.data.worlds.new("Studio")
scene.world.color = (.15,.15,.15)
scene.render.engine = "CYCLES"
scene.cycles.device = "CPU"
scene.cycles.samples = 12
scene.cycles.use_denoising = True
scene.render.threads_mode = "FIXED"
scene.render.threads = 3
scene.render.resolution_x = 900
scene.render.resolution_y = 650
scene.render.resolution_percentage = 100
args.image.parent.mkdir(parents=True, exist_ok=True)
scene.render.filepath = str(args.image.resolve())
bpy.ops.render.render(write_still=True)
