"""Original centre tables with rounded timber tops and upholstered dining chairs."""
from pathlib import Path
s=Path(__file__).with_name('ModelEvelynDiner.py').read_text();exec(s[:s.index("box('Solid subfloor'")])
box('Rounded wood dining table',(0,0,.8),(1.55,.9,.10),'Walnut',.10)
cylinder('Table pedestal',(0,0,.4),.075,.76,'Bronze');cylinder('Stable table foot',(0,0,.035),.38,.07,'Bronze')
for y in [-.92,.92]:
 for x in [-.28,.28]:
  for dy in [-.23,.23]:box('Chair timber leg',(x,y+dy,.24),(.055,.055,.48),'DarkWood')
 box('Padded chair seat',(0,y,.48),(.68,.60,.12),'RedVinyl',.07)
 back=y+(-.28 if y<0 else .28);box('Upholstered chair back',(0,back,.91),(.68,.10,.78),'RedVinyl',.06)
 for x in [-.25,0,.25]:orb('Chair tuft button',(x,back+(.055 if y<0 else -.055),.92),(.024,.014,.024),'RedTrim')
box('Napkin holder',(.55,.1,.96),(.16,.14,.22),'Chrome',.018)
box('Daily menu',(-.35,.1,.86),(.32,.34,.012),'Paper',.002)
for x,finish in [(.40,'RedTrim'),(.60,'Amber')]:cylinder('Sauce bottle',(x,-.20,.98),.04,.26,finish,top=.02)
export('EvelynCentreTable')
