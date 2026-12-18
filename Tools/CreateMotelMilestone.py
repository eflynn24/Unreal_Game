"""Extend the saved native reception with the Desert Lantern motel and its grounds.

Run in Unreal Editor 5.8.4. Architecture, placement and the new furniture
meshes are authored with Unreal Static Meshes and Geometry Script.
"""
from pathlib import Path
import json
import math
import random
import unreal
import CreateReceptionMilestone as reception

SOURCE = reception.MAP
MAP = "/Game/Evergreen/Maps/DesertLantern_Motel"
ROOT = "/Game/Evergreen/Motel"
ACTORS = reception.EDITOR
ASSETS = reception.ASSET
SAVE = reception.SAVE
ROOM_WIDTH = 466.0
FLOOR_HEIGHT = 314.0
ROOMS_PER_FLOOR = 6
materials = {}
meshes = {}


def mesh_asset(name, details):
    """Bake bevelled native pieces into an editable static mesh with separate finish slots."""
    path = ROOT + "/Meshes/SM_" + name
    existing = reception.get(path)
    if existing:
        return existing
    dynamic = unreal.new_object(unreal.DynamicMesh)
    slots = list(dict.fromkeys(detail[3] for detail in details))
    origin = unreal.GeometryScriptPrimitiveOriginMode.CENTER
    for form, xyz, dimensions, finish, bevel in details:
        shape = unreal.new_object(unreal.DynamicMesh)
        transform = unreal.Transform(location=unreal.Vector(*xyz))
        options = unreal.GeometryScriptPrimitiveOptions()
        if form == "cylinder":
            unreal.GeometryScript_Primitives.append_cylinder(
                shape, options, transform, dimensions[0], dimensions[2], 28, 0, True, origin)
        elif form == "sphere":
            radius = max(dimensions) / 2
            scale = tuple(value / (2 * radius) for value in dimensions)
            transform = unreal.Transform(location=unreal.Vector(*xyz), scale=unreal.Vector(*scale))
            unreal.GeometryScript_Primitives.append_sphere_lat_long(shape, options, transform, radius, 16, 20)
        else:
            unreal.GeometryScript_Primitives.append_box(shape, options, transform, *dimensions, 0, 0, 0, origin)
            if bevel:
                bevel_options = unreal.GeometryScriptMeshBevelOptions()
                bevel_options.bevel_distance = bevel
                unreal.GeometryScript_MeshModeling.apply_mesh_polygroup_bevel(shape, bevel_options)
        for face in range(shape.get_triangle_count()):
            unreal.GeometryScript_Materials.set_triangle_material_id(shape, face, slots.index(finish))
        unreal.GeometryScript_MeshEdits.append_mesh(dynamic, shape, unreal.Transform())
    settings = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    settings.enable_recompute_tangents = True
    settings.enable_collision = True
    settings.collision_mode = unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
    result = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dynamic, path, settings)
    asset = result[0] if isinstance(result, (list, tuple)) else result
    if not asset:
        raise RuntimeError("Geometry Script could not bake " + name)
    for index, slot in enumerate(slots):
        asset.set_material(index, materials[slot])
    ASSETS.save_loaded_asset(asset)
    return asset


def piece(xyz, dimensions, finish, bevel=0., form="box"):
    return form, xyz, dimensions, finish, bevel


def model_furniture():
    bed = [
        piece((0,0,21),(137,203,37),"DarkWood",2.4),
        piece((0,0,37),(143,211,25),"Fabric",5),
        piece((0,0,56),(140,208,16),"Linen",4),
        piece((0,-95,68),(148,13,125),"Walnut",2.3),
        piece((0,-100,108),(129,10,32),"DarkWood",2.2),
        piece((0,-92,98),(113,7,42),"Walnut",2.6),
        piece((0,24,64),(143,150,7),"Rug",2.2),
        piece((-70,30,45),(5,138,42),"Rug",1.8),
        piece((70,30,45),(5,138,42),"Rug",1.8),
        piece((0,103,46),(139,5,37),"Rug",1.6),
        piece((-33,-69,71),(57,41,15),"White",4.1),
        piece((33,-69,71),(57,41,15),"White",4.1),
        piece((-37,-50,77),(32,22,16),"Fabric",3.5),
        piece((37,-50,77),(32,22,16),"Fabric",3.5),
    ]
    for x in (-70,70):
        bed.append(piece((x,-96,64),(10,11,125),"DarkWood",2.0))
        bed.append(piece((x,-96,127),(11,11,13),"Walnut",form="sphere"))
    sofa = [
        piece((0,0,39),(83,79,13),"Walnut",2),
        piece((0,0,48),(74,69,15),"Fabric",5),
        piece((0,34,71),(76,15,57),"DarkWood",2),
        piece((0,26,73),(67,12,51),"Fabric",4),
        piece((0,20,71),(40,19,36),"Plaid",4),
    ]
    for x in (-39,39):
        sofa.append(piece((x,0,69),(9,81,5),"Walnut",2))
        for y in (-34,34):
            sofa.append(piece((x,y,29),(7.5,8,58),"Walnut",1.3))
    worktable = [
        piece((0,0,77),(128,55,7),"Walnut",2.1),
        piece((0,0,65),(120,48,20),"DarkWood",1.8),
        piece((0,-26,64),(113,5,16),"Walnut",1.4),
        piece((0,-30,64),(5,0,4),"Bronze",form="cylinder"),
    ]
    for x in (-54,54):
        for y in (-18,18):
            worktable.append(piece((x,y,32.5),(8,8,65),"Walnut",1.1))
    stock = [
        piece((0,0,106),(142,11,202),"Walnut",1.2),
        piece((-67,25,106),(9,58,209),"DarkWood",1.2),
        piece((67,25,106),(9,58,209),"DarkWood",1.2),
    ]
    for tier, z in enumerate((30,72,113,155,200)):
        stock.append(piece((0,26,z),(140,60,6),"Walnut",1.7))
        if tier % 2 == 0:
            for level in range(3):
                for x in (-40,14):
                    stock.append(piece((x,29,z+6+level*7),(44,41,7),"Linen" if x<0 else "White",1.8))
        else:
            for x in (-50,-24,9,42):
                stock.append(piece((x,24,z+14),(18,18,27),"Beige" if x%2 else "Green",2))
                stock.append(piece((x,24,z+29),(5.7,0,4),"Bronze",form="cylinder"))
    cart = [
        piece((0,0,18),(100,58,6),"DarkWood",1.8),
        piece((0,0,56),(100,58,6),"DarkWood",1.8),
        piece((0,0,96),(100,58,6),"DarkWood",1.8),
        piece((22,0,113),(39,47,20),"Linen",2.8),
        piece((15,2,129),(45,42,12),"White",2.5),
        piece((-28,0,111),(25,45,23),"Plaid",3),
        piece((-7,21,113),(7.5,0,22),"Accent",form="cylinder"),
    ]
    for x in (-46,46):
        for y in (-25,25):
            cart.append(piece((x,y,56),(5,0,101),"Bronze",form="cylinder"))
            cart.append(piece((x,y,8),(8,0,11),"Black",form="cylinder"))
    washer = [
        piece((0,0,49),(70,68,95),"Beige",4.2),
        piece((0,0,94),(73,70,6),"White",1.7),
        piece((0,-37,81),(66,6,14),"Black",1.5),
        piece((-16,-41,81),(6,6,5),"Bronze",1.2),
        piece((0,-36,45),(43,8,43),"Black",3.2),
        piece((0,-42,45),(31,5,31),"Glass",3.0),
    ]
    fire_ring = [
        piece((0,0,7),(71,0,14),"Asphalt",form="cylinder"),
        piece((0,0,13),(46,0,13),"Black",form="cylinder"),
    ]
    for tier in range(2):
        for i in range(16):
            theta = (i + .5 * tier)*math.tau/16
            fire_ring.append(piece((math.cos(theta)*64,math.sin(theta)*64,14+tier*17),
                                   (25,24,18),"Plaster" if i%3 else "Linen",3.5))
    restroom = [
        piece((0,37,34),(42,50,28),"White",6.0),
        piece((0,26,20),(26,33,40),"White",4.6),
        piece((0,56,63),(42,20,37),"White",4.0),
        piece((0,56,83),(43,21,5),"Linen",1.7),
        piece((0,29,46),(34,35,7),"Linen",3.8),
    ]
    picnic = [
        piece((0,0,77),(184,69,7),"Walnut",2.1),
        piece((0,-57,43),(182,28,7),"DarkWood",2.5),
        piece((0,57,43),(182,28,7),"DarkWood",2.5),
    ]
    for x in (-68,68):
        picnic.append(piece((x,0,35),(12,146,9),"Walnut",1.6))
        for y in (-28,28):
            picnic.append(piece((x,y,37),(10,11,74),"Walnut",1.8))
    names = {"GuestBed":bed,"PorchChair":sofa,"GuestDesk":worktable,"LinenShelves":stock,"HousekeepingCart":cart,
             "LaundryWasher":washer,"FireRing":fire_ring,"GuestToilet":restroom,"PicnicTable":picnic}
    for name, recipe in names.items():
        meshes[name] = mesh_asset(name,recipe)


class Frame:
    def __init__(self, origin, yaw, folder):
        self.origin, self.yaw, self.folder = origin, yaw, folder
        angle = math.radians(yaw)
        self.cos, self.sin = math.cos(angle), math.sin(angle)

    def world(self, local):
        x,y,z = local
        ox,oy,oz = self.origin
        return ox+x*self.cos-y*self.sin, oy+x*self.sin+y*self.cos, oz+z

    def block(self, name, where, size, finish, angle=0, pitch=0, roll=0, collision=True):
        placed = reception.box(name,self.world(where),size,materials[finish],self.folder,self.yaw+angle,collision)
        if pitch or roll:
            placed.set_actor_rotation(reception.rot(self.yaw+angle,pitch,roll),False)
        return placed

    def prop(self, name, mesh, where, rotation=0, scale=(1,1,1), collision=True):
        return reception.authored(meshes[mesh],name,self.world(where),rotation+self.yaw,scale,collision,self.folder)

    def sign(self, name, where, normal_yaw, label, height):
        placed = reception.lettering(name,self.world(where),self.yaw+normal_yaw,label,height)
        placed.set_folder_path(self.folder)
        return placed

    def light(self, name, xyz, power=180,radius=245):
        light = reception.light(unreal.PointLight,name,self.world(xyz),power,radius,(1,.76,.51))
        light.get_owner().set_folder_path(self.folder)
        reception.setp(light,"source_radius",10.0)


def cloth_bath(room):
    room.block("Bathroom porcelain floor",(-523,134,2),(154,159,4),"FloorTile")
    room.block("Bathroom partition",(-516,54,128),(174,10,256),"Plaster")
    room.block("Bathroom side pier",(-440,186,126),(10,57,252),"Plaster")
    room.block("Bathroom lintel",(-440,129,230),(10,171,45),"Plaster")
    room.prop("Bathroom toilet","GuestToilet",(-548,145,4),0)
    room.block("Vanity cabinet",(-472,185,40),(56,43,77),"Green")
    room.block("Vanity stone counter",(-472,184,80),(61,51,5),"Plaster")
    room.block("Vanity mirror",(-466,208,138),(46,3,66),"Glass",collision=False)
    room.block("Shower glass panel",(-581,103,103),(3,95,202),"Glass")
    room.light("Bathroom globe",(-524,144,218),105,160)


def bath_hinge(room, number):
    hinge = reception.mounted_door(meshes["OfficeDoor"], f"Room {number} bathroom door",
        room.world((-440,59,3)), room.yaw, (-room.sin,room.cos,0))
    hinge.set_folder_path(room.folder)
    for child in hinge.get_attached_actors():
        child.set_folder_path(room.folder)


def timber_gable():
    path = ROOT + "/Meshes/SM_TimberGable"
    existing = reception.get(path)
    if existing:
        return existing
    mesh = unreal.new_object(unreal.DynamicMesh)
    poly = [unreal.Vector2D(-605,0),unreal.Vector2D(51,0),unreal.Vector2D(-274,103)]
    transform = unreal.Transform(location=unreal.Vector(0,0,596),
                                 rotation=reception.rot(0,0,-90))
    unreal.GeometryScript_Primitives.append_simple_extrude_polygon(
        mesh,unreal.GeometryScriptPrimitiveOptions(),transform,poly,11,0,True)
    options = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    result = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh,path,options)
    baked = result[0] if isinstance(result,(list,tuple)) else result
    if not baked:
        raise RuntimeError("Could not bake the native gable")
    baked.set_material(0,materials["Walnut"])
    ASSETS.save_loaded_asset(baked)
    return baked


def suite(wing, x_offset, index, floor, number):
    center_y = -index * ROOM_WIDTH
    z = floor * FLOOR_HEIGHT
    room = Frame(wing.world((x_offset,center_y,z)),wing.yaw,wing.folder+f"/Room {number}")
    room.block("Room carpet over subfloor",(-299,0,-5),(589,ROOM_WIDTH,10),"Fabric")
    room.block("Painted room ceiling",(-298,0,280),(596,ROOM_WIDTH,9),"Plaster")
    room.block("Rear timber and plaster wall",(-598,0,139),(12,ROOM_WIDTH,280),"Plaster")
    room.block("Green wall behind headboards",(-299,-ROOM_WIDTH/2,140),(609,13,280),"Accent")
    room.block("Room side wall",(-299,ROOM_WIDTH/2,140),(609,13,280),"Plaster")
    room.block("Room porch lintel",(-4,0,255),(14,ROOM_WIDTH,63),"Walnut")
    for name,y,width in (("Outer jamb wall",208,51),("Wall between entry and window",34,79),("End front panel",-188,89)):
        room.block(name,(-4,y,112),(14,width,223),"Walnut")
    room.block("Window apron",(-4,-82,44),(15,151,89),"Walnut")
    room.block("Window head casing",(-3,-82,219),(19,158,10),"DarkWood")
    window=room.block("Guest window glass",(-4,-82,151),(3,148,124),"Glass")
    window.static_mesh_component.set_cast_shadow(False)
    for y in (-157,-82,-7):
        room.block("Green sash vertical",(-2,y,150),(18,6,128),"Green")
    room.block("Window sill",(-12,-82,86),(25,156,6),"Walnut")
    room.block("Room front door left casing",(0,76,113),(22,9,229),"Green")
    room.block("Room front door right casing",(0,188,113),(22,9,229),"Green")
    hinge = reception.mounted_door(meshes["OfficeDoor"],f"Guest room {number} door",
                                    room.world((1,83,0)),wing.yaw,(-room.sin,room.cos,0))
    hinge.set_folder_path(room.folder)
    for child in hinge.get_attached_actors():
        child.set_folder_path(room.folder)
    room.sign(f"Room {number} number",(13,134,180),0,str(number),11.0)
    room.prop("Window plaid valance","PlaidValance",(-23,-82,224),0,(.9,.55,.66),False)
    room.prop("Pine quilt bed near window","GuestBed",(-169,-109,0))
    room.prop("Pine quilt second bed","GuestBed",(-350,-109,0))
    room.prop("Nightstand between beds","SideTable",(-260,-185,0))
    room.prop("Bedside fabric lamp","GuestTableLamp",(-260,-185,67),0,(.88,.88,.86),False)
    room.prop("Framed lakeside print","ForestArtwork",(-169,-220,153),-90,(1,1.8,.78),False)
    room.prop("Framed mountain print","ForestArtwork",(-351,-220,153),-90,(1,1.8,.78),False)
    room.prop("Wood writing desk","GuestDesk",(-276,194,0),0)
    room.prop("Desk armchair","PorchChair",(-276,133,0),0,(.70,.70,.73))
    room.prop("Guest desk telephone","DeskTelephone",(-246,195,82),180,(.84,.84,.84),False)
    room.prop("Desk reading lamp","GuestTableLamp",(-318,194,82),0,(.74,.74,.74),False)
    room.prop("Woven rug","WoodlandRug",(-218,48,.3),0,(.77,.68,.8),False)
    room.block("Luggage bench",(-528,-124,29),(85,51,55),"Walnut")
    room.block("Air conditioning console",(-30,-81,29),(46,135,43),"Beige")
    for grille in range(9):
        room.block("Air conditioning grille",(-55,-136+grille*13,32),(5,3,18),"Black",collision=False)
    cloth_bath(room)
    bath_hinge(room, number)
    room.light("Warm room ceiling practical",(-278,10,259),239,390)
    room.light("Bedside lamp glow",(-260,-183,105),137,180)
    room.light("Desk lamp glow",(-318,194,110),100,155)
    room.prop("Porch Adirondack chair","PorchChair",(95,-144,0),155,(.92,.92,.92))
    room.prop("Porch potted greenery","PottedPlant",(58,191,0),10,(1.36,1.36,1.36),False)
    room.block("Outdoor wall lamp plate",(12,59,200),(8,30,42),"Bronze",collision=False)
    room.block("Wall lantern glass",(21,59,190),(18,23,28),"Shade",collision=False)
    room.light("Entry lantern",(30,59,184),128,226)


def stairs(wing, end_y, label):
    stair = Frame(wing.world((297,end_y,0)),wing.yaw,wing.folder+"/"+label)
    n = 17
    rung = 25.0
    rise = FLOOR_HEIGHT/n
    for step in range(n):
        h = rise*(step+1)
        stair.block(f"Timber tread {step+1}",(0,-rung*step,h-4),(126,rung+.8,8),"Walnut")
        stair.block("Closed stair riser",(0,-rung*step+12,h-rise*.5),(121,4,rise),"DarkWood")
    for x in (-66,66):
        for i in (0,4,8,12,16):
            stair.block("Stair newel",(x,-rung*i,(i+1)*rise+50),(10,11,104),"Green")
        stair.block("Sloped stair handrail",(x,-rung*8,271),(10,525,10),"Green",
                    pitch=0,roll=-36.5)
    stair.block("Stair upper landing",(0,-rung*n-21,FLOOR_HEIGHT-8),(133,82,16),"Walnut")
    stair.block("Landing end guard",(0,-rung*n-59,FLOOR_HEIGHT+99),(134,10,11),"Green")
    for index in range(10):
        stair.block("Landing end picket",(-61+13.5*index,-rung*n-59,FLOOR_HEIGHT+48),(6,6,99),"Green")
    stair.block("Stair foot landing",(0,64,-8),(158,111,16),"FloorTile")


def wing(origin, yaw, count, numbers, label):
    frame = Frame(origin,yaw,label)
    length = count*ROOM_WIDTH
    mid_y = -(count-1)*ROOM_WIDTH/2
    for floor in (0,1):
        z = floor*FLOOR_HEIGHT
        frame.block("Covered gallery", (86,mid_y,z-10),(181,length+32,20),"Walnut")
        frame.block("Porch fascia board", (177,mid_y,z-12),(14,length+39,25),"DarkWood")
        for index in range(count):
            suite(frame,0,index,floor,numbers[floor][index])
        for n in range(count+1):
            y = ROOM_WIDTH/2 - n*ROOM_WIDTH
            if floor == 1 and n == 0:
                y -= 65
            frame.block("Forest green gallery column",(166,y,z+143),(19,22,286),"Green")
            for turn in (-1,1):
                frame.block("Porch knee brace",(166,y+turn*24,z+262),(13,74,12),"Walnut",roll=turn*37)
        if floor:
            rail_opening = 112
            frame.block("Gallery top rail",(175,mid_y-rail_opening/2,z+103),(13,length-rail_opening,10),"Green")
            frame.block("Gallery toe rail",(175,mid_y-rail_opening/2,z+13),(10,length-rail_opening,8),"Green")
            for n in range(math.ceil(rail_opening/14),round(length/14)):
                frame.block("Timber railing picket",(175,length*.5+mid_y-14*n,z+54),(5.5,5.5,96),"Green")
    mid = length/2-ROOM_WIDTH/2
    frame.block("Front shingle roof",(-48,-mid,FLOOR_HEIGHT+301),(483,length+85,18),"Asphalt",pitch=-19)
    frame.block("Back shingle roof",(-473,-mid,FLOOR_HEIGHT+301),(442,length+85,18),"Asphalt",pitch=20)
    frame.block("Long timber ridge",(-274,-mid,FLOOR_HEIGHT+386),(26,length+93,22),"DarkWood")
    frame.block("Porch gutter",(184,-mid,FLOOR_HEIGHT+222),(16,length+95,16),"Green")
    for end in (ROOM_WIDTH/2, ROOM_WIDTH/2-length):
        frame.prop("Closed timber gable end", "TimberGable", (0,end,0))
    stairs(frame,ROOM_WIDTH / 2 + 445,"Exterior stairs")
    frame.block("Upper gallery stair connector",(184,ROOM_WIDTH/2+21,FLOOR_HEIGHT-9),(337,94,18),"Walnut")
    frame.block("Connector guard rail",(110,ROOM_WIDTH/2+63,FLOOR_HEIGHT+99),(190,9,10),"Green")
    for n in range(14):
        frame.block("Connector guard picket",(25+n*14,ROOM_WIDTH/2+63,FLOOR_HEIGHT+51),(5,6,96),"Green")
    return frame


def reception_portico():
    frame = Frame((0,0,0),0,"Motel/Reception exterior")
    frame.block("Reception masonry skirt",(786,-140,25),(25,423,50),"Plaster")
    frame.block("Reception entrance threshold",(845,160,1),(145,152,9),"FloorTile")
    frame.block("Reception porch slab",(868,-5,-8),(199,749,16),"FloorTile")
    for y in (-343,337):
        frame.block("Stone porch column pier",(939,y,34),(46,46,68),"Plaster")
        frame.block("Solid timber porch post",(939,y,178),(21,21,224),"Walnut")
    frame.block("Porch outer oak header",(948,-4,277),(24,735,27),"DarkWood")
    frame.block("Reception porch south gable",(881,-180,324),(207,410,13),"Asphalt",roll=-19)
    frame.block("Reception porch north gable",(881,185,324),(207,405,13),"Asphalt",roll=19)
    frame.block("Wide reception ridge cap",(881,0,395),(221,20,21),"DarkWood")
    for y in (-326,312):
        frame.prop("Planter at entrance","PottedPlant",(901,y,0),0,(2,2,2),False)
        frame.light("Reception porch sconce",(921,y,210),200,250)
    frame.sign("Arrival sign text",(960,-8,265),0,"DESERT LANTERN  ·  RECEPTION",12)


def service_lane():
    service = Frame((-396,-1030,0),180,"Motel/Service lane and supplies")
    service.block("Gravel service court",(178,30,-11),(520,1040,21),"Apron")
    service.block("Supplies room slab",(-190,0,-8),(382,454,16),"FloorTile")
    service.block("Supplies back wall",(-383,0,140),(14,452,277),"Accent")
    service.block("Supplies side wall",(-190,-223,139),(383,14,278),"Walnut")
    service.block("Laundry partition",(-190,223,139),(383,14,278),"Plaster")
    service.block("Supplies front wall west",(-7,-142,143),(15,160,287),"Walnut")
    service.block("Service wall between door and window",(-7,99,139),(15,79,277),"Walnut")
    service.block("Service window wall",(-7,179,47),(15,91,92),"Walnut")
    service.block("Supplies entrance head",(-7,0,247),(15,449,65),"Walnut")
    service.block("Supplies canopy",(-131,0,285),(573,465,18),"Asphalt",pitch=8)
    service.block("Service window glass",(-5,180,152),(3,88,124),"Glass")
    hinge = reception.mounted_door(meshes["OfficeDoor"],"Supply room service door",service.world((0,-51,0)),180,(0,-1,0))
    hinge.set_folder_path(service.folder)
    service.sign("Supply room lettering",(12,-120,170),0,"SUPPLIES",12)
    service.prop("Clean towels and housekeeping inventory","LinenShelves",(-326,-104,0),90)
    service.prop("Restock closet inventory","LinenShelves",(-325,68,0),90)
    service.prop("Cart loaded with towels and cleaning kit","HousekeepingCart",(-188,-101,0),90)
    service.prop("Supply room work table","GuestDesk",(-186,174,0),0)
    service.prop("Laundry machine","LaundryWasher",(-165,106,0),-90)
    service.prop("Rolling clean linen cart","HousekeepingCart",(56,162,0),175)
    service.light("Supplies exterior sconce",(20,-66,211),220,260)
    service.light("Housekeeping workroom light",(-193,21,249),340,430)
    marker = reception.actor(unreal.TargetPoint,"Supplies inventory interaction",
                              service.world((-240,-83,104)),folder=service.folder)
    reception.set_tags(marker,"EvergreenInteractable=Supplies")
    for y in (-472,-348,359):
        service.block("Service bollard",(46,y,47),(16,16,94),"Bronze")
    for y in (-541,518):
        service.block("Service lane fence",(182,y,80),(402,11,159),"DarkWood")
    service.block("Laundry shed base",(337,-395,2),(135,177,13),"Plaster")
    service.block("Laundry shed wall",(357,-397,104),(155,168,200),"Walnut")
    service.block("Shed roof", (361,-398,210),(190,200,16),"Asphalt",pitch=11)


def grounds():
    ground = Frame((0,0,0),0,"Motel/Parking and courtyard")
    ground.block("Continuous asphalt and arrival drive",(1594,-886,-21),(1540,3440,32),"Apron")
    ground.block("Native gravel entry drive",(2667,-334,-21),(1460,516,31),"Apron")
    ground.block("Motel loop sidewalk",(970,-1443,-7),(165,3145,17),"FloorTile")
    ground.block("Courtyard garden lathe terrace",(1440,-1900,-7),(795,1040,20),"FloorTile")
    for y in range(-2220,-405,195):
        ground.block("Painted bay divider",(1097,y,1),(330,8,2),"Linen",collision=False)
        ground.block("Tire stop",(927,y+75,4),(19,126,8),"Plaster",collision=False)
    ground.prop("Courtyard fieldstone fire circle","FireRing",(1440,-1861,7))
    for i in range(5):
        a=math.tau*i/5
        ground.prop("Fire circle Adirondack seat","PorchChair",
                    (1440+133*math.cos(a),-1861+133*math.sin(a),7),math.degrees(a)+90)
    for x,y in ((1590,-2140),(1215,-2120)):
        ground.prop("Guest picnic table","PicnicTable",(x,y,5),5)
    for i,(x,y) in enumerate(((1228,-1590),(1580,-1630),(1710,-2030),(1154,-1905),(1708,-2248),(1112,-2285))):
        ground.prop("Courtyard planted barrel","PottedPlant",(x,y,3),i*82,(1.68,1.68,1.52),False)
        ground.block("Low stone planter edge",(x,y,5),(93,74,15),"Plaster",collision=False)
    for x,y in ((1227,-1780),(1670,-1816),(1630,-2200),(1159,-2240)):
        ground.block("Path bollard",(x,y,29),(11,11,56),"DarkWood",collision=False)
        ground.block("Path bollard lens",(x,y,59),(10,10,8),"Shade",collision=False)
        ground.light("Courtyard path light",(x,y,60),47,134)
    sign = Frame((2312,-539,0),180,"Motel/Roadside sign")
    for y in (-117,117):
        sign.block("Fieldstone sign plinth",(0,y,32),(63,71,67),"Plaster")
        sign.block("Roadside timber post",(0,y,175),(25,28,235),"DarkWood")
    sign.block("Heavy sign crossbar",(0,0,291),(29,284,26),"Walnut")
    sign.prop("Roadside Desert Lantern wooden sign","MotelSign",(-7,0,116),0,(1,.81,1.35),False)
    sign.light("Roadside sign downlight",(-25,0,257),225,310)


def camera(label, position, yaw, pitch, field):
    a=reception.actor(unreal.CameraActor,label,position,yaw,pitch,"Motel/Reference views")
    a.camera_component.set_field_of_view(field)
    a.tags = [unreal.Name(label.replace(" ",""))]


def load_assets():
    for key in reception.FINISHES:
        material = reception.get(reception.ROOT + "/Materials/MI_" + key)
        if material:
            materials[key] = material
    for key, name in (("FloorTile","FloorTile"),("Apron","ParkingAsphalt")):
        materials[key] = reception.get(reception.ROOT + "/Materials/MI_" + name)
    for name in ("OfficeDoor","PottedPlant","GuestTableLamp","ForestArtwork","MotelSign","DeskTelephone",
                 "SideTable","PlaidValance","WoodlandRug","WindowFir"):
        meshes[name] = reception.get(reception.ROOT + "/Meshes/SM_" + name)
    model_furniture()
    meshes["TimberGable"] = timber_gable()


def tune_motel_lighting():
    for a in ACTORS.get_all_level_actors():
        name = a.get_actor_label()
        if isinstance(a, unreal.SkyLight):
            a.get_component_by_class(unreal.SkyLightComponent).set_intensity(0.95)
        elif name == "Reception exposure":
            post = a.get_editor_property("settings")
            reception.setp(post,"auto_exposure_min_brightness",6.65)
            reception.setp(post,"auto_exposure_bias",.37)
            reception.setp(a,"settings",post)
        elif name.startswith("Warm room ceiling practical"):
            a.get_component_by_class(unreal.PointLightComponent).set_intensity(665)
        elif name.startswith("Housekeeping workroom light"):
            a.get_component_by_class(unreal.PointLightComponent).set_intensity(575)
    for name, xyz, power, reach, yaw, colors in (
        ("Open woodland bounce", (1700,-1340,485),4200,1550,166,(1,.89,.74)),
        ("Courtyard canopy bounce", (1560,-1758,466),3200,1220,-99,(1,.89,.71)),
        ("Service lane sky bounce", (-700,-1035,318),1920,655,0,(1,.91,.81)),
        ("Reception side daylight fill", (405,173,282),755,610,-108,(1,.84,.66)),
    ):
        fill = reception.light(unreal.RectLight,name,xyz,power,reach,colors,yaw,-25)
        reception.setp(fill,"source_width",265.0)
        reception.setp(fill,"source_height",108.0)
        reception.setp(fill,"cast_shadows",False)
    frame=Frame((0,0,0),0,"Motel/Landscape")
    frame.block("Woodland grade beyond the parking court",(690,-1300,-79),(19500,18600,92),"Accent",
                collision=False)
    for x,y,size,rise in ((1600,-6600,4800,1250),(4000,-6060,5700,1650),(6435,-1890,4200,1230)):
        reception.authored(ASSETS.load_asset("/Engine/BasicShapes/Sphere.Sphere"),"Distant wooded ridge",
                           (x,y,-400),25,(size/100,size/140,rise/100),False,frame.folder).static_mesh_component.set_material(0,materials["Accent"])
    for clump in ACTORS.get_all_level_actors():
        if "spruce" in clump.get_actor_label().lower() or "fir at forest edge" in clump.get_actor_label().lower():
            location = clump.get_actor_location()
            if (location-unreal.Vector(2527,-335,location.z)).length() < 570:
                clump.set_actor_location(unreal.Vector(location.x+1040,location.y+600,location.z),False,True)


def main():
    if ASSETS.does_asset_exist(MAP):
        raise RuntimeError("The saved motel map already exists. Edit its actors directly in Unreal.")
    world = SAVE.load_map(SOURCE)
    if not world:
        raise RuntimeError("The reception milestone map is required")
    load_assets()
    reception_portico()
    wing((765,-960,0),0,4,((101,102,103,104),(201,202,203,204)),"Motel/Main two-storey wing")
    wing((1175,-2833,0),90,2,((105,106),(205,206)),"Motel/Courtyard wing")
    grounds()
    service_lane()
    rng = random.Random(31973)
    backdrop = Frame((0,0,0),0,"Motel/Forest edge")
    backdrop.block("Forest grade beneath the motel",(670,-1380,-53),(6130,7230,42),"Accent")
    for i in range(38):
        if i < 11:
            x,y=rng.uniform(-1510,-630),rng.uniform(-3600,1000)
        elif i < 25:
            x,y=rng.uniform(101,3310),rng.uniform(-4370,-3420)
        else:
            x,y=rng.uniform(2600,3920),rng.uniform(-2800,750)
        s=rng.uniform(.62,1.07)
        backdrop.prop("Fir at forest edge","WindowFir",(x,y,-22),rng.uniform(0,360),(s,s,s),False)
    camera("Exterior arrival reference",(1940,456,179),-137,-3,82)
    camera("Covered upper gallery reference",(887,-737,471),-99,-3,78)
    camera("Roadside sign reference",(2550,-317,156),-144,-3,83)
    camera("Courtyard reference",(1066,-1423,161),-62,-6,82)
    camera("Supply lane reference",(-723,-877,157),-29,-5,81)
    camera("Guest room reference",(726,-805,148),-144,-8,84)

    tune_motel_lighting()
    if not SAVE.save_map(world,MAP):
        raise RuntimeError("The motel map did not save")
    report={"map":MAP,"source":SOURCE,"rooms":2*ROOMS_PER_FLOOR,
            "newNativeMeshAssets": sorted(meshes),"actors":len(ACTORS.get_all_level_actors())}
    output=Path(unreal.Paths.project_saved_dir())/"MotelMilestone.json"
    output.write_text(json.dumps(report,indent=2),encoding="utf-8")
    unreal.log("Native motel milestone saved " + json.dumps(report))


if __name__ == "__main__":
    main()
