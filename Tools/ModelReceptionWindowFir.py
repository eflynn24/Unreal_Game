"""Pack a fir from the local Poly Haven Pine Fir Forest Blender source."""
import math
from pathlib import Path
import random
import sys
import bpy

output = Path(sys.argv[sys.argv.index("--") + 1])
scene = bpy.context.scene
originals = [bpy.data.objects[name] for name in ("fir_trunk_02", "fir_twig_main_a.001",
                                                "fir_twig_main_b.001", "fir_twig_main_c.001")]
trunk_material = bpy.data.materials.new("FirBark")
needle_material = bpy.data.materials.new("FirNeedles")
bpy.ops.object.select_all(action="DESELECT")
rng = random.Random(2026)
selected = []


def copy(source, material, offset, rotation, scale):
    obj = source.copy()
    obj.data = source.data.copy()
    obj.data.materials.clear()
    obj.data.materials.append(material)
    scene.collection.objects.link(obj)
    obj.parent = None
    obj.location = offset
    obj.rotation_euler = rotation
    obj.scale = scale
    obj.hide_render = False
    obj.hide_viewport = False
    obj.hide_set(False)
    selected.append(obj)
    return obj


trunk = copy(originals[0], trunk_material, (0, 0, 0), (0, 0, 0), (1, 1, 1))
bpy.context.view_layer.objects.active = trunk
mod = trunk.modifiers.new("Backdrop mesh reduction", "DECIMATE")
mod.ratio = .26
bpy.ops.object.modifier_apply(modifier=mod.name)

for n in range(15):
    z = 1.8 + n * .70
    radius = 1.87 * (1.0 - n / 16) ** .62
    for j in range(5):
        angle = n * 1.9 + math.tau * j / 5 + rng.uniform(-.22, .22)
        d = radius * rng.uniform(.54,.86)
        scale = radius * rng.uniform(.86,1.05)
        copy(originals[1 + (n+j)%3], needle_material,
             (math.cos(angle)*d, math.sin(angle)*d, z+rng.uniform(-.11,.11)),
             (rng.uniform(-.3,.3),rng.uniform(-.3,.3),angle),
             (scale,scale,scale))
for obj in selected:
    obj.select_set(True)
bpy.context.view_layer.objects.active = trunk
bpy.ops.object.join()
trunk.name = "WindowFir"
scene.cursor.location = (0,0,0)
bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
bpy.ops.export_scene.fbx(filepath=str(output), use_selection=True, object_types={"MESH"},
                         mesh_smooth_type="FACE", apply_unit_scale=True, axis_forward="-Y", axis_up="Z")
