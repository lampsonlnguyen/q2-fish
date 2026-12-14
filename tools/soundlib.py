"""A small synth and sequencer for Q2 Fishing's music and effects.

Everything is numpy arrays of float samples (mono). Instruments are
functions (freq, seconds, vel, sr) -> samples (including their release tail).
Songs are bars of chords plus parts written as note strings; see songs.py.
"""
import re
import numpy as np
from scipy.signal import lfilter

RNG = np.random.default_rng(2026)

# ---------------------------------------------------------------- pitch
NOTE = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def midi(name):
    m = re.fullmatch(r"([A-G])([#b]?)(-?\d)", name)
    if not m:
        raise ValueError(f"bad note {name!r}")
    n = NOTE[m.group(1)] + {"#": 1, "b": -1, "": 0}[m.group(2)]
    return 12 * (int(m.group(3)) + 1) + n


def hz(m):
    return 440.0 * 2 ** ((m - 69) / 12)


QUALITY = {
    "": (0, 4, 7), "m": (0, 3, 7), "7": (0, 4, 7, 10), "m7": (0, 3, 7, 10), "maj7": (0, 4, 7, 11),
    "dim": (0, 3, 6), "sus2": (0, 2, 7), "sus4": (0, 5, 7), "6": (0, 4, 7, 9), "m6": (0, 3, 7, 9),
    "9": (0, 4, 7, 10, 14), "m9": (0, 3, 7, 10, 14), "add9": (0, 4, 7, 14), "maj9": (0, 4, 7, 11, 14),
}


def chord(sym):
    """'Am7', 'G/B', 'F#m' -> (root pitch class, [intervals], bass pitch class)"""
    main, _, bass = sym.partition("/")
    m = re.fullmatch(r"([A-G][#b]?)(.*)", main)
    root = (NOTE[m.group(1)[0]] + {"#": 1, "b": -1}.get(m.group(1)[1:], 0)) % 12
    iv = QUALITY[m.group(2)]
    b = root
    if bass:
        b = (NOTE[bass[0]] + {"#": 1, "b": -1}.get(bass[1:], 0)) % 12
    return root, list(iv), b


def near(pc, around):
    """the midi note of pitch class pc closest to midi note `around`"""
    base = around - ((around - pc) % 12)
    return base if around - base <= 6 else base + 12


# ---------------------------------------------------------------- oscillators
def phase(freq, n, sr):
    f = np.broadcast_to(np.asarray(freq, dtype=np.float64), (n,))
    return np.cumsum(f / sr) % 1.0, f / sr


def _blep(p, dt):
    out = np.zeros_like(p)
    a = p < dt
    x = p[a] / dt[a]
    out[a] = x + x - x * x - 1
    b = p > 1 - dt
    x = (p[b] - 1) / dt[b]
    out[b] = x * x + x + x + 1
    return out


def saw(freq, n, sr):
    p, dt = phase(freq, n, sr)
    return 2 * p - 1 - _blep(p, dt)


def pulse(freq, n, sr, duty=0.5):
    p, dt = phase(freq, n, sr)
    y = np.where(p < duty, 1.0, -1.0)
    return y + _blep(p, dt) - _blep((p - duty) % 1.0, dt)


def tri(freq, n, sr):
    p, _ = phase(freq, n, sr)
    return 1 - 4 * np.abs(p - 0.5)


def sine(freq, n, sr, ph=0.0):
    p, _ = phase(freq, n, sr)
    return np.sin(2 * np.pi * (p + ph))


def noise(n):
    return RNG.uniform(-1, 1, n)


def additive(freq, n, sr, amp):
    """sum of harmonics k*freq with amplitude amp(k, t) (t in seconds)"""
    f = np.broadcast_to(np.asarray(freq, dtype=np.float64), (n,))
    t = np.arange(n) / sr
    base = 2 * np.pi * np.cumsum(f / sr)
    y = np.zeros(n)
    k = 1
    while k * f.min() < sr * 0.45 and k < 60:
        a = amp(k, t)
        if np.isscalar(a) and a == 0:
            k += 1
            continue
        y += a * np.sin(k * base)
        k += 1
    return y


# ---------------------------------------------------------------- envelopes and filters
def env_adsr(n, sr, a=0.005, d=0.1, s=0.7, r=0.1, hold=None):
    """hold: seconds before release starts (default: n minus release)"""
    t = np.arange(n) / sr
    hold = (n / sr - r) if hold is None else hold
    e = np.where(t < a, t / max(a, 1e-6), s + (1 - s) * np.exp(-(t - a) / max(d, 1e-6)))
    rel = np.clip(1 - (t - hold) / max(r, 1e-6), 0, 1)
    return e * np.where(t > hold, rel, 1.0)


def env_exp(n, sr, decay, a=0.002):
    t = np.arange(n) / sr
    return np.minimum(t / a, 1.0) * np.exp(-t / decay)


def lowpass(x, cutoff, sr):
    a = np.exp(-2 * np.pi * cutoff / sr)
    return lfilter([1 - a], [1, -a], x)


def highpass(x, cutoff, sr):
    return x - lowpass(x, cutoff, sr)


def bandpass(x, lo, hi, sr, order=2):
    from scipy.signal import butter
    lo, hi = max(lo, 20.0), min(hi, sr * 0.45)
    if hi <= lo * 1.05:
        hi = lo * 1.05
    b, a = butter(order, [lo / (sr / 2), hi / (sr / 2)], btype="band")
    return lfilter(b, a, x)


def lowpass_sweep(x, cutoff, sr):
    """one-pole lowpass with a time-varying cutoff array (python loop: keep x short)"""
    c = np.broadcast_to(np.asarray(cutoff, dtype=np.float64), x.shape)
    a = np.exp(-2 * np.pi * c / sr)
    y = np.empty_like(x)
    acc = 0.0
    for i in range(len(x)):
        acc = (1 - a[i]) * x[i] + a[i] * acc
        y[i] = acc
    return y


def comb(x, delay, g):
    """y[n] = x[n] + g*y[n-delay], blockwise"""
    y = x.copy()
    for s in range(delay, len(y), delay):
        e = min(s + delay, len(y))
        y[s:e] += g * y[s - delay:e - delay]
    return y


def allpass(x, delay, g):
    y = np.zeros_like(x)
    xd = np.concatenate([np.zeros(delay), x[:-delay]])
    y[:delay] = -g * x[:delay] + xd[:delay]
    for s in range(delay, len(y), delay):
        e = min(s + delay, len(y))
        y[s:e] = -g * x[s:e] + xd[s:e] + g * y[s - delay:e - delay]
    return y


def reverb(x, sr, size=1.0, wet=0.25, damp=4000):
    combs = [int(sr * d * size) for d in (0.0297, 0.0371, 0.0411, 0.0437)]
    w = sum(comb(x, d, 0.80) for d in combs) * 0.25
    w = lowpass(w, damp, sr)
    for d in (int(sr * 0.005), int(sr * 0.0017)):
        w = allpass(w, d, 0.7)
    return x + wet * w


def echo(x, sr, seconds, fb=0.35, wet=0.3, damp=3500):
    d = int(sr * seconds)
    w = comb(np.concatenate([np.zeros(d), x[:-d]]), d, fb)
    return x + wet * lowpass(w, damp, sr)


def karplus(freq, n, sr, decay=0.996, bright=0.5):
    """plucked string: blockwise Karplus-Strong"""
    p = max(2, int(round(sr / freq)))
    buf = noise(p)
    buf = lowpass(buf, 600 + bright * 7000, sr)
    out = np.empty(n + p)
    out[:p] = buf
    prev = buf
    for s in range(p, n + p, p):
        e = min(s + p, n + p)
        shifted = np.concatenate([[out[s - 1]], prev[:-1]])
        blk = decay * 0.5 * (prev + shifted)
        out[s:e] = blk[:e - s]
        prev = blk
    return out[:n]


def soft_clip(x, at=0.9):
    y = x.copy()
    over = np.abs(y) > at
    y[over] = np.sign(y[over]) * (at + (1 - at) * np.tanh((np.abs(y[over]) - at) / (1 - at)))
    return y


# ---------------------------------------------------------------- instruments
# each: f(freq, dur, vel, sr) -> samples, dur = held seconds (the tail is added)
def _n(dur, tail, sr):
    return int((dur + tail) * sr)


def vib(f, n, sr, depth=0.006, rate=5.5, delay=0.15):
    t = np.arange(n) / sr
    amt = np.clip((t - delay) / 0.25, 0, 1) * depth
    return f * (1 + amt * np.sin(2 * np.pi * rate * t))


def inst_pulse_lead(duty=0.25, vdepth=0.005, tail=0.08):
    def f(freq, dur, vel, sr):
        n = _n(dur, tail, sr)
        y = pulse(vib(freq, n, sr, vdepth), n, sr, duty)
        return 0.45 * vel * y * env_adsr(n, sr, 0.004, 0.12, 0.65, tail, dur)
    return f


def inst_flute(freq, dur, vel, sr):
    n = _n(dur, 0.12, sr)
    fr = vib(freq, n, sr, 0.007, 5.0, 0.2)
    y = sine(fr, n, sr) + 0.18 * sine(fr * 2, n, sr) + 0.05 * sine(fr * 3, n, sr)
    breath = bandpass(noise(n), freq * 0.8, freq * 3, sr) * 0.35
    e = env_adsr(n, sr, 0.06, 0.2, 0.85, 0.12, dur)
    return 0.55 * vel * (y + breath * np.exp(-np.arange(n) / sr / 0.15) + 0.08 * breath) * e


def inst_shakuhachi(freq, dur, vel, sr):
    n = _n(dur, 0.2, sr)
    t = np.arange(n) / sr
    fr = vib(freq * (1 - 0.02 * np.exp(-t / 0.08)), n, sr, 0.01, 4.5, 0.3)   # scoops up
    y = sine(fr, n, sr) + 0.1 * sine(fr * 2, n, sr)
    breath = bandpass(noise(n), freq, freq * 4, sr) * (0.25 + 0.5 * np.exp(-t / 0.2))
    return 0.55 * vel * (y + breath) * env_adsr(n, sr, 0.09, 0.3, 0.8, 0.2, dur)


def inst_ep(freq, dur, vel, sr):
    n = _n(dur, 0.5, sr)
    t = np.arange(n) / sr
    mod = sine(freq, n, sr) * (1.6 * vel) * np.exp(-t / 0.35)
    p, _ = phase(freq, n, sr)
    y = np.sin(2 * np.pi * p + mod)
    tine = sine(freq * 14, n, sr) * 0.12 * np.exp(-t / 0.03)
    return 0.45 * vel * (y + tine) * env_adsr(n, sr, 0.002, 0.9, 0.35, 0.5, dur)


def inst_vibes(freq, dur, vel, sr):
    n = _n(dur, 0.9, sr)
    t = np.arange(n) / sr
    trem = 1 + 0.25 * np.sin(2 * np.pi * 5.5 * t)
    y = sine(freq, n, sr) + 0.25 * sine(freq * 4, n, sr) * np.exp(-t / 0.25) + 0.08 * sine(freq * 10, n, sr) * np.exp(-t / 0.05)
    return 0.42 * vel * y * trem * env_exp(n, sr, 0.9) * env_adsr(n, sr, 0.001, 1, 1, 0.3, dur + 0.6)


def inst_marimba(freq, dur, vel, sr):
    n = _n(min(dur, 0.25), 0.45, sr)
    t = np.arange(n) / sr
    y = sine(freq, n, sr) * np.exp(-t / 0.35) + 0.35 * sine(freq * 4, n, sr) * np.exp(-t / 0.06) \
        + 0.12 * sine(freq * 10, n, sr) * np.exp(-t / 0.015)
    return 0.5 * vel * y * np.minimum(t / 0.002, 1)


def inst_bell(freq, dur, vel, sr, decay=1.2):
    n = _n(dur, decay, sr)
    t = np.arange(n) / sr
    y = sine(freq, n, sr) * np.exp(-t / decay) + 0.4 * sine(freq * 2.76, n, sr) * np.exp(-t / (decay * 0.35)) \
        + 0.2 * sine(freq * 5.4, n, sr) * np.exp(-t / (decay * 0.12))
    return 0.4 * vel * y * np.minimum(t / 0.001, 1)


def inst_musicbox(freq, dur, vel, sr):
    n = _n(dur, 1.4, sr)
    t = np.arange(n) / sr
    y = sine(freq, n, sr) * np.exp(-t / 1.0) + 0.3 * sine(freq * 3, n, sr) * np.exp(-t / 0.2) \
        + 0.15 * sine(freq * 6.1, n, sr) * np.exp(-t / 0.05)
    return 0.38 * vel * y * np.minimum(t / 0.0015, 1)


def inst_glock(freq, dur, vel, sr):
    return inst_bell(freq, dur, vel, sr, decay=0.7)


def inst_pluck(bright=0.5, decay=0.996, tail=0.6, body=True):
    def f(freq, dur, vel, sr):
        n = _n(dur, tail, sr)
        y = karplus(freq, n, sr, decay, bright * (0.6 + 0.4 * vel))
        if body:
            y = y + 0.3 * lowpass(y, 900, sr)
        hold = int(dur * sr)
        e = np.ones(n)
        e[hold:] = np.exp(-np.arange(n - hold) / sr / 0.08)   # damped when released
        return 0.6 * vel * y * e
    return f


def inst_koto(freq, dur, vel, sr):
    n = _n(dur, 1.2, sr)
    t = np.arange(n) / sr
    y = karplus(freq * (1 + 0.004 * np.exp(-t[0])), n, sr, 0.9975, 0.75)
    return 0.6 * vel * (y + 0.15 * sine(freq * 2, n, sr) * np.exp(-t / 0.4))


def inst_banjo(freq, dur, vel, sr):
    n = _n(dur, 0.35, sr)
    y = karplus(freq, n, sr, 0.990, 0.95)
    return 0.6 * vel * (y + 0.3 * highpass(y, 1500, sr))


def inst_steel(freq, dur, vel, sr):
    n = _n(dur, 0.7, sr)
    t = np.arange(n) / sr
    y = sine(freq, n, sr) * np.exp(-t / 0.6) + 0.6 * sine(freq * 2.0, n, sr) * np.exp(-t / 0.35) \
        + 0.35 * sine(freq * 3.01, n, sr) * np.exp(-t / 0.15) + 0.2 * sine(freq * 4.2, n, sr) * np.exp(-t / 0.06)
    return 0.42 * vel * y * np.minimum(t / 0.003, 1)


def inst_harmonica(freq, dur, vel, sr):
    n = _n(dur, 0.1, sr)
    t = np.arange(n) / sr
    fr = vib(freq * (1 - 0.03 * np.exp(-t / 0.05)), n, sr, 0.012, 6.0, 0.15)    # bends up into the note
    y = pulse(fr, n, sr, 0.32) + 0.5 * pulse(fr * 1.003, n, sr, 0.45)
    y = lowpass(y, 2200, sr)
    return 0.42 * vel * y * env_adsr(n, sr, 0.02, 0.2, 0.8, 0.1, dur)


def inst_accordion(freq, dur, vel, sr):
    n = _n(dur, 0.1, sr)
    y = saw(freq, n, sr) + saw(freq * 1.004, n, sr) + 0.5 * saw(freq * 2.002, n, sr)
    y = lowpass(y, 1600, sr)
    return 0.16 * vel * y * env_adsr(n, sr, 0.04, 0.2, 0.85, 0.1, dur)


def inst_strings(freq, dur, vel, sr, bright=1.0):
    n = _n(dur, 0.5, sr)
    y = sum(saw(freq * d, n, sr) for d in (0.997, 1.0, 1.0035))
    y = lowpass(lowpass(y, 1400 * bright + freq, sr), 2500 * bright + freq, sr)
    return 0.12 * vel * y * env_adsr(n, sr, 0.25, 0.4, 0.85, 0.5, dur)


def inst_pad(freq, dur, vel, sr):
    n = _n(dur, 0.9, sr)
    t = np.arange(n) / sr
    y = sum(tri(freq * d, n, sr) for d in (0.996, 1.0, 1.004)) + 0.3 * sine(freq * 2, n, sr)
    y *= 1 + 0.15 * np.sin(2 * np.pi * 0.7 * t)
    return 0.12 * vel * y * env_adsr(n, sr, 0.6, 0.5, 0.9, 0.9, dur)


def inst_choir(freq, dur, vel, sr):
    n = _n(dur, 0.8, sr)
    fr = vib(freq, n, sr, 0.004, 4.8, 0.3)

    def amp(k, t):
        h = k * freq
        return (np.exp(-((h - 700) / 260) ** 2) + 0.7 * np.exp(-((h - 1150) / 300) ** 2)
                + 0.25 * np.exp(-((h - 2600) / 500) ** 2) + 0.15 / k)
    y = additive(fr, n, sr, amp) + 0.7 * additive(fr * 1.006, n, sr, amp)
    return 0.12 * vel * y * env_adsr(n, sr, 0.35, 0.5, 0.9, 0.8, dur)


def inst_brass(freq, dur, vel, sr):
    n = _n(dur, 0.15, sr)
    t = np.arange(n) / sr
    fr = vib(freq * (1 - 0.01 * np.exp(-t / 0.04)), n, sr, 0.004, 5.0, 0.25)
    bright = 3 + 9 * vel * (1 - np.exp(-t / 0.06)) * (0.75 + 0.25 * np.exp(-t / 0.5))

    def amp(k, t_):
        return np.exp(-k / bright) / k ** 0.3
    y = additive(fr, n, sr, amp)
    return 0.2 * vel * y * env_adsr(n, sr, 0.03, 0.3, 0.8, 0.15, dur)


def inst_horn(freq, dur, vel, sr):
    n = _n(dur, 0.2, sr)
    t = np.arange(n) / sr
    fr = vib(freq, n, sr, 0.004, 5.0, 0.3)
    bright = 2.5 + 4 * vel * (1 - np.exp(-t / 0.08))

    def amp(k, t_):
        return np.exp(-k / bright) / k ** 0.5
    return 0.22 * vel * additive(fr, n, sr, amp) * env_adsr(n, sr, 0.05, 0.3, 0.85, 0.2, dur)


def inst_pizz(freq, dur, vel, sr):
    n = _n(0.05, 0.4, sr)
    y = karplus(freq, n, sr, 0.993, 0.35)
    return 0.7 * vel * lowpass(y, 2500, sr)


def inst_harp(freq, dur, vel, sr):
    n = _n(dur, 1.0, sr)
    y = karplus(freq, n, sr, 0.998, 0.45)
    return 0.5 * vel * lowpass(y, 4000, sr)


# ---- basses
def inst_tri_bass(freq, dur, vel, sr):
    n = _n(dur, 0.04, sr)
    return 0.6 * vel * tri(freq, n, sr) * env_adsr(n, sr, 0.003, 0.1, 0.8, 0.04, dur)


def inst_sine_bass(freq, dur, vel, sr):
    n = _n(dur, 0.12, sr)
    t = np.arange(n) / sr
    y = sine(freq, n, sr) + 0.3 * sine(freq * 2, n, sr) * np.exp(-t / 0.2) + 0.1 * sine(freq * 3, n, sr) * np.exp(-t / 0.05)
    return 0.7 * vel * y * env_adsr(n, sr, 0.006, 0.4, 0.6, 0.12, dur)


def inst_upright(freq, dur, vel, sr):
    n = _n(dur, 0.25, sr)
    t = np.arange(n) / sr
    y = karplus(freq, n, sr, 0.997, 0.2)
    y = lowpass(y, 700, sr) * 2.2 + 0.4 * sine(freq, n, sr) * np.exp(-t / 0.5)
    hold = int(dur * sr)
    e = np.ones(n)
    e[hold:] = np.exp(-np.arange(n - hold) / sr / 0.06)
    return 0.7 * vel * y * e


def inst_synth_bass(freq, dur, vel, sr):
    n = _n(dur, 0.05, sr)
    t = np.arange(n) / sr
    y = saw(freq, n, sr) + 0.6 * pulse(freq * 0.5, n, sr, 0.5)
    cut = 250 + 1800 * vel * np.exp(-t / 0.09)
    y = lowpass_sweep(y, cut, sr)
    return 0.55 * vel * y * env_adsr(n, sr, 0.003, 0.15, 0.7, 0.05, dur)


def inst_tuba(freq, dur, vel, sr):
    n = _n(dur, 0.1, sr)
    bright = 2.2 + 1.5 * vel

    def amp(k, t):
        return np.exp(-k / bright)
    return 0.5 * vel * additive(freq, n, sr, amp) * env_adsr(n, sr, 0.02, 0.2, 0.7, 0.1, dur)


# ---- drums: f(vel, sr) -> samples
def dr_kick(vel, sr, tone=55.0, decay=0.28):
    n = int(sr * (decay + 0.05))
    t = np.arange(n) / sr
    f = tone + 120 * np.exp(-t / 0.03)
    y = sine(f, n, sr) * np.exp(-t / decay * 1.4) + 0.3 * noise(n) * np.exp(-t / 0.004)
    return 0.9 * vel * y


def dr_snare(vel, sr, tone=190.0, snappy=0.6, decay=0.16):
    n = int(sr * (decay + 0.1))
    t = np.arange(n) / sr
    body = sine(tone * (1 + 0.5 * np.exp(-t / 0.01)), n, sr) * np.exp(-t / 0.06)
    nz = bandpass(noise(n), 1200, 7000, sr) * np.exp(-t / decay)
    return 0.6 * vel * (0.7 * body + snappy * 1.6 * nz)


def dr_brush(vel, sr):
    n = int(sr * 0.22)
    t = np.arange(n) / sr
    nz = bandpass(noise(n), 2500, 8000, sr) * np.minimum(t / 0.02, 1) * np.exp(-t / 0.08)
    return 0.5 * vel * nz


def dr_hat(vel, sr, open_=False):
    n = int(sr * (0.35 if open_ else 0.06))
    t = np.arange(n) / sr
    y = highpass(noise(n), 7000, sr) * np.exp(-t / (0.12 if open_ else 0.018))
    return 0.45 * vel * y


def dr_shaker(vel, sr):
    n = int(sr * 0.08)
    t = np.arange(n) / sr
    y = bandpass(noise(n), 4000, 10000, sr) * np.minimum(t / 0.01, 1) * np.exp(-t / 0.025)
    return 0.4 * vel * y


def dr_rim(vel, sr):
    n = int(sr * 0.06)
    t = np.arange(n) / sr
    y = sine(1700, n, sr) * np.exp(-t / 0.008) + 0.5 * bandpass(noise(n), 2000, 6000, sr) * np.exp(-t / 0.005)
    return 0.5 * vel * y


def dr_tom(vel, sr, tone=110.0):
    n = int(sr * 0.4)
    t = np.arange(n) / sr
    y = sine(tone * (1 + 0.4 * np.exp(-t / 0.05)), n, sr) * np.exp(-t / 0.18) + 0.2 * noise(n) * np.exp(-t / 0.01)
    return 0.7 * vel * y


def dr_conga(vel, sr, tone=330.0):
    n = int(sr * 0.25)
    t = np.arange(n) / sr
    y = sine(tone * (1 + 0.15 * np.exp(-t / 0.02)), n, sr) * np.exp(-t / 0.09) + 0.15 * noise(n) * np.exp(-t / 0.004)
    return 0.6 * vel * y


def dr_block(vel, sr, tone=1100.0):
    n = int(sr * 0.08)
    t = np.arange(n) / sr
    return 0.5 * vel * (sine(tone, n, sr) + 0.3 * sine(tone * 2.7, n, sr)) * np.exp(-t / 0.02)


def dr_crash(vel, sr):
    n = int(sr * 1.6)
    t = np.arange(n) / sr
    y = highpass(noise(n), 4000, sr) * np.exp(-t / 0.55) + 0.3 * bandpass(noise(n), 2000, 5000, sr) * np.exp(-t / 0.2)
    return 0.4 * vel * y


def dr_timpani(vel, sr, tone=73.4):
    n = int(sr * 1.2)
    t = np.arange(n) / sr
    y = sine(tone * (1 + 0.03 * np.exp(-t / 0.05)), n, sr) * np.exp(-t / 0.6) \
        + 0.4 * sine(tone * 1.5, n, sr) * np.exp(-t / 0.3) + 0.3 * lowpass(noise(n), 800, sr) * np.exp(-t / 0.03)
    return 0.9 * vel * y


def dr_tamb(vel, sr):
    n = int(sr * 0.15)
    t = np.arange(n) / sr
    y = highpass(noise(n), 6000, sr) * np.exp(-t / 0.05) + 0.2 * sine(5200, n, sr) * np.exp(-t / 0.03)
    return 0.35 * vel * y


def dr_clap(vel, sr):
    n = int(sr * 0.2)
    t = np.arange(n) / sr
    e = sum(np.exp(-np.clip(t - o, 0, None) / 0.008) * (t >= o) for o in (0, 0.011, 0.022)) + np.exp(-t / 0.07) * 0.5
    return 0.5 * vel * bandpass(noise(n), 900, 5000, sr) * e


def dr_triangle(vel, sr):
    n = int(sr * 0.8)
    t = np.arange(n) / sr
    return 0.25 * vel * (sine(2600, n, sr) + 0.5 * sine(6900, n, sr)) * np.exp(-t / 0.35)


def dr_cricket(vel, sr):
    n = int(sr * 0.18)
    t = np.arange(n) / sr
    am = (np.sin(2 * np.pi * 55 * t) > 0.2).astype(float)
    return 0.12 * vel * sine(4300, n, sr) * am * np.exp(-t / 0.08)


def dr_frog(vel, sr):
    n = int(sr * 0.22)
    t = np.arange(n) / sr
    am = 0.5 + 0.5 * np.sin(2 * np.pi * 28 * t)
    y = lowpass(pulse(150 * (1 - 0.15 * t / 0.22), n, sr, 0.3), 900, sr) * am
    return 0.35 * vel * y * env_adsr(n, sr, 0.01, 0.1, 0.8, 0.05)


DRUMS = {
    "k": dr_kick, "K": lambda v, sr: dr_kick(v, sr, 45, 0.45), "s": dr_snare, "S": lambda v, sr: dr_snare(v, sr, 170, 0.9, 0.25),
    "b": dr_brush, "h": dr_hat, "o": lambda v, sr: dr_hat(v, sr, True), "z": dr_shaker, "r": dr_rim,
    "t": dr_tom, "T": lambda v, sr: dr_tom(v, sr, 75), "c": dr_conga, "C": lambda v, sr: dr_conga(v, sr, 220),
    "g": lambda v, sr: dr_conga(v, sr, 480), "w": dr_block, "W": lambda v, sr: dr_block(v, sr, 750), "x": dr_crash,
    "p": dr_timpani, "P": lambda v, sr: dr_timpani(v, sr, 55.0), "m": dr_tamb, "l": dr_clap, "i": dr_triangle,
    "q": dr_cricket, "f": dr_frog,
}


# ---------------------------------------------------------------- song notation
def parse_notes(text, steps_per_bar, transpose=0):
    """'E5:4 G5:2 r:2 | ...' -> [(start_step, len, midi)]; checks every bar's length"""
    out = []
    pos = 0
    for bar_no, bar in enumerate(text.split("|")):
        toks = bar.split()
        if not toks:
            continue
        start = pos
        for tok in toks:
            name, _, ln = tok.partition(":")
            ln = float(ln) if ln else 1
            if name not in ("r", "-"):
                for nm in name.split("+"):          # chords: C5+E5+G5:4
                    out.append((pos, ln, midi(nm) + transpose))
            pos += ln
        if abs(pos - start - steps_per_bar) > 1e-6:
            raise ValueError(f"bar {bar_no + 1} is {pos - start} steps, not {steps_per_bar}: {bar.strip()}")
    return out


class Song:
    def __init__(self, name, bpm, chords, steps_per_bar=16, swing=0.0, sr=22050, beat_steps=4):
        self.name, self.bpm, self.sr = name, bpm, sr
        self.spb = steps_per_bar
        self.step = 60.0 / bpm / beat_steps          # seconds per step (a 16th at beat_steps=4)
        self.swing = swing
        self.bars = []                               # per bar: list of (start_step, chord)
        for b in chords:
            parts = [c.strip() for c in b.split(",")]
            self.bars.append([(i * steps_per_bar / len(parts), chord(c)) for i, c in enumerate(parts)])
        self.length = len(self.bars) * steps_per_bar
        self.parts = []                              # (instrument, [(start, len, midi, vel)], gain)
        self.hits = []                               # (drum fn, step, vel, gain)

    # chord at step
    def chord_at(self, step):
        bar = self.bars[int(step // self.spb) % len(self.bars)]
        within = step % self.spb
        cur = bar[0][1]
        for s, c in bar:
            if within >= s:
                cur = c
        return cur

    def time(self, step):
        """seconds for a step, with swing on the off-8ths"""
        d = self.swing * 2 if (self.swing and int(np.floor(step + 1e-9)) % 4 == 2) else 0
        return (step + d) * self.step

    def melody(self, inst, text, gain=1.0, vel=0.9, transpose=0, accent=True):
        notes = parse_notes(text, self.spb, transpose)
        self.parts.append((inst, [(s, ln, m, vel * (1.0 if not accent or s % 4 == 0 else 0.85)) for s, ln, m in notes], gain))

    def notes(self, inst, notes, gain=1.0):
        self.parts.append((inst, notes, gain))

    def drums(self, patterns, gain=1.0):
        """patterns: list of strings, one char per step for one bar (repeated); '.' rest;
        upper case = accent. A list item may be [bar strings...] to vary per bar."""
        for pat in patterns:
            bars = pat if isinstance(pat, list) else [pat]
            for b in range(len(self.bars)):
                p = bars[b % len(bars)].replace(" ", "")
                if len(p) != self.spb:
                    raise ValueError(f"{self.name}: drum pattern {p!r} is not {self.spb} steps")
                for i, ch in enumerate(p):
                    if ch == ".":
                        continue
                    fn = DRUMS[ch]
                    v = 0.85
                    self.hits.append((fn, b * self.spb + i, v, gain))

    def render(self, tail=3.0):
        sr = self.sr
        loop_n = int(round(self.length * self.step * sr))
        buf = np.zeros(loop_n + int(tail * sr) + sr * 3)
        cache = {}
        for inst, notes, gain in self.parts:
            for s, ln, m, v in notes:
                t0 = self.time(s)
                dur = max(self.time(s + ln) - t0 - 0.01, 0.03)
                key = (inst, m, round(dur, 3), round(v, 2))
                if key not in cache:
                    cache[key] = inst(hz(m), dur, v, sr)
                y = cache[key]
                i0 = int(t0 * sr)
                e = min(i0 + len(y), len(buf))
                buf[i0:e] += gain * y[:e - i0]
        for fn, s, v, gain in self.hits:
            key = (fn, round(v, 2))
            if key not in cache:
                cache[key] = fn(v, sr)
            y = cache[key]
            i0 = int(self.time(s) * sr)
            e = min(i0 + len(y), len(buf))
            buf[i0:e] += gain * y[:e - i0]
        self.loop_n = loop_n
        return buf

    # ---- accompaniment helpers
    def chord_notes(self, step, low, high):
        root, iv, _ = self.chord_at(step)
        out = []
        for octave in range(-1, 10):
            for i in iv:
                m = 12 * octave + root + i
                if low <= m <= high:
                    out.append(m)
        return sorted(set(out))

    def arp(self, inst, pattern, low, high, every=2, length=None, vel=0.7, gain=1.0, start=0):
        """pattern: indexes into the chord notes in [low, high], one per `every` steps"""
        notes = []
        k = 0
        for s in range(start, self.length, every):
            cn = self.chord_notes(s, low, high)
            idx = pattern[k % len(pattern)]
            k += 1
            if idx is None:
                continue
            notes.append((s, length or every, cn[idx % len(cn)], vel * (1.0 if s % 4 == 0 else 0.8)))
        self.parts.append((inst, notes, gain))

    def bass(self, inst, pattern, octave_root=40, vel=0.85, gain=1.0):
        """pattern per bar: list of (step, len, degree) with degree 'R' root, '5', '8' octave,
        '3', 'b7', '6', 'B' (slash bass), 'A' approach to next root"""
        notes = []
        for b in range(len(self.bars)):
            for st, ln, deg in pattern:
                s = b * self.spb + st
                root, iv, slash = self.chord_at(s)
                r = near(slash if deg in ("R", "B") else root, octave_root)
                off = {"R": 0, "B": 0, "5": 7, "8": 12, "3": iv[1], "b7": 10, "6": 9, "-5": -5, "4": 5, "2": 2}.get(deg, 0)
                if deg == "A":
                    nr, _, nb = self.chord_at((b + 1) * self.spb)
                    m = near(nb, octave_root) - 1
                else:
                    m = r + off
                notes.append((s, ln, m, vel))
        self.parts.append((inst, notes, gain))

    def pad(self, inst, low, high, vel=0.6, gain=1.0, per_bar=1):
        notes = []
        for b in range(len(self.bars)):
            for k in range(per_bar):
                s = b * self.spb + k * self.spb / per_bar
                for m in self.chord_notes(s, low, high):
                    notes.append((s, self.spb / per_bar, m, vel))
        self.parts.append((inst, notes, gain))

    def comp(self, inst, pattern, low, high, vel=0.6, gain=1.0, strum=0.0):
        """chord stabs at the steps marked in pattern ('x' full, 'o' soft)"""
        notes = []
        for b in range(len(self.bars)):
            for i, ch in enumerate(pattern.replace(" ", "")):
                if ch == ".":
                    continue
                s = b * self.spb + i
                for k, m in enumerate(self.chord_notes(s, low, high)):
                    notes.append((s + k * strum, 1.5, m, vel * (1 if ch == "x" else 0.6)))
        self.parts.append((inst, notes, gain))


def master(buf, loop_n, sr, rms_db=-17.0, verb=None, echo_=None):
    y = buf
    if echo_:
        y = echo(y, sr, *echo_)
    if verb:
        y = reverb(y, sr, *verb)
    y = highpass(y, 25, sr)
    out = y[:loop_n].copy()
    tail = y[loop_n:]
    k = 0
    while k < len(tail):                          # fold the tail onto the start: a seamless loop
        e = min(len(tail) - k, loop_n)
        out[:e] += tail[k:k + e]
        k += e
    rms = np.sqrt(np.mean(out ** 2)) + 1e-9
    out *= 10 ** (rms_db / 20) / rms
    return soft_clip(out, 0.85) * 0.97


def write_wav(path, x, sr):
    import wave
    pcm = np.clip(np.round(x * 32767), -32768, 32767).astype("<i2")
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(sr)
        w.writeframes(pcm.tobytes())
