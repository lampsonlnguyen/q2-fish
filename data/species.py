"""Q2 Fishing species table.

This file is the single source of truth for every fish in the game.
tools/gen_assets.py turns it into C data, and tools/fishart.py paints a
sprite for every entry into art/fish/<id>.png.  To add a breed, add an
entry here, run `make sprites` and touch up the PNG by hand if you like
(a hand-edited PNG is kept unless you delete it or run `make sprites-force`).

Fields
  id         short lowercase id, also the sprite file name
  name       display name (A-Z, 0-9, space, ' . -)
  habitat    scene where it lives: "lake" for now; rivers/sea come later
  rarity     1 common, 2 uncommon, 3 rare, 4 legendary
  weight     relative spawn weight inside its habitat
  size_cm    (min, max) length range in centimetres
  shadow     shadow size class seen in the water: 1 small .. 4 huge
  behavior   how it moves on the catch meter:
             smooth, mixed, dart, sinker, floater
  difficulty 0-100, speed and erraticness on the catch meter
  value      coins for an average-size catch (small ~0.6x, trophy ~1.5x)
  quip       one-line catch message, keep it under ~34 characters
  look       parameters for tools/fishart.py
"""

SPECIES = [
    dict(id="bluegill", value=8, name="Bluegill", habitat="lake", rarity=1, weight=30,
         size_cm=(10, 24), shadow=1, behavior="smooth", difficulty=15,
         quip="Small, round and full of sass!",
         look=dict(length=22, height=13, top="3f6b5a", mid="6f9c6a", belly="f2c25b",
                   fin="3d5e55", tail="round", pattern="bars", pattern_color="2f4f45",
                   gill_spot="1d2c3a", hump=0.15)),
    dict(id="perch", value=10, name="Yellow Perch", habitat="lake", rarity=1, weight=26,
         size_cm=(12, 30), shadow=1, behavior="mixed", difficulty=25,
         quip="Perched right on my hook!",
         look=dict(length=25, height=10, top="5d7a2c", mid="d9c046", belly="f4ecb0",
                   fin="e0742c", tail="fork", pattern="bars", pattern_color="3e5222",
                   spiny=True)),
    dict(id="crappie", value=14, name="Crappie", habitat="lake", rarity=1, weight=20,
         size_cm=(15, 32), shadow=2, behavior="floater", difficulty=30,
         quip="Not crappy at all, honestly.",
         look=dict(length=24, height=13, top="5c6f6a", mid="b8c4b6", belly="e9eee4",
                   fin="7b8a80", tail="fork", pattern="spots", pattern_color="34403d",
                   hump=0.25)),
    dict(id="carp", value=24, name="Common Carp", habitat="lake", rarity=1, weight=16,
         size_cm=(35, 80), shadow=3, behavior="smooth", difficulty=35,
         quip="A golden-brown bottom feeder!",
         look=dict(length=31, height=12, top="6b5222", mid="b58b3a", belly="e8cf82",
                   fin="8a5a2a", tail="fork", pattern="scales", pattern_color="8a6a2c",
                   barbels=True, hump=0.2)),
    dict(id="bass", value=40, name="Largemouth Bass", habitat="lake", rarity=2, weight=14,
         size_cm=(25, 60), shadow=3, behavior="mixed", difficulty=50,
         quip="What a big mouth on this one!",
         look=dict(length=29, height=11, top="3d6b35", mid="7fae58", belly="eef0c8",
                   fin="4d7a3c", tail="square", pattern="stripe", pattern_color="2c4a2a",
                   big_mouth=True)),
    dict(id="trout", value=55, name="Rainbow Trout", habitat="lake", rarity=2, weight=11,
         size_cm=(25, 65), shadow=2, behavior="dart", difficulty=58,
         quip="Somewhere over the rainbow...",
         look=dict(length=29, height=9, top="4f6e6a", mid="b9c6b8", belly="f4f1e6",
                   fin="7d8f86", tail="square", pattern="rainbow", pattern_color="e06b7c",
                   spots="2d3a3a")),
    dict(id="catfish", value=60, name="Channel Catfish", habitat="lake", rarity=2, weight=10,
         size_cm=(40, 95), shadow=4, behavior="sinker", difficulty=55,
         quip="Purr-fectly whiskered!",
         look=dict(length=33, height=9, top="4b5a66", mid="8796a0", belly="e6e3da",
                   fin="56646e", tail="fork", pattern="specks", pattern_color="2f3940",
                   barbels=True, long_barbels=True, flat_head=True)),
    dict(id="pike", value=160, name="Northern Pike", habitat="lake", rarity=3, weight=5,
         size_cm=(50, 120), shadow=4, behavior="dart", difficulty=75,
         quip="Sharp teeth, sharper attitude!",
         look=dict(length=37, height=8, top="3f5a2e", mid="7f9a4e", belly="ece7bd",
                   fin="a46a3a", tail="fork", pattern="chain", pattern_color="d9e0a0",
                   long_snout=True, dorsal_back=True)),
    dict(id="koi", value=500, name="Golden Koi", habitat="lake", rarity=4, weight=2,
         size_cm=(40, 90), shadow=3, behavior="floater", difficulty=85,
         quip="A legend of the lake! Lucky!",
         look=dict(length=30, height=11, top="f0a020", mid="ffcf3a", belly="fff1b0",
                   fin="ffe07a", tail="flowing", pattern="koi", pattern_color="ffffff",
                   barbels=True, shiny=True)),
]

RARITY_NAMES = ["", "Common", "Uncommon", "Rare", "Legendary"]
BEHAVIORS = ["smooth", "mixed", "dart", "sinker", "floater"]
