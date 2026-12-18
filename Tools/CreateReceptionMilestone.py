"""Assemble the native UE reception level in a Windows 5.8.4 project.

The FBX files and textures come from ModelReception.py and TextureReception.py.
No Unity content is used for the reception or its view through the windows.
"""
import json
import math
from pathlib import Path
import random
import unreal

MAP = "/Game/Evergreen/Maps/DesertLantern_Reception"
ROOT = "/Game/Evergreen/Reception"
INPUT = Path(unreal.Paths.project_saved_dir()) / "ReceptionSource"
EDITOR = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ASSET = unreal.EditorAssetLibrary
SAVE = unreal.EditorLoadingAndSavingUtils
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EDIT = unreal.MaterialEditingLibrary

FINISHES = {
    "Walnut": ((1.00, .94, .86), .44, "Wood", "Wood_N", 0, None),
    "DarkWood": ((.50, .47, .40), .58, "Wood", "Wood_N", 0, None),
    "Green": ((.75, .87, .70), .34, "Counter", "Plaster_N", 0, None),
    "Accent": ((.83, .95, .89), .84, "Accent", "Plaster_N", 0, None),
    "Plaster": ((.88, .86, .80), .79, "Plaster", "Plaster_N", 0, None),
    "Tile": ((1.0, .93, .83), .47, "Tile", "Tile_N", 0, None),
    "Beige": ((.49, .40, .27), .61, None, "Plaster_N", 0, None),
    "Black": ((.023, .024, .019), .46, None, "Plaster_N", 0, None),
    "Bronze": ((.49, .29, .094), .32, None, None, .75, None),
    "Glass": ((.61, .73, .64), .13, None, None, 0, .11),
    "Fabric": ((.88, .97, .80), .88, "Fabric", "Fabric_N", 0, None),
    "Plaid": ((.86, .82, .75), .93, "Plaid", "Fabric_N", 0, None),
    "Linen": ((.68, .56, .41), .84, None, "Fabric_N", 0, None),
    "White": ((.72, .66, .54), .72, None, "Fabric_N", 0, None),
    "Leaf": ((.68, .85, .59), .79, "Accent", "Plaster_N", 0, None),
    "Terracotta": ((.31, .17, .095), .68, None, "Plaster_N", 0, None),
    "Shade": ((.91, .65, .34), .66, None, "Fabric_N", 0, None),
    "Screen": ((.95, 1.0, .89), .43, "Screen_Facing", None, 0, None),
    "Sign": ((.98, .93, .87), .64, "Sign", None, 0, None),
    "Poster": ((.96, .92, .84), .73, "Poster", None, 0, None),
    "ForestArt": ((.84, .88, .82), .71, "ForestArt", None, 0, None),
    "Rug": ((.88, .85, .76), .93, "Rug", None, 0, None),
    "Paper": ((.92, .88, .79), .81, "Paper", None, 0, None),
    "Cork": ((.82, .78, .70), .88, "Cork", "Plaster_N", 0, None),
    "Asphalt": ((.76, .78, .79), .86, "Asphalt", "Plaster_N", 0, None),
    "FirBark": ((.80,.73,.63), .88, "FirBark", None, 0, None),
    "FirNeedles": ((.73,.81,.64), .84, "FirNeedles", None, 0, None),
}


def setp(obj, name, value):
    obj.set_editor_property(name, value)
    return obj


def get(path):
    return ASSET.load_asset(path) if ASSET.does_asset_exist(path) else None


def new_asset(name, path, klass, factory):
    return get(path + "/" + name) or TOOLS.create_asset(name, path, klass, factory)


def import_asset(filename, directory, name, options=None):
    existing = get(directory + "/" + name)
    if existing:
        return existing
    task = unreal.AssetImportTask()
    setp(task, "filename", str(INPUT / filename))
    setp(task, "destination_path", directory)
    setp(task, "destination_name", name)
    setp(task, "automated", True)
    setp(task, "save", True)
    if options:
        setp(task, "options", options)
    TOOLS.import_asset_tasks([task])
    asset = get(directory + "/" + name)
    if not asset and task.imported_object_paths:
        asset = ASSET.load_asset(task.imported_object_paths[0])
    if not asset:
        raise RuntimeError("Could not import " + filename)
    return asset


def tex(name):
    return import_asset(name + ".png", ROOT + "/Textures", "T_" + name)


def make_finish(name, base, rough, albedo, normal, metal, opacity, tiling=1.0):
    folder = ROOT + "/Materials"
    parent = new_asset("M_" + name, folder, unreal.Material, unreal.MaterialFactoryNew())
    instance = get(folder + "/MI_" + name)
    if instance:
        return instance
    EDIT.delete_all_material_expressions(parent)
    node = lambda cls, x, y: EDIT.create_material_expression(parent, cls, x, y)
    tint = node(unreal.MaterialExpressionVectorParameter, -440, 0)
    setp(tint, "parameter_name", "Tint")
    setp(tint, "default_value", unreal.LinearColor(*base, 1))
    uv = node(unreal.MaterialExpressionTextureCoordinate, -670, 205)
    setp(uv, "u_tiling", tiling)
    setp(uv, "v_tiling", tiling)
    colors = tint
    if albedo:
        sample = node(unreal.MaterialExpressionTextureSampleParameter2D, -440, 210)
        setp(sample, "parameter_name", "Albedo")
        setp(sample, "texture", tex(albedo))
        EDIT.connect_material_expressions(uv, "", sample, "UVs")
        colors = node(unreal.MaterialExpressionMultiply, -160, 65)
        EDIT.connect_material_expressions(tint, "RGB", colors, "A")
        EDIT.connect_material_expressions(sample, "RGB", colors, "B")
    EDIT.connect_material_property(colors, "RGB" if colors == tint else "", unreal.MaterialProperty.MP_BASE_COLOR)
    if normal:
        normal_tex = tex(normal)
        setp(normal_tex, "compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        setp(normal_tex, "srgb", False)
        ASSET.save_loaded_asset(normal_tex)
        sample = node(unreal.MaterialExpressionTextureSampleParameter2D, -440, 465)
        setp(sample, "parameter_name", "Normal")
        setp(sample, "texture", normal_tex)
        setp(sample, "sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        EDIT.connect_material_expressions(uv, "", sample, "UVs")
        EDIT.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_NORMAL)
    for i, (label, number, output) in enumerate((
        ("Roughness", rough, unreal.MaterialProperty.MP_ROUGHNESS),
        ("Metallic", metal, unreal.MaterialProperty.MP_METALLIC),
    )):
        scalar = node(unreal.MaterialExpressionScalarParameter, -165, 320 + 150*i)
        setp(scalar, "parameter_name", label)
        setp(scalar, "default_value", number)
        EDIT.connect_material_property(scalar, "", output)
    if name == "FirNeedles":
        setp(parent, "blend_mode", unreal.BlendMode.BLEND_MASKED)
        setp(parent, "two_sided", True)
        EDIT.connect_material_property(sample, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    if opacity is not None:
        setp(parent, "blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        setp(parent, "two_sided", True)
        scalar = node(unreal.MaterialExpressionScalarParameter, -165, 650)
        setp(scalar, "parameter_name", "Opacity")
        setp(scalar, "default_value", opacity)
        EDIT.connect_material_property(scalar, "", unreal.MaterialProperty.MP_OPACITY)
    if name in ("Shade", "Screen"):
        EDIT.connect_material_property(colors, "RGB" if colors == tint else "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if name in ("Rug", "Poster", "Sign", "ForestArt", "Screen"):
        setp(parent, "two_sided", True)
    EDIT.recompile_material(parent)
    ASSET.save_loaded_asset(parent)
    instance = new_asset("MI_" + name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    EDIT.set_material_instance_parent(instance, parent)
    ASSET.save_loaded_asset(instance)
    return instance


def import_mesh(name, finishes):
    option = unreal.FbxImportUI()
    setp(option, "automated_import_should_detect_type", False)
    setp(option, "mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    setp(option, "import_mesh", True)
    setp(option, "import_materials", False)
    setp(option, "import_textures", False)
    options = option.static_mesh_import_data
    setp(options, "combine_meshes", True)
    setp(options, "auto_generate_collision", True)
    setp(options, "normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS)
    mesh = import_asset(name + ".fbx", ROOT + "/Meshes", "SM_" + name, option)
    slots = mesh.get_editor_property("static_materials")
    for index, slot in enumerate(slots):
        label = str(slot.get_editor_property("material_slot_name"))
        imported = str(slot.get_editor_property("imported_material_slot_name"))
        material = finishes.get(label, finishes.get(imported))
        if not material:
            raise RuntimeError(f"Unmapped finish {name}: {label} / {imported}")
        mesh.set_material(index, material)
    ASSET.save_loaded_asset(mesh)
    return mesh


def vector(values):
    return unreal.Vector(*values)


def rot(yaw=0, pitch=0, roll=0):
    return unreal.Rotator(pitch=pitch, yaw=yaw, roll=roll)


def actor(cls, label, location, yaw=0, pitch=0, folder="Reception"):
    a = EDITOR.spawn_actor_from_class(cls, vector(location), rot(yaw, pitch))
    a.set_actor_label(label)
    if hasattr(a, "set_folder_path"):
        a.set_folder_path(folder)
    return a


def authored(mesh, label, where, yaw=0, scale=(1,1,1), collision=True, folder="Reception/Furniture"):
    a = actor(unreal.StaticMeshActor, label, where, yaw, folder=folder)
    component = a.static_mesh_component
    component.set_static_mesh(mesh)
    component.set_collision_profile_name("BlockAll" if collision else "NoCollision")
    a.set_actor_scale3d(vector(scale))
    return a


def box(label, where, dimensions, finish, folder="Reception/Architecture", yaw=0, collision=True):
    a = authored(ASSET.load_asset("/Engine/BasicShapes/Cube.Cube"), label, where, yaw,
                 tuple(v / 100.0 for v in dimensions), collision, folder)
    a.static_mesh_component.set_material(0, finish)
    return a


def set_tags(a, *tags):
    a.tags = [unreal.Name(tag) for tag in tags]


def light(kind, label, where, power, radius, shade, yaw=0, pitch=-90):
    a = actor(kind, label, where, yaw, pitch, "Reception/Lighting")
    component = a.get_component_by_class(unreal.LightComponent)
    setp(component, "mobility", unreal.ComponentMobility.MOVABLE)
    component.set_intensity(power)
    component.set_light_color(unreal.LinearColor(*shade, 1))
    if radius:
        component.set_attenuation_radius(radius)
    return component


def architecture(mat):
    shell = "Reception/Architecture"
    box("Warm clay tile floor", (388, 0, -8), (784, 730, 16), mat["Floor"])
    box("Plaster ceiling", (388, 0, 326), (784, 730, 16), mat["Plaster"])
    for x in (4, 233, 480, 739):
        box("Rough-sawn ceiling beam", (x,0,306), (23,723,27), mat["DarkWood"])
    for x in range(48, 739, 48):
        box("Ceiling board seam", (x,0,317), (1.3,721,1.3), mat["Linen"], collision=False)
    box("Rear plaster wall", (-4, 0, 158), (16, 728, 320), mat["Plaster"])
    box("Coffee wall", (387, 366, 158), (792, 16, 320), mat["Plaster"])
    box("Forest green desk wall", (241, -363, 158), (488, 16, 320), mat["Accent"])
    box("Office door return wall", (684, -363, 158), (181, 16, 320), mat["Accent"])
    box("Office lintel", (543,-363,272), (117,16,94), mat["Accent"])
    for x, length in ((242,488),(684,179)):
        box("Stained reception wainscoting", (x,-354,49), (length,3,98), mat["Walnut"])
        box("Wainscot cap", (x,-352,100), (length,5,6), mat["DarkWood"])
        for panel in range(0, length, 17):
            box("Vertical millwork", (x-length/2+panel,-351,48), (1.7,1.5,93), mat["DarkWood"], collision=False)
    for y, finish in ((-351,"Walnut"),(355,"Walnut")):
        box("Wood ceiling trim", (385,y,298), (772,12,12), mat[finish])
    box("Office timber floor", (552,-500,-8), (285,270,16), mat["Floor"])
    box("Office plaster ceiling", (552,-500,326), (285,270,16), mat["Plaster"])
    for x in (408,691):
        box("Small office side wall", (x,-502,160), (16,278,320), mat["Plaster"])
    box("Office rear wall", (550,-637,160), (286,16,320), mat["Accent"])
    for x in (488,599):
        box("Office door jamb", (x,-363,116), (10,22,227), mat["DarkWood"])
    box("Office casing head", (544,-363,228), (121,22,12), mat["DarkWood"])
    # The front has one wide picture window, a separate transom and a glazed door.
    box("Front window sill wall", (776,-140,47), (18,423,94), mat["Walnut"])
    box("Front picture-window top wall", (776,-140,284), (18,423,69), mat["Plaster"])
    box("Front left jamb", (776,-354,160), (18,22,320), mat["DarkWood"])
    box("Front dividing pier", (776,79,160), (18,31,320), mat["Plaster"])
    box("Front right pane wall", (776,297,161), (18,138,320), mat["Plaster"])
    box("Door transom head", (776,160,299), (18,135,42), mat["Plaster"])
    for y in (-333,-202,-65,61,97,221):
        box("Front timber mullion", (772,y,178), (22,8,168 if y < 90 else 291), mat["DarkWood"])
    for z in (96,249):
        box("Picture window sash rail", (772,-135,z), (21,401,8), mat["DarkWood"])
    box("Door transom rail", (772,160,229),(21,131,8),mat["DarkWood"])
    for name, center, size in (
        ("Picture glazing", (777,-135,173),(2.5,393,146)),
        ("Entrance transom glazing", (777,160,255),(2.5,124,45)),
    ):
        a = box(name, center, size, mat["Glass"])
        a.static_mesh_component.set_cast_shadow(False)
    box("Picture window stool", (761,-135,93),(31,409,6),mat["Walnut"])
    box("Coffee wall wainscot", (385,356,48),(766,4,96),mat["Walnut"])


def mounted_door(mesh, name, where, yaw, expected_delta):
    hinge = actor(unreal.TargetPoint, name + " hinge", where, yaw, folder="Reception/Doors")
    setp(hinge.root_component, "mobility", unreal.ComponentMobility.MOVABLE)
    set_tags(hinge, "EvergreenInteractable=Door", "EvergreenDoorId=" + name.replace(" ", "_"))
    slab = authored(mesh, name, where, yaw, folder="Reception/Doors")
    bounds, extent = slab.get_actor_bounds(False)
    delta = bounds - vector(where)
    if delta.dot(vector(expected_delta)) < 0:
        # Different FBX scene conversion options can reverse the leaf's local Y axis.
        slab.set_actor_scale3d(unreal.Vector(1, -1, 1))
    setp(slab.static_mesh_component, "mobility", unreal.ComponentMobility.MOVABLE)
    slab.attach_to_actor(hinge, "None", unreal.AttachmentRule.KEEP_WORLD,
                         unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)
    return hinge


def setup(world, materials, meshes):
    blueprint = get(ROOT + "/BP_ReceptionIntroduction")
    if not blueprint:
        factory = unreal.BlueprintFactory()
        setp(factory, "parent_class", unreal.EvergreenReceptionGameMode.static_class())
        blueprint = TOOLS.create_asset("BP_ReceptionIntroduction", ROOT, unreal.Blueprint, factory)
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    ASSET.save_loaded_asset(blueprint)
    settings = world.get_world_settings()
    setp(settings, "default_game_mode", unreal.load_class(None, ROOT + "/BP_ReceptionIntroduction.BP_ReceptionIntroduction_C"))
    architecture(materials)
    pieces = [
        ("ReceptionCounter","Reception counter",(239,-113,0),0,(1,1,1),True),
        ("RetroWorkstation","Beige CRT and keyboard",(139,-118,110),90,(1,1,1),False),
        ("DeskTelephone","Corded desk phone",(80,-81,110),20,(1,1,1),False),
        ("RegistrationLedger","Open registration book",(306,-101,110),18,(1,1,1),False),
        ("ReceptionBell","Brass reception bell",(392,-105,110),0,(1,1,1),False),
        ("DeskBrassLamp","Brass work lamp",(240,-135,110),-62,(1,1,1),False),
        ("CoffeeMug","Caretaker mug",(266,-78,110),40,(1,1,1),False),
        ("Paperwork","Forecourt notes",(358,-139,110),-12,(1,1,1),False),
        ("RoomKeyCubbies","Twelve brass-key cubbies",(222,-349,110),90,(1,1,1),True),
        ("MotelSign","Desert Lantern wood sign",(225,-349,215),-90,(1,1,.93),False),
        ("ForestArtwork","Framed forest lake",(448,-348,118),-90,(1,1,1),False),
        ("NoticeBoard","Guest notices",(655,-348,125),-90,(1,1,1),False),
        ("AnalogClock","Wall clock",(653,-348,253),-90,(1,1,1),False),
        ("BrochureRack","Local attractions brochures",(697,-292,0),-12,(1,1,1),True),
        ("GuestArmchair","West guest chair",(686,-218,0),-10,(1,1,1),True),
        ("GuestArmchair","East guest chair",(682,-22,0),10,(1,1,1),True),
        ("SideTable","Reading side table",(685,-120,0),0,(1,1,1),True),
        ("GuestTableLamp","Guest reading lamp",(680,-119,67),0,(1,1,1),False),
        ("WoodlandRug","Guest seating woodland rug",(607,-133,.3),0,(1,1,1),False),
        ("WoodlandRug","Desk runner",(232,-41,.3),0,(1.25,.41,1),False),
        ("PlaidValance","Window valance",(751,-137,255),0,(1,1.43,1),False),
        ("PottedPlant","Window sill plant",(749,-261,98),0,(.84,.84,.84),False),
        ("PottedPlant","Front window succulent",(751,-29,98),95,(.58,.58,.58),False),
        ("PottedPlant","Desk wall ivy",(58,-330,209),10,(1,1,1.1),False),
        ("CoffeeCabinet","Coffee and refreshments cabinet",(520,317,0),0,(1,1,1),True),
        ("CoffeeBrewer","Drip coffee brewer",(442,307,100),0,(1,1,1),False),
        ("CoffeeService","Cups, creamer jars and stirrers",(530,297,100),-4,(1,1,1),False),
        ("CoffeeMug","Spare ceramic cup",(582,301,100),0,(1,1,1),False),
        ("TourismPoster","Pine Valley framed print",(533,352,149),90,(1,1,1),False),
        ("PottedPlant","Coffee station greenery",(602,312,100),45,(.55,.55,.70),False),
        ("CeilingFan","Walnut ceiling fan",(462,28,316),0,(1,1,1),False),
        ("SideTable","Employee writing console",(551,-562,0),0,(2.6,1.2,1.18),True),
        ("Paperwork","Employee records",(539,-555,79),0,(1,1,1),False),
        ("GuestArmchair","Employee chair",(550,-478,0),-90,(1,1,1),True),
        ("ForestArtwork","Office framed art",(659,-613,133),90,(1,1,1),False),
    ]
    for mesh, name, xyz, yaw, scale, collision in pieces:
        authored(meshes[mesh], name, xyz, yaw, scale, collision)
    mounted_door(meshes["GlazedEntrance"], "Glass reception entrance", (775,102,1), 0, (0,1,0))
    mounted_door(meshes["OfficeDoor"], "Employee office door", (494,-361,1), -90, (1,0,0))

    # The window view uses a small self-contained apron and woodland backdrop.
    exterior = "Reception/Window View"
    box("Parking apron", (1240,0,-10),(1100,1750,20),materials["Apron"],exterior)
    box("Forest floor beyond asphalt", (1770,0,-44),(1900,3820,70),materials["Accent"],exterior)
    for i in range(6):
        box("Parking bay line", (1155,-470+175*i,1),(410,8,2),materials["Linen"],exterior,collision=False)
    rnd = random.Random(127)
    for i in range(27):
        x = rnd.uniform(1280,2630)
        y = rnd.uniform(-1620,1740)
        if x < 1820 and abs(y) < 565:
            continue
        scale = rnd.uniform(.79,1.75)
        authored(meshes["WindowPine"], "Forest spruce", (x,y,-13),rnd.uniform(0,360),
                 (scale,scale,scale),False,exterior)

    start = actor(unreal.PlayerStart, "Reception player start", (292,47,90), -66, folder="Reception/Gameplay")
    set_tags(start, "EvergreenSpawn=Reception")
    desk = actor(unreal.TargetPoint, "Front desk interaction", (142,-206,112), folder="Reception/Gameplay")
    set_tags(desk, "EvergreenInteractable=FrontDesk")
    camera = actor(unreal.CameraActor, "Reference view", (32,-48,161),10,-2,"Reception/Gameplay")
    set_tags(camera, "EvergreenReceptionMenuCamera")
    camera.camera_component.set_field_of_view(82)
    actor(unreal.CameraActor,"Seating and glazed entry", (416,142,165),-18,-4,"Reception/Gameplay").camera_component.set_field_of_view(76)

    sun = light(unreal.DirectionalLight,"Late afternoon sunlight",(0,0,500),38000,0,(1.0,.87,.72),166,-29)
    setp(sun,"atmosphere_sun_light",True)
    setp(sun,"light_source_angle",1.25)
    actor(unreal.SkyAtmosphere,"Forest sky atmosphere",(0,0,0),folder="Reception/Lighting")
    sky = actor(unreal.SkyLight,"Daylight and room reflections",(500,0,355),folder="Reception/Lighting")
    component = sky.get_component_by_class(unreal.SkyLightComponent)
    setp(component,"mobility",unreal.ComponentMobility.MOVABLE)
    setp(component,"real_time_capture",True)
    component.set_intensity(.68)
    for name, xyz, power, radius, color in (
        ("Ceiling fan practical",(462,28,275),460,540,(1,.78,.53)),
        ("Guest reading lamp",(680,-119,113),210,270,(1,.70,.42)),
        ("Brass work lamp",(255,-129,151),88,210,(1,.79,.50)),
        ("Desk left sconce",(75,-331,247),240,260,(1,.71,.43)),
        ("Desk right sconce",(393,-331,247),240,260,(1,.71,.43)),
        ("Employee office light",(545,-507,278),360,310,(1,.82,.61)),
        ("Entry ceiling practical",(682,149,282),370,460,(1,.79,.56)),
    ):
        lamp = light(unreal.PointLight,name,xyz,power,radius,color)
        setp(lamp, "source_radius", 16.0)
    window = light(unreal.RectLight,"Soft front-window daylight",(763,-142,184),1600,660,(1,.95,.84),180,-8)
    setp(window,"source_width",350.0)
    setp(window,"source_height",137.0)
    volume = actor(unreal.PostProcessVolume, "Reception exposure", (380,0,150),folder="Reception/Lighting")
    setp(volume,"unbound",True)
    post = volume.get_editor_property("settings")
    for field, value in (
        ("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM),
        ("auto_exposure_min_brightness", 7.8),
        ("auto_exposure_max_brightness", 11.6),
        ("auto_exposure_bias", .15),
    ):
        setp(post,"override_" + field,True)
        setp(post,field,value)
    setp(volume,"settings",post)


def lettering(label, xyz, yaw, content, size):
    text = actor(unreal.TextRenderActor, label, xyz, yaw, folder="Reception/Signs")
    component = text.text_render
    component.set_text(unreal.Text(content))
    component.set_world_size(size)
    component.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    component.set_text_render_color(unreal.Color(221,191,133,255))
    return text


def refine(world):
    actors = {a.get_actor_label(): a for a in EDITOR.get_all_level_actors()}
    sun = actors["Late afternoon sunlight"].get_component_by_class(unreal.DirectionalLightComponent)
    sun.set_intensity(3100.0)
    sun.set_light_color(unreal.LinearColor(1, .91, .77, 1))
    actors["Daylight and room reflections"].get_component_by_class(unreal.SkyLightComponent).set_intensity(.43)
    actors["Soft front-window daylight"].get_component_by_class(unreal.RectLightComponent).set_intensity(575.0)
    for name, power in (("Desk left sconce", 435), ("Desk right sconce", 410),
                        ("Guest reading lamp", 260), ("Ceiling fan practical", 585)):
        actors[name].get_component_by_class(unreal.PointLightComponent).set_intensity(power)
    fill = light(unreal.RectLight,"Reflected desk-side light",(197,135,258),920,660,(1,.78,.59),-93,-29)
    setp(fill,"source_width",234.0)
    setp(fill,"source_height",108.0)
    setp(fill,"cast_shadows",False)
    volume = actors["Reception exposure"]
    post = volume.get_editor_property("settings")
    setp(post,"auto_exposure_min_brightness", 7.15)
    setp(post,"auto_exposure_max_brightness", 9.65)
    setp(post,"auto_exposure_bias", .05)
    setp(volume,"settings",post)

    camera = actors["Reference view"]
    camera.set_actor_location(vector((38,108,152)),False,True)
    camera.set_actor_rotation(rot(-12,-7),False)
    camera.camera_component.set_field_of_view(93)
    start = actors["Reception player start"]
    start.set_actor_location(vector((292,29,90)),False,True)
    start.set_actor_rotation(rot(-58,-5),False)
    window = actors["Seating and glazed entry"]
    window.set_actor_location(vector((437,132,148)),False,True)
    window.set_actor_rotation(rot(-7,-5),False)

    imported_fir = INPUT / "WindowFir.fbx"
    if imported_fir.exists():
        fir = import_mesh("WindowFir", {
            name:make_finish(name,*FINISHES[name]) for name in ("FirBark","FirNeedles")
        })
        for trunk in EDITOR.get_all_level_actors():
            if trunk.get_actor_label().startswith("Forest spruce"):
                trunk.static_mesh_component.set_static_mesh(fir)
                p = trunk.get_actor_location()
                trunk.set_actor_location(vector((p.x + 450, p.y, -7)),False,True)
                trunk.set_actor_scale3d(unreal.Vector(.72,.72,.76))

    screen_material = get(ROOT + "/Materials/MI_Screen")
    if screen_material and (INPUT / "Screen_Facing.png").exists():
        EDIT.set_material_instance_texture_parameter_value(screen_material,"Albedo",tex("Screen_Facing"))
        ASSET.save_loaded_asset(screen_material)
    sample = get("/Game/Characters/Paragon/Global/MaterialLayers/Wood/T_ChestWood")
    if sample:
        sample_path = ROOT + "/Textures/T_WeatheredWoodSample"
        if not ASSET.does_asset_exist(sample_path):
            ASSET.duplicate_asset(sample.get_path_name(), sample_path)
        weathered = get(sample_path)
        if weathered:
            ASSET.save_loaded_asset(weathered)
            timber = get(ROOT + "/Materials/MI_DarkWood")
            EDIT.set_material_instance_texture_parameter_value(timber,"Albedo",weathered)
            EDIT.set_material_instance_vector_parameter_value(timber,"Tint",unreal.LinearColor(.63,.49,.35,1))
            ASSET.save_loaded_asset(timber)

    deep_wood = get(ROOT + "/Materials/MI_DarkWood")
    box("Check-in schedule plaque",(297,-65,64),(92,3.8,33),deep_wood,"Reception/Signs",collision=False)
    lettering("Published check-in",(297,-61,73),90,"CHECK IN    3:00 PM",7.0)
    lettering("Published check-out",(297,-61,59),90,"CHECK OUT   11:00 AM",6.5)
    for index in range(12):
        row,col=divmod(index,8)
        lettering("Key fob "+str(101+index),(360-col*39.5,-335,192-row*24),90,str(101+index),3.1)

    for name, xyz, yaw, content, size in (
        ("Office plaque",(543,-352,155),90,"OFFICE",7.2),
        ("Motel reception door sign",(765,161,161),180,"MOTEL RECEPTION",7.0),
        ("Local attractions",(679,-293,142),180,"LOCAL ATTRACTIONS",5.7),
    ):
        text = lettering(name,xyz,yaw,content,size)
        door = "OfficeDoor" if name == "Office plaque" else "Entrance" if "door" in name else None
        if door:
            owner = actors["Employee office door hinge" if door == "OfficeDoor" else "Glass reception entrance hinge"]
            setp(text.root_component,"mobility",unreal.ComponentMobility.MOVABLE)
            text.attach_to_actor(owner,"None",unreal.AttachmentRule.KEEP_WORLD,
                                 unreal.AttachmentRule.KEEP_WORLD,unreal.AttachmentRule.KEEP_WORLD,False)


def main():
    if ASSET.does_asset_exist(MAP):
        raise RuntimeError("The reception level already exists. Open it for manual editing.")
    ue_console = unreal.SystemLibrary
    # Use the deterministic legacy FBX importer with authored slot names.
    world = SAVE.new_blank_map(False)
    ue_console.execute_console_command(world, "Interchange.FeatureFlags.Import.FBX 0")
    finishes = {name:make_finish(name,*entry) for name,entry in FINISHES.items()}
    finishes["Floor"] = make_finish("FloorTile",*FINISHES["Tile"],tiling=4.0)
    finishes["Apron"] = make_finish("ParkingAsphalt",*FINISHES["Asphalt"],tiling=7.0)
    meshes = {file.stem:import_mesh(file.stem,finishes) for file in sorted(INPUT.glob("*.fbx"))}
    setup(world,finishes,meshes)
    refine(world)
    ASSET.make_directory("/Game/Evergreen/Maps")
    if not SAVE.save_map(world,MAP):
        raise RuntimeError("Saving the reception level failed")
    report = {"map":MAP,"meshes":sorted(meshes),"actorCount":len(EDITOR.get_all_level_actors())}
    (INPUT.parent / "ReceptionBuild.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
    unreal.log("Reception milestone saved: " + json.dumps(report))


if __name__ == "__main__":
    main()
