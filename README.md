# Q2 Fishing

![Build](https://github.com/lampsonlnguyen/q2-fish/actions/workflows/build.yml/badge.svg)

A relaxing pixel-art fishing game for the **Shanling Q2** running **Q2 Pod**. Spot fish shadows, cast in front of them, wait out the nibbles, strike on the real bite, then **turn the clickwheel like a fishing reel** to land your catch. Fill the **Fishpedia** across three locations and upgrade your tackle with the coins you earn.

The waiting is modelled on Animal Crossing: you see only shadows, in AC's sizes from tiny to huge, plus narrow eels and fins cutting the surface. You don't know what you've hooked until it leaps out of the water. The reeling is modelled on Stardew Valley's catch meter, driven by the wheel.

![Title](docs/screenshots/01-title.png)

## Controls

Only the clickwheel and the two centre buttons play the game. Play/Pause and the side buttons stay with the music player, so your music keeps playing and you can skip tracks while you fish.

| Button | Action |
| --- | --- |
| Clickwheel | Menus; aim the cast; **reel** on the catch meter (clockwise lifts the bar) |
| Centre | Start, cast, strike, select, buy |
| Return | Pause menu (Resume, Fishpedia, Tackle Shop, Travel, Options, Title screen); back out of a screen; quit from the title |
| Play/Pause, Previous, Next | Your music (the game never takes them) |

Touch is not used.

## How to play

![A round of fishing](docs/gameplay.png)

1. **Pick a spot.** Start opens **Travel**. Sunset Lake is open; Pine River opens at 6 kinds of fish caught and Coral Bay at 15.
2. **Aim.** Turn the wheel to move the target and press **Centre** to cast near a shadow. Landing right on top of one scares it off.
3. **Wait.** The fish swims over and nibbles (the bobber twitches). **Don't strike yet.**
4. **Strike.** On the real bite the bobber plunges and a **!** appears. Press **Centre** quickly.
5. **Reel.** Keep the fish icon inside the green bar by turning the wheel clockwise (stop and the bar sinks). Every few seconds the fish fights back with a challenge (below). The species stays hidden until you land it.
6. **Catch.** The fish leaps out on your line, then the card shows its name, size, rarity and coins. **NEW!** catches pay double.
7. **Upgrade** in the **Tackle Shop** and track your collection in the **Fishpedia**.

## Fighting the fish

Reeling mixes steady spinning with short challenges. Between them you work the Stardew-style catch bar. Every few seconds the fish does something, the bar pauses and you have to answer it:

| Challenge | What the fish does | What you do |
| --- | --- | --- |
| **JUMP!** | Leaps out of the water (as a silhouette: still no peeking) | Press **Centre** as the shrinking ring meets the gold band. The bright middle stripe is a **PERFECT** |
| **IT'S RUNNING!** | Takes line | **Stop reeling**, or turn anticlockwise to give line. Keep spinning and the tension hits the red. On big fish the line **snaps** and it's gone |
| **REEL! REEL! REEL!** | Tires out | **Spin clockwise** as fast as you can to fill the bar in time (fast enough is a PERFECT) |
| **TUG OF WAR!** | Pulls hard | Press **Centre** again and again |

Winning a challenge moves the catch gauge on (PERFECT moves it further); failing sets it back. Darting fish jump a lot, bottom-dwellers run, and harder fish challenge you more often.

![Challenges](docs/challenges.png)

## Locations

Each location has its own painted scene and its own fish.

![Location backgrounds](docs/scenes.png)

In play:

![Locations in play](docs/locations.png)

## Fish (50 species)

Shadow size hints at the fish: a tiny shadow might be a Bitterling or a Killifish, a fin means a shark or an Ocean Sunfish. Rarer fish favour deeper water (cast farther out), and a better bobber makes them more common.

**Sunset Lake** (13)

| Fish | Shadow | Size | Rarity | Value |
| --- | --- | --- | --- | --- |
| Bluegill | Small | 10–24 cm | Common | 8 |
| Yellow Perch | Small | 12–30 cm | Common | 10 |
| Crappie | Medium | 15–32 cm | Common | 14 |
| Common Carp | Large | 35–80 cm | Common | 24 |
| Largemouth Bass | Large | 25–60 cm | Uncommon | 40 |
| Golden Koi | Large | 40–90 cm | Legendary | 500 |
| Bitterling | Tiny | 4–9 cm | Common | 9 |
| Goldfish | Tiny | 5–15 cm | Uncommon | 13 |
| Pop-eyed Goldfish | Tiny | 8–16 cm | Rare | 130 |
| Ranchu Goldfish | Small | 10–20 cm | Rare | 450 |
| Crucian Carp | Small | 15–35 cm | Common | 16 |
| Killifish | Tiny | 2–5 cm | Uncommon | 30 |
| Giant Snakehead | Very large | 50–100 cm | Rare | 550 |

**Pine River** (18)

| Fish | Shadow | Size | Rarity | Value |
| --- | --- | --- | --- | --- |
| Rainbow Trout | Medium | 25–65 cm | Uncommon | 55 |
| Channel Catfish | Large | 40–95 cm | Uncommon | 60 |
| Northern Pike | Very large | 50–120 cm | Rare | 160 |
| Pale Chub | Tiny | 8–15 cm | Common | 20 |
| Dace | Medium | 12–25 cm | Common | 24 |
| Loach | Small | 10–25 cm | Common | 40 |
| Freshwater Goby | Small | 5–12 cm | Common | 40 |
| Cherry Salmon | Medium | 25–50 cm | Uncommon | 100 |
| Char | Medium | 30–60 cm | Rare | 380 |
| Golden Trout | Medium | 30–60 cm | Legendary | 1500 |
| Salmon | Large | 60–100 cm | Uncommon | 70 |
| King Salmon | Huge | 80–150 cm | Rare | 180 |
| Piranha | Small | 15–30 cm | Rare | 250 |
| Angelfish | Small | 8–15 cm | Uncommon | 300 |
| Arowana | Large | 50–100 cm | Legendary | 1000 |
| Sturgeon | Huge | 100–250 cm | Rare | 1000 |
| Gar | Huge | 100–200 cm | Rare | 600 |
| Dorado | Very large | 50–100 cm | Legendary | 1500 |

**Coral Bay** (19)

| Fish | Shadow | Size | Rarity | Value |
| --- | --- | --- | --- | --- |
| Anchovy | Small | 8–20 cm | Common | 20 |
| Horse Mackerel | Small | 15–35 cm | Common | 15 |
| Clownfish | Tiny | 6–11 cm | Uncommon | 65 |
| Seahorse | Tiny | 5–15 cm | Uncommon | 110 |
| Butterfly Fish | Small | 10–20 cm | Uncommon | 100 |
| Surgeonfish | Small | 15–30 cm | Uncommon | 100 |
| Puffer Fish | Medium | 15–40 cm | Uncommon | 250 |
| Sea Bass | Very large | 40–100 cm | Common | 40 |
| Red Snapper | Large | 30–80 cm | Uncommon | 300 |
| Olive Flounder | Very large | 30–80 cm | Common | 80 |
| Squid | Medium | 20–50 cm | Common | 50 |
| Moray Eel | Narrow | 60–150 cm | Rare | 200 |
| Ribbon Eel | Narrow | 70–130 cm | Uncommon | 60 |
| Tuna | Huge | 100–250 cm | Rare | 700 |
| Blue Marlin | Huge | 150–400 cm | Legendary | 1000 |
| Ocean Sunfish | Fin | 100–300 cm | Rare | 400 |
| Hammerhead Shark | Fin | 200–400 cm | Rare | 800 |
| Great White Shark | Fin | 300–600 cm | Legendary | 1500 |
| Oarfish | Huge | 300–800 cm | Legendary | 900 |

All 50 sprites:

![Fish sprites](docs/fish-sheet.png)

## Menus

![Title, travel, pause, Fishpedia and shop](docs/menus.png)

## Fishpedia

All fish in a grid, grouped by location. Fish you've caught show in colour with their longest size, catch count, value and catch line. Fish you haven't caught show as a silhouette with where to look and their shadow size.

## Tackle shop

![The five rods](docs/rods.png)

| Gear | Upgrade effect | Tiers (price) |
| --- | --- | --- |
| Rod | Bigger green catch bar (300 → 480) | Bamboo, Fiberglass (120), Graphite (450), Carbon (1400), Legend (4000) |
| Reel | Gauge fills faster while the fish is in the bar | Old, Spin (90), Baitcaster (350), Pro (1100), Golden (3200) |
| Hook | Longer strike window; from Barbed up, the gauge also drains slower | Rusty, Steel (70), Barbed (280), Circle (900), Diamond (2600) |
| Bobber | Fish notice it from farther and bite sooner; from Glow up, rare fish are more common | Cork, Red (60), Glow (240), Feather (800), Golden (2400) |

Each rod looks like its material: Bamboo is split cane with nodes and red silk wraps; Fiberglass is chunky translucent amber glass with white wraps; Graphite is slim matte charcoal with gold-trimmed wraps; Carbon shows the woven carbon-fibre pattern with red wraps and a black foam split grip; Legend is polished metallic blue with gold wraps, gold guides and a glowing tip.

A catch pays its fish's value, 0.6× for a small one up to 1.5× for a trophy. Prices and stats are in `gear_table` in `src/game.c`.

## Roadmap

- [x] Core fishing: shadows, nibbles, strike, wheel-reel catch meter, pull-up reveal
- [x] Gear progression: fish values, tackle shop
- [x] Catalogue: 50 fish, three locations with unlocks, Fishpedia
- [ ] Sound effects. Plan: switch `q2app` to `audio=2` with an in-game **Sound** option. With it off, the game leaves the sound and the music keys to the player (as now); with it on, the game asks for the sound via `/tmp/q2-fish.audio`, the same way q2-arcade's Music in Games works.
- [ ] Time of day and seasons (fish that only appear at night), Fishpedia completion rewards

## Adding a fish

Every species lives in [`data/species.py`](data/species.py): name, location, rarity, spawn weight, size range, shadow class, meter behaviour, difficulty, value, catch line and sprite look (body shape, colours, fins, pattern). Append new fish at the end: saves store records by position.

```sh
make sprites         # paint art/fish/<id>.png for new entries (keeps hand-edited PNGs)
make sprites-force   # repaint every sprite from its parameters
make scenes          # repaint the location backgrounds
make check && make   # regenerate C assets, test and build
```

## Install

1. Use a Q2 running Q2 Pod with SD-card game support.
2. Download `q2-fish-card-app` from a successful [GitHub Actions](https://github.com/lampsonlnguyen/q2-fish/actions/workflows/build.yml) run and extract `q2-fish.zip`.
3. Extract `q2-fish.zip` to the root of the microSD card. This creates the hidden `.fish/` folder.
4. Open **Library → Games → Fishing**.

Progress (coins, gear, catches, last location) is saved to `.fish/state` (version 3, checksummed, written via temp file + rename). Older saves carry over.

## Build from source

```sh
sudo apt-get install -y git clang lld gcc make python3 python3-pil zip unzip file
make check         # host gameplay tests
make               # dist/q2-fish.zip
make screenshots   # docs/screenshots/*.png from the host renderer
make docs          # README sheets: docs/gameplay.png, challenges.png, scenes.png, locations.png, menus.png, rods.png, fish-sheet.png
```

## Technical notes

| Component | Implementation |
| --- | --- |
| Language | C11, freestanding MIPS32r2 static executable (no libc) |
| Display | 375 × 320 logical, rotated 32-bit framebuffer, page-flipped when available |
| Simulation | Fixed 30 Hz tick |
| Input | Q2 Pod datagrams on `/tmp/q2-fish.input.sock`: wheel, Centre (218), Return (170) |
| Art | PNGs converted at build time by `tools/gen_assets.py` (palette + RLE for full screens) |

```text
data/species.py     species table (single source of truth)
art/                title, scenes, fish sprites (PNG)
tools/              sprite painter, scene painter, asset converter, icons
src/game.c          rules: menus, shadows, bites, catch meter, shop, travel, records
src/render.c        renderer, pixel font, UI
src/platform_q2.c   startup, framebuffer, input socket, saves
tests/              host gameplay tests and screenshot renderer
```

**Status:** builds and passes host tests; not yet validated on a physical Q2. Wheel feel and difficulty need tuning on hardware.

## Credits and license

Q2 MIPS startup and syscall trampoline adapted from Diamond Bond's MIT-licensed Buddy platform; see [LICENSE.txt](LICENSE.txt). Title art supplied by the author.
