"""Q2 Fishing's soundtrack: twelve loops, written as chords and note strings.

Notes are NAME:STEPS (a step is a 16th unless the song says otherwise), r is a
rest, and | marks bars (each bar is checked for length). Rendered by sound.py.
"""
from soundlib import *  # noqa: F401,F403

SR = 22050


def title():
    s = Song("title", 126, ["C", "G/B", "Am", "F", "C", "G", "F", "G",
                            "Am", "F", "C", "G", "Am", "F", "Dm7", "G7"], sr=SR)
    s.melody(inst_pulse_lead(0.25), """
        E5:4 G5:2 E5:2 C6:4 B5:2 G5:2 | A5:4 G5:4 D5:6 r:2 | C5:2 E5:2 A5:4 G5:2 E5:2 C5:2 D5:2 |
        E5:6 D5:2 C5:4 A4:4 | E5:4 G5:2 E5:2 C6:4 D6:2 E6:2 | D6:4 B5:4 G5:6 r:2 |
        A5:2 C6:2 A5:2 F5:2 G5:2 A5:2 F5:2 E5:2 | D5:8 G5:2 r:2 G4:2 B4:2 |
        C5:4 B4:2 C5:2 E5:6 r:2 | F5:4 E5:2 D5:2 C5:6 r:2 | G4:2 C5:2 E5:2 G5:2 C6:4 B5:2 A5:2 |
        B5:8 r:4 G5:2 A5:2 | C6:4 B5:2 A5:2 E5:6 r:2 | F5:2 A5:2 C6:2 A5:2 F5:4 E5:2 F5:2 |
        D5:4 F5:4 A5:4 C6:4 | B5:6 G5:2 F5:2 D5:2 B4:2 G4:2""", gain=0.9)
    s.melody(inst_glock, """
        E6:4 G6:2 E6:2 C7:4 B6:2 G6:2 | A6:4 G6:4 D6:6 r:2 | r:16 | r:16 |
        E6:4 G6:2 E6:2 C7:4 D7:2 E7:2 | D7:4 B6:4 G6:6 r:2 | r:16 | r:16 |
        r:16 | r:16 | r:16 | r:16 | C7:4 B6:2 A6:2 E6:6 r:2 | F6:2 A6:2 C7:2 A6:2 F6:4 E6:2 F6:2 | r:16 | r:16""", gain=0.25)
    s.arp(inst_harp, [0, 1, 2, 3, 4, 3, 2, 1], 55, 79, every=1, length=2, vel=0.55, gain=0.55)
    s.bass(inst_tri_bass, [(0, 2, "R"), (2, 2, "8"), (4, 2, "R"), (6, 2, "8"), (8, 2, "R"), (10, 2, "8"), (12, 2, "5"), (14, 2, "8")], 40, gain=0.9)
    s.pad(inst_strings, 55, 70, vel=0.5, gain=0.5)
    s.drums(["k.....k.k.......", "....s.......s...", "h.h.h.h.h.h.h.hh",
             ["x...............", "................", "................", "................"]], gain=0.8)
    return s, dict(verb=(1.0, 0.18), echo_=None)


def lake():
    s = Song("sunset-lake", 92, ["Gmaj7", "Cmaj7", "Em7", "D", "Gmaj7", "Cmaj7", "Am7", "D7",
                                  "Cmaj7", "Bm7", "Em7", "Em7/D", "Cmaj7", "Bm7", "Am7", "D7"], sr=SR, swing=0.12)
    s.melody(inst_flute, """
        B4:4 D5:4 F#5:6 E5:2 | E5:8 D5:2 B4:2 G4:4 | G4:2 A4:2 B4:4 D5:4 B4:4 | A4:12 r:4 |
        B4:4 D5:4 G5:6 F#5:2 | E5:6 G5:2 E5:4 C5:4 | C5:4 B4:2 A4:2 E5:4 D5:4 | D5:12 r:4 |
        G5:4 E5:4 C5:4 E5:4 | F#5:6 D5:2 B4:8 | G5:4 F#5:2 E5:2 B4:4 D5:4 | E5:12 r:4 |
        E5:2 G5:2 B5:4 A5:4 G5:4 | F#5:4 D5:4 A5:4 F#5:4 | E5:4 C5:2 B4:2 A4:4 C5:4 | D5:4 F#5:4 A5:4 C5:4""", gain=0.85)
    s.arp(inst_marimba, [0, 2, 1, 3, 2, 4, 3, 1], 55, 76, every=2, vel=0.6, gain=0.55)
    s.bass(inst_sine_bass, [(0, 6, "R"), (6, 2, "5"), (8, 6, "R"), (14, 2, "5")], 43, gain=0.8)
    s.pad(inst_pad, 52, 67, vel=0.5, gain=0.45)
    s.drums(["k.......k.....k.", "....r.......r...", "b.b.b.b.b.b.b.b.", "..z...z...z...z."], gain=0.55)
    return s, dict(verb=(1.1, 0.25))


def river():
    # 6/8 jig: 12 steps per bar, the eighth is two steps
    form = ["D", "G", "D", "A", "D", "G", "A", "D", "Bm", "G", "D", "A", "Bm", "G", "A", "D"]
    s = Song("pine-river", 126, form * 2, steps_per_bar=12, sr=SR)
    tune = """
        F#5:4 E5:2 D5:4 F#5:2 | G5:4 B5:2 A5:4 G5:2 | F#5:2 A5:2 F#5:2 D5:4 E5:2 | E5:4 C#5:2 A4:6 |
        F#5:4 E5:2 D5:4 F#5:2 | G5:4 B5:2 D6:4 B5:2 | A5:2 G5:2 F#5:2 E5:4 C#5:2 | D5:6 r:2 A4:2 D5:2 |
        F#5:4 B5:2 A5:4 F#5:2 | G5:4 E5:2 D5:4 B4:2 | A4:2 D5:2 F#5:2 A5:4 F#5:2 | E5:6 r:4 E5:2 |
        F#5:2 G5:2 A5:2 B5:4 A5:2 | G5:2 F#5:2 E5:2 D5:4 B4:2 | C#5:4 E5:2 A5:4 G5:2 | F#5:4 E5:2 D5:6 |"""
    rest = " r:12 |" * 16
    s.melody(inst_flute, tune + rest, gain=0.8)
    s.melody(inst_banjo, rest + tune, gain=0.75, vel=0.95)
    s.arp(inst_banjo, [0, 2, 3, 1, 2, 3], 50, 74, every=2, vel=0.65, gain=0.6)
    s.bass(inst_upright, [(0, 5, "R"), (6, 5, "5")], 40, gain=0.95)
    s.drums(["k.....k.....", "z.z.z.z.z.z.", "......r....."], gain=0.6)
    return s, dict(verb=(0.8, 0.15))


def sea():
    s = Song("coral-bay", 100, ["F", "Bb", "C", "F", "F", "Bb", "Gm7", "C7",
                                "Dm", "Bb", "F", "C", "Dm", "Bb", "Gm7, C7", "F"], sr=SR)
    s.melody(inst_steel, """
        A4:2 C5:2 F5:3 E5:1 F5:2 A5:4 r:2 | G5:3 F5:3 D5:2 F5:4 r:4 | E5:2 G5:2 C6:3 Bb5:1 A5:2 G5:4 r:2 | A5:6 F5:2 C5:4 r:4 |
        A4:2 C5:2 F5:3 E5:1 F5:2 C6:4 r:2 | D6:3 C6:3 Bb5:2 F5:4 r:4 | G5:2 A5:2 Bb5:3 A5:1 G5:2 D5:4 r:2 | E5:6 G5:2 C5:4 r:4 |
        D5:2 F5:2 A5:3 G5:1 F5:2 D5:4 r:2 | F5:3 D5:3 Bb4:2 D5:4 F5:4 | C5:2 F5:2 A5:3 G5:1 A5:2 C6:4 r:2 | Bb5:3 A5:3 G5:2 E5:6 r:2 |
        F5:2 A5:2 D6:3 C6:1 A5:2 F5:4 r:2 | G5:3 F5:3 D5:2 Bb4:4 D5:4 | G5:2 Bb5:2 A5:2 G5:2 E5:2 G5:2 C6:4 | A5:8 r:8""", gain=0.9)
    s.comp(inst_pluck(0.7, 0.993, 0.3), "x..x..x.x..x..x.", 57, 72, vel=0.5, gain=0.45, strum=0.08)
    s.bass(inst_sine_bass, [(0, 3, "R"), (3, 3, "5"), (6, 4, "8"), (10, 2, "5"), (12, 4, "R")], 41, gain=0.65)
    s.drums(["k.......k.......", "zzzzzzzzzzzzzzzz", "c..c..g...c.g...", "..r..r....r.r..."], gain=0.55)
    return s, dict(verb=(1.0, 0.2))


def pond():
    s = Song("lily-pond", 76, ["Dm7", "Dm7", "C", "C", "Bbmaj7", "Bbmaj7", "Am7", "Am7",
                                "Dm7", "Fmaj7", "Gm7", "Am7", "Bbmaj7", "C", "Dm7", "Dm7"], sr=SR)
    s.melody(inst_shakuhachi, """
        A4:8 C5:4 D5:4 | D5:12 r:4 | G5:6 F5:2 D5:8 | C5:12 r:4 |
        D5:4 F5:4 A5:8 | G5:6 F5:2 D5:8 | E5:4 C5:4 A4:8 | r:16 |
        F5:4 G5:4 A5:8 | C6:6 A5:2 G5:8 | F5:4 D5:4 G5:8 | A5:6 G5:2 E5:8 |
        F5:4 D5:4 C5:4 D5:4 | G5:12 r:4 | A5:6 G5:2 F5:4 D5:4 | D5:12 r:4""", gain=0.8)
    # koto: pentatonic patterns from the chord, eighths
    s.arp(inst_koto, [0, 2, 4, 3, 1, 3, 2, 4], 50, 77, every=2, vel=0.55, gain=0.55)
    s.bass(inst_sine_bass, [(0, 15, "R")], 38, gain=0.7, vel=0.7)
    s.melody(inst_bell, """
        r:16 | D6:4 r:12 | r:16 | E6:4 r:12 | r:16 | F6:4 r:12 | r:16 | A5:4 C6:4 E6:8 |
        r:16 | C6:4 r:12 | r:16 | E6:4 r:12 | r:16 | G6:4 r:12 | r:16 | D6:4 F6:4 A6:8""", gain=0.25)
    s.drums([["T...............", "................"], ["................", "........w......."]], gain=0.5)
    return s, dict(verb=(1.4, 0.35), echo_=(0.395, 0.3, 0.2))


def swamp():
    s = Song("cypress-swamp", 84, ["E7", "A7", "E7", "E7", "A7", "A7", "E7", "E7", "B7", "A7", "E7", "B7"],
             sr=SR, swing=0.33)
    s.melody(inst_harmonica, """
        r:2 G4:1 G#4:1 B4:4 E5:2 D5:2 B4:4 | C#5:4 A4:2 E5:6 D5:2 C#5:2 | B4:4 G4:2 E4:2 G4:2 A4:2 Bb4:2 B4:2 | E5:12 r:4 |
        r:2 E5:2 G5:4 E5:2 D5:2 C#5:4 | A4:6 C5:2 C#5:4 E5:4 | G5:4 E5:2 D5:2 B4:4 G4:4 | E4:8 r:4 B4:2 D5:2 |
        D#5:6 F#5:2 A5:4 F#5:4 | G5:4 E5:2 C#5:2 A4:8 | G4:2 G#4:2 B4:2 E5:2 D5:2 B4:2 G4:4 | F#4:6 A4:2 B4:8""", gain=0.85)
    s.comp(inst_accordion, "....x.......x...", 52, 66, vel=0.55, gain=0.6)
    s.bass(inst_upright, [(0, 2, "R"), (2, 2, "3"), (4, 2, "5"), (6, 2, "6"), (8, 2, "b7"), (10, 2, "6"), (12, 2, "5"), (14, 2, "3")], 40, gain=0.95)
    s.drums(["k.......k.......", "....b.......b...", "h.hh..hhh.hh..hh"[:16].replace("h", "h"),
             ["................", "................", "................", "..........f....."]], gain=0.55)
    return s, dict(verb=(1.2, 0.22))


def night():
    s = Song("night", 70, ["Fmaj7", "G6", "Em7", "Am7", "Fmaj7", "G6", "Am7", "Am7",
                           "Dm9", "G", "Cmaj7", "Fmaj7", "Dm7", "E7", "Am7", "Am7"], sr=SR)
    s.melody(inst_musicbox, """
        A5:4 C6:4 E6:4 C6:4 | B5:4 D6:4 E6:8 | G5:4 B5:4 D6:4 B5:4 | C6:8 A5:8 |
        A5:4 C6:4 G6:4 E6:4 | D6:4 B5:4 G5:8 | A5:4 B5:4 C6:4 E6:4 | E6:12 r:4 |
        F5:4 A5:4 E6:4 C6:4 | D6:6 B5:2 G5:8 | E5:4 G5:4 B5:4 G5:4 | A5:12 r:4 |
        F5:4 A5:4 C6:4 A5:4 | G#5:4 B5:4 D6:4 B5:4 | C6:4 B5:4 A5:4 E5:4 | A5:12 r:4""", gain=0.85)
    s.pad(inst_pad, 48, 64, vel=0.55, gain=0.55)
    s.arp(inst_harp, [0, 1, 2, 3], 52, 72, every=4, vel=0.4, gain=0.35)
    s.bass(inst_sine_bass, [(0, 15, "R")], 36, gain=0.6, vel=0.6)
    s.drums([["....q.......q...", "........q.....q.", "..q.......q.....", "......q.........", ]], gain=0.6)
    return s, dict(verb=(1.5, 0.35))


def fight():
    s = Song("fight", 152, ["Em", "Em", "C", "D", "Em", "Em", "C", "B7",
                            "Am", "Am", "Em", "Em", "C", "D", "B7", "B7"], sr=SR)
    s.melody(inst_pulse_lead(0.125, 0.004), """
        E5:2 r:1 E5:1 G5:2 E5:2 B5:3 A5:1 G5:2 F#5:2 | E5:2 r:1 E5:1 G5:2 E5:2 D6:3 B5:1 A5:4 |
        G5:3 E5:3 C5:2 E5:2 G5:2 C6:4 | A5:3 F#5:3 D5:2 F#5:2 A5:2 D6:4 |
        E5:2 r:1 E5:1 G5:2 E5:2 B5:3 A5:1 G5:2 F#5:2 | E5:2 r:1 E5:1 G5:2 B5:2 E6:6 r:2 |
        C6:2 B5:2 A5:2 G5:2 E5:4 G5:4 | F#5:4 A5:4 D#5:4 B4:4 |
        A5:4 C6:2 B5:2 A5:2 E5:2 r:2 A5:2 | C6:3 B5:3 A5:2 G5:4 E5:4 | B5:4 G5:2 E5:2 G5:2 B5:2 E6:4 | D6:3 B5:3 G5:2 E5:8 |
        E6:2 D6:2 C6:2 B5:2 C6:4 G5:4 | F#5:2 A5:2 D6:4 C6:2 A5:2 F#5:4 | D#6:6 B5:2 F#5:4 A5:4 | B5:4 A5:4 G5:4 F#5:4""", gain=0.75)
    s.arp(inst_pulse_lead(0.5, 0.0, 0.02), [0, 2, 1, 2], 52, 71, every=1, vel=0.35, gain=0.3)
    s.bass(inst_synth_bass, [(i * 2, 2, "R" if i % 4 != 3 else "8") for i in range(8)], 40, gain=0.6)
    s.drums(["k.....k.k.....k.", "....s.......s...", "hhhhhhhhhhhhhhhh",
             ["x...............", "................", "................", "............t.T."]], gain=0.75)
    return s, dict(verb=(0.8, 0.14), echo_=(0.197, 0.25, 0.2))


def legend():
    s = Song("legendary-fight", 132, ["Dm", "Dm", "Bb", "C", "Dm", "Dm", "Gm", "A",
                                      "Bb", "C", "Dm", "Dm", "Bb", "C", "A", "A7"], sr=SR)
    s.melody(inst_brass, """
        D5:8 A4:4 D5:4 | F5:6 E5:2 D5:8 | Bb4:4 D5:4 F5:8 | G5:8 E5:8 |
        A5:8 F5:4 A5:4 | D6:12 r:4 | Bb5:6 A5:2 G5:4 D5:4 | E5:8 C#5:8 |
        F5:4 Bb5:4 D6:8 | C6:4 G5:4 E5:8 | F5:4 A5:4 D6:4 F6:4 | E6:6 D6:2 A5:8 |
        D6:6 C6:2 Bb5:4 F5:4 | G5:6 A5:2 Bb5:4 C6:4 | C#6:8 E6:8 | G5:6 F5:2 E5:4 C#5:4""", gain=0.8)
    s.arp(lambda f, d, v, sr: inst_strings(f, d, v, sr, 1.6), [0, 2, 0, 3], 50, 69, every=2, vel=0.75, gain=0.7)
    s.pad(inst_choir, 57, 74, vel=0.7, gain=0.55)
    s.bass(inst_synth_bass, [(0, 4, "R"), (4, 2, "R"), (6, 2, "8"), (8, 4, "R"), (12, 2, "5"), (14, 2, "8")], 38, gain=0.55)
    s.drums(["p.......p.......", "K.....K.K.......", "....S.......S...",
             ["x...............", "................", "................", "........t.t.T.T."],
             "..m...m...m...m."], gain=0.8)
    return s, dict(verb=(1.3, 0.25))


def shop():
    s = Song("tackle-shop", 112, ["Bbmaj7", "Gm7", "Cm7", "F7", "Bbmaj7", "Gm7", "Cm7", "F7",
                                  "Ebmaj7", "Ebmaj7", "Dm7", "G7", "Cm7", "F7", "Bb6", "F7"], sr=SR)
    s.melody(inst_vibes, """
        D5:3 F5:3 A5:2 F5:4 D5:4 | Bb4:2 D5:2 F5:4 G5:6 r:2 | Eb5:3 G5:3 Bb5:2 G5:4 Eb5:4 | A5:6 G5:2 F5:4 Eb5:4 |
        D5:3 F5:3 A5:2 C6:4 A5:4 | Bb5:4 A5:2 G5:2 D5:8 | C5:2 Eb5:2 G5:2 Bb5:2 A5:4 G5:4 | F5:12 r:4 |
        G5:3 Bb5:3 D6:2 C6:4 Bb5:4 | G5:8 r:4 F5:2 G5:2 | A5:3 F5:3 D5:2 F5:4 A5:4 | B5:6 D6:2 B5:4 G5:4 |
        Eb6:4 D6:2 C6:2 Bb5:4 G5:4 | A5:4 C6:4 Eb6:4 C6:4 | D6:4 Bb5:4 G5:4 F5:4 | F5:4 A5:4 C6:4 Eb5:4""", gain=0.85)
    s.comp(inst_pluck(0.45, 0.994, 0.25), "x..x..x...x..x..", 55, 70, vel=0.5, gain=0.45, strum=0.05)
    s.bass(inst_upright, [(0, 3, "R"), (3, 3, "5"), (8, 3, "5"), (11, 5, "R")], 41, gain=0.85)
    s.drums(["r..r...r..r...r.", "zzzzzzzzzzzzzzzz", "k.......k......."], gain=0.45)
    return s, dict(verb=(1.0, 0.2))


def dex():
    s = Song("fishpedia", 88, ["C", "Am", "F", "G", "C", "Em", "F", "G",
                               "Am", "Em", "F", "C", "Dm", "G", "C", "G7"], sr=SR)
    s.melody(inst_bell, """
        G5:2 E5:2 C5:2 E5:2 G5:4 C6:4 | A5:2 C6:2 E6:4 C6:4 A5:4 | F5:2 A5:2 C6:2 A5:2 F5:4 E5:4 | D5:4 G5:4 B5:6 r:2 |
        C6:2 B5:2 C6:2 G5:2 E5:4 G5:4 | B5:2 G5:2 E5:2 G5:2 B5:4 E6:4 | D6:2 C6:2 A5:2 F5:2 A5:4 C6:4 | B5:8 r:8 |
        E5:4 A5:4 C6:4 B5:2 A5:2 | G5:4 E5:4 B4:6 r:2 | A5:4 F5:4 C6:6 A5:2 | G5:8 E5:4 r:4 |
        F5:2 A5:2 D6:4 C6:2 A5:2 F5:4 | G5:2 B5:2 D6:4 B5:2 G5:2 D5:4 | E5:4 G5:4 C6:8 | B5:4 G5:2 F5:2 D5:4 G4:4""", gain=0.8)
    s.arp(inst_harp, [0, 1, 2, 1], 55, 72, every=2, vel=0.45, gain=0.45)
    s.bass(inst_pizz, [(0, 2, "R"), (4, 2, "5"), (8, 2, "R"), (12, 2, "5")], 43, gain=0.9)
    s.drums(["....w.......w...", "..h...h...h...h."], gain=0.35)
    return s, dict(verb=(1.2, 0.25))


def travel():
    s = Song("travel-map", 108, ["A", "D", "E", "A", "F#m", "D", "E", "E7",
                                 "D", "A", "Bm", "E", "D", "A/C#", "Bm7", "E7"], sr=SR)
    s.melody(inst_horn, """
        E5:4 A5:4 C#6:6 B5:2 | A5:4 F#5:4 D5:8 | E5:2 F#5:2 G#5:4 B5:4 E5:4 | A5:12 r:4 |
        C#6:4 B5:2 A5:2 F#5:8 | D6:4 C#6:2 B5:2 A5:8 | G#5:4 A5:2 B5:2 E5:8 | D5:4 E5:4 G#5:4 B5:4 |
        F#5:6 A5:2 D6:8 | C#6:6 B5:2 A5:8 | B5:4 D6:4 F#5:8 | G#5:4 B5:4 E6:8 |
        F#6:6 E6:2 D6:4 A5:4 | C#6:6 B5:2 A5:4 E5:4 | D5:4 F#5:4 A5:4 B5:4 | G#5:4 B5:4 D6:4 E5:4""", gain=0.75, transpose=-12)
    s.melody(inst_glock, """
        E6:4 A6:4 C#7:6 B6:2 | A6:4 F#6:4 D6:8 | E6:2 F#6:2 G#6:4 B6:4 E6:4 | A6:12 r:4 |
        r:16 | r:16 | r:16 | r:16 |
        F#6:6 A6:2 D7:8 | C#7:6 B6:2 A6:8 | r:16 | r:16 | F#7:6 E7:2 D7:4 A6:4 | C#7:6 B6:2 A6:4 E6:4 | r:16 | r:16""", gain=0.22)
    s.pad(inst_strings, 57, 73, vel=0.5, gain=0.5, per_bar=2)
    s.bass(inst_tuba, [(0, 3, "R"), (8, 3, "5")], 40, gain=0.85)
    s.drums(["k.......k.......", "s.s.s.sss.s.s.s.", "....r.......r..."], gain=0.45)
    return s, dict(verb=(1.0, 0.2))


SONGS = {"title": title, "sunset-lake": lake, "pine-river": river, "coral-bay": sea, "lily-pond": pond,
         "cypress-swamp": swamp, "night": night, "fight": fight, "legendary-fight": legend,
         "tackle-shop": shop, "fishpedia": dex, "travel-map": travel}
