# Q2 Fishing

![Build](https://github.com/lampsonlnguyen/q2-fish/actions/workflows/build.yml/badge.svg)

A relaxing pixel-art fishing game for the **Shanling Q2** running **Q2 Pod**. Spot fish shadows, cast in front of them, wait out the nibbles, strike on the real bite, then **turn the clickwheel like a fishing reel** to land your catch.

The loop is modelled on Animal Crossing (shadows, nibbles, strike) and Stardew Valley (catch meter), with the clickwheel as the reel.

![Title](docs/screenshots/1-title.png) ![Reeling](docs/screenshots/6-reel.png)

## How to play

1. **Aim.** Turn the wheel to move the target across the lake and press **Centre** to cast. Watch for fish shadows: a fish notices a bobber that lands near it. Landing right on top of one scares it off.
2. **Wait.** The fish swims over and nibbles. The bobber twitches 0–2 times. **Don't strike yet.**
3. **Strike.** On the real bite the bobber plunges and a **!** appears. Press **Centre** quickly. Rarer fish give you less time.
4. **Reel.** A catch meter appears on the right. Turn the wheel **clockwise** to lift the green bar, stop and it sinks, and anticlockwise pulls it down. Keep the fish icon inside the green bar to fill the progress gauge. If the gauge empties, the fish escapes.
5. **Catch.** The fish leaps out of the water on your line, so you only see what you hooked now. Each catch then shows its species, size, rarity and coins. First catches are marked **NEW!** and pay double, and bigger fish set a **RECORD!**
6. **Upgrade.** Spend coins in the **Tackle Shop** (pause menu, or tap the red tackle box in the top bar).

![Tackle shop](docs/screenshots/10-shop.png)

## Tackle shop

Every fish has a coin value. A small catch pays about 0.6× its value and a trophy pays about 1.5×. Four gear lines have five tiers each, and your current rod, reel and bobber show their tier colours on screen.

| Gear | Upgrade effect | Tiers (price) |
| --- | --- | --- |
| Rod | Bigger green catch bar (300 → 480) | Bamboo, Fiberglass (120), Graphite (450), Carbon (1400), Legend (4000) |
| Reel | Gauge fills faster while the fish is in the bar | Old, Spin (90), Baitcaster (350), Pro (1100), Golden (3200) |
| Hook | Longer strike window; from Barbed up, the gauge also drains slower | Rusty, Steel (70), Barbed (280), Circle (900), Diamond (2600) |
| Bobber | Fish notice it from farther and bite sooner; from Glow up, rare fish are more common | Cork, Red (60), Glow (240), Feather (800), Golden (2400) |

Prices and stats are in `gear_table` in `src/game.c`.

| Control | Action |
| --- | --- |
| Clickwheel | Menus and shop; aim the cast; **reel** on the catch meter |
| Centre | Start, cast, strike; hold it on the meter to reel without the wheel |
| Return | Pause menu: resume, tackle shop, options, title, quit (title screen: quit) |
| Touch | Tap the water to cast, tap to strike, hold anywhere to reel, tap ❚❚ to pause, tap the tackle box to shop |

Options: wheel speed (slow / normal / fast), hints on/off, and reset progress (press twice).

## Fish (Sunset Lake)

| Species | Rarity | Size | Value | Meter behaviour |
| --- | --- | --- | --- | --- |
| Bluegill | Common | 10–24 cm | 8 | smooth |
| Yellow Perch | Common | 12–30 cm | 10 | mixed |
| Crappie | Common | 15–32 cm | 14 | floater |
| Common Carp | Common | 35–80 cm | 24 | smooth |
| Largemouth Bass | Uncommon | 25–60 cm | 40 | mixed |
| Rainbow Trout | Uncommon | 25–65 cm | 55 | dart |
| Channel Catfish | Uncommon | 40–95 cm | 60 | sinker |
| Northern Pike | Rare | 50–120 cm | 160 | dart |
| Golden Koi | Legendary | 40–90 cm | 500 | floater |

![Fish sprites](docs/fish-sheet.png)

Rarer fish tend to hang out in deeper water (the far side of the lake). Behaviours: *smooth* drifts, *mixed* wanders, *dart* jumps around the meter, *sinker* hugs the bottom, *floater* hugs the top.

## Roadmap

- [x] **Milestone 1: core fishing.** Title screen, shadows, cast, nibbles, strike, wheel-reel catch meter, catch card, coins, saves, options, touch.
- [ ] **Milestone 2: catalogue and locations.** Many more breeds with sprites, several backgrounds (river, ocean, night, …), habitat-specific fish and a location picker.
- [ ] **Milestone 3: Fish Dex.** A Pokédex-style collection screen (silhouettes for unseen fish, best size, catch count, completion %), with rewards for finishing it.
- [x] **Gear progression.** Fish values, coins, tackle shop with rods, reels, hooks and bobbers.
- [ ] Later: sound effects and music, day/night cycle, bait.

## Adding a fish

Every species lives in [`data/species.py`](data/species.py): name, habitat, rarity, spawn weight, size range, shadow size, meter behaviour, difficulty, catch quip and sprite look.

```sh
make sprites         # paint art/fish/<id>.png for new entries (keeps hand-edited PNGs)
make sprites-force   # repaint every sprite from its parameters
make check && make   # regenerate C assets, test and build
```

Sprites face left, use transparency, and are drawn at 2–3× scale. You can hand-edit any PNG in `art/fish/`; the build picks it up. Scenes are painted by `tools/paint_scene.py` (`make scenes`). The title art is `art/title.png`.

## Install

1. Use a Q2 running Q2 Pod with SD-card game support.
2. Download `q2-fish-card-app` from a successful [GitHub Actions](https://github.com/lampsonlnguyen/q2-fish/actions/workflows/build.yml) run and extract `q2-fish.zip`.
3. Extract `q2-fish.zip` to the root of the microSD card. This creates the hidden `.fish/` folder.
4. Open **Library → Games → Fishing**.

Progress (coins, gear, catches) is saved to `.fish/state` (version 3, checksummed, written via temp file + rename). Older saves carry over.

## Build from source

```sh
sudo apt-get install -y git clang lld gcc make python3 python3-pil zip unzip file
make check         # host gameplay tests
make               # dist/q2-fish.zip
make screenshots   # docs/screenshots/*.png from the host renderer
```

## Technical notes

| Component | Implementation |
| --- | --- |
| Language | C11, freestanding MIPS32r2 static executable (no libc) |
| Display | 375 × 320 logical, rotated 32-bit framebuffer, page-flipped when available |
| Simulation | Fixed 30 Hz tick |
| Input | Q2 Pod datagrams on `/tmp/q2-fish.input.sock` (keys, wheel, touch) |
| Art | PNGs converted at build time by `tools/gen_assets.py` (palette + RLE for full screens) |

```text
data/species.py     species table (single source of truth)
art/                title, scenes, fish sprites (PNG)
tools/              sprite painter, scene painter, asset converter, icons
src/game.c          rules: menus, shadows, bites, catch meter, records
src/render.c        renderer, pixel font, UI
src/platform_q2.c   startup, framebuffer, input socket, saves
tests/              host gameplay tests and screenshot renderer
```

**Status:** builds and passes host tests; not yet validated on a physical Q2. Wheel feel (reel strength, gravity) and difficulty need tuning on hardware.

## Credits and license

Q2 MIPS startup and syscall trampoline adapted from Diamond Bond's MIT-licensed Buddy platform; see [LICENSE.txt](LICENSE.txt). Title art supplied by the author.
