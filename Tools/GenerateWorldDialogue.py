"""Original synthetic voices; fixed identity references for every line and audition."""
from pathlib import Path
import json,torch,numpy as np,soundfile as sf,gc
from qwen_tts import Qwen3TTSModel
root=Path(__file__).resolve().parents[1];out=root/'Content/Evergreen/Narrative/SourceAudio';refs=root/'Content/Evergreen/Narrative/VoiceReferences'
lines=json.loads((root/'Tools/WorldDialogue.json').read_text())
directions={
'Claire':("I'm Claire Hayes, with the local paper. Thanks for taking a moment. We can talk whenever you're free.",'An American woman in her late thirties, an ordinary local newspaper journalist. Clear low midrange voice, measured and empathetic, slightly husky, thoughtful conversational pauses. Natural unhurried speech with a small breath, never a narrator, no dramatic or ominous delivery.'),
'Evelyn':("Come in, take a seat. Coffee's fresh. I'm Evelyn. I've been running this diner longer than I care to admit.",'An American woman in her late fifties with a warm slightly gravelly low alto and a mild rural Pacific Northwest accent. An independent diner owner talking with a new neighbor, practical and gently amused. Relaxed uneven pace and little breaths, understated, no theatrical acting.')}
if any(not (refs/('Reference_'+n+'.wav')).exists() for n in directions):
 model=Qwen3TTSModel.from_pretrained('Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign',device_map='cuda:0',dtype=torch.bfloat16,attn_implementation='sdpa')
 for i,(name,(text,direction)) in enumerate(directions.items()):
  path=refs/('Reference_'+name+'.wav')
  if not path.exists():
   torch.manual_seed(42010+i);waves,sr=model.generate_voice_design(text=text,language='English',instruct=direction,max_new_tokens=500,temperature=.65);sf.write(path,waves[0],sr,subtype='PCM_16')
 del model;gc.collect();torch.cuda.empty_cache()
model=Qwen3TTSModel.from_pretrained('Qwen/Qwen3-TTS-12Hz-1.7B-Base',device_map='cuda:0',dtype=torch.bfloat16,attn_implementation='sdpa')
prompts={name:model.create_voice_clone_prompt(ref_audio=str(refs/('Reference_'+ref+'.wav')),x_vector_only_mode=True) for name,ref in [('Protagonist','Ellie'),('Claire','Claire'),('Evelyn','Evelyn')]}
manifest=[]
for scene,entries in lines.items():
 for index,(name,text) in enumerate(entries):
  key='World_'+scene+'_'+str(index);path=out/(key+'.wav')
  if not path.exists():
   torch.manual_seed(42020+len(manifest));waves,sr=model.generate_voice_clone(text=text,language='English',voice_clone_prompt=prompts[name],non_streaming_mode=True,max_new_tokens=700,temperature=.65)
   wave=np.asarray(waves[0],dtype=np.float32);wave-=wave.mean();active=np.flatnonzero(abs(wave)>.004)
   if len(active):wave=wave[max(0,active[0]-int(.09*sr)):min(len(wave),active[-1]+int(.35*sr))]
   rms=np.sqrt(np.mean(wave**2));wave*=min(.11/(rms+1e-9),.93/(np.max(abs(wave))+1e-9));sf.write(path,wave,sr,subtype='PCM_16')
  wave,sr=sf.read(path);manifest.append({'id':key,'speaker':name,'text':text,'duration':len(wave)/sr,'sampleRate':sr,'synthetic':True})
  (root/'Content/Evergreen/Narrative/WorldDialogueManifest.json').write_text(json.dumps(manifest,indent=2));print('WORLD_LINE',key,len(wave)/sr,flush=True)
