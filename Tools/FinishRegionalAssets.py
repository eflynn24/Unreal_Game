import runpy
from pathlib import Path
root=Path(__file__).resolve().parents[1]
for name in ['RepairRegionCoordinates.py','ApplyTownBrick.py','InspectNewTownCharacters.py','InspectRoadMeshBounds.py']:
 runpy.run_path(str(root/'Tools'/name))
