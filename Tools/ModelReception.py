"""Model the reception's original modular meshes in Blender for import into Unreal."""
import bpy
import math
import random
import sys
from pathlib import Path
from mathutils import Vector

OUTPUT = Path(sys.argv[sys.argv.index("--") + 1])
OUTPUT.mkdir(parents=True, exist_ok=True)
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)

NAMES = ("Walnut", "DarkWood", "Green", "Plaster", "Accent", "Tile", "Beige", "Black",
         "Bronze", "Glass", "Fabric", "Plaid", "Linen", "White", "Leaf", "Terracotta",
         "Shade", "Screen", "Sign", "Poster", "ForestArt", "Rug", "Paper", "Cork", "Asphalt")
mats = {name: bpy.data.materials.new(name) for name in NAMES}
pieces = []


def material(obj, name):
    obj.data.materials.append(mats[name])
    pieces.append(obj)
    return obj


def bevel(obj, radius, steps=3):
    if radius:
        mod = obj.modifiers.new("Rounded edges", "BEVEL")
        mod.width = radius
        mod.segments = steps
        mod.limit_method = "ANGLE"
        bpy.context.view_layer.objects.active = obj
        bpy.ops.object.modifier_apply(modifier=mod.name)
    normal = obj.modifiers.new("Weighted face normals", "WEIGHTED_NORMAL")
    normal.keep_sharp = True
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.modifier_apply(modifier=normal.name)


def box(name, xyz, size, finish, radius=0.006, turn=0):
    bpy.ops.mesh.primitive_cube_add(size=1, location=xyz)
    obj = bpy.context.object
    obj.name = name
    obj.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    bevel(obj, radius)
    obj.rotation_euler.z = math.radians(turn)
    return material(obj, finish)


def cylinder(name, xyz, radius, depth, finish, top=None, vertices=24, direction=None):
    if top is None:
        top = radius
    bpy.ops.mesh.primitive_cone_add(vertices=vertices, radius1=radius, radius2=top, depth=depth, location=xyz)
    obj = bpy.context.object
    obj.name = name
    if direction:
        obj.rotation_euler = Vector(direction).to_track_quat("Z", "Y").to_euler()
    bevel(obj, min(0.004, radius * 0.10, depth * 0.10), 2)
    for poly in obj.data.polygons:
        if len(poly.vertices) < vertices:
            poly.use_smooth = True
    return material(obj, finish)


def rod(name, first, second, radius, finish):
    a, b = Vector(first), Vector(second)
    return cylinder(name, (a + b) / 2, radius, (b - a).length, finish, direction=b - a)


def orb(name, xyz, dimensions, finish, segments=16):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=segments, ring_count=10, location=xyz)
    obj = bpy.context.object
    obj.name = name
    obj.dimensions = dimensions
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    for poly in obj.data.polygons:
        poly.use_smooth = True
    return material(obj, finish)


def torus(name, xyz, major, minor, finish, orientation=None):
    bpy.ops.mesh.primitive_torus_add(major_segments=24, minor_segments=8, major_radius=major,
                                    minor_radius=minor, location=xyz)
    obj = bpy.context.object
    obj.name = name
    if orientation:
        obj.rotation_euler = orientation
    return material(obj, finish)


def card(name, center, width, tall, finish, ground=False):
    x, y, z = center
    coords = [(x - width / 2, y - tall / 2, z), (x + width / 2, y - tall / 2, z),
              (x + width / 2, y + tall / 2, z), (x - width / 2, y + tall / 2, z)] if ground else [
              (x, y + width / 2, z - tall / 2), (x, y - width / 2, z - tall / 2),
              (x, y - width / 2, z + tall / 2), (x, y + width / 2, z + tall / 2)]
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(coords, [], [[0, 1, 2, 3]])
    uv = mesh.uv_layers.new()
    for loop, coordinate in zip(uv.data, [(0, 0), (1, 0), (1, 1), (0, 1)]):
        loop.uv = coordinate
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return material(obj, finish)


def export(name):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in pieces:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = pieces[0]
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = name
    bpy.context.scene.cursor.location = (0, 0, 0)
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    bpy.ops.export_scene.fbx(filepath=str(OUTPUT / (name + ".fbx")), use_selection=True,
                             object_types={"MESH"}, mesh_smooth_type="FACE",
                             apply_unit_scale=True, axis_forward="-Y", axis_up="Z")
    bpy.data.objects.remove(obj, do_unlink=True)
    pieces.clear()


def desk():
    # Customer side faces +Y before conversion. Small variations keep the millwork from repeating.
    box("Case", (0, 0, .49), (3.70, .86, .92), "DarkWood", .025)
    for i in range(31):
        x = -1.78 + .118 * i
        box("Beaded tongue and groove", (x, .444, .56), (.111, .031, .79), "Walnut", .009)
        box("Rear inset", (x, -.449, .52), (.111, .022, .85), "Walnut", .006)
    for x in (-1.80, 1.80):
        for y in (-.438, .438):
            box("Mortised corner rail", (x, y, .51), (.12, .075, .98), "DarkWood", .012)
    box("Skirting", (0, 0, .055), (3.77, .94, .11), "DarkWood", .015)
    box("Counteredge", (0, 0, 1.019), (3.94, 1.04, .098), "Walnut", .027)
    box("Linoleum counter inset", (0, 0, 1.076), (3.80, .93, .032), "Green", .011)
    export("ReceptionCounter")


def chair():
    for x in (-.30, .28):
        for y in (-.325, .325):
            box("Tapered oak leg", (x, y, .17), (.083, .075, .34), "DarkWood", .010)
    box("Upholstered seat base", (0, 0, .37), (.73, .72, .15), "Fabric", .05)
    box("Seat piping", (-.022, 0, .44), (.69, .59, .03), "Green", .014)
    box("Seat cushion", (-.03, 0, .495), (.65, .57, .14), "Fabric", .06)
    back = box("Shaped upholstered back", (.307, 0, .78), (.20, .66, .65), "Fabric", .085)
    back.rotation_euler.y = -.12
    for y in (-.356, .356):
        box("Arm upright", (-.235, y, .55), (.074, .07, .40), "Walnut", .012)
        box("Wooden armrest", (0.015, y, .723), (.686, .093, .066), "Walnut", .024)
    cushion = box("Plaid pillow", (.188, -.04, .739), (.15, .40, .39), "Plaid", .065)
    cushion.rotation_euler.y = -.19
    export("GuestArmchair")


def side_table():
    box("Rounded tabletop", (0, 0, .64), (.55, .55, .055), "Walnut", .021)
    box("Shallow drawer", (0, 0, .51), (.46, .46, .15), "DarkWood", .015)
    for x in (-.20, .20):
        for y in (-.20, .20):
            box("Table leg", (x, y, .29), (.055, .055, .58), "Walnut", .010)
    box("Lower shelf", (0, 0, .18), (.45, .45, .04), "Walnut", .009)
    cylinder("Drawer pull", (-.255, 0, .517), .023, .033, "Bronze", direction=(1,0,0))
    export("SideTable")


def monitor():
    box("Desktop computer case", (0, 0, .056), (.43, .455, .112), "Beige", .018)
    box("Floppy drive face", (.22, -.10, .068), (.012, .12, .035), "Black", .004)
    box("Power button", (.22, .166, .063), (.017, .023, .026), "Bronze", .004)
    box("CRT outer shell", (-.015, 0, .324), (.42, .438, .401), "Beige", .049)
    box("Screen bezel", (.199, 0, .328), (.031, .394, .329), "Beige", .022)
    box("Recessed screen surround", (.217, 0, .341), (.009, .328, .256), "Black", .004)
    screen = card("CRT phosphor display", (.223, 0, .34), .30, .227, "Screen")
    for poly in screen.data.polygons:
        poly.flip()
    for z in (.157, .169, .181):
        for y in (-.199, .199):
            box("Cooling grille", (-.046, y, z), (.192, .015, .005), "Black", .002)
    box("Keyboard body", (.405, 0, .032), (.172, .443, .038), "Beige", .016)
    for col in range(18):
        for row in range(5):
            if row == 4 and 4 < col < 12:
                continue
            box("Key cap", (.346 + row * .025, -.196 + col * .023, .061 - row * .002),
                (.020, .019, .014), "White" if col % 5 else "Beige", .002)
    box("Space bar", (.447, .007, .051), (.021, .15, .014), "White", .003)
    export("RetroWorkstation")


def phone():
    box("Phone base", (0, 0, .046), (.20, .23, .090), "Beige", .021)
    box("Handset grip", (-.06, 0, .113), (.049, .18, .037), "Beige", .015)
    for y in (-.08, .08):
        box("Handset earpiece", (-.06, y, .101), (.067, .059, .055), "Beige", .020)
    for i in range(12):
        box("Dial button", (-.004 + (i // 3) * .024, -.045 + (i % 3) * .045, .097),
            (.016, .024, .013), "DarkWood" if i % 5 == 0 else "Black", .003)
    for i in range(16):
        p = i * .011
        torus("Curled phone cord", (-.1 - p, -.093 - .021 * math.sin(i / 4), .021),
              .012, .002, "DarkWood", (0, math.pi / 2, 0))
    export("DeskTelephone")


def key_rack():
    box("Solid key rack back", (0, 0, .45), (.045, 3.14, 1.04), "DarkWood", .014)
    for n in range(5):
        box("Cubbies shelf", (.107, 0, .005 + .241 * n), (.252, 3.19, .039), "Walnut", .009)
    for n in range(9):
        box("Cubbies divider", (.106, -1.585 + n * .395, .45), (.245, .038, 1.00), "Walnut", .007)
    for n in range(12):
        col, row = n % 8, n // 8
        y, z = -1.379 + col * .395, .852 - row * .241
        rod("Brass hook", (.044, y, z), (.10, y, z), .006, "Bronze")
        torus("Split key ring", (.103, y, z - .019), .016, .0025, "Bronze", (0, math.pi / 2, 0))
        box("Numbered fob", (.109, y, z - .065), (.012, .046, .065), "Bronze", .009)
    export("RoomKeyCubbies")


def lamp(name, task):
    cylinder("Lamp foot", (0, 0, .021), .115, .042, "Bronze")
    if task:
        rod("Pivoted arm", (0, 0, .039), (-.10, 0, .32), .016, "Bronze")
        rod("Counterweighted arm", (-.10, 0, .32), (.15, 0, .43), .014, "Bronze")
        orb("Spun brass shade", (.158, 0, .409), (.27, .27, .147), "Bronze")
        cylinder("Warm lamp diffuser", (.158, 0, .365), .103, .012, "Shade")
    else:
        cylinder("Turned stem", (0, 0, .227), .035, .412, "Bronze", top=.028)
        orb("Stem collar", (0, 0, .16), (.106,.106,.12), "DarkWood")
        cylinder("Linen shade", (0, 0, .425), .175, .235, "Shade", top=.092)
        torus("Shade hem", (0, 0, .307), .173, .0045, "Bronze")
    export(name)


def cabinet():
    box("Cabinet case", (0, 0, .46), (2.22, .61, .88), "Green", .015)
    for x in (-.74, 0, .74):
        box("Paneled cabinet door", (x, .322, .44), (.711, .049, .735), "Green", .019)
        box("Recessed panel", (x, .352, .438), (.56, .027, .58), "Accent", .014)
        rod("Antique cabinet pull", (x + .275, .388, .56), (x + .275, .388, .66), .012, "Bronze")
    box("Coffee counter", (0, .015, .951), (2.33, .693, .085), "Walnut", .025)
    box("Toe kick", (0, .052, .047), (2.18, .52, .09), "DarkWood", .011)
    export("CoffeeCabinet")


def coffee():
    box("Brewer plinth", (0, 0, .042), (.28, .28, .075), "Black", .021)
    box("Coffee machine back", (.081, 0, .215), (.11, .264, .40), "Black", .019)
    box("Filter head", (-.047, 0, .378), (.259, .272, .108), "Black", .022)
    cylinder("Brew basket", (-.066, 0, .311), .087, .075, "Bronze", top=.099)
    orb("Coffee carafe", (-.052, 0, .157), (.164, .181, .164), "Glass")
    cylinder("Coffee inside carafe", (-.052, 0, .117), .073, .045, "DarkWood")
    torus("Carafe handle", (-.161, -.01, .170), .057, .011, "Black", (math.pi / 2, 0, 0))
    cylinder("Carafe lid", (-.052, 0, .238), .068, .027, "Black")
    export("CoffeeBrewer")


def door(office):
    # Hinge sits at the local origin. The open side spans the +Y side of the leaf.
    width = .98 if office else 1.19
    if office:
        box("Office door", (0, width / 2, 1.07), (.053, width, 2.12), "Walnut", .018)
        for z in (.66, 1.59):
            for x in (-.031, .031):
                box("Raised door panel", (x, width/2, z), (.02, width-.23, .73), "DarkWood", .016)
    else:
        for y in (.045, width - .045):
            box("Stile", (0, y, 1.12), (.065, .09, 2.22), "DarkWood", .012)
        box("Kick rail", (0, width/2, .11), (.063, width, .22), "DarkWood", .011)
        box("Top rail", (0, width/2, 2.18), (.063, width, .10), "DarkWood", .010)
        box("Tempered glass", (0, width/2, 1.18), (.014, width-.175, 1.98), "Glass", .002)
        rod("Push bar", (-.061, .121, 1.04), (-.061, width-.12, 1.04), .021, "Bronze")
    for x in (-.062, .062):
        cylinder("Knob", (x, width - .11, 1.01), .038, .047, "Bronze", direction=(1,0,0))
    export("OfficeDoor" if office else "GlazedEntrance")


def plant():
    cylinder("Pot", (0,0,.097), .105, .194, "Terracotta", top=.137)
    torus("Pot lip", (0,0,.194), .137, .012, "Terracotta")
    cylinder("Potting soil", (0,0,.19), .120, .016, "DarkWood")
    randomizer = random.Random(81)
    for i in range(20):
        angle = i * 2.4
        r = randomizer.uniform(.06, .21)
        x, y, z = r * math.cos(angle), r * math.sin(angle), randomizer.uniform(.25,.55)
        rod("Stem", (0,0,.20), (x,y,z), .003, "Leaf")
        leaf = orb("Leaf", (1.1*x,1.1*y,z), (.151,.062,.016), "Leaf", 12)
        leaf.rotation_euler = (0, randomizer.uniform(-.2, .8), angle)
    export("PottedPlant")


def fan():
    cylinder("Ceiling mount", (0,0,-.024), .114,.048,"Bronze")
    rod("Fan downrod", (0,0,-.034), (0,0,-.233), .021, "Bronze")
    orb("Motor housing", (0,0,-.245), (.33,.33,.15), "Bronze")
    for i in range(5):
        angle = math.tau * i / 5
        box("Carved fan blade", (.50*math.cos(angle),.50*math.sin(angle),-.258),
            (.781,.15,.026), "Walnut", .012, i*72)
    orb("Opal diffuser", (0,0,-.333), (.254,.254,.136), "Shade")
    export("CeilingFan")


def furniture_details():
    for i in range(2):
        box("Ledger cover", (0, (-.136 if i == 0 else .136), .023), (.38,.273,.037), "Green", .006)
        page = box("Lined ledger pages", (0, (-.136 if i == 0 else .136), .049), (.35,.252,.019), "Linen", .006)
        page.rotation_euler.x = (-.07 if i == 0 else .07)
        for line in range(14):
            box("Registration ledger ruling", (-.150+line*.022, (-.136 if i == 0 else .136), .060),
                (.0011,.216,.0008), "Walnut", 0)
    rod("Open book spine", (-.185,0,.032), (.185,0,.032), .014, "DarkWood")
    export("RegistrationLedger")
    cylinder("Bell base", (0,0,.014), .060,.028,"DarkWood")
    orb("Brass bell", (0,0,.043), (.104,.104,.067), "Bronze")
    cylinder("Bell button", (0,0,.086), .014,.026,"Bronze")
    export("ReceptionBell")
    cylinder("Ceramic mug", (0,0,.055), .052,.11,"Linen")
    cylinder("Coffee", (0,0,.111), .045,.002,"DarkWood")
    torus("Mug handle", (0,.056,.064), .033,.007,"Linen",(0,math.pi/2,0))
    export("CoffeeMug")
    for i in range(15):
        box("Paper sheet", (.003*math.sin(i), .003*math.cos(i),.003*i), (.23,.303,.002), "Paper", .0004)
    rod("Pen", (-.08,.076,.056), (.055,.047,.056), .005, "Bronze")
    box("Sticky notes", (.082,-.10,.055), (.078,.076,.010), "Beige", .002)
    export("Paperwork")
    for i in range(6):
        cylinder("Nested cups", (-.12,0,.055+i*.016), .036,.11,"White",top=.047)
    for x in (.01,.14):
        cylinder("Glass refreshment jar", (x,0,.071), .047,.137,"Glass")
        cylinder("Jar contents", (x,0,.045), .041,.080,"Beige")
        cylinder("Jar lid", (x,0,.143), .05,.017,"Bronze")
    for i in range(10):
        rod("Coffee stirrer", (.242+(i%3)*.009, -.012+(i%4)*.008,.035),
            (.222+(i%4)*.018, -.038+(i%3)*.027,.168+i*.005), .0023,"Walnut")
    cylinder("Stirrer cup", (.244,0,.041), .034,.082,"Linen")
    export("CoffeeService")


def wall_pieces():
    for asset, finish, width, tall in (("MotelSign", "Sign", 2.72, .97),
                                       ("ForestArtwork", "ForestArt", .47, .69),
                                       ("TourismPoster", "Poster", .71, .91),
                                       ("NoticeBoard", "Cork", .64, .80)):
        box("Backing", (0,0,tall/2), (.055,width,tall), "DarkWood", .020)
        if finish == "Cork":
            box("Cork pinboard", (-.03,0,tall/2), (.012,width-.06,tall-.06), "Cork", .010)
            for i in range(7):
                box("Printed notice", (-.042, -.192 + (i%3)*.188, .141 + (i//3)*.224),
                    (.003, .145,.169), "Paper", .003)
        else:
            card("Printed face", (-.031,0,tall/2), width-.062,tall-.062,finish)
        export(asset)
    card("Bound woven rug", (0,0,.01), 2.46,1.57,"Rug",True)
    export("WoodlandRug")
    for i in range(49):
        y, x = (i-24)*.056, .04*math.sin(i*math.pi/2)
        box("Folded plaid fabric", (x,y,-.09), (.066,.069,.214+math.cos(i*.4)*.013), "Plaid", .020)
    rod("Valance rail", (0,-1.45,.03),(0,1.45,.03),.027,"Bronze")
    export("PlaidValance")
    cylinder("Clock case", (0,0,0), .189,.057,"DarkWood", direction=(1,0,0))
    cylinder("Clock face", (-.035,0,0), .163,.009,"Linen",direction=(1,0,0))
    for i in range(12):
        a=i*math.tau/12
        rod("Hour marker", (-.042,.126*math.sin(a),.126*math.cos(a)),
            (-.042,.146*math.sin(a),.146*math.cos(a)),.0028,"Black")
    rod("Minute hand", (-.045,0,0),(-.045,.063,.117),.0045,"Black")
    rod("Hour hand", (-.048,0,0),(-.048,-.062,.037),.006,"Black")
    export("AnalogClock")
    box("Brochure case", (0,0,.741), (.16,.59,1.40), "DarkWood",.012)
    for n in range(4):
        box("Shelf rail", (-.108,0,.252+.30*n),(.11,.60,.046),"Walnut",.009)
        for col in range(2):
            card("Visitor brochure", (-.145,-.135+col*.27,.367+.30*n),.21,.26,"Poster")
    export("BrochureRack")


def pine():
    rnd = random.Random(48)
    cylinder("Spruce trunk", (0,0,3.5),.165,7,"DarkWood",top=.039,vertices=9)
    for level in range(12):
        z = 1.4 + .47*level
        radius = 1.45 * ((12-level)/12)**.72
        for j in range(6):
            a = j*math.tau/6+level*.62
            x,y=math.cos(a),math.sin(a)
            end=(x*radius,y*radius,z-.28)
            rod("Individual branch",(0,0,z),end,.026,"DarkWood")
            for twig in range(3):
                l = radius*(twig+.78)/3.6
                foliage = orb("Needle volume", (x*l,y*l,z + rnd.uniform(-.18,.17)),
                              (radius*1.08,radius*.32,radius*.38),"Leaf",9)
                foliage.rotation_euler.z = a
    export("WindowPine")


desk()
chair()
side_table()
monitor()
phone()
key_rack()
lamp("DeskBrassLamp", True)
lamp("GuestTableLamp", False)
cabinet()
coffee()
door(False)
door(True)
plant()
fan()
furniture_details()
wall_pieces()
pine()
