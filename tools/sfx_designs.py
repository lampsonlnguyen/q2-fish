"""Q2 Fishing's sound effects, one function each (names as in src/sfx.h).

44.1 kHz mono. The jingles use the same instruments as the soundtrack, so
they sit with it.
"""
import numpy as np
from soundlib import (RNG, additive, bandpass, dr_conga, dr_crash, dr_kick, dr_snare, dr_timpani, dr_tom, env_adsr,
                      env_exp, highpass, hz, inst_bell, inst_brass, inst_horn, inst_choir, inst_ep, inst_glock, inst_harp,
                      inst_marimba, inst_pulse_lead, inst_steel, inst_strings, karplus, lowpass, midi, noise, pulse,
                      reverb, saw, sine, soft_clip, tri)

SR = 44100


def secs(s):
    return int(s * SR)


def T(n):
    return np.arange(n) / SR


def place(buf, y, at, gain=1.0):
    i = int(at * SR)
    e = min(len(buf), i + len(y))
    buf[i:e] += gain * y[:e - i]
    return buf


def canvas(s):
    return np.zeros(secs(s))


def seq(inst, notes, total, gain=1.0, buf=None):
    """notes: (time s, note name or midi, dur s, vel)"""
    buf = canvas(total) if buf is None else buf
    for at, nm, dur, vel in notes:
        m = midi(nm) if isinstance(nm, str) else nm
        place(buf, inst(hz(m), dur, vel, SR), at, gain)
    return buf


def sweep(f0, f1, n, curve=1.0):
    x = np.linspace(0, 1, n) ** curve
    return f0 * (f1 / f0) ** x


def blip(f0, f1, dur, wave="sine", decay=None, duty=0.5):
    n = secs(dur)
    f = sweep(f0, f1, n)
    y = {"sine": lambda: sine(f, n, SR), "tri": lambda: tri(f, n, SR), "pulse": lambda: pulse(f, n, SR, duty),
         "saw": lambda: saw(f, n, SR)}[wave]()
    e = env_exp(n, SR, decay or dur / 3, 0.002)
    return y * e


def whoosh(dur, lo, hi, peak=0.5, q=1.6):
    n = secs(dur)
    t = T(n) / dur
    c = sweep(lo, hi, n)
    nz = noise(n)
    # a sweeping band: lowpass above, highpass below, done in chunks
    out = np.zeros(n)
    step = 512
    for i in range(0, n, step):
        f = c[i]
        out[i:i + step] = bandpass(nz[max(0, i - 2048):i + step], f / q, f * q, SR)[-len(nz[i:i + step]):]
    env = np.where(t < peak, t / peak, (1 - t) / (1 - peak)) ** 1.5
    return out * env * 2.5


def water(dur, size=1.0, drops=6):
    """a splash: filtered noise burst plus droplets"""
    n = secs(dur)
    t = T(n)
    body = lowpass(noise(n), 1800 * size + 600, SR) * np.exp(-t / (0.08 * size + 0.03)) * 1.6
    body += bandpass(noise(n), 2000, 7000, SR) * np.exp(-t / (0.05 * size + 0.02)) * 0.7
    for _ in range(drops):
        at = RNG.uniform(0.02, dur * 0.8)
        f = RNG.uniform(700, 2200)
        place(body, blip(f, f * 1.8, 0.05, decay=0.015) * RNG.uniform(0.15, 0.35), at)
    return body


def plop_tone(f0=420, f1=140, dur=0.16):
    return blip(f0, f1, dur, decay=dur / 2.5)


def click(dur=0.012, f=3000, bright=8000):
    n = secs(dur)
    t = T(n)
    return (bandpass(noise(n), f, bright, SR) * 2 + 0.6 * sine(f, n, SR)) * np.exp(-t / (dur / 4))


def norm(y, peak=0.7, verb=None, tail=0.0):
    if tail:
        y = np.concatenate([y, np.zeros(secs(tail))])
    if verb:
        y = reverb(y, SR, *verb)
    y = highpass(y, 30, SR)
    m = np.max(np.abs(y)) + 1e-9
    y = soft_clip(y / m * peak, 0.9)
    # trim the silent end, fade the last 5 ms
    idx = np.nonzero(np.abs(y) > 0.0015)[0]
    end = min(len(y), (idx[-1] + secs(0.01)) if len(idx) else 1)
    y = y[:end]
    f = min(len(y), secs(0.005))
    y[len(y) - f:] *= np.linspace(1, 0, f)
    return y


LEAD = inst_pulse_lead(0.25, 0.0, 0.05)
SQ = inst_pulse_lead(0.5, 0.0, 0.04)
THIN = inst_pulse_lead(0.125, 0.0, 0.04)


def fanfare(notes, total, lead=LEAD, gain=0.8, bells=True, bass=None, verb=(0.9, 0.25)):
    b = seq(lead, notes, total, gain)
    if bells:
        seq(inst_glock, [(at, (midi(n) if isinstance(n, str) else n) + 12, d, v * 0.7) for at, n, d, v in notes], 0, 0.35, b)
    if bass:
        seq(inst_marimba, bass, 0, 0.6, b)
    return norm(b, 0.75, verb, tail=0.4)


def sparkle(dur, start=1800, n=10, buf=None, at=0.0, gain=0.3):
    buf = canvas(dur + at) if buf is None else buf
    for k in range(n):
        f = start * 2 ** (RNG.integers(0, 24) / 12)
        place(buf, sine(f, secs(0.25), SR) * np.exp(-T(secs(0.25)) / 0.06), at + k * dur / n, gain)
    return buf


# ---------------------------------------------------------------- the effects
def cast():
    b = canvas(0.6)
    place(b, whoosh(0.32, 500, 4000, 0.35), 0, 0.8)
    for k in range(10):                                              # the reel spins out
        place(b, click(0.008, 2600, 7000), 0.12 + k * 0.035 + k * k * 0.0012, 0.25 * (1 - k / 12))
    return norm(b, 0.7)


def plop():
    b = canvas(0.45)
    place(b, plop_tone(460, 150, 0.16), 0, 1.0)
    place(b, water(0.35, 0.4, 4), 0.01, 0.5)
    return norm(b, 0.7)


def nibble():
    b = canvas(0.12)
    place(b, blip(1000, 650, 0.05, decay=0.015), 0, 1)
    place(b, water(0.08, 0.1, 1), 0, 0.25)
    return norm(b, 0.45)


def bite():
    b = canvas(0.6)
    place(b, plop_tone(520, 110, 0.28), 0, 1)
    place(b, water(0.45, 0.8, 6), 0.02, 0.6)
    place(b, blip(880, 1320, 0.09, "pulse", duty=0.25), 0.0, 0.25)
    place(b, blip(1320, 1320, 0.12, "pulse", duty=0.25), 0.09, 0.25)
    return norm(b, 0.8)


def strike():
    b = canvas(0.7)
    place(b, whoosh(0.18, 800, 5000, 0.3), 0, 0.7)
    place(b, dr_kick(1.0, SR, 70, 0.15), 0.1, 0.7)
    place(b, karplus(hz(midi("E6")), secs(0.5), SR, 0.995, 0.9) * env_exp(secs(0.5), SR, 0.15), 0.1, 0.6)
    place(b, water(0.4, 0.7, 5), 0.1, 0.5)
    return norm(b, 0.85)


def reel():
    b = canvas(0.05)
    place(b, click(0.014, 2200, 6000), 0)
    place(b, sine(3400, secs(0.03), SR) * np.exp(-T(secs(0.03)) / 0.006), 0, 0.3)
    return norm(b, 0.4)


def perfect():
    b = seq(inst_glock, [(0, "C6", 0.08, 1), (0.06, "E6", 0.08, 1), (0.12, "G6", 0.08, 1), (0.18, "C7", 0.3, 1)], 1.0)
    seq(LEAD, [(0, "C5", 0.06, 0.8), (0.06, "E5", 0.06, 0.8), (0.12, "G5", 0.06, 0.8), (0.18, "C6", 0.2, 0.9)], 0, 0.6, b)
    sparkle(0.5, 2500, 8, b, 0.2, 0.15)
    return norm(b, 0.75, (0.7, 0.2))


def good():
    return norm(seq(SQ, [(0, "G5", 0.07, 0.8), (0.08, "C6", 0.16, 0.9)], 0.45), 0.6, (0.5, 0.15))


def miss():
    b = seq(inst_pulse_lead(0.5, 0.0, 0.05), [(0, "E4", 0.12, 0.8), (0.13, "C4", 0.25, 0.8)], 0.6)
    return norm(b, 0.55)


def line_snap():
    b = canvas(0.8)
    n = secs(0.03)
    place(b, noise(n) * np.exp(-T(n) / 0.004) * 2, 0)
    place(b, blip(2400, 400, 0.35, "saw", decay=0.08), 0.005, 0.5)
    place(b, whoosh(0.3, 3000, 800, 0.15), 0.02, 0.6)
    place(b, karplus(hz(midi("B6")), secs(0.3), SR, 0.98, 1.0), 0.0, 0.5)
    return norm(b, 0.85)


def splash():
    return norm(water(0.7, 1.0, 10), 0.75)


def catch():
    return fanfare([(0, "C5", 0.09, 0.9), (0.1, "E5", 0.09, 0.9), (0.2, "G5", 0.09, 0.9), (0.3, "C6", 0.45, 1.0)], 1.0,
                   bass=[(0, "C4", 0.2, 0.8), (0.3, "G3", 0.2, 0.8), (0.32, "C4", 0.3, 0.9)])


def new_species():
    notes = [(0, "G4", 0.1, 0.9), (0.11, "C5", 0.1, 0.9), (0.22, "E5", 0.1, 0.9), (0.33, "G5", 0.1, 0.9),
             (0.44, "E5", 0.1, 0.8), (0.55, "G5", 0.1, 0.9), (0.66, "C6", 0.6, 1.0)]
    b = seq(LEAD, notes, 2.0, 0.8)
    seq(inst_glock, [(at, midi(n) + 12, d, v * 0.7) for at, n, d, v in notes], 0, 0.35, b)
    seq(inst_strings, [(0.66, "C4", 0.7, 0.8), (0.66, "E4", 0.7, 0.8), (0.66, "G4", 0.7, 0.8)], 0, 1.2, b)
    sparkle(0.9, 2000, 14, b, 0.66, 0.2)
    return norm(b, 0.8, (1.0, 0.3), 0.3)


def legendary_catch():
    b = canvas(4.2)
    stabs = [(0.0, ["D4", "F4", "A4"], 0.25), (0.3, ["Bb3", "D4", "F4"], 0.25), (0.6, ["C4", "E4", "G4"], 0.25),
             (0.9, ["D4", "F#4", "A4", "D5"], 1.6)]
    for at, ch, d in stabs:
        seq(inst_brass, [(at, n, d, 1.0) for n in ch], 0, 0.9, b)
    seq(inst_choir, [(0.9, n, 1.8, 0.9) for n in ("D4", "A4", "D5", "F#5")], 0, 1.4, b)
    for k in range(10):                                                        # timpani roll into the chord
        place(b, dr_timpani(0.4 + 0.06 * k, SR, 73.4), 0.3 + k * 0.06, 0.5)
    place(b, dr_timpani(1.0, SR, 73.4), 0.9, 1.0)
    place(b, dr_crash(1.0, SR), 0.9, 0.7)
    seq(inst_glock, [(0.9 + k * 0.08, n, 0.2, 0.8) for k, n in enumerate(["D6", "F#6", "A6", "D7", "F#7", "A7"])], 0, 0.4, b)
    sparkle(1.6, 2400, 18, b, 1.0, 0.18)
    return norm(b, 0.9, (1.4, 0.3), 0.3)


def escape():
    b = canvas(1.2)
    notes = [(0, "G4", 0.18, 0.8), (0.2, "F#4", 0.18, 0.8), (0.4, "F4", 0.18, 0.8), (0.6, "E4", 0.5, 0.8)]
    for at, nm, d, v in notes:
        n = secs(d + 0.05)
        f = hz(midi(nm)) * (1 + 0.012 * np.sin(2 * np.pi * 6 * T(n))) * (1 - 0.03 * (T(n) / (d + 0.05)) * (nm == "E4"))
        y = lowpass(saw(f, n, SR) + 0.5 * pulse(f, n, SR, 0.3), 1400, SR) * env_adsr(n, SR, 0.02, 0.1, 0.8, 0.05, d)
        place(b, y, at, 0.5)
    place(b, water(0.35, 0.5, 3), 0, 0.4)
    return norm(b, 0.6, (0.6, 0.15))


def buy():
    b = seq(inst_bell, [(0, "B6", 0.06, 1.0), (0.07, "E7", 0.4, 1.0)], 0.7, 0.8)
    place(b, click(0.03, 2000, 9000), 0, 0.4)
    return norm(b, 0.65)


def menu_move():
    n = secs(0.02)
    return norm(sine(1500, n, SR) * np.exp(-T(n) / 0.004), 0.3)


def menu_select():
    return norm(seq(SQ, [(0, "E6", 0.03, 0.8), (0.04, "B6", 0.06, 0.8)], 0.2), 0.45)


def menu_back():
    return norm(seq(SQ, [(0, "B5", 0.03, 0.7), (0.04, "E5", 0.06, 0.7)], 0.2), 0.42)


def daily_done():
    return fanfare([(0, "E5", 0.08, 0.9), (0.09, "G5", 0.08, 0.9), (0.18, "E6", 0.08, 0.9), (0.27, "C6", 0.08, 0.9),
                    (0.36, "D6", 0.08, 0.9), (0.45, "G6", 0.5, 1.0)], 1.4,
                   bass=[(0.45, "C4", 0.4, 0.9), (0.45, "G4", 0.4, 0.8)])


def aim_tick():
    n = secs(0.012)
    return norm(sine(2400, n, SR) * np.exp(-T(n) / 0.002), 0.18)


def aim_set():
    b = canvas(0.25)
    place(b, click(0.02, 900, 3000), 0, 0.6)
    place(b, blip(700, 1050, 0.08, "tri", decay=0.04), 0.01, 0.6)
    return norm(b, 0.45)


def aim_lock():
    b = seq(inst_bell, [(0, "A6", 0.05, 0.9), (0.05, "E7", 0.25, 0.8)], 0.6, 1.0)
    return norm(b, 0.4)


def aim_undo():
    return norm(blip(900, 600, 0.08, "tri", decay=0.04), 0.35)


def line_out():
    n = secs(0.05)
    y = highpass(noise(n), 3000, SR) * np.exp(-T(n) / 0.015) + 0.3 * blip(1800, 1200, 0.05, decay=0.01)
    return norm(y, 0.2)


def line_in():
    b = canvas(0.03)
    place(b, click(0.012, 3200, 9000), 0)
    return norm(b, 0.22)


def depth_block():
    b = canvas(0.3)
    place(b, dr_kick(0.8, SR, 90, 0.08), 0, 0.8)
    place(b, lowpass(pulse(110, secs(0.18), SR, 0.5), 900, SR) * np.exp(-T(secs(0.18)) / 0.06), 0.02, 0.5)
    return norm(b, 0.5)


def hook_settle():
    b = canvas(0.3)
    place(b, plop_tone(300, 200, 0.08), 0, 0.6)
    for k in range(3):
        place(b, blip(500 + 200 * k, 900 + 300 * k, 0.05, decay=0.012), 0.05 + 0.05 * k, 0.25)
    return norm(b, 0.3)


def reel_in():
    b = canvas(0.7)
    k, at = 0, 0.0
    while at < 0.5:
        place(b, click(0.01, 2400, 7000), at, 0.35)
        at += 0.04 - 0.025 * min(k / 10, 1)
        k += 1
    place(b, whoosh(0.5, 600, 1800, 0.6), 0.1, 0.4)
    place(b, plop_tone(600, 300, 0.07), 0.55, 0.4)
    return norm(b, 0.55)


def too_early():
    b = canvas(0.6)
    place(b, whoosh(0.2, 1200, 4000, 0.3), 0, 0.7)
    place(b, blip(600, 300, 0.25, "pulse", decay=0.12, duty=0.25), 0.15, 0.5)
    return norm(b, 0.55)


def too_slow():
    b = canvas(0.8)
    place(b, plop_tone(200, 500, 0.12), 0, 0.6)
    place(b, seq(inst_pulse_lead(0.5, 0.0, 0.06), [(0, "D5", 0.12, 0.7), (0.14, "A4", 0.3, 0.7)], 0.6), 0.12, 0.6)
    return norm(b, 0.5)


def hook_bent():
    b = canvas(0.9)
    n = secs(0.7)
    f = sweep(1600, 700, n, 0.6)
    y = np.sin(2 * np.pi * np.cumsum(f) / SR + 2.5 * sine(f * 1.41, n, SR) * np.exp(-T(n) / 0.2))
    place(b, y * env_exp(n, SR, 0.22), 0, 0.6)
    place(b, click(0.02, 1500, 8000), 0, 0.6)
    return norm(b, 0.65)


def rod_broke():
    b = canvas(1.0)
    n = secs(0.06)
    place(b, lowpass(noise(n), 3000, SR) * np.exp(-T(n) / 0.01) * 2, 0)
    place(b, lowpass(noise(n), 2000, SR) * np.exp(-T(n) / 0.015) * 1.5, 0.05)
    place(b, dr_kick(1.0, SR, 120, 0.1), 0, 0.6)
    m = secs(0.5)
    creak = lowpass(saw(90 + 15 * np.sin(2 * np.pi * 3 * T(m)), m, SR), 1200, SR) * (np.sin(2 * np.pi * 23 * T(m)) > 0) * env_exp(m, SR, 0.2)
    place(b, creak, 0.1, 0.35)
    place(b, seq(inst_pulse_lead(0.5, 0, 0.05), [(0, "C4", 0.15, 0.7), (0.17, "F#3", 0.35, 0.7)], 0.7), 0.25, 0.4)
    return norm(b, 0.8)


def fish_jump():
    b = canvas(0.9)
    place(b, whoosh(0.3, 500, 3000, 0.7), 0, 0.6)
    place(b, water(0.6, 0.9, 8), 0.25, 0.8)
    place(b, seq(SQ, [(0, "E6", 0.05, 0.7), (0.06, "A6", 0.08, 0.7)], 0.3), 0.0, 0.25)
    return norm(b, 0.8)


def fish_run():
    b = canvas(1.0)
    n = secs(0.9)
    rate = sweep(30, 55, n)
    am = (np.sin(2 * np.pi * np.cumsum(rate) / SR) > 0.6).astype(float)
    scream = bandpass(noise(n), 2500, 6500, SR) * am * 1.5 + 0.2 * saw(sweep(900, 1300, n), n, SR) * am
    place(b, scream * env_adsr(n, SR, 0.02, 0.3, 0.8, 0.2), 0, 0.8)
    place(b, seq(THIN, [(0, "D6", 0.06, 0.8), (0.07, "D6", 0.06, 0.8)], 0.3), 0, 0.3)
    return norm(b, 0.7)


def reel_now():
    notes = [(k * 0.04, midi("C5") + s, 0.035, 0.8) for k, s in enumerate([0, 4, 7, 12, 4, 7, 12, 16, 7, 12, 16, 19])]
    return norm(seq(THIN, notes, 0.7, 0.8), 0.6)


def tug_of_war():
    b = canvas(0.7)
    place(b, dr_tom(1.0, SR, 90), 0, 0.8)
    place(b, dr_tom(1.0, SR, 90), 0.16, 0.8)
    m = secs(0.3)
    creak = lowpass(saw(140 * (1 + 0.1 * np.sin(2 * np.pi * 4 * T(m))), m, SR), 1600, SR) * (np.sin(2 * np.pi * 30 * T(m)) > 0.3)
    place(b, creak * env_exp(m, SR, 0.12), 0.3, 0.3)
    place(b, seq(SQ, [(0, "G5", 0.05, 0.8), (0.07, "G5", 0.05, 0.8)], 0.2), 0.0, 0.25)
    return norm(b, 0.7)


def tug():
    b = canvas(0.2)
    place(b, dr_tom(0.9, SR, 130), 0, 0.8)
    place(b, click(0.015, 1200, 4000), 0, 0.3)
    return norm(b, 0.45)


def line_strain():
    m = secs(0.35)
    t = T(m)
    creak = lowpass(saw(180 + 40 * t / 0.35, m, SR), 2000, SR) * (np.sin(2 * np.pi * 37 * t) > 0.1)
    return norm(creak * env_adsr(m, SR, 0.03, 0.1, 0.8, 0.1), 0.3)


def slack_bolt():
    b = canvas(0.6)
    place(b, whoosh(0.25, 2500, 700, 0.2), 0, 0.7)
    place(b, water(0.35, 0.5, 4), 0.1, 0.5)
    return norm(b, 0.55)


def fish_leap():
    b = canvas(0.8)
    place(b, whoosh(0.45, 400, 3500, 0.6), 0, 0.6)
    sparkle(0.4, 2200, 6, b, 0.25, 0.25)
    return norm(b, 0.6)


def new_record():
    b = fanfare([(0, "G5", 0.08, 0.9), (0.09, "G5", 0.08, 0.9), (0.18, "G5", 0.08, 0.9), (0.27, "E6", 0.3, 1.0),
                 (0.6, "D6", 0.08, 0.9), (0.69, "E6", 0.08, 0.9), (0.78, "G6", 0.5, 1.0)], 1.7,
                bass=[(0.27, "C4", 0.3, 0.8), (0.78, "C4", 0.4, 0.9), (0.78, "E4", 0.4, 0.8)])
    return b


def treble_bonus():
    b = seq(inst_bell, [(0, "E6", 0.06, 1), (0.08, "B6", 0.06, 1), (0.2, "E6", 0.06, 1), (0.28, "B6", 0.06, 1),
                        (0.36, "E7", 0.4, 1)], 1.0, 0.7)
    seq(LEAD, [(0.36, "E5", 0.06, 0.8), (0.42, "G#5", 0.06, 0.8), (0.48, "B5", 0.25, 0.9)], 0, 0.5, b)
    return norm(b, 0.7, (0.6, 0.2))


def ran_out():
    b = canvas(0.5)
    place(b, blip(700, 500, 0.06, decay=0.02), 0, 0.6)
    place(b, blip(500, 330, 0.12, decay=0.05), 0.09, 0.6)
    return norm(b, 0.45)


def cant_afford():
    b = seq(inst_pulse_lead(0.5, 0, 0.03), [(0, "C4", 0.09, 0.9), (0.11, "C4", 0.18, 0.9)], 0.45)
    return norm(lowpass(b, 1800, SR), 0.55)


def error():
    b = canvas(0.3)
    place(b, lowpass(pulse(140, secs(0.07), SR, 0.5), 1200, SR), 0, 0.7)
    place(b, lowpass(pulse(110, secs(0.12), SR, 0.5), 1000, SR) * env_exp(secs(0.12), SR, 0.06), 0.08, 0.7)
    return norm(b, 0.45)


def trash():
    """a dull clunk, then a deflating 'wah-wah' and two coins falling out"""
    b = canvas(1.5)
    place(b, dr_kick(0.9, SR, 95, 0.12), 0, 0.7)
    place(b, click(0.03, 600, 2500), 0, 0.5)
    for k, (f0, f1) in enumerate(((392, 370), (370, 330), (330, 262))):
        n = secs(0.2 if k < 2 else 0.5)
        f = sweep(f0, f1, n) * (1 + 0.015 * np.sin(2 * np.pi * 7 * T(n)))
        y = lowpass(saw(f, n, SR) + 0.6 * pulse(f, n, SR, 0.3), 1200, SR) * env_adsr(n, SR, 0.02, 0.1, 0.8, 0.08)
        place(b, y, 0.12 + k * 0.22, 0.45)
    seq(inst_bell, [(0.95, "E6", 0.05, 0.7), (1.08, "B5", 0.05, 0.6)], 0, 0.35, b)
    return norm(b, 0.6, (0.6, 0.15))


def repair():
    b = canvas(1.0)
    for k in range(3):                      # three hammer taps on metal
        n = secs(0.25)
        f = 1650 + 60 * k
        y = (sine(f, n, SR) + 0.6 * sine(f * 2.71, n, SR) + 0.4 * sine(f * 4.1, n, SR)) * np.exp(-T(n) / 0.07)
        place(b, y, k * 0.16, 0.4)
        place(b, click(0.02, 1000, 6000), k * 0.16, 0.6)
    seq(LEAD, [(0.5, "C6", 0.06, 0.8), (0.57, "G6", 0.2, 0.9)], 0, 0.5, b)
    return norm(b, 0.65, (0.5, 0.15))


def upgrade():
    notes = [(k * 0.05, midi("C5") + s, 0.05, 0.85) for k, s in enumerate([0, 4, 7, 12, 16, 19, 24])]
    b = seq(LEAD, notes, 1.2, 0.7)
    seq(inst_glock, [(0.35, "C7", 0.4, 0.9), (0.35, "G7", 0.4, 0.6)], 0, 0.5, b)
    sparkle(0.5, 2500, 8, b, 0.35, 0.18)
    return norm(b, 0.7, (0.7, 0.2))


def equip():
    b = canvas(0.35)
    place(b, click(0.015, 1800, 6000), 0, 0.7)
    place(b, click(0.015, 2600, 8000), 0.06, 0.7)
    seq(inst_bell, [(0.08, "A6", 0.15, 0.7)], 0, 0.4, b)
    return norm(b, 0.5)


def bait_ball():
    b = canvas(0.9)
    place(b, whoosh(0.25, 600, 2500, 0.5), 0, 0.5)
    place(b, plop_tone(380, 140, 0.18), 0.28, 1.0)
    place(b, water(0.3, 0.5, 3), 0.28, 0.4)
    for k in range(6):
        place(b, blip(400 + 120 * k, 800 + 200 * k, 0.05, decay=0.015), 0.4 + 0.06 * k, 0.18)
    return norm(b, 0.65)


def bait_ball_end():
    b = canvas(0.7)
    for k in range(5):
        place(b, blip(1100 - 120 * k, 700 - 80 * k, 0.05, decay=0.015), 0.07 * k, 0.3 * (1 - k / 6))
    seq(inst_marimba, [(0.3, "G5", 0.1, 0.7), (0.42, "D5", 0.2, 0.7)], 0, 0.6, b)
    return norm(b, 0.45)


def travel():
    b = canvas(1.2)
    place(b, whoosh(0.5, 300, 1500, 0.5), 0, 0.35)
    seq(inst_bell, [(0.3, "C6", 0.15, 0.8), (0.45, "G6", 0.15, 0.8), (0.6, "E6", 0.4, 0.9)], 0, 0.7, b)
    seq(inst_harp, [(0.3 + 0.04 * k, n, 0.3, 0.6) for k, n in enumerate(["C5", "E5", "G5", "C6", "E6"])], 0, 0.4, b)
    return norm(b, 0.6, (0.8, 0.25))


def locked():
    b = canvas(0.5)
    place(b, click(0.02, 1400, 6000), 0, 0.8)
    place(b, click(0.02, 1100, 5000), 0.07, 0.7)
    place(b, lowpass(pulse(98, secs(0.25), SR, 0.5), 800, SR) * env_exp(secs(0.25), SR, 0.1), 0.12, 0.6)
    return norm(b, 0.5)


def pause():
    return norm(seq(inst_ep, [(0, "E5", 0.08, 0.7), (0.07, "B4", 0.2, 0.7)], 0.6), 0.45)


def resume():
    return norm(seq(inst_ep, [(0, "B4", 0.08, 0.7), (0.07, "E5", 0.2, 0.7)], 0.6), 0.45)


def page_turn():
    n = secs(0.22)
    t = T(n)
    env = np.exp(-((t - 0.07) / 0.05) ** 2) + 0.5 * np.exp(-((t - 0.15) / 0.03) ** 2)
    y = bandpass(noise(n), 1500, 7000, SR) * env * (0.7 + 0.3 * np.sin(2 * np.pi * 90 * t))
    return norm(y, 0.35)


def reward():
    b = canvas(2.6)
    m = secs(0.4)
    creak = lowpass(saw(120 + 60 * T(m) / 0.4, m, SR), 1500, SR) * (np.sin(2 * np.pi * 26 * T(m)) > 0) * env_adsr(m, SR, 0.05, 0.1, 0.8, 0.1)
    place(b, creak, 0, 0.3)                                                   # the chest lid
    place(b, dr_kick(0.7, SR, 80, 0.1), 0.38, 0.5)
    notes = [(0.45, "C5", 0.1, 0.9), (0.56, "E5", 0.1, 0.9), (0.67, "G5", 0.1, 0.9), (0.78, "C6", 0.1, 0.9),
             (0.89, "B5", 0.1, 0.9), (1.0, "C6", 0.1, 0.9), (1.11, "E6", 0.7, 1.0)]
    seq(LEAD, notes, 0, 0.7, b)
    seq(inst_glock, [(at, midi(nm) + 12, d, v * 0.6) for at, nm, d, v in notes], 0, 0.3, b)
    seq(inst_strings, [(1.11, n, 0.8, 0.8) for n in ("C4", "G4", "E5")], 0, 1.0, b)
    sparkle(1.0, 2200, 16, b, 0.45, 0.2)
    return norm(b, 0.8, (1.0, 0.28), 0.3)


def option_toggle():
    b = canvas(0.1)
    place(b, click(0.012, 1600, 6000), 0, 0.7)
    place(b, blip(1300, 1300, 0.03, "tri", decay=0.01), 0.01, 0.4)
    return norm(b, 0.4)


def reset_warning():
    return norm(seq(SQ, [(0, "A5", 0.08, 0.8), (0.16, "A5", 0.08, 0.8)], 0.4), 0.5)


def reset():
    n = secs(0.9)
    y = pulse(sweep(1200, 80, n, 0.7), n, SR, 0.5) * env_exp(n, SR, 0.4)
    return norm(lowpass(y, 2500, SR), 0.5, (0.6, 0.2))


def start():
    notes = [(0, "G4", 0.07, 0.9), (0.08, "C5", 0.07, 0.9), (0.16, "E5", 0.07, 0.9), (0.24, "G5", 0.3, 1.0)]
    b = seq(LEAD, notes, 0.9, 0.7)
    place(b, whoosh(0.4, 400, 3000, 0.6), 0.1, 0.3)
    seq(inst_glock, [(0.24, "G6", 0.3, 0.7), (0.24, "C7", 0.3, 0.5)], 0, 0.4, b)
    return norm(b, 0.65, (0.7, 0.2))


def legendary_near():
    b = canvas(2.0)
    n = secs(1.6)
    t = T(n)
    trem = 0.6 + 0.4 * np.sin(2 * np.pi * 7 * t)
    glass = (sine(1568, n, SR) + 0.6 * sine(2349, n, SR) + 0.4 * sine(3136 * 1.003, n, SR)) * trem
    place(b, glass * env_adsr(n, SR, 0.4, 0.4, 0.8, 0.6), 0, 0.15)
    seq(inst_choir, [(0, "D4", 1.2, 0.7), (0, "A4", 1.2, 0.7), (0.4, "F5", 0.9, 0.6)], 0, 1.2, b)
    place(b, dr_timpani(0.6, SR, 55.0), 0, 0.5)
    sparkle(1.2, 2600, 10, b, 0.2, 0.1)
    return norm(b, 0.6, (1.3, 0.35))


def shadow_appears():
    n = secs(0.35)
    t = T(n)
    y = lowpass(noise(n), 900, SR) * np.exp(-((t - 0.12) / 0.07) ** 2)
    return norm(y, 0.15)


def fish_spooked():
    b = canvas(0.35)
    place(b, whoosh(0.12, 1500, 4000, 0.2), 0, 0.6)
    place(b, water(0.25, 0.3, 3), 0.03, 0.5)
    return norm(b, 0.4)


def location_unlocked():
    notes = [(0, "C5", 0.1, 0.9), (0.11, "G5", 0.1, 0.9), (0.22, "C6", 0.25, 1.0), (0.5, "A5", 0.1, 0.9),
             (0.61, "B5", 0.1, 0.9), (0.72, "C6", 0.1, 0.9), (0.83, "D6", 0.1, 0.9), (0.94, "E6", 0.7, 1.0)]
    b = seq(inst_horn, notes, 2.2, 0.8)
    seq(LEAD, notes, 0, 0.4, b)
    seq(inst_strings, [(0.94, n, 0.8, 0.8) for n in ("C4", "G4", "E5")], 0, 1.0, b)
    place(b, dr_crash(0.8, SR), 0.94, 0.4)
    sparkle(0.8, 2200, 12, b, 0.94, 0.2)
    return norm(b, 0.8, (1.0, 0.28), 0.3)


def new_day():
    b = seq(inst_bell, [(0, "G5", 0.3, 0.8), (0.18, "B5", 0.3, 0.8), (0.36, "D6", 0.3, 0.8), (0.54, "G6", 0.6, 0.9)], 1.6, 0.8)
    return norm(b, 0.55, (1.1, 0.3))


EFFECTS = {
    "cast": cast, "plop": plop, "nibble": nibble, "bite": bite, "strike": strike, "reel": reel,
    "perfect": perfect, "good": good, "miss": miss, "line-snap": line_snap, "splash": splash, "catch": catch,
    "new-species": new_species, "legendary-catch": legendary_catch, "escape": escape, "buy": buy,
    "menu-move": menu_move, "menu-select": menu_select, "menu-back": menu_back, "daily-done": daily_done,
    "aim-tick": aim_tick, "aim-set": aim_set, "aim-lock": aim_lock, "aim-undo": aim_undo, "line-out": line_out,
    "line-in": line_in, "depth-block": depth_block, "hook-settle": hook_settle, "reel-in": reel_in,
    "too-early": too_early, "too-slow": too_slow, "hook-bent": hook_bent, "rod-broke": rod_broke,
    "fish-jump": fish_jump, "fish-run": fish_run, "reel-now": reel_now, "tug-of-war": tug_of_war, "tug": tug,
    "line-strain": line_strain, "slack-bolt": slack_bolt, "fish-leap": fish_leap, "new-record": new_record,
    "treble-bonus": treble_bonus, "ran-out": ran_out, "cant-afford": cant_afford, "error": error, "repair": repair,
    "upgrade": upgrade, "equip": equip, "bait-ball": bait_ball, "bait-ball-end": bait_ball_end, "travel": travel,
    "locked": locked, "pause": pause, "resume": resume, "page-turn": page_turn, "reward": reward,
    "option-toggle": option_toggle, "reset-warning": reset_warning, "reset": reset, "start": start,
    "legendary-near": legendary_near, "shadow-appears": shadow_appears, "fish-spooked": fish_spooked,
    "location-unlocked": location_unlocked, "new-day": new_day, "trash": trash,
}


def make(name):
    return EFFECTS[name]()
