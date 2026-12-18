"""Offline Qwen speech with fixed fictional voice references, plus an in-car radio mix."""
import ast, gc, json, re, shutil
from pathlib import Path
import numpy as np
import soundfile as sf
from scipy import signal
import torch
from qwen_tts import Qwen3TTSModel

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'Saved/DialogueRevision'
SOURCE=ROOT/'Content/Evergreen/Narrative/SourceAudio'
REFERENCES=ROOT/'Content/Evergreen/Narrative/VoiceReferences'
OUT.mkdir(parents=True,exist_ok=True)
backup=ROOT/'Saved/Backups/BeforeRadioAndDialogueRevision'
backup.mkdir(parents=True,exist_ok=True)
for p in SOURCE.glob('*.wav'):
    if not (backup/p.name).exists(): shutil.copy2(p,backup/p.name)
lines=next(ast.literal_eval(n.value) for n in ast.parse((ROOT/'Tools/GenerateOpeningVoices.py').read_text()).body
    if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='LINES' for t in n.targets))
texts={item[0]:item[3] for item in lines}
# Keep the narrative, but let the protagonist ask the final question before Walter answers.
texts['Walter_reception_intro']=texts['Walter_reception_intro'].replace(' Different. Very different.','')
texts['Walter_different_reply']='Different. Very different.'
texts.update({
 'Guest_arrival':"Hi. I have a reservation under Maya Bennett.",
 'Guest_checkin_thanks':"Thank you. It's been a long drive. I'll follow you over.",
 'Guest_checkout_request':"Good morning. I'm ready to check out, please.",
 'Guest_departure':"Thank you for everything. Have a good day.",
 'Sophie_introduction':"You must be the new owner. I'm Sophie. I've been staying here a while. I was hoping we could talk about my room.",
})
manifest={}
def save(name,wave,rate,text,voice):
    wave=np.asarray(wave,dtype=np.float32).reshape(-1)
    active=np.flatnonzero(np.abs(wave)>.004)
    if len(active): wave=wave[max(0,active[0]-int(.08*rate)):min(len(wave),active[-1]+int(.18*rate))]
    wave-=np.mean(wave)
    rms=float(np.sqrt(np.mean(wave**2))+1e-9)
    wave*=min(.11/rms,.92/(np.max(np.abs(wave))+1e-9))
    sf.write(OUT/(name+'.wav'),wave,rate,subtype='PCM_16')
    manifest[name]={'text':text,'sample_rate':rate,'seconds':len(wave)/rate,'voice_identity':voice,
                    'peak':float(np.max(np.abs(wave))),'rms':float(np.sqrt(np.mean(wave**2)))}
    print(name,round(len(wave)/rate,2),flush=True)
    (OUT/'manifest.json').write_text(json.dumps(manifest,indent=2))
    return wave

# VoiceDesign is used once per new fictional voice, then Base reuses that identity.
anchors={
 'Ellie':("Did you know my family? I wanted to see it for myself. I haven't decided what I'm going to do with it.",
    'A young adult American woman. Natural conversational speech, warm middle register, clear and unforced. Quietly curious, a little guarded. A real person talking to someone she has just met, with small natural pauses. No announcer delivery, no exaggerated breathiness.'),
 'Guest':("Hi. I have a reservation under Maya Bennett. It's been a long drive. Thank you for helping with my bags.",
    'An American woman in her thirties. Friendly, practical, slightly tired after driving. Easy natural conversational rhythm and clear pronunciation. A hotel guest speaking to the receptionist, never a narrator.'),
 'Radio':("Good morning, Evergreen County. It's a quiet morning out there, with clear skies expected through most of the afternoon.",
    'An American local radio news presenter in her forties. A warm, clear middle register, steady broadcast cadence, friendly but professional. Read local community news at a brisk natural pace without dramatic emphasis.'),
}
for key in anchors:
    reference=REFERENCES/('Reference_'+key+'.wav')
    if reference.exists():shutil.copy2(reference,OUT/reference.name)
missing=[key for key in anchors if not (OUT/('Reference_'+key+'.wav')).exists()]
if missing:
    design=Qwen3TTSModel.from_pretrained('Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign',device_map='cuda:0',dtype=torch.bfloat16,attn_implementation='sdpa')
    for index,key in enumerate(missing):
        torch.manual_seed(8217+index)
        text,direction=anchors[key]
        waves,rate=design.generate_voice_design(text=text,language='English',instruct=direction,max_new_tokens=1200,temperature=.65)
        sf.write(OUT/('Reference_'+key+'.wav'),waves[0],rate,subtype='PCM_16')
        print('Reference voice ready:',key,flush=True)
    del design;gc.collect();torch.cuda.empty_cache()
base=Qwen3TTSModel.from_pretrained('Qwen/Qwen3-TTS-12Hz-1.7B-Base',device_map='cuda:0',dtype=torch.bfloat16,attn_implementation='sdpa')
walter_ref=REFERENCES/'Reference_Walter.wav'
walter_text="Everyone around here did. Some better than others. I'm Walter. Used to look after this place—repairs, plumbing, whatever needed doing. I wasn't sure you'd come. Figured you'd just sell it."
prompts={'Walter':base.create_voice_clone_prompt(ref_audio=str(walter_ref),ref_text=walter_text)}
for key,(text,_) in anchors.items():
    prompts[key]=base.create_voice_clone_prompt(ref_audio=str(OUT/('Reference_'+key+'.wav')),ref_text=text)
radio_sentences=[
 'Good morning, Evergreen County.',
 "It's a quiet morning out there, with clear skies expected through most of the afternoon.",
 'In local news, representatives from Vale Development are expected to meet with county officials later this week to discuss the proposed redevelopment project.',
 'The company estimates that the project could bring hundreds of jobs back to the region.',
 'Not everyone, however, is convinced that redevelopment is the answer.',
 'For a town that has spent the better part of thirty years trying to recover, the question remains whether this time will be any different.',
]
for index,text in enumerate(radio_sentences): texts['Radio_sentence_%d'%index]=text
for index,(name,text) in enumerate(texts.items()):
    if name=='RadioBroadcast':continue
    voice='Walter' if name.startswith('Walter_') else 'Ellie' if name.startswith('Protagonist_') else 'Radio' if name.startswith('Radio_') else 'Guest'
    path=OUT/(name+'.wav')
    if path.exists():
        wave,rate=sf.read(path);manifest[name]={'text':text,'sample_rate':rate,'seconds':len(wave)/rate,'voice_identity':voice};continue
    torch.manual_seed(2194+index)
    # Short fixed-reference utterances avoid the identity drift of independent voice designs.
    pieces=[]
    sentences=re.split(r'(?<=[.!?])\s+',text) if voice=='Walter' and len(text)>160 else [text]
    for sentence in sentences:
        waves,rate=base.generate_voice_clone(text=sentence,language='English',voice_clone_prompt=prompts[voice],
            non_streaming_mode=True,max_new_tokens=1200,temperature=.65,top_p=.9,repetition_penalty=1.05)
        pieces.extend([np.asarray(waves[0]),np.zeros(int(rate*.16),dtype=np.float32)])
    save(name,np.concatenate(pieces),rate,text,voice)
del base;gc.collect();torch.cuda.empty_cache()

# Music is clearly audible before the presenter interrupts, then ducks under speech.
rate=24000;lead=6.0
speech=[];caption_ends=[];elapsed=0.0
for i in range(6):
    part,sr=sf.read(OUT/('Radio_sentence_%d.wav'%i))
    if sr!=rate:part=signal.resample_poly(part,rate,sr)
    speech.extend([part,np.zeros(int(rate*.18))]);elapsed+=len(part)/rate+.18;caption_ends.append(elapsed)
voice=np.concatenate(speech)
# Small car speakers: steep band limits, speech compression and a little saturation.
sos=signal.butter(4,[330,3400],btype='bandpass',fs=rate,output='sos')
voice=signal.sosfilt(sos,voice)
voice=np.tanh(voice*3.5)
voice*=.20/(np.sqrt(np.mean(voice**2))+1e-9)
voice=np.clip(voice,-.87,.87)
duration=lead+len(voice)/rate+.6
n=int(duration*rate);t=np.arange(n)/rate
# Existing original score is the radio music source, with an original plucked melody.
score,sr=sf.read(backup/'OpeningScore.wav')
if sr!=rate:score=signal.resample_poly(score,rate,sr)
music=np.resize(score,n)*2.8
notes=[196,246.94,293.66,329.63,293.66,246.94,220,196,164.81,196,220,246.94]
for i,hz in enumerate(notes):
    start=int(i*.5*rate);length=min(int(.55*rate),n-start)
    if length<=0:break
    u=np.arange(length)/rate
    music[start:start+length]+=.06*np.exp(-u*7)*(np.sin(2*np.pi*hz*u)+.25*np.sin(2*np.pi*2*hz*u))
music=signal.sosfilt(signal.butter(2,[150,4500],btype='bandpass',fs=rate,output='sos'),music)
duck=np.interp(t,[0,.6,lead-.30,lead,lead+len(voice)/rate,duration],[0,1,1,.10,.10,0])
radio=music*duck
start=int(lead*rate);radio[start:start+len(voice)]+=voice
# A quiet station change/presenter mic switch, not a loud interference effect.
rng=np.random.default_rng(1258)
noise=rng.normal(0,.00065,n)
radio+=noise*np.minimum(1,t/.4)*np.minimum(1,(duration-t)/.3)
radio*=np.minimum(1,(duration-t)/.4)
sf.write(OUT/'RadioBroadcast.wav',np.clip(radio,-.95,.95),rate,subtype='PCM_16')
manifest['RadioBroadcast']={'seconds':duration,'sample_rate':rate,'voice_start_seconds':lead,'caption_end_seconds':caption_ends,
    'text':' '.join(radio_sentences),'mix':'6s music lead, 20dB music duck, 330-3400Hz presenter, soft saturation, low station noise'}
(OUT/'manifest.json').write_text(json.dumps(manifest,indent=2))
for name in texts:
    if name.startswith('Radio_sentence_') or name=='RadioBroadcast':continue
    shutil.copy2(OUT/(name+'.wav'),SOURCE/(name+'.wav'))
shutil.copy2(OUT/'RadioBroadcast.wav',SOURCE/'RadioBroadcast.wav')
header='// Generated by Tools/GenerateConsistentDialogue.py\n'
header+='constexpr double RadioLeadInSeconds = %.6f;\n'%lead
header+='constexpr double RadioCaptionEndSeconds[] = {'+', '.join('%.6f'%x for x in caption_ends)+'};\n'
(ROOT/'Source/EvergreenVentures/Private/EvergreenRadioTiming.inl').write_text(header)
print('Dialogue sources and radio mix ready. Radio duration:',duration,flush=True)
