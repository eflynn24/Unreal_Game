import unreal

for path in ("/Game/Evergreen/Reception/Meshes/SM_WindowFir",
             "/Game/Evergreen/Reception/Meshes/SM_WindowPine"):
    mesh = unreal.load_asset(path)
    if not mesh:
        unreal.log_warning("Missing tree: " + path)
        continue
    bounds = mesh.get_bounds()
    unreal.log("TREE " + path + " bounds=" + str(bounds))
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        unreal.log("TREE SLOT " + str(index) + " " + str(slot))
