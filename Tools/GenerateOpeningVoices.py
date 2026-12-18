"""Generate licensed, offline Chapter One placeholder performances with Kokoro TTS.

Run with the task-local .venv_kokoro Python environment. No voice cloning is used.
The Unreal assets stay self-contained and never request online speech at runtime.
"""
import json
from pathlib import Path

import numpy as np
import soundfile as sf
from kokoro import KPipeline

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "Content/Evergreen/Narrative/SourceAudio"
OUTPUT.mkdir(parents=True, exist_ok=True)

LINES = [
    ("RadioBroadcast", "RadioPresenter", "af_heart", "Good morning, Evergreen County. It's a quiet morning out there, with clear skies expected through most of the afternoon. In local news, representatives from Vale Development are expected to meet with county officials later this week to discuss the proposed redevelopment project. The company estimates that the project could bring hundreds of jobs back to the region. Not everyone, however, is convinced that redevelopment is the answer. For a town that has spent the better part of thirty years trying to recover, the question remains whether this time will be any different.", "A steady local radio read. Warm, restrained, lightly concerned.", ""),
    ("Walter_greeting", "WalterBennett", "am_onyx", "Well, I'll be damned. You look just like them, you know.", "Quiet surprise, measured and slightly raspy.", ""),
    ("Protagonist_family_question", "Protagonist", "af_sarah", "Did you know my family?", "Natural, guarded curiosity.", ""),
    ("Walter_family_history", "WalterBennett", "am_onyx", "Everyone around here did. Some better than others. I'm Walter. Used to look after the place. Repairs, plumbing, whatever needed doing. I wasn't sure you'd come. Figured you'd just sell it.", "Measured, protective, with an uncomfortable pause before the last thought.", ""),
    ("Protagonist_response_0", "Protagonist", "af_sarah", "I wanted to see it for myself.", "Open, quietly hopeful.", "choice=0"),
    ("Protagonist_response_1", "Protagonist", "af_sarah", "I haven't decided what I'm going to do with it.", "Uncertain, honest.", "choice=1"),
    ("Protagonist_response_2", "Protagonist", "af_sarah", "Selling it might still be the plan.", "Matter-of-fact, guarded.", "choice=2"),
    ("Protagonist_response_3", "Protagonist", "af_sarah", "What can you tell me about my family?", "Direct, searching.", "choice=3"),
    ("Walter_response_0", "WalterBennett", "am_onyx", "I'm glad you did. This place deserves at least that much.", "Genuinely relieved, understated.", "choice=0"),
    ("Walter_response_1", "WalterBennett", "am_onyx", "Fair enough. You've got a lot to think about.", "Respectful, thoughtful.", "choice=1"),
    ("Walter_response_2", "WalterBennett", "am_onyx", "Can't say I'd blame you. Just make sure you know what you're selling.", "Dry, guarded, with a faint warning.", "choice=2"),
    ("Walter_response_3", "WalterBennett", "am_onyx", "That's a conversation for another day, I reckon. There's quite a bit to tell.", "Hesitant, deflecting a painful memory.", "choice=3"),
    ("Walter_handover", "WalterBennett", "am_onyx", "Reception, the office, storage. These keys open what still works. It's not much, but it's yours now. Come on. I'll show you around before the first guests get here.", "Quietly earnest, a little sad. Leave space after the first sentence.", ""),
    ("Protagonist_different_question", "Protagonist", "af_sarah", "Walter? What was it like here before?", "Softly, curious.", ""),
    ("Walter_reception_intro", "WalterBennett", "am_onyx", "Most of the business runs through that old computer. Reservations, rooms, expenses. It's not pretty, but it works. There should be a couple of guests coming in today. The rooms are ready, so at least you've got one less thing to worry about. You'll want somebody to help with the luggage. Take a look at the computer. I'll be around if you need me. Different. Very different.", "Practical explanation turns guarded on the final words.", ""),
    ("Walter_ledger_clue", "WalterBennett", "am_onyx", "Keep the north room empty until Walter says otherwise.", "Low, wary, as if reading an unsettling note.", "optional_clue"),
]

def radio_filter(samples: np.ndarray) -> np.ndarray:
    """Simple band-limited, slightly noisy vehicle-speaker texture."""
    x = np.asarray(samples, dtype=np.float32)
    # First-order high pass (~350 Hz), followed by low pass (~3.2 kHz).
    hp = np.empty_like(x)
    previous_y = 0.0
    previous_x = 0.0
    alpha = 0.90
    for i, value in enumerate(x):
        y = alpha * (previous_y + float(value) - previous_x)
        hp[i] = y
        previous_y, previous_x = y, float(value)
    lp = np.empty_like(hp)
    previous = 0.0
    beta = 0.58
    rng = np.random.default_rng(82517)
    noise = rng.normal(0, 0.0015, len(hp)).astype(np.float32)
    for i, value in enumerate(hp):
        previous += beta * (float(value) - previous)
        lp[i] = previous + noise[i]
    return np.clip(lp * 0.88, -1.0, 1.0)

def generate_opening_beds():
    """Create original, low-level, local-only engine/road and score beds."""
    rate = 24000
    duration = 34.425
    t = np.arange(int(rate * duration), dtype=np.float32) / rate
    # A quiet 1960s sedan engine bed with speed-dependent pitch plus filtered
    # broadband tire and wind texture; no sampled or third-party audio.
    pitch = 42.0 + 12.0 * (0.5 + 0.5 * np.sin(2 * np.pi * t * 0.055))
    phase = 2 * np.pi * np.cumsum(pitch / rate)
    engine = .035*np.sin(phase) + .017*np.sin(2*phase) + .008*np.sin(3*phase)
    rng = np.random.default_rng(33081)
    noise = rng.normal(0, 1, len(t)).astype(np.float32)
    road = np.empty_like(noise)
    value = 0.0
    for i, sample in enumerate(noise):
        value += .035 * (float(sample) - value)
        road[i] = value
    high = noise - road
    ambience = engine + .016*road + .0035*high
    ambience *= np.minimum(1.0, t/1.2) * np.minimum(1.0, (duration-t)/1.0)
    sf.write(OUTPUT / "OpeningVehicleAmbience.wav", np.clip(ambience, -1, 1), rate, subtype="PCM_16")

    # Original quiet harmonic score: slow warm chords under the road sequence.
    notes = [(164.81, 207.65, 246.94, 329.63), (146.83, 185.00, 220.00, 293.66),
             (130.81, 164.81, 196.00, 261.63), (146.83, 185.00, 220.00, 293.66)]
    score = np.zeros_like(t)
    for chord_index, chord in enumerate(notes):
        start, stop = chord_index*8.6, min(duration, (chord_index+1)*8.6)
        mask = (t >= start) & (t < stop)
        local_t = t[mask] - start
        fade = np.minimum(1, local_t/1.3) * np.minimum(1, (stop-start-local_t)/1.5)
        layer = np.zeros_like(local_t)
        for n, hz in enumerate(chord):
            layer += np.sin(2*np.pi*hz*local_t + n*.31) / (n+1)
        score[mask] = layer * fade * .013
    sf.write(OUTPUT / "OpeningScore.wav", np.clip(score, -1, 1), rate, subtype="PCM_16")

def main():
    pipelines = {}
    registry = {"license": "Kokoro-82M weights: Apache-2.0 (Hugging Face model card)",
                "runtime": "Offline packaged WAVs; no runtime TTS calls", "voiceCloning": False,
                "characters": {}, "dialogue": []}
    for dialogue_id, character, voice, text, emotion, condition in LINES:
        if "a" not in pipelines:
            pipelines["a"] = KPipeline(lang_code="a")
        pipeline = pipelines["a"]
        parts = []
        for _, _, audio in pipeline(text, voice=voice, speed=0.92 if character == "WalterBennett" else 1.0):
            parts.append(np.asarray(audio, dtype=np.float32))
        audio = np.concatenate(parts) if parts else np.zeros(2400, dtype=np.float32)
        if dialogue_id == "RadioBroadcast":
            audio = radio_filter(audio)
        source = OUTPUT / f"{dialogue_id}.wav"
        sf.write(source, audio, 24000, subtype="PCM_16")
        registry["characters"].setdefault(character, {"model": "hexgrad/Kokoro-82M", "voicePreset": voice,
            "license": "Apache-2.0 weights", "voiceCloning": False})
        registry["dialogue"].append({"characterId": character, "dialogueId": dialogue_id,
            "spokenText": text, "audioAsset": f"/Game/Evergreen/Narrative/Audio/SW_{dialogue_id}",
            "emotionalDelivery": emotion, "subtitleText": text, "condition": condition})
        print(dialogue_id, len(audio) / 24000)
    generate_opening_beds()
    (ROOT / "Content/Evergreen/Narrative/VoiceRegistry.json").write_text(
        json.dumps(registry, indent=2, ensure_ascii=False), encoding="utf-8")

if __name__ == "__main__":
    main()
