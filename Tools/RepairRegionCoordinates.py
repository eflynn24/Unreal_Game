# Re-import corrected FBX handedness, then rebuild navigation and recover hotel.
import runpy
from pathlib import Path
root=Path(__file__).resolve().parents[1]
runpy.run_path(str(root/'Tools/BuildRegionalTown.py'))
runpy.run_path(str(root/'Tools/RecoverExistingSecondHotel.py'))
