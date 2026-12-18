"""Additional story lines use fixed synthetic identities; existing recordings are preserved."""
from pathlib import Path
import json,torch,numpy as np,soundfile as sf
from qwen_tts import Qwen3TTSModel
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'Content/Evergreen/Narrative/SourceAudio';REF=ROOT/'Content/Evergreen/Narrative/VoiceReferences'
LINES=[
('Maya_new_owner','Maya',"You're the new owner?"),
('Ellie_obvious','Ellie',"That obvious?"),
('Maya_stayed','Maya',"I've stayed here a few times. Didn't expect to see someone different behind the counter."),
('Ellie_not_bad','Ellie',"Hopefully that's not a bad thing."),
('Maya_strange','Maya',"No. Just strange, that's all."),
('Maya_open','Maya',"Glad someone's keeping the place open."),
('Adrian_room7','Adrian',"Any chance Room seven is available?"),
('Ellie_special','Ellie',"Is there something special about that room?"),
('Adrian_before','Adrian',"No. Just stayed there before."),
('Adrian_nevermind','Adrian',"Actually, never mind. Anywhere is fine."),
('Ellie_room7_earlier','Ellie',"Someone asked specifically for Room seven earlier."),
('Walter_name','Walter',"Did they give you a name?"),
('Ellie_why','Ellie',"Why?"),
('Walter_wondering','Walter',"No reason. Just wondering if it was someone I knew."),
]
LINES += [
('Maya_towels','Maya',"Sorry to bother you. Would you happen to have another couple of towels?"),
('Walter_supplies','Walter',"There should be some in the storage room. You'll want to keep an eye on how much we have left, too."),
('Walter_box','Walter',"Before I forget, there's a box of your relative's things in the office. I figured you'd want to go through it yourself."),
('Ellie_important','Ellie',"Anything important?"),
('Walter_particular','Walter',"I wouldn't know. They were pretty particular about who went through their things."),
]
LINES += [
('Adrian_checkin_thanks','Adrian',"Thank you. It's been a long drive. I'll follow you over."),
('Adrian_checkout_request','Adrian',"Good morning. I'm ready to check out, please."),
('Adrian_departure','Adrian',"Thank you for everything. Have a good day."),
]
LINES += [('Walter_first_day', 'Walter', "Not a bad first day. Better than some of the ones we've had around here."), ('Ellie_understand_help', 'Ellie', "I'm starting to understand why they needed help running this place."), ('Walter_one_person', 'Walter', "It's a lot for one person. Don't make the mistake of trying to do everything yourself."), ('Ellie_sticking_around', 'Ellie', 'Are you planning on sticking around?'), ('Walter_habit', 'Walter', "I'll be around. I've spent half my life working here. Hard habit to break."), ('Walter_meet_sophie', 'Walter', "Before I head out, there's someone you should meet. Sophie Reed. She's been staying here for a while."), ('Ellie_one_guest', 'Ellie', 'One of the guests?'), ('Walter_arrangement', 'Walter', "Sort of. Your relative had an arrangement with her. I'll let her explain it herself."), ('Adrian_arrival', 'Adrian', 'Hi. I have a reservation under Adrian Cole.')]
model=Qwen3TTSModel.from_pretrained('Qwen/Qwen3-TTS-12Hz-1.7B-Base',device_map='cuda:0',dtype=torch.bfloat16,attn_implementation='sdpa')
refs={'Ellie':REF/'Reference_Ellie.wav','Maya':REF/'Reference_Guest.wav','Walter':REF/'Reference_Walter.wav','Adrian':ROOT/'Evidence/Refinement/VoiceAuditions/SecondGuest_A.wav'}
prompts={name:model.create_voice_clone_prompt(ref_audio=str(path),x_vector_only_mode=True) for name,path in refs.items()}
manifest=[]
for i,(key,speaker,text) in enumerate(LINES):
    path=OUT/(key+'.wav')
    if not path.exists():
        torch.manual_seed(12460+i)
        waves,sr=model.generate_voice_clone(text=text,language='English',voice_clone_prompt=prompts[speaker],non_streaming_mode=True,max_new_tokens=550,temperature=.65)
        wave=np.asarray(waves[0],dtype=np.float32);wave-=wave.mean()
        active=np.flatnonzero(abs(wave)>.004)
        if len(active):wave=wave[max(0,active[0]-int(.06*sr)):min(len(wave),active[-1]+int(.2*sr))]
        rms=np.sqrt(np.mean(wave**2));wave*=min(.11/(rms+1e-9),.93/(np.max(abs(wave))+1e-9))
        sf.write(path,wave,sr,subtype='PCM_16')
    wave,sr=sf.read(path);manifest.append({'id':key,'character':speaker,'text':text,'duration':len(wave)/sr,'sampleRate':sr,'syntheticReference':str(refs[speaker].relative_to(ROOT))})
    (ROOT/'Content/Evergreen/Narrative/CommunityDialogue.json').write_text(json.dumps(manifest,indent=2));print('STORY_LINE',key,len(wave)/sr,flush=True)
