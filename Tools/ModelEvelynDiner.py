"""Original diner meshes authored from diner.jpg and diner inside.jpg.
Blender background --python Tools/ModelEvelynDiner.py -- Saved/DinerSource
"""
from pathlib import Path
import bpy,math
# Keep the proven FBX centimetre/handedness conversion from the town modeller.
s=Path(__file__).with_name('ModelTownAssets.py').read_text();s=s[:s.index("for name in ['Brick'")];exec(s)
for n in ['Brick','Roof','Gravel','StoreGreen','Clapboard','RedTrim','Chrome','RedVinyl','IvoryTile','RedTile','Amber','NeonRed','NeonCyan']:
 mats[n]=bpy.data.materials.new(n)
box('Solid subfloor',(0,-6,-.12),(16,12,.24),'DarkWood',0)
for i in range(32):
 for j in range(24):box('Checker tile',(-7.75+i*.5,-.25-j*.5,.006),(.497,.497,.012),'IvoryTile' if (i+j)%2 else 'RedTile',.002)
# Rear service access and side walls; no invisible geometry across the entrance.
box('Rear panel wall',(-2,-12,1.65),(12,.22,3.3),'DarkWood')
box('Rear right pier',(7,-12,1.65),(2,.22,3.3),'DarkWood')
box('Kitchen door header',(4.8,-12,2.95),(1.6,.22,.7),'DarkWood')
for x in [-8,8]:
 box('Structural side wall',(x,-6,1.65),(.22,12,3.3),'DarkWood')
 for j in range(60):box('Vertical timber panel seam',(x- .125 if x>0 else x+.125,-.1-j*.2,1.65),(.028,.024,3.1),'Walnut',.002)
 for z in [.18+i*.19 for i in range(17)]:box('Painted horizontal clapboard',(x+.13 if x>0 else x-.13,-6,z),(.06,12,.18),'Clapboard',.005)
 box('Brick plinth',(x,-6,.22),(.34,12,.44),'Brick')
for x in [-7.8,-4.9,-1.3,1.3,4.9,7.8]:box('Red storefront pier',(x,0,1.65),(.16,.30,3.3),'RedTrim')
for lo,hi in [(-7.65,-5),(-4.8,-1.42),(1.42,4.8),(5,7.65)]:
 mid=(lo+hi)/2;w=hi-lo
 box('Brick window plinth',(mid,0,.2),(w,.30,.4),'Brick')
 box('Blue green apron',(mid,0,.51),(w,.28,.24),'Clapboard')
 box('Window glass',(mid,0,1.68),(w,.018,2),'Glass',0)
 for x in [lo,hi]:box('Red window frame',(x,.045,1.7),(.09,.13,2.2),'RedTrim')
 for z in [.64,2.74]:box('Red window rail',(mid,.045,z),(w+.08,.13,.09),'RedTrim')
 for k in range(7):box('Raised timber blind slat',(mid,-.07,2.70-k*.052),(w,.025,.035),'Walnut',.002)
box('Transom',(0,0,3.02),(2.45,.018,.48),'Glass',0)
box('Roof slab',(0,-6,3.4),(16.6,12.6,.18),'Roof')
box('Stainless front fascia',(0,.19,3.23),(16.7,.25,.52),'Chrome')
for x in [-8.25,8.25]:box('Stainless side fascia',(x,-6,3.23),(.23,12.6,.52),'Chrome')
for z in [3.05,3.48]:box('Neon roof outline',(0,.34,z),(16.7,.035,.035),'NeonRed')
for x in [-8.30,8.30]:box('Side neon outline',(x,-6,3.48),(.035,12.6,.035),'NeonRed')
# Arched rooftop sign silhouette.
box('Sign enamel base',(0,-.1,4.12),(5.4,.18,1.12),'StoreGreen',.08)
for k in range(24):
 a=math.pi*k/24;b=math.pi*(k+1)/24
 rod('Arched chrome sign rim',(2.7*math.cos(a),.02,4.35+1.35*math.sin(a)),(2.7*math.cos(b),.02,4.35+1.35*math.sin(b)),.055,'Chrome')
# Shallow, broad entrance transition: threshold top remains level with the floor.
box('Entrance apron',(0,.95,-.08),(4,1.9,.16),'Gravel',.015)
export('EvelynDinerShell')
# Tufted red vinyl booths, rounded wood tables, cream piping and chrome bases.
for y in [-1.02,1.02]:
 box('Bench base',(0,y,.22),(1.82,.68,.44),'DarkWood',.045)
 box('Padded seat',(0,y,.48),(1.84,.68,.17),'RedVinyl',.075)
 back=y+(-.31 if y<0 else .31)
 box('Padded tufted back',(0,back,.96),(1.85,.18,1.02),'RedVinyl',.075)
 for z in [.64,1.4]:box('Cream piping',(0,back+(.103 if y<0 else -.103),z),(1.70,.018,.018),'IvoryTile',.008)
 for row in range(3):
  for col in range(7):orb('Upholstery button',(-.73+col*.24,back+(.095 if y<0 else -.095),.74+row*.22),(.026,.015,.026),'RedTrim')
cylinder('Brass pedestal',(0,0,.39),.07,.78,'Bronze');cylinder('Weighted table foot',(0,0,.04),.35,.08,'Bronze')
box('Thick rounded wood tabletop',(0,0,.80),(1.85,.98,.10),'Walnut',.10)
box('Napkin holder',(.60,.12,.96),(.16,.14,.22),'Chrome',.018)
for x,m in [(.70,'RedTrim'),(.50,'Amber')]:
 cylinder('Condiment bottle',(x,-.18,.99),.045,.28,m,top=.02);cylinder('Bottle nozzle',(x,-.18,1.15),.012,.06,'White')
for x in [-.60,-.32]:cylinder('Salt and pepper',(x,.25,.91),.035,.13,'White');cylinder('Shaker cap',(x,.25,.99),.036,.025,'Chrome')
box('Folded menu',(.15,.22,.87),(.28,.32,.012),'Paper',.003)
export('EvelynDinerBooth')
# Amber fluted pendant, brass suspension and warm core.
rod('Pendant chain',(0,0,0),(0,0,-.5),.012,'Bronze')
orb('Amber glass shade',(0,0,-.70),(.27,.27,.43),'Amber',24)
for k in range(12):
 a=k*math.tau/12;rod('Brass glass rib',(.13*math.cos(a),.13*math.sin(a),-.68),(.04*math.cos(a),.04*math.sin(a),-.9),.006,'Bronze')
cylinder('Pendant cap',(0,0,-.48),.12,.05,'Bronze');cylinder('Pendant foot',(0,0,-.93),.045,.07,'Bronze');export('EvelynPendant')
# Vintage jukebox with speaker lattice, chrome trim and illuminated selector.
box('Jukebox walnut cabinet',(0,0,.68),(.86,.48,1.36),'Walnut',.07)
box('Jukebox chrome face',(0,.255,.68),(.78,.035,1.18),'Chrome',.045)
box('Speaker grille',(0,.28,.46),(.68,.02,.66),'Black')
for i in range(13):box('Speaker vertical grille',(-.31+i*.052,.30,.46),(.008,.01,.64),'Bronze',0)
for i in range(8):box('Speaker horizontal grille',(0,.31,.16+i*.084),(.66,.01,.008),'Bronze',0)
box('Song selector',(0,.29,1.02),(.64,.025,.30),'Amber')
for i in range(8):box('Jukebox song card',(-.27+i*.076,.313,1.04),(.06,.008,.22),'Paper',.001)
export('EvelynJukebox')
# Tangible locked archive cabinet for the Room 107 evidence interaction.
box('Archive cabinet',(0,0,.58),(1.05,.50,1.16),'DarkWood',.025)
for z in [.24,.60,.96]:
 box('Archive drawer',(0,.26,z),(.98,.05,.30),'Walnut',.01)
 box('Label frame',(0,.295,z+.03),(.28,.012,.09),'Bronze',.003)
 rod('Drawer handle',(-.12,.31,z-.06),(.12,.31,z-.06),.015,'Bronze')
cylinder('Keyhole',(.36,.30,1.02),.025,.025,'Black',direction=(0,1,0));export('ArchiveCabinet')

# Glazed entrance leaf with a real hinge pivot for the shared door component.
for x in [.04,1.16]:box('Red door stile',(x,0,1.4),(.08,.08,2.8),'RedTrim')
for z in [.05,1.05,2.75]:box('Red door rail',(.60,0,z),(1.12,.08,.10),'RedTrim')
box('Door upper glazing',(.60,0,1.90),(1.04,.018,1.60),'Glass',0)
box('Door lower panel',(.60,0,.55),(1.04,.04,.90),'Clapboard')
rod('Door pull',(1.04,.08,1.15),(1.04,.08,1.45),.018,'Chrome');export('EvelynEntranceLeaf')
