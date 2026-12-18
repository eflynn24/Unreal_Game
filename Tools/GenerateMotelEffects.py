from pathlib import Path
import numpy as np,soundfile as sf
from scipy import signal
root=Path(__file__).resolve().parents[1];out=root/'Content/Evergreen/Narrative/SourceAudio/Soundscape';sr=24000;rng=np.random.default_rng(29411)
t=np.arange(sr*6)/sr
engine=sum(.028/h*np.sin(2*np.pi*30*h*t+.04*np.sin(2*np.pi*.5*t)) for h in range(1,12))
engine+=signal.sosfilt(signal.butter(2,[100,1300],btype='bandpass',fs=sr,output='sos'),rng.normal(0,.009,len(t)))
# A short periodic crossfade joins the combustion/air-noise loop.
k=int(.12*sr);engine[:k]=np.linspace(0,1,k)*engine[:k]+np.linspace(1,0,k)*engine[-k:]
sf.write(out/'VehicleEngine.wav',engine,sr,subtype='PCM_16')
t=np.arange(int(sr*.28))/sr;noise=signal.sosfilt(signal.butter(2,[80,2900],btype='bandpass',fs=sr,output='sos'),rng.normal(0,1,len(t)))
step=(noise*.08+np.sin(2*np.pi*85*t)*.09)*np.exp(-t*28)*np.minimum(1,t/.005)
sf.write(out/'Footstep.wav',step,sr,subtype='PCM_16')
t=np.arange(int(sr*.34))/sr;latch=(rng.normal(0,.08,len(t))+sum(.03*np.sin(2*np.pi*f*t) for f in [170,330,670]))*np.exp(-t*24)*np.minimum(1,t/.003)
sf.write(out/'DoorLatch.wav',latch,sr,subtype='PCM_16')
