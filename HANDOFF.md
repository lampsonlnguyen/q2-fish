# Q2 Fishing: developer handoff

For the next developer or coding agent on this repo. Read it all before your first change, then work from the code: the code wins wherever this note and the code disagree. Written at **v1.0.0** (December 2026).

---

## 1. What this is

**Q2 Fishing** (`lampsonlnguyen/q2-fish`, app id `fish`) is a pixel-art fishing game for the **Shanling Q2** digital audio player running **Q2 Pod** (custom firmware, `DiamondBond/q2-pod`, now 2.0.x). You play it with the click wheel, Centre and Return. The game mixes three influences:

- Stardew Valley's catch bar
- Animal Crossing's fish shadows, where you don't know the species until it's reeled up
- A Pokédex-style "Fishpedia" to complete

It is a freestanding static MIPS binary that draws straight to the framebuffer. It also has a small dynamically linked ALSA sound worker.

Current state:

- **v1.0.0** is the latest full release, and CI publishes it.
- The game has been run on a real Q2 (the owner found and confirmed the black-screen alpha bug there).
- Balance, wheel feel and sound levels have had little hardware play. Tuning from play is the main open work.

## 2. Working with the owner (Lam): rules that matter

| Rule | Detail |
| --- | --- |
| **One branch** | Work goes straight to `main`. Don't leave feature branches or open PRs on this repo. |
| **Not public** | "This game is never meant for public." Don't open a `sources.list` PR to the Q2 Pod App Store. Don't promote it. |
| **Releases** | Releases come from the `VERSION` file only (section 7). Bump it only when Lam asks for a release. A dashed version is a prerelease; `1.0.0` style is a full release. |
| **Controls** | Only the **wheel, Centre and Return** play the game. Play/Pause, Prev and Next belong to the music player. The exception is GAME MUSIC / ALL EFFECTS modes: there Play/Pause hands the music back. |
| **Rounded corners** | The Q2 screen has very rounded corners (~34 px radius). Anything near a corner is hidden. HUD and UI keep `SAFE_X = 26` from the sides along the top and bottom edges. |
| **Talk before redesigning** | For a new mechanic or UI change, Lam sometimes wants the plan first. For example, aiming: "talk to me first, how are you gonna implement it?" When a request is a design change and not a clear fix, propose briefly, then build. |
| **His art and taste** | `art/fish/magicalcarp.png` is Lam's own art: never redraw it. He prefers the **original chunky pixel sprites** in `art/fish/` (the cuter ones): a 16-bit redraw shipped in beta.4 to 1.0.0, he didn't like it, and the pixel set was restored after 1.0.0. The 16-bit set sits unused in `art/fish-16bit/`. Don't redraw the fish in another style without asking. `art/title.png` and `art/title-menu.png` are his title art. |
| **Explain, then one step** | He's a senior engineer (aerospace/defense, embedded). Be direct and technical. When debugging: state the likely cause, give one diagnostic, check, then continue. Don't make destructive changes without saying so. |
| **Device-first** | The real target is the Q2. Always ask how it looks and behaves on hardware. The black-screen bug passed every host test. |

Garrett is a friend who play-tests builds. Testing feedback uses `TESTING.md`.

## 3. Repository map

```
q2app                 card manifest: name=Fishing game=1 audio=2 wifi=0
VERSION               the release version; CI publishes v<VERSION> when it changes
Makefile              build, check, screenshots, docs, sounds, sprites, fish16
src/
  fish.h              the whole game state (struct fish), enums, the public game API
  game.c              rules: state machine, input, spawning, fight, shop, box, travel, catch
  fx.c                visual effects: particles, shake, flash, UI nudges (cosmetic RNG)
  daily.c             daily challenges (local-midnight reset, rewards)
  dexreward.c         Fishpedia completion rewards (12 milestones)
  clock.c             local time from the RTC + config.ini time-zone index, periods, seasons
  render.c            every screen, drawn in software into the rotated framebuffer
  assets.h            species_info, scene enum, sprite types (data comes from build/assets.c)
  platform_q2.c       Q2 entry: raw syscalls, fb mmap + pan, input socket, save, audio hand-over
  sfx.h               every sound effect and music track (X-macros), wire protocol, jingle set
  sfx_names.c         file names from sfx.h
  sfx_worker.c        q2-fish-sfx: ALSA output, socket loop (glibc + libasound, dynamic)
  mixer.c / mixer.h   the worker's mixer: effect voices, jingle queue, music streaming, crossfade
  wav.c / wav.h       WAV reader (PCM 8/16/24/32, float, mono/stereo, any rate) + resampling
  sfx_crt.c           tiny crt for the dynamic worker (__start, no init_array)
data/species.py       the 168 species (157 Fishpedia entries + 11 trash): single source of truth (append-only, see section 6)
art/fish/*.png        one sprite per species id: chunky pixel art the game uses (magicalcarp.png is Lam's)
art/fish-16bit/*.png  the 16-bit redraw from the betas, kept aside, unused
art/scene_*.png       the five location backgrounds
sound/sfx/*.wav       66 effects, 44.1 kHz mono   (replaceable, same names)
sound/music/*.wav     12 loops, 22.05 kHz mono    (replaceable, same names)
tools/
  gen_assets.py       species.py + PNGs -> build/assets.c (sprites, thumbnails, tables)
  fish16.py, fish16_specs.py, fish16_critters.py   the 16-bit toolkit (writes art/fish-16bit/, unused)
  trash_sprites.py    the trash sprites as pixel maps
  paint_scene.py      scene painter; icons.py, sprite_sheet.py, ppm2png.py, docs.py
  sound.py            writes the WAVs: soundlib.py (synth + sequencer), songs.py (12 tracks),
                      sfx_designs.py (effects)
tests/check.c         host tests (gameplay, renderer, saves-adjacent logic, sound, fx)
tests/shots.c         deterministic screenshots -> docs/screenshots/*.png
docs/                 README images (screenshots, sheets, effects.png, legendaries)
README.md, TESTING.md
```

Line counts at v1.0.0 (the pixel sprites were restored on main after 1.0.0): render.c ~2000, game.c ~1250, check.c ~950, species.py ~620.

## 4. Build, test, release

### Commands

```sh
make check          # host build of the game + tests/check.c (gcc/cc, -Werror); run before every push
make screenshots    # build/shots -> docs/screenshots/*.png (deterministic)
make docs           # README sheets from the screenshots (tools/docs.py, needs Pillow)
make                # MIPS game binary + dist/q2-fish.zip (no sound worker without SFX=1)
make SFX=1          # also the sound worker + sound/ in the zip: needs the Q2 sysroot
make sounds         # regenerate ALL WAVs (overwrites replacements!); python3 tools/sound.py NAME for one
make fish16         # redraw the unused 16-bit set in art/fish-16bit/
```

### Toolchain

**Game binary:**

- Built with `clang --target=mipsel-linux-gnu -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008 -mno-abicalls -fno-pic -G0 -ffreestanding -fno-builtin` and linked with `ld.lld`.
- It is static and freestanding: no libc and no libgcc. That rules out 64-bit division and variable 64-bit shifts.
- `memcpy`/`memset` only work where the platform file provides them. Prefer explicit loops in render code.
- Floats are fine (hard float, fp64).

**Sound worker `q2-fish-sfx`:**

- Dynamic, against the **Q2 V1.36 firmware sysroot** (glibc 2.28 + alsa-lib), with loader `/lib/ld-linux-mipsn8.so.1`.
- The sysroot lives at `~/.cache/q2/sysroot`. CI builds it from the pinned firmware zip with q2-rockbox's `mksysroot.sh` (see `.github/workflows/build.yml`).
- Locally you usually can't link the worker without that sysroot. `cc -fsyntax-only src/sfx_worker.c` plus `make check` (which compiles `mixer.c` and `wav.c` on the host) is the local check, and CI does the real link.

**Tools and environment:**

- Python tools need Pillow; `sound.py` also needs numpy and scipy.
- Some agent sandboxes have no network and no package installs.

### CI (`.github/workflows/build.yml`)

On every push to main, CI:

1. Runs `make check`.
2. Runs a syntax check of the worker.
3. Runs `make SFX=1`.
4. Verifies the zip: q2app keys, ELF types, worker links `libasound`, sound files present.
5. Uploads the artifact.
6. If `VERSION` names a new tag, publishes the release.

### Releases

1. Edit `VERSION` on main. `0.9.0-beta.10` is published as a prerelease with a "Test build" note; `1.0.0` is published as a full release and becomes latest.
2. Push. CI tags `v<VERSION>` and attaches `q2-fish.zip` (about 23 MB, mostly WAVs).
3. A tag that already exists is skipped, so each release needs a new version.

Agent sessions may be blocked from editing releases through the API (403). Hand Lam release notes to paste if he wants them.

### Install on the device

Extract the zip to the microSD root. That gives `.fish/q2-fish`, `.fish/q2-fish-sfx`, `.fish/q2app`, `.fish/sound/...`. Then open **Library → Games → Fishing**.

## 5. Platform contract (Q2 Pod card app)

### Launch and exit

- Q2 Pod reads `.fish/q2app` (`name=Fishing game=1 audio=2 wifi=0`), then forks and execs `q2-fish` in the app folder: `/mnt/mmc/.fish/`, or `/mnt/mmc/.q2/apps/fish/` once Q2 Pod 2.0.6+ has moved it (`relocatable=1`). The game finds its folder with `src/q2_app_dir_fs.h` (`Q2_APP_DIR`, else `/proc/self/exe`); never hard-code `/mnt/mmc/.fish`.
- Return held ~700 ms sends TERM (KILL after 3 s).
- Two minutes idle closes the game unless it owns the audio.

### Display

- Logical screen is **375×320 landscape**; the panel is 320×375 portrait. Pixels are written rotated: `fb[x*stride + (HEIGHT-1-y)]`.
- Double buffering is done with `FBIOPAN_DISPLAY`.
- **The X2000 display treats the top byte of each pixel as alpha; alpha 0 shows black.** `fish_render()` ends by OR-ing `0xff000000` into every pixel, and a test asserts it. Any new full-frame pass must keep pixels opaque. This was the v0.9.0-beta.5 black-screen bug.

### Input

- Datagrams arrive on `/tmp/q2-fish.input.sock`, in these forms:
  - `k d|u CODE`: key down/up. Centre 218, Return 170, Play 171, Prev 222, Next 223.
  - `w N`: wheel; 200 per turn, positive = anticlockwise.
  - `t ...`: touch, unused.
- Play, Prev and Next reach the game only while it holds the audio.

### Audio (`audio=2`)

- The game writes `game` or `music` to `/tmp/q2-fish.audio` to take or return the sound.
- While it has the sound, it runs `q2-fish-sfx` with an ALSA device argument and an optional volume.
- Q2 Pod **cannot mix** game audio over the music player today. The game can only pause the music and take over. A firmware mixing PR is **parked** until gameplay is done (Lam's call).

### Other

- **Time:** the RTC is UTC. The time zone is an index in `/mnt/data/config.ini`. `clock.c` maps it and flips seasons for southern-hemisphere zones.
- **Mono/Swap:** `/tmp/q2mono` and `/tmp/q2swap` (each holds an int). The worker re-reads them about once a second.
- **RAM:** ~128 MB total on the device, shared with the music player.

## 6. Architecture

### Game core (`game.c`, `fish.h`)

- `struct fish` holds all game state. `fish_init(seed)`, `fish_tick()` (30 Hz, `TICK_HZ`), `fish_input(g, "k d 218")` / `fish_wheel()` / `fish_back()`, and `fish_render()` are the whole API. The platform layer and tests drive the same functions.
- **States:** `ST_TITLE, ST_OPTIONS, ST_AIM, ST_CAST, ST_WAIT, ST_BITE, ST_FIGHT, ST_LANDING, ST_CAUGHT, ST_ESCAPED, ST_PAUSE, ST_SHOP, ST_TRAVEL, ST_DEX, ST_BOX, ST_DAILY, ST_EXIT`.
  - Menus remember where to return to: `back_state`, `opt_back`, `box_back`, `travel_back`.
- **Determinism:** gameplay randomness comes only from `g->rng` (xorshift).
  - Visual effects use their own `g->fx.seed`, so they can never change the game. A test plays two identical games, wiping one game's effects as it goes, and asserts that the state and RNG match throughout.
  - Keep it that way: never call `rnd(g)` from cosmetic code.
- **Sound queue:**
  - `fish_sfx(g, id)` first calls `fish_fx(g, id)`, so every sound event also triggers its visual effect, whatever the Sound setting.
  - It then queues the byte in `g->sfx_q[32]`, filtered by the sound mode. `platform_q2.c` sends the queue to the worker each frame.

### Gameplay systems

**Aiming (two steps).**

1. The wheel sets distance (`aim_dist` 0..1000), then Centre.
2. The wheel sets side (`aim_side`), then Centre casts. Return in step 2 goes back to step 1.

The aim slows to a third near a shadow and snaps (`aim_snap`) with a ring.

**Depth.**

- The hook depth runs 0..1000 (`hook_depth`), moving toward `depth_set`. The wheel in WAIT/BITE changes `depth_set`: clockwise is deeper.
- The hook sinks `6 + 3 × weight tier` per tick and rises 30.
- Species have depth zones: shallow 0–380, mid 300–720, deep 620–1000, or any.
- Reach is limited by the weight: the weight's reach in decimetres over the scene's water depth (`scene_depth_m = {6,4,30,2,3}`). Rods cap the weight tier (`rod_max_weight = {1,2,3,4,4}`).

**Gear.** There are five lines × five tiers in `gear_table`: ROD (catch bar size), REEL (reel speed), LINE (bite feel, slip), BOBBER (attraction, rarity) and WEIGHT (reach).

> **Gotcha:** the enum for LINE is still `GEAR_HOOK` (the line was once "hook"). Hooks are now a separate consumable.

Rods wear out (`rod_durability = {25,50,90,140,250}`) and are repaired in the shop.

**Hooks (consumable per strike).** Size classes come from the shadow size; 5-star legendaries are GIANT.

| Hook | Fits | Price |
| --- | --- | --- |
| BENT PIN | LIGHT only | free, infinite |
| SMALL | LIGHT–MEDIUM | 30 per 10 |
| LARGE | MEDIUM–HEAVY | 90 per 10 |
| BIG-GAME | HEAVY–GIANT | 300 per 5 |
| TREBLE | LIGHT–HEAVY, 40% chance of a second fish (never a legendary) | 900 per 3 |

A fish too big for the hook bends it (`ESC_BENT`). Running out falls back to the bent pin.

**Bait (lures, consumable per cast).** Worm, Dough, Shrimp, Spinner, Squid Jig, Big Game Plug, Golden Lure (all fish, rare boost). Species list the baits they accept in `species.py`. **Bait balls** (Bread, Chum, Golden) are thrown from the tackle box and boost spawns and rarity for a while.

**Fight.**

- A Stardew-style catch bar on a meter, where the fish has a behaviour: smooth, mixed, dart, sinker or floater. Wheel spinning reels.
- Quick-time events: Jump (press Centre in a ring window), Run (ease off or the line snaps), Sprint (reel fast) and Mash (tug-of-war).
- Results are Perfect, Good or Miss.
- Escapes: `ESC_EARLY`, `ESC_SLOW`, `ESC_LOST`, `ESC_SNAP`, `ESC_BENT`.

**Catch.**

- Value scales with size: small ~0.6×, trophy ~1.5×. A first catch pays double.
- Records are per species (`rec[]`: count, best size).
- The landing animation is followed by the catch card.

**Locations.**

- Lake, River, Sea (Coral Bay), Pond and Swamp, unlocked by species found: `scene_needs = {0, 6, 15, 0, 25}`.
- Time of day: dawn, day, dusk and night, plus seasons. Species may be limited to certain times or seasons (`ACTIVE` in `species.py`).

**Legendaries (six).**

- Ghost Koi (lake), Old Whiskers (river), Kraken (sea), Lotus Dragon (pond) and Swamp Guardian (swamp) are rarity 5.
- The Magical Carp is rarity 4, flagged `legendary`, and roams every location.
- They come only as special spawns (`pick_mythic`), one at a time, and have `weight=0` in normal spawning.
- Rarity tiers: 1 Common, 2 Uncommon, 3 Rare, 4 **Epic**, 5 **Legendary**. The Magical Carp displays as LEGENDARY with 4 stars. Moby Dick is a 4-star Epic regular sea spawn.

**Trash** (`species.py` `TRASH`, `species_info.trash`): 11 kinds (Old Boot, Rusty Can and Empty Bottle keep their old indexes 61-63; 8 more are appended at 160-167). Trash bites on any bait, has no reeling challenges, and on landing costs its value (scaled 0.8x to 1.2x by size, never taking coins below 0): `catch_coins` is negative, there's no first-catch bonus, and it skips daily challenges, the treble bonus and `g->total`. It isn't in the Fishpedia: `fish_dex_total()` (157), `fish_species_found`, `fish_habitat_found`, `fish_dex_order` and the dex rewards all skip it. In `pick_species_at`, trash weights are rescaled so trash's share is 1.25x the rare (rarity 3+) fishes' share after every boost (at least 1/16 of the fish): Lam asked that trash always show up more than rare fish, and a test checks it in every location with starter and best gear. Sound `trash.wav` (`SFX_TRASH`, not a jingle); effect: coins drop out of the counter. Sprites: `tools/trash_sprites.py` draws the 8 new ones as pixel maps.

**Shop, tackle box, travel, Fishpedia, daily challenges, Fishpedia rewards.** Each is its own state and screen; see `game.c` and `render.c`. The shop and box use the scroll-row layout (`SHOP_TOP`, `SHOP_ROW`, `SHOP_VISIBLE`).

### Rendering (`render.c`)

- All drawing is software into the rotated framebuffer through `canvas` helpers: `rect`, `blend`, `ellipse`, `ring`, `line`, `thick`, `text`, `panel`, `sprite_fit`, `mixc`, and so on. The font is built in.
- `draw_frame()` draws one screen per state. `fish_render()` wraps it with four steps:
  1. Screen shake (`shift_frame`).
  2. Top-layer particles (`fx_top`: confetti, stars, coins).
  3. Flash.
  4. The opaque pass (alpha bits).
- World-layer particles (`fx_world`: drops, bubbles, sparks, splinters) are drawn inside the scene, before the rod.
- Sprites are scaled with `sprite_fit` (caps width at 96 px, averages pixels when shrinking). Fishpedia grid thumbnails are pre-built (`thumb`).
- Reels: `draw_reel(kind, seat, rod direction, scale, angle, colour)` draws each tier as its own kind (old round reel, spinning reels below the rod, baitcaster and big-game reel on top, placed further up the rod's curve so they clear the screen edge). The shop icon reuses it.
- The UI anchor `fish_ui_anchor_x/y` (a global set by render) tells fx where the selected shop/box row's price is, for the coin pop.

### Visual effects (`fx.c`)

- A pool of `MAX_PARTS = 160` particles. Kinds: drop, bubble, confetti, star, spark, splinter and coin; coins can home into the HUD coin counter.
- Timers: `shake_t/amp`, `flash_t/col`, `legend_t` (darkening and shimmer when a legendary appears), `bent_t`, `snap_t` (line whip), `jiggle_t` (bobber), `bounce_t`/`deny_t` (selected menu row hop, or red shake), `lock_t` (padlock rattle), `coin_bump_t`.
- The mapping from sound event to effect is the `switch` in `fish_fx()`. Add a case there when you add an effect.

### Sound

- `sfx.h` holds `SFX_LIST` (66 effects) and `MUSIC_LIST` (12 tracks) as X-macros of `(ID, "file-name")`.
  - The tools, worker and tests all read names from this file. `tools/sound.py` parses it with a regex: keep the `X(ID, "name")` format.
- **Wire protocol:** one byte per event. A byte from 1 to 127 is an effect; `0x80 | track` switches music (`0x80` alone stops it).
- **Modes** (`enum sound_mode`, save order `JINGLES=0, TAKE=1, OFF=2, MUSIC=3`; Options cycles JINGLES → GAME MUSIC → ALL EFFECTS → OFF):

  | Mode | Behaviour |
  | --- | --- |
  | JINGLES (default) | Music keeps playing. Only jingles (`sfx_is_jingle()`: catch, new, record, treble, legendary catch, legendary near, daily, reward, unlock) briefly take the sound. The worker runs in `j` mode and exits 0.4 s after the last jingle. |
  | GAME MUSIC | The game holds the sound: soundtrack plus every effect. `fish_music(g)` picks the track per screen; the platform sends a music byte whenever it changes. |
  | ALL EFFECTS | Every effect, no soundtrack. |
  | OFF | Nothing. |

- **Worker** (`sfx_worker.c` + `mixer.c`):
  - Loads effect WAVs from `<dir of argv[0]>/sound/` (all at start, or lazily in jingle mode) and resamples to 44.1 kHz. It mixes 8 voices.
  - Jingles queue so two never overlap.
  - Music streams from its WAV, loops, crossfades over 0.4 s, resumes each track where it left off, and dips to 30% under a jingle.
  - Music level is 0.5 relative to effects. A soft knee limits the output.
- **Replacing sounds:** any WAV with the same name works. Tell users `make sounds` overwrites replacements.
- **Making sounds:** everything is synthesised in `tools/` (no samples):
  - `soundlib.py`: PolyBLEP oscillators, FM, Karplus-Strong, additive brass and choir, drums, reverb and echo, a seamless-loop `master()`.
  - `songs.py`: each song is chords plus note strings, where `NOTE:steps` and `|` mark bars, and each bar's length is checked.
  - `sfx_designs.py`: one function per effect.

  Nobody has listened critically to the tracks on hardware yet. Expect Lam to ask for mixing or level tweaks.

### Saves (`platform_q2.c`)

- The file is `state` in the app folder (see above), written to `state.new`, fsynced, then renamed. Each version is checked with an FNV checksum.
- **Current magic is V8** (`struct saved_v8` = `saved_v6` base + daily challenges). Loading accepts v1…v8 and migrates.
- Newer fields were packed into spare bytes to avoid a format bump:

  | Field | Location |
  | --- | --- |
  | hooks | `v6.lures[8+i]` (i = 1..4) |
  | `hook_eq` | `v6.pad[0]` |
  | hooks-era marker | `v6.pad[1] = 1` (older saves keep the starter hooks) |
  | `depth_set / 4` | `v6.pad[2]` |
  | sound mode | `v8.pad[0]` |
  | Fishpedia rewards claimed | `v8.pad[1..2]` |

- `_Static_assert`s pin the struct sizes.
- **Rules:** never reorder or delete species in `species.py` (records are by index, `MAX_SPECIES = 256`); only append. If you need more saved fields, either find spare bytes or add `SAVE_MAGIC_V9` with a migration from V8, plus a test. Never break loading of old saves: Lam and Garrett have real progress.
- Species index migrations exist (`fish_migrate_legacy_tuna`, the Balloon Fish → Magical Carp slot reuse). Copy that pattern if you ever must repurpose a slot.

## 7. Data and art pipelines

**`data/species.py`:** fields are `id, name, habitat, rarity, weight, size_cm, shadow, behavior, difficulty, value, bait, quip, look`.

Plus these overrides:

| Override | Purpose |
| --- | --- |
| `ACTIVE` | times and seasons |
| `EXTRA_HABITATS` | additional locations |
| `DEPTH` | depth-zone overrides; the default comes from behaviour: sinker → deep, floater → shallow |
| `LEGENDARIES` | the six legendaries, with asserts |

`gen_assets.py` asserts invariants:

- Legendaries have `weight = 0`.
- Rarity 5 is exactly the five location legendaries.
- Non-legendaries have `weight > 0`, except Nessy.

Adding a fish:

1. Append an entry.
2. Add `art/fish/<id>.png`.
3. `make check`.
4. Update the README catalogue tables and the Fishpedia counts in tests and README if location totals change.

**Sprites:** `art/fish/*.png` are the editable sources the game uses: small chunky pixel art, drawn at the biggest whole scale that fits (`sprite_fit` maxscale 4 on the catch card and Fishpedia detail, 3 in the landing, 2 in the Fishpedia grid; a sprite too big for a grid cell uses its smoothed thumbnail). The build crops each sprite to its alpha bounding box and makes 28×19 thumbnails. The 16-bit set in `art/fish-16bit/` (from `tools/fish16.py`) is not used; Lam preferred the pixel set.

**Scenes:** `art/scene_<habitat>.png`, painted by `tools/paint_scene.py`. Time-of-day grading is applied at render time.

**Docs:** README images come from `make screenshots && make docs`. Regenerate them when screens change, and commit the PNGs.

## 8. Tests (`tests/check.c`)

### Helpers

- `#define fish_input input` wraps input so a single Centre in AIM step 0 also confirms. This keeps old one-press-cast tests working. Set `raw_aim = 1` to test true two-step aiming.
- `ticks()`, `wait_bite()` and `fish_once()` are bot helpers. The bot rotates depth and equips the right hook.

### Coverage

- Every state and screen renders with fully opaque pixels.
- Aiming, depth, weights, hooks, bait and treble catches.
- Legendaries: six of them, one per habitat, the Carp in all five, Moby not legendary.
- Fishpedia location counts.
- Shop rows, daily challenges, Fishpedia rewards, time of day and seasons.
- Sound:
  - Every `SFX_*` id is referenced in game code.
  - Every WAV exists and parses with sane levels.
  - The WAV reader handles 8-bit stereo, 24-bit and float, and refuses junk.
  - Mixer behaviour: silence, effect, jingle queue, music fade, loop and stop, mono/swap.
  - The `fish_music()` mapping.
- Effects: they fire with sound OFF, they don't touch `g->rng`, particles die out, coins reach the counter, shake changes the frame, and gameplay is unchanged with or without effects.

### Screenshots

`tests/shots.c` stages states directly (setting fields, then `shot()`), including the `fx-*` stills. If a test or screenshot hangs after an input change, a wrapper or bot loop is probably waiting on a state that no longer occurs.

## 9. Gotchas and lessons learned

- **Alpha byte.** Pixels need alpha 0xff, or the Q2 shows black; host renders won't show it.
- **No libc in the game binary.** No `memcpy` you didn't write, no 64-bit division, no `printf`. Use loops and the existing `fmt_u` and similar helpers.
- **Corners.** Test UI placement against the corner radius, and look at the screenshots.
- **Bluetooth can't mix.** An earlier claim that it could was wrong. Without a firmware change the game cannot play over the user's music on any output. JINGLES mode is the agreed compromise.
- **`make sounds` overwrites everything in `sound/`.** Regenerate single files by name.
- **The sound worker can't be linked without the sysroot.** Rely on CI for the real build, and check the Actions run after each push (`gh api repos/lampsonlnguyen/q2-fish/actions/runs?per_page=1`).
- **`gh release edit` may be blocked** in agent sessions (GraphQL and release writes return 403). Use the REST API for reads.
- **Wheel sign.** Positive N is anticlockwise. In WAIT/BITE, clockwise goes deeper.
- **`GEAR_HOOK` means the LINE line.** Hooks are `hooks[]` / `hook_eq` / `hook_table`.
- **Stale wording.** Older text and some identifiers still say "mythic" (`pick_mythic`, `SFX_MYTHIC` → `legendary-catch.wav`, `docs/mythic*.png`). The design language is now Epic and Legendary. User-facing text should say "legendary".
- **The zip is ~23 MB** because of uncompressed WAVs. If size becomes a problem, shorten the loops or lower the rate; the format must stay WAV, since Lam wants replaceable WAVs.

## 10. Open work and ideas

### Most important

1. **Hardware tuning from play:**
   - Wheel feel (`wheel_pct = {65,100,150}`).
   - Catch-bar and QTE difficulty, rod wear rates, prices and economy pacing.
   - Effect and music levels (`MUSIC_LEVEL`, `DUCK` in `mixer.c`).
   - Frame rate during the busiest effects (a legendary catch: flash + shake + 160 particles).
2. **Listen to the soundtrack and effects on the Q2.** Fix anything harsh, too loud, or clicking at loop points. Each track is mastered to about −17 dBFS RMS.

### Parked by Lam

- The Q2 Pod firmware **audio mixing** PR (a generic capability so game audio can play over music on jack, USB and Bluetooth). Then a mode where the soundtrack is off and effects play over the user's music. Don't start it until he says.

### Nice to have

- Polish any pixel sprites Lam points out (ask first; he likes the current chunky style).
- Fishpedia detail screens for legendaries (lore), and more daily challenge kinds.
- The README still has some older "mythic" file names. `data/species.py`'s docstring rarity line is updated, but scan for leftovers.
- Optional: a per-option music volume in Options.

## 11. First steps for a new agent

1. `make check` must print `Q2 Fishing gameplay and renderer tests passed`.
2. `make screenshots` and look at a few PNGs in `docs/screenshots/`.
3. Read `src/fish.h` top to bottom, then skim `game.c` (`fish_tick`, `fish_input`, `cast`, `start_fight`, `land_catch`).
4. Before any change, check whether it touches saves, `species.py` order, corners, controls or the alpha pass (sections 2, 5, 6, 9).
5. Commit to `main` with a clear message. Watch CI. Release only when asked, by bumping `VERSION`.
