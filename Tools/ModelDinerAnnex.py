"""Back-of-house spaces: corridor, working kitchen, store, office and two toilets."""
from pathlib import Path
s=Path(__file__).with_name('ModelEvelynDiner.py').read_text();exec(s[:s.index("box('Solid subfloor'")])
box('Annex floor',(0,-16.5,-.10),(16,9,.20),'Tile')
box('Annex roof',(0,-16.5,3.35),(16.5,9.3,.15),'Roof')
for x in [-8,8]:
 box('Annex exterior wall',(x,-16.5,1.65),(.22,9,3.3),'DarkWood')
 for z in [.12+i*.19 for i in range(17)]:box('Annex clapboard',(x+(.13 if x>0 else -.13),-16.5,z),(.06,9,.18),'Clapboard')
box('Annex rear wall',(0,-21,1.65),(16,.22,3.3),'DarkWood')
# Cross corridor 150cm deep; four 110cm door openings in the room wall.
openings=[-6,-2,1.6,5.5];edges=[-8]+[v for x in openings for v in [x-.55,x+.55]]+[8]
for i in range(0,len(edges)-1,2):
 lo,hi=edges[i],edges[i+1];box('Room corridor wall',((lo+hi)/2,-13.6,1.65),(hi-lo,.16,3.3),'Plaster')
for x in openings:box('Room door header',(x,-13.6,2.99),(1.10,.16,.62),'DarkWood')
for x in [-4,-.2,3.4]:box('Back room partition',(x,-17.3,1.65),(.16,7.4,3.3),'Plaster')
# Stock room has shelves and crates added as original existing props in the editor.
# Office desk, return and wall noticeboard.
box('Office desk',(-2,-17,.75),(2.4,.8,.12),'Walnut',.04)
for x in [-3,-1]:box('Office desk leg',(x,-17,.36),(.12,.64,.72),'DarkWood')
box('Office filing cabinet',(-3.4,-19,.63),(.65,.55,1.26),'StoreGreen')
box('Office cork board',(-2,-20.85,1.9),(2.0,.06,.9),'Cork')
# Two separate restrooms within the sanitary room.
box('Restroom privacy divider',(1.6,-18.4,1.15),(.12,5.2,2.3),'Plaster')
for x in [.7,2.5]:
 box('Porcelain basin',(x,-15.1,.83),(.6,.46,.16),'White',.08)
 cylinder('Tap',(x,-15.22,.97),.018,.20,'Chrome');rod('Tap spout',(x,-15.22,1.06),(x,-15.02,1.06),.018,'Chrome')
 box('Restroom mirror',(x,-14.9,1.65),(.56,.025,.75),'Chrome')
# Galley kitchen, grill, refrigerator, extraction hood and prep island.
for y in [-15.3,-17.8,-20]:
 box('Stainless kitchen cabinet',(7.35,y,.43),(1,2,.86),'Chrome',.025)
 box('Kitchen work surface',(7.32,y,.9),(1.1,2.1,.08),'Chrome',.015)
 for x in [7.05,7.5]:cylinder('Stove hotplate',(x,y,.96),.16,.02,'Black')
box('Extraction hood',(7.2,-17.8,2.45),(1.5,2.2,.38),'Chrome',.08)
box('Extraction duct',(7.5,-17.8,2.98),(.48,.48,.7),'Chrome')
box('Kitchen refrigerator',(4.1,-20,.98),(1.15,1.0,1.96),'Chrome',.04)
for z in [.7,1.6]:box('Refrigerator door handle',(4.1,-19.46,z),(.4,.04,.04),'Black')
box('Kitchen preparation island',(5.4,-17.2,.86),(1.1,2,.12),'Chrome',.025)
for y in [-17.9,-16.5]:box('Island leg',(5.4,y,.41),(.7,.08,.82),'Chrome')
export('EvelynDinerAnnex')
