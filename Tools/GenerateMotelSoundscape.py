"""Original deterministic score and environmental synthesis; no third-party recordings."""
from pathlib import Path
import json, numpy as np, soundfile as sf
from scipy import signal
ROOT=Path(__file__).resolve().parents[1]; OUT=ROOT/'Content/Evergreen/Narrative/SourceAudio/Soundscape'; OUT.mkdir(parents=True,exist_ok=True)
SR=24000; rng=np.random.default_rng(731907); manifest={}
def save(name,x,description):
 x=np.asarray(x,dtype=np.float32);x-=np.mean(x,axis=0)
 peak=np.max(np.abs(x));x*=min(1,.85/max(peak,1e-9))
 sf.write(OUT/(name+'.wav'),x,SR,subtype='PCM_16')
 manifest[name]={'duration':len(x)/SR,'peak':float(np.max(abs(x))),'rms':float(np.sqrt(np.mean(x*x))),'description':description,'rights':'Original synthesis authored for Evergreen Ventures; no samples or borrowed melodies.'}
 print(name,flush=True)
def note(freq,duration,kind='guitar'):
 t=np.arange(int(SR*duration))/SR
 if kind=='guitar':
  n=max(3,round(SR/freq));seed=rng.normal(0,.5,n);y=np.zeros(len(t)+n);y[:n]=seed
  # Plucked-string resonator; decays without identical repeated note samples.
  for k in range(n,len(y)):y[k]=.497*(y[k-n]+y[k-n+1])
  y=y[n:];y=signal.sosfilt(signal.butter(2,3300,fs=SR,output='sos'),y)
 else:
  y=sum((1/h**1.7)*np.sin(2*np.pi*freq*h*t+.003*h*np.sin(2*np.pi*.3*t))*np.exp(-t*(.55+.15*h)) for h in range(1,7))
  y*=1-np.exp(-t*110)
 y*=np.minimum(1,(duration-t)/.3);return y/(max(abs(y))+.001)
def score(name,duration,bpm,kind,night=False):
 x=np.zeros((int(SR*duration),2),np.float32);beat=60/bpm
 chords=[[40,47,52,55,59],[36,43,48,52,55],[43,50,55,59,62],[38,45,50,54,57]]
 for bar in range(int(duration/(beat*4))):
  chord=chords[(bar//2+bar//16)%4];start=bar*beat*4
  # Sparse voicings, changing density, a longer eight-phrase form.
  pattern=[0,1.5,2.5] if night else [0,.5,1.5,2,3,3.5]
  for j,b in enumerate(pattern):
   if night and rng.random()<.3:continue
   midi=chord[(j+bar)%len(chord)]+(12 if j>1 else 0)
   y=note(440*2**((midi-69)/12),min(4.8,duration-start-b*beat),kind)*rng.uniform(.11,.19)
   p=int((start+b*beat+rng.uniform(0,.025))*SR);n=min(len(y),len(x)-p)
   if n>0:x[p:p+n,0]+=y[:n]*.80;x[p:p+n,1]+=y[:n]*.70
 # Quiet room reflections, no dense master limiting.
 for delay,gain in [(int(.071*SR),.16),(int(.163*SR),.10),(int(.279*SR),.05)]:x[delay:]+=x[:-delay,::-1]*gain
 t=np.arange(len(x))/SR;x*=np.minimum(1,t/3)[:,None]*np.minimum(1,(duration-t)/5)[:,None]
 save(name,x,'Original '+kind+' composition with evolving voicings and humanized timing.')
score('MotelFolkRadio',180,76,'guitar')
score('ReceptionPiano',216,64,'piano')
score('EveningUnderscore',224,52,'piano',True)
score('LateNightUnderscore',240,44,'guitar',True)
for night in [False,True]:
 duration=150;n=SR*duration;t=np.arange(n)/SR
 wind=signal.sosfilt(signal.butter(2,[70,1300],btype='bandpass',fs=SR,output='sos'),rng.normal(0,1,n))
 x=wind*(.016+.012*np.sin(t*.053)**2);stereo=np.column_stack([x,x*.92])
 # Independent randomized birds / crickets, moving distant road wash.
 for start in rng.uniform(0,duration-3,110 if night else 32):
  d=.25 if night else rng.uniform(.3,1.0);u=np.arange(int(d*SR))/SR
  freq=4100 if night else rng.uniform(1600,3200)
  phase=2*np.pi*(freq*u+(80 if night else 500)*u*u)
  y=np.sin(phase)*np.sin(np.pi*u/d)**2*(.5+.5*np.sin(2*np.pi*(24 if night else 9)*u))*.012
  p=int(start*SR);pan=rng.uniform(.1,.9);stereo[p:p+len(y),0]+=y*pan;stereo[p:p+len(y),1]+=y*(1-pan)
 for start in [19,67,124]:
  u=np.arange(SR*9)/SR;noise=signal.sosfilt(signal.butter(2,850,fs=SR,output='sos'),rng.normal(0,1,len(u)))
  y=noise*np.sin(np.pi*u/9)**3*.032;p=start*SR;stereo[p:p+len(y),0]+=y*np.linspace(.8,.2,len(y));stereo[p:p+len(y),1]+=y*np.linspace(.2,.8,len(y))
 save('ForestNight' if night else 'ForestDay',stereo,'Wind, foliage, distant traffic and randomized '+('crickets.' if night else 'bird calls.'))
n=SR*120;t=np.arange(n)/SR
hum=signal.sosfilt(signal.butter(2,[45,350],btype='bandpass',fs=SR,output='sos'),rng.normal(0,.008,n))+.0015*np.sin(2*np.pi*60*t)
save('GuestRoomTone',hum,'Quiet ventilation and distant building tone; no room music.')
t=np.arange(SR*9)/SR;clue=sum(.025*np.sin(2*np.pi*f*t+np.sin(t*.12)) for f in [146.83,220,233.08]);clue*=np.sin(np.pi*t/9)**2
save('LedgerClue',clue,'Restrained original bowed-tone clue accent.')
(OUT/'manifest.json').write_text(json.dumps(manifest,indent=2))
