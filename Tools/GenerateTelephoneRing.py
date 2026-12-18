from pathlib import Path
import numpy as np,soundfile as sf
sr=24000;t=np.arange(sr*3.4)/sr
# Original two-pulse electromechanical telephone bell, with a soft decay.
a=np.zeros_like(t)
for begin,end in [(0,.8),(1.1,1.9)]:
 local=t-begin;gate=(local>=0)&(t<end);env=np.minimum(1,np.maximum(0,local)/.018)*np.exp(-np.maximum(0,t-end)*18)
 trem=.55+.45*np.sin(2*np.pi*21*local)**2
 a+=gate*env*trem*(.11*np.sin(2*np.pi*1090*local)+.075*np.sin(2*np.pi*1445*local)+.025*np.sin(2*np.pi*2170*local))
root=Path(__file__).resolve().parents[1];sf.write(root/'Content/Evergreen/Narrative/SourceAudio/TelephoneRing.wav',a,sr,subtype='PCM_16')
