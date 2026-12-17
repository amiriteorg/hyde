"""
Synthesizes 8 grounded coastal-noir 44.1kHz 16-bit PCM WAV assets into ArtSource/Audio/:
  1. SFX_Rain_StormLoop.wav     - Lush stereo-filtered coastal rain downpour on asphalt (6.0s seamless loop)
  2. SFX_Harbor_Thunder.wav     - Deep rolling distant coastal thunderclap (4.5s)
  3. SFX_Footstep_WetAsphalt.wav- Crisp rain-puddle boot step splash (0.32s)
  4. SFX_Vehicle_V8Idle.wav     - Deep low American patrol interceptor V8 engine hum (3.0s seamless loop)
  5. SFX_Police_SirenWail.wav   - Authentic distant NYC wail police siren (3.6s seamless loop)
  6. SFX_Diner_InteriorAmb.wav  - Warm low muffled late-night diner hum & rain on glass (5.0s seamless loop)
  7. SFX_Hyde_RageHeartbeat.wav - Tense deep double-beat adrenaline pulse for Hyde Rage mode (1.1s loop)
  8. SFX_Takedown_Impact.wav    - Heavy grounded physical melee/subdue thud (0.45s)
Pure stdlib Python — zero external deps!
"""
import math
import os
import random
import struct
import wave

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/Audio"
os.makedirs(OUT_DIR, exist_ok=True)
SR = 44100


def write_wav(filename, samples):
    path = os.path.join(OUT_DIR, filename)
    peak = max((abs(x) for x in samples), default=1.0)
    scale = 0.88 / max(peak, 1e-6)
    with wave.open(path, "w") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        raw = bytearray()
        for s in samples:
            v = max(-1.0, min(1.0, s * scale))
            raw.extend(struct.pack("<h", int(v * 32767)))
        wf.writeframes(bytes(raw))
    print(f"[HYDE_AUDIO] Wrote {path} ({len(samples)/SR:.2f}s)")


def make_loop_crossfade(samples, fade_sec=0.25):
    n = int(SR * fade_sec)
    if n * 2 >= len(samples):
        return samples
    out = list(samples[:-n])
    tail = samples[-n:]
    for i in range(n):
        t = i / float(n)
        out[i] = out[i] * t + tail[i] * (1.0 - t)
    return out


def gen_rain_loop():
    rng = random.Random(42)
    n = int(SR * 6.25)
    # Pink-ish filtered noise + occasional wet droplet clicks
    b0 = b1 = b2 = lp = 0.0
    s = []
    for i in range(n):
        w = rng.uniform(-1.0, 1.0)
        b0 = 0.997 * b0 + w * 0.029
        b1 = 0.985 * b1 + w * 0.032
        b2 = 0.950 * b2 + w * 0.048
        pink = (b0 + b1 + b2 + w * 0.12)
        lp = lp * 0.62 + pink * 0.38
        drop = 0.0
        if rng.random() < 0.0022:
            drop = rng.uniform(0.35, 0.95) * (1.0 if rng.random() > 0.5 else -1.0)
        # Subtle coastal wind swell
        swell = 0.84 + 0.16 * math.sin(2.0 * math.pi * (i / float(SR)) * 0.33)
        s.append((lp * 0.65 + drop * 0.25) * swell)
    write_wav("SFX_Rain_StormLoop.wav", make_loop_crossfade(s, 0.25))


def gen_thunder():
    rng = random.Random(101)
    n = int(SR * 4.5)
    lp1 = lp2 = 0.0
    s = []
    for i in range(n):
        t = i / float(SR)
        env = math.exp(-t * 0.85) * (1.0 - math.exp(-t * 18.0))
        rumble_mod = 0.65 + 0.35 * math.sin(t * 7.5 + math.sin(t * 3.1) * 2.0)
        w = rng.uniform(-1.0, 1.0)
        lp1 = lp1 * 0.965 + w * 0.035
        lp2 = lp2 * 0.988 + lp1 * 0.012
        sub = math.sin(2.0 * math.pi * 44.0 * t + 0.8 * math.sin(t * 6.0)) * 0.22
        s.append((lp2 * 2.2 + sub) * env * rumble_mod)
    write_wav("SFX_Harbor_Thunder.wav", s)


def gen_wet_footstep():
    rng = random.Random(77)
    n = int(SR * 0.32)
    lp = 0.0
    s = []
    for i in range(n):
        t = i / float(SR)
        heel = math.sin(2.0 * math.pi * (120.0 - 70.0 * min(1.0, t / 0.06)) * t) * math.exp(-t * 36.0)
        w = rng.uniform(-1.0, 1.0)
        lp = lp * 0.45 + w * 0.55
        splash = (w - lp) * math.exp(-max(0.0, t - 0.015) * 16.0) * (1.0 if t > 0.012 else 0.2)
        s.append(heel * 0.72 + splash * 0.55)
    write_wav("SFX_Footstep_WetAsphalt.wav", s)


def gen_v8_engine():
    n = int(SR * 3.2)
    rng = random.Random(88)
    s = []
    for i in range(n):
        t = i / float(SR)
        f0 = 38.0  # Deep low idle rumble (V8 firing harmonics)
        val = (0.55 * math.sin(2.0 * math.pi * f0 * t) +
               0.35 * math.sin(2.0 * math.pi * f0 * 2.0 * t + 0.4) +
               0.18 * math.sin(2.0 * math.pi * f0 * 3.0 * t + 0.9) +
               0.10 * math.sin(2.0 * math.pi * f0 * 4.0 * t) +
               0.05 * rng.uniform(-1.0, 1.0))
        lope = 0.88 + 0.12 * math.sin(2.0 * math.pi * 6.5 * t)
        s.append(val * lope)
    write_wav("SFX_Vehicle_V8Idle.wav", make_loop_crossfade(s, 0.20))


def gen_police_siren():
    n = int(SR * 3.8)
    phase = 0.0
    s = []
    for i in range(n):
        t = i / float(SR)
        # Authentic NYC wail sweep 620Hz <-> 1380Hz
        freq = 980.0 + 380.0 * math.sin(2.0 * math.pi * (t / 3.6) - math.pi * 0.5)
        phase += 2.0 * math.pi * freq / float(SR)
        val = 0.65 * math.sin(phase) + 0.22 * math.sin(phase * 2.0) + 0.10 * math.sin(phase * 3.0)
        s.append(val * 0.7)
    write_wav("SFX_Police_SirenWail.wav", make_loop_crossfade(s, 0.20))


def gen_diner_ambience():
    rng = random.Random(55)
    n = int(SR * 5.25)
    lp = 0.0
    s = []
    for i in range(n):
        t = i / float(SR)
        w = rng.uniform(-1.0, 1.0)
        lp = lp * 0.94 + w * 0.06
        hum = 0.18 * math.sin(2.0 * math.pi * 60.0 * t) + 0.09 * math.sin(2.0 * math.pi * 120.0 * t)
        # Muffled warm late-night Rhodes/jazz chord drone in the far background
        chord = (0.08 * math.sin(2.0 * math.pi * 196.0 * t) +
                 0.06 * math.sin(2.0 * math.pi * 233.08 * t) +
                 0.05 * math.sin(2.0 * math.pi * 293.66 * t) +
                 0.04 * math.sin(2.0 * math.pi * 349.23 * t)) * (0.7 + 0.3 * math.sin(2.0 * math.pi * 0.2 * t))
        s.append(lp * 0.55 + hum + chord)
    write_wav("SFX_Diner_InteriorAmb.wav", make_loop_crossfade(s, 0.25))


def gen_rage_heartbeat():
    n = int(SR * 1.1)
    s = []
    for i in range(n):
        t = i / float(SR)
        # Lub-dub deep visceral adrenaline heartbeat
        b1 = math.sin(2.0 * math.pi * 54.0 * t) * math.exp(-((t - 0.14) ** 2) / 0.0022)
        b2 = 0.78 * math.sin(2.0 * math.pi * 46.0 * t) * math.exp(-((t - 0.36) ** 2) / 0.0028)
        s.append(b1 + b2)
    write_wav("SFX_Hyde_RageHeartbeat.wav", s)


def gen_takedown_impact():
    rng = random.Random(19)
    n = int(SR * 0.45)
    lp = 0.0
    s = []
    for i in range(n):
        t = i / float(SR)
        thud = math.sin(2.0 * math.pi * (95.0 - 55.0 * min(1.0, t / 0.12)) * t) * math.exp(-t * 14.0)
        w = rng.uniform(-1.0, 1.0)
        lp = lp * 0.72 + w * 0.28
        cloth = lp * math.exp(-t * 10.0) * 0.55
        s.append(thud * 0.95 + cloth)
    write_wav("SFX_Takedown_Impact.wav", s)


if __name__ == "__main__":
    gen_rain_loop()
    gen_thunder()
    gen_wet_footstep()
    gen_v8_engine()
    gen_police_siren()
    gen_diner_ambience()
    gen_rage_heartbeat()
    gen_takedown_impact()
    print("=== HYDE PROCEDURAL NOIR AUDIO SYNTHESIS COMPLETE ===")
