import unreal
from pathlib import Path
out=[]
def log(*x): out.append(' '.join(str(v) for v in x))
seq=unreal.load_asset('/Game/Evergreen/Narrative/Sequences/LS_ChapterOneArrival')
for method in ['get_tracks','find_tracks_by_type','find_tracks_by_exact_type']:
 f=getattr(seq,method); log('METHOD',method,getattr(f,'__doc__',None))
 for arg in [(),(unreal.MovieSceneCameraCutTrack,)]:
  try:
   value=f(*arg); log('RESULT',method,'args',len(arg),'count',len(value))
   for track in value: log('TRACK',track.get_class().get_path_name(),track.get_name(),'methods',' '.join(n for n in dir(track) if 'section' in n.lower()))
  except Exception as e: log('CALLERR',method,'args',len(arg),repr(e))
Path(r'C:/Users/elain/UnrealBuild/EvergreenVentures-ReceptionMilestone/Saved/SequenceApi.txt').write_text('\n'.join(out),encoding='utf-8')
