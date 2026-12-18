"""Short Qwen3-TTS auditions. Does not replace any production recording."""
from pathlib import Path
import json,torch,numpy as np,soundfile as sf
from qwen_tts import Qwen3TTSModel
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'Evidence/Refinement/VoiceAuditions';OUT.mkdir(parents=True,exist_ok=True)
entries=[
('Walter_A','Walter Bennett',"Did they give you a name? No reason. Just wondering if it was someone I knew.",'An American man in his mid sixties, low slightly grainy voice. A practical older motel maintenance worker talking quietly to the new owner. Understated, warm but guarded. A brief thoughtful pause after the question, small breath before no reason, uneven conversational pacing. No narrator cadence or theatrical emotion.'),
('Walter_B','Walter Bennett',"Did they give you a name? No reason. Just wondering if it was someone I knew.",'A sixty five year old American male maintenance worker with a soft lived-in baritone and faint rasp. Dry ordinary conversational delivery, unhurried but not slow. The question slips out with mild interest, then he casually changes the subject. Subtle breath and natural hesitation, no dramatic mysterious tone.'),
('Maya_A','Maya Bennett',"You're the new owner? I've stayed here a few times. Glad someone's keeping the place open.",'An American woman in her thirties with a clear mid range voice. An ordinary returning motel guest, observant, a little tired after driving, quietly relieved. Friendly matter of fact conversation with natural pauses, no performance or narrator voice.'),
('SecondGuest_A','Adrian Cole',"Any chance Room seven is available? No. Just stayed there before. Actually, never mind. Anywhere is fine.",'An American male traveller in his early forties, light mid register and a relaxed urban accent. Ordinary polite conversation at a reception counter. A slight hesitation before actually, then an easy offhand correction. No sinister or exaggerated emotion.'),
('Elliot_A','Elliot Ward',"I'll get your bags. Are these both yours? All right. I'll bring them up once you've checked in.",'An American male bellhop in his twenties, bright tenor, helpful and professional without sounding formal. Easy conversational pace with an attentive short pause between questions. Clear casual diction, never an announcer.'),
('Nora_A','Nora Ellis',"Fresh linen's on the cart. I'll start with the bathroom, then let you know when the room's ready.",'An American woman in her fifties, warm low middle register. An experienced housekeeper, calm practical and assured. Short conversational phrases, slight breath between thoughts, natural emphasis on what she will do. No narrator or theatrical emotion.'),
]
model=Qwen3TTSModel.from_pretrained('Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign',device_map='cuda:0',dtype=torch.bfloat16,attn_implementation='sdpa')
manifest=[]
for i,(key,name,line,direction) in enumerate(entries):
    path=OUT/(key+'.wav')
    if not path.exists():
        torch.manual_seed(73100+i)
        waves,sr=model.generate_voice_design(text=line,language='English',instruct=direction,max_new_tokens=500,temperature=.65)
        wave=np.asarray(waves[0],dtype=np.float32); wave-=wave.mean();wave*=min(1,.93/(np.max(np.abs(wave))+1e-9))
        sf.write(path,wave,sr,subtype='PCM_16')
    wave,sr=sf.read(path)
    manifest.append({'id':key,'character':name,'text':line,'direction':direction,'file':path.name,'duration':len(wave)/sr,'sampleRate':sr,'status':'audition only','syntheticVoice':True,'model':'Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign'})
    (OUT/'manifest.json').write_text(json.dumps(manifest,indent=2));print('AUDITION',key,len(wave)/sr,flush=True)
