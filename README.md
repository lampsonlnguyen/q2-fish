# Q2 Fishing

![Build](https://github.com/lampsonlnguyen/q2-fish/actions/workflows/build.yml/badge.svg)

A relaxing, original pixel-art fishing game for the **Shanling Q2** running **Q2 Pod**. Cast your line, wait for a bite, and use the clickwheel like a fishing reel. Keep the line tension under control to land your catch, earn coins and discover rarer fish.

Written in native C for the Q2, with no emulator, internet connection or additional firmware modifications intended.

## Features

- Animated lakeside scenery, swimming fish, water ripples and bobber.
- Clickwheel-controlled casting, hooking and reeling.
- Line tension and reeling progress meters.
- Four fish species with variable weights and encounter probabilities.
- Coins, lifetime catch count and personal weight record.
- Persistent progress saved to the microSD card.
- Pause menu with Resume, New Cast and Exit.
- Touchscreen controls and Q2 Pod application artwork.

## Title screen

Fishing starts at a dedicated title screen. Press Centre to start, or turn the wheel down to Options and press Centre to view the controls, weight record, Back and Exit. Touch the corresponding on-screen button to select it. Return on the title screen exits the application.

The supplied artwork is loaded from `.fish/title.rgb565` when present. The build automatically converts `assets/title.jpg` to the device-native asset (375 × 320, little-endian RGB565, 240,000 bytes) and packages it. The conversion preserves the original 4:3 aspect ratio with narrow horizontal bars. If the asset is missing or invalid, the game uses its built-in title screen. **The original JPEG must be added to `assets/title.jpg` before the custom artwork is included in automated builds.**

## How to play

1. Press Centre on the title screen, then turn the wheel to choose a casting position, then press Centre to cast.
2. Wait for **BITE!** and press Centre before the fish escapes.
3. Turn clockwise to reel in. Turn counterclockwise to reduce tension.
4. Keep the line from reaching maximum tension and complete the reeling meter before the fight timer expires.
5. Collect your reward, then press Centre to fish again.

| Control | Action |
| --- | --- |
| Clickwheel | Aim before casting; reel or release tension during a fight |
| Centre | Cast, hook a fish, acknowledge a result or confirm a menu item |
| Return / Back | Pause or resume |
| Touch water | Choose casting position and cast |
| Tap left / right during reeling | Release tension / reel |
| Tap Menu | Open the pause menu |

## Fish

| Species | Encounter probability | Weight range |
| --- | ---: | ---: |
| Bluegill | 50% | 150–599 g |
| Bass | 28% | 450–899 g |
| Trout | 18% | 750–1,199 g |
| Golden Koi | 4% | 1,050–1,499 g |

Higher-tier fish generally put more strain on the line and award more coins.

## Install

1. Use a Q2 running Q2 Pod with SD-card game support.
2. Open [GitHub Actions](https://github.com/lampsonlnguyen/q2-fish/actions/workflows/build.yml) and select a successful build.
3. Download the `q2-fish-card-app` artifact and extract it to obtain `q2-fish.zip`.
4. Extract the inner ZIP directly to the root of your microSD card.
5. Safely eject the card, insert it into your Q2 and reopen **Library → Games** to find Fishing.

The hidden app folder should look like this:

```text
microSD/
└── .fish/
    ├── q2app
    ├── q2-fish
    ├── icon.png
    ├── icon-40.png
    ├── pane.png
    └── LICENSE.txt
```

The game creates its own `.fish/state` save file after catches. Keep this file when updating the game to preserve your coins and statistics. On Windows, enable hidden items if you cannot see the app folder.

## Build from source

On Ubuntu or WSL:

```sh
sudo apt-get update
sudo apt-get install -y git clang lld gcc make python3 python3-pil zip unzip file
git clone https://github.com/lampsonlnguyen/q2-fish.git
cd q2-fish
make check
make
```

The installable archive is `dist/q2-fish.zip`. GitHub Actions runs the host tests, builds the MIPS executable and checks the ZIP on pushes to main and pull requests.

## Technical architecture

| Component | Implementation |
| --- | --- |
| Language | C11 |
| Target | MIPS32r2 little-endian, freestanding Linux executable |
| Display | 375 × 320 logical pixels, rotated 32-bit framebuffer |
| Simulation | Fixed 20 Hz update step |
| Input | Q2 Pod Unix datagram input socket |
| Graphics | Procedural pixel-art renderer |
| Persistence | Versioned save file with temporary-file rename |
| Network | Not required for gameplay |

```text
src/
  fish.h          Shared state and interfaces
  fish.c          Fishing rules, simulation and input
  render.c        Pixel-art scene, sprites and HUD
  platform_q2.c   Q2 startup, framebuffer, input and persistence
tests/check.c    Host gameplay and renderer smoke tests
tools/icons.py   Application icon generator
```

## Development roadmap

- [x] Core fishing mechanics and clickwheel interaction
- [x] Basic animated lakeside scene
- [x] Fish species, rewards and persistent progress
- [x] Application packaging and automated build
- [x] Title-screen navigation and custom artwork loader
- [ ] Commit the supplied title artwork to `assets/title.jpg`
- [ ] Refined layered pixel artwork, character sprites and animations
- [ ] Fish collection and personal records screen
- [ ] Rod, line and bait upgrades with a tackle shop
- [ ] Ambient audio, splashes and reel sound effects
- [ ] Additional lakes, rivers and ocean locations
- [ ] Day/night cycle and weather
- [ ] Firmware-configurable wheel sensitivity
- [ ] Physical Q2 validation and performance tuning

## Development status

This is an early playable prototype. The original prototype commit passed its GitHub Actions build. Physical-device behavior, input sensitivity, battery use and measured frame rate are not yet verified. The current procedural artwork is not the final visual concept. Audio, the equipment shop and additional locations are planned, not implemented.

## Credits and license

The Q2 MIPS startup and syscall trampoline are adapted from Diamond Bond's MIT-licensed Buddy platform. See [LICENSE.txt](LICENSE.txt) for its notice.

Built for the Q2 Pod community.
