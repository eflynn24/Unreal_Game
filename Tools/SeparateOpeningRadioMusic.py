"""Keep the existing presenter and timing; let the music channel own the original score."""
from pathlib import Path
import shutil,numpy as np,soundfile as sf
from scipy import signal
root=Path(__file__).resolve().parents[1];src=root/'Content/Evergreen/Narrative/SourceAudio';old=root/'Saved/Backups/BeforeImmersionRadio';old.mkdir(parents=True,exist_ok=True)
if not (old/'RadioBroadcast.wav').exists():shutil.copy2(src/'RadioBroadcast.wav',old/'RadioBroadcast.wav')
parts=[];rate=24000
for i in range(6):
 wave,sr=sf.read(root/'Saved/DialogueRevision'/('Radio_sentence_%d.wav'%i));
 if sr!=rate:wave=signal.resample_poly(wave,rate,sr)
 parts.extend([wave,np.zeros(int(rate*.18))])
voice=np.concatenate(parts);voice=signal.sosfilt(signal.butter(4,[330,3400],btype='bandpass',fs=rate,output='sos'),voice);voice=np.tanh(voice*3.5);voice*=.20/(np.sqrt(np.mean(voice**2))+1e-9);voice=np.clip(voice,-.87,.87)
y=np.zeros(int(6*rate)+len(voice)+int(.6*rate));y[int(6*rate):int(6*rate)+len(voice)]=voice
sf.write(src/'RadioBroadcast.wav',y,rate,subtype='PCM_16')
