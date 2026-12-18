"""Record only the game's default-speaker loopback, never the microphone."""
import sys,time
from pathlib import Path
import soundcard as sc
import soundfile as sf
speaker=sc.default_speaker()
loop=sc.get_microphone(id=speaker.id,include_loopback=True)
path=Path(sys.argv[1]); duration=float(sys.argv[2]);rate=48000
stop=Path(sys.argv[3]) if len(sys.argv)>3 else None
print('RECORDING_LOOPBACK',speaker.name,flush=True)
with loop.recorder(samplerate=rate,channels=2,blocksize=96000) as source, sf.SoundFile(path,'w',samplerate=rate,channels=2,subtype='PCM_16') as output:
    start=time.monotonic()
    while time.monotonic()-start<duration and not (stop and stop.exists()):
        output.write(source.record(numframes=2048))
print('LOOPBACK_SAVED',path,flush=True)
