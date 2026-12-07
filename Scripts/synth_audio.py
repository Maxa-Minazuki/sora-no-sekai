"""Procedural sound effects and music for Sora no Sekai (numpy only, no samples needed).

Writes 16-bit mono WAVs to SourceArt/Audio/. Everything is original and generated here:
  sfx: swing, hit, hit_heavy, dodge, skill, levelup, pickup, step1, step2, ui_move, ui_ok, page, boss, death
  loops: amb_wind, music_explore (koto-like pentatonic over a pad), music_battle (taiko + shamisen-like riff)
"""
import os
import wave

import numpy as np

SR = 32000
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "SourceArt", "Audio")
os.makedirs(OUT, exist_ok=True)
rng = np.random.default_rng(7)


def write(name, x, peak=0.9):
    x = np.asarray(x, dtype=np.float64)
    m = np.max(np.abs(x)) or 1.0
    x = x / m * peak
    data = (x * 32767).astype(np.int16)
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(data.tobytes())
    print("wrote", name, f"{len(x) / SR:.1f}s")


def t(dur):
    return np.arange(int(SR * dur)) / SR


def env(n, a=0.005, d=0.2, curve=4.0):
    """Attack + exponential decay envelope."""
    tt = np.arange(n) / SR
    att = np.clip(tt / max(a, 1e-4), 0, 1)
    dec = np.exp(-np.maximum(tt - a, 0) * curve / max(d, 1e-4))
    return att * dec


def lowpass(x, cutoff):
    """One-pole low-pass; cutoff may be a scalar or an array (sweeps)."""
    cutoff = np.broadcast_to(np.asarray(cutoff, dtype=np.float64), x.shape)
    a = 1.0 - np.exp(-2 * np.pi * cutoff / SR)
    y = np.empty_like(x)
    acc = 0.0
    for i in range(len(x)):
        acc += a[i] * (x[i] - acc)
        y[i] = acc
    return y


def highpass(x, cutoff):
    return x - lowpass(x, cutoff)


def noise(n):
    return rng.uniform(-1, 1, n)


def pluck(freq, dur, bright=0.5, decay=0.996):
    """Karplus-Strong string: koto / shamisen-like."""
    n = int(SR * dur)
    period = max(2, int(SR / freq))
    buf = rng.uniform(-1, 1, period) * bright + rng.uniform(-1, 1, period) * (1 - bright) * 0.3
    out = np.empty(n)
    for i in range(n):
        out[i] = buf[i % period]
        nxt = buf[(i + 1) % period]
        buf[i % period] = decay * 0.5 * (buf[i % period] + nxt)
    return out * env(n, 0.002, dur, 3.0)


def mix_at(dst, src, start_s, gain=1.0):
    s = int(start_s * SR)
    e = min(len(dst), s + len(src))
    if s < len(dst):
        dst[s:e] += src[: e - s] * gain


# ---------------------------------------------------------------- combat sfx
def whoosh(dur, f0, f1, gain=1.0):
    n = int(SR * dur)
    sweep = np.linspace(f0, f1, n)
    x = lowpass(noise(n), sweep)
    x = highpass(x, 300)
    shape = np.sin(np.linspace(0, np.pi, n)) ** 1.5
    return x * shape * gain


write("swing", whoosh(0.28, 700, 4200))
write("dodge", whoosh(0.35, 400, 1800) * 0.8)

n = int(SR * 0.35)
thump = np.sin(2 * np.pi * np.cumsum(np.linspace(180, 60, n)) / SR) * env(n, 0.001, 0.18, 4)
crack = highpass(noise(n), 1500) * env(n, 0.0005, 0.05, 6)
write("hit", thump * 0.9 + crack * 0.6)

n = int(SR * 0.6)
thump = np.sin(2 * np.pi * np.cumsum(np.linspace(140, 40, n)) / SR) * env(n, 0.001, 0.35, 4)
crack = lowpass(noise(n), 3000) * env(n, 0.0005, 0.12, 5)
write("hit_heavy", thump + crack * 0.7)

# ---------------------------------------------------------------- magic / ui
n = int(SR * 0.9)
tt = t(0.9)
chime = sum(np.sin(2 * np.pi * f * tt) * env(n, 0.01, 0.7, 3) / (k + 1) for k, f in enumerate([660, 990, 1320, 1980]))
write("skill", chime + whoosh(0.9, 300, 3000) * 0.4)

notes = [523.25, 659.25, 783.99, 1046.5, 1318.5]  # C major arpeggio up
lv = np.zeros(int(SR * 1.6))
for i, f in enumerate(notes):
    tone = np.sin(2 * np.pi * f * t(1.0)) + 0.3 * np.sin(2 * np.pi * f * 2 * t(1.0))
    mix_at(lv, tone * env(len(tone), 0.005, 0.6, 3), i * 0.09, 0.6)
write("levelup", lv)

n = int(SR * 0.35)
write("pickup", (np.sin(2 * np.pi * 1568 * t(0.35)) + np.sin(2 * np.pi * 2093 * t(0.35)) * 0.6) * env(n, 0.002, 0.25, 4))
write("ui_move", np.sin(2 * np.pi * 880 * t(0.06)) * env(int(SR * 0.06), 0.001, 0.05, 4))
write("ui_ok", (np.sin(2 * np.pi * 1175 * t(0.15)) + np.sin(2 * np.pi * 1568 * t(0.15))) * env(int(SR * 0.15), 0.002, 0.12, 4))
write("page", lowpass(noise(int(SR * 0.12)), 2500) * env(int(SR * 0.12), 0.01, 0.1, 4))

for k, cut in enumerate([700, 900]):
    n = int(SR * 0.16)
    step = lowpass(noise(n), cut) * env(n, 0.002, 0.08, 5) + np.sin(2 * np.pi * 90 * t(0.16)) * env(n, 0.001, 0.06, 5) * 0.5
    write(f"step{k + 1}", step)

n = int(SR * 2.2)
tt = t(2.2)
growl = np.sin(2 * np.pi * (70 + 25 * np.sin(2 * np.pi * 7 * tt)) * tt) * (0.6 + 0.4 * noise(n))
write("boss", lowpass(growl, 900) * env(n, 0.15, 1.8, 2.5) + whoosh(2.2, 200, 900) * 0.4)

n = int(SR * 1.0)
write("death", lowpass(noise(n), np.linspace(2000, 200, n)) * env(n, 0.005, 0.8, 3)
      + np.sin(2 * np.pi * np.cumsum(np.linspace(220, 80, n)) / SR) * env(n, 0.005, 0.6, 3) * 0.5)

# ---------------------------------------------------------------- ambience
dur = 20.0
n = int(SR * dur)
gust = 0.5 + 0.5 * np.sin(2 * np.pi * np.arange(n) / n * 3) * np.sin(2 * np.pi * np.arange(n) / n * 5 + 1)
wind = lowpass(noise(n), 350 + 400 * gust) * (0.4 + 0.6 * gust)
fade = int(SR * 0.5)  # seamless loop: crossfade the ends
wind[:fade] = wind[:fade] * np.linspace(0, 1, fade) + wind[-fade:] * np.linspace(1, 0, fade)
write("amb_wind", wind[:-fade], peak=0.6)

# ---------------------------------------------------------------- music: exploration (D minor pentatonic, 72 bpm)
BPM = 72
beat = 60 / BPM
bars = 16
dur = bars * 4 * beat
music = np.zeros(int(SR * dur))
scale = [293.66, 349.23, 392.0, 440.0, 523.25, 587.33, 698.46, 783.99]  # D F G A C D F G
melody = [0, 2, 3, 4, 3, 2, 1, 0, 2, 4, 5, 4, 3, 2, 3, None,
          5, 6, 5, 4, 3, 4, 2, None, 0, 1, 2, 3, 2, 1, 0, None]
for i, step in enumerate(melody * 2):
    if step is None:
        continue
    mix_at(music, pluck(scale[step], 2.2, 0.6, 0.997), i * beat, 0.5)
# Soft pad: root + fifth, slowly changing chords
chords = [(146.83, 220.0), (174.61, 261.63), (130.81, 196.0), (146.83, 220.0)]
for c in range(bars):
    f1, f2 = chords[c % 4]
    seg_t = t(4 * beat)
    pad = (np.sin(2 * np.pi * f1 * seg_t) + 0.6 * np.sin(2 * np.pi * f2 * seg_t) + 0.3 * np.sin(2 * np.pi * f1 * 2 * seg_t))
    pad *= np.sin(np.linspace(0, np.pi, len(seg_t))) ** 0.8
    mix_at(music, pad, c * 4 * beat, 0.12)
write("music_explore", music, peak=0.55)

# ---------------------------------------------------------------- music: battle (taiko + shamisen riff, 132 bpm)
BPM = 132
beat = 60 / BPM
bars = 16
dur = bars * 4 * beat
battle = np.zeros(int(SR * dur))


def taiko(gain=1.0, pitch=70):
    n = int(SR * 0.6)
    body = np.sin(2 * np.pi * np.cumsum(np.linspace(pitch * 1.6, pitch, n)) / SR) * env(n, 0.001, 0.45, 4)
    skin = lowpass(noise(n), 1200) * env(n, 0.0005, 0.05, 6)
    return (body + skin * 0.4) * gain


pattern = [1, 0, 0.5, 0, 1, 0.4, 0.6, 0]  # eighth notes
for b in range(bars * 8):
    g = pattern[b % 8]
    if g:
        mix_at(battle, taiko(g, 60 if b % 8 == 0 else 80), b * beat / 2, 0.8)
riff = [0, 0, 3, 2, 0, None, 5, 4, 3, None, 2, 3, 0, None, 1, 2]
for b in range(bars * 4):
    step = riff[b % len(riff)]
    if step is not None:
        mix_at(battle, pluck(scale[step] / 2, 0.5, 0.9, 0.99), b * beat, 0.45)
for c in range(bars):
    f1, f2 = chords[(c // 2) % 4]
    seg_t = t(4 * beat)
    drone = np.sin(2 * np.pi * f1 / 2 * seg_t) + 0.5 * np.sin(2 * np.pi * f2 / 2 * seg_t)
    mix_at(battle, drone * np.sin(np.linspace(0, np.pi, len(seg_t))), c * 4 * beat, 0.15)
write("music_battle", battle, peak=0.6)
