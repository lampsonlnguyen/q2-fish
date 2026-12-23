# Q2 Fishing

![Build](https://github.com/lampsonlnguyen/q2-fish/actions/workflows/build.yml/badge.svg)

A relaxing pixel-art fishing game for the **Shanling Q2** running **Q2 Pod**. Spot fish shadows, cast in front of them, wait out the nibbles, strike on the real bite, then **turn the clickwheel like a fishing reel** to land your catch. Fill the **Fishpedia** across five locations and upgrade your tackle with the coins you earn.

The waiting is modelled on Animal Crossing: you see only shadows, in AC's sizes from tiny to huge, plus narrow eels and fins cutting the surface. You don't know what you've hooked until it leaps out of the water. The reeling is modelled on Stardew Valley's catch meter, driven by the wheel.

![Q2 Fishing title screen — Start selected](docs/screenshots/01-title.png)

### Title menu

**Start** is the larger primary button; **Options** is the smaller secondary button. Turn the clickwheel up or down to highlight either and press Centre to select. Start opens Travel; Options opens the existing settings menu. The selected button is highlighted in gold.

The title artwork features a fishing reel shaped like the letter Q, with the Q2 clickwheel on its face and the crank forming the Q's tail. The approved image is stored at `art/title-menu.png` (375 × 320) and compiled into the game. The title preview above uses the same native-resolution artwork. Run `make screenshots` to regenerate the title captures, including the Options-selected state.

## Controls

Only the clickwheel and the two centre buttons play the game. Play/Pause and the side buttons belong to your music (see [Sound](#sound)).

| Button | Action |
| --- | --- |
| Clickwheel | Move up/down on the title menu; other menus; aim the cast; **reel** on the catch meter (clockwise lifts the bar) |
| Centre | Start, set the cast distance then cast, strike, select, buy |
| Return | Pause menu (Resume, Daily Challenges, Tackle Box, Fishpedia, Tackle Shop, Travel, Options, Title screen); back out of a screen; quit from the title |
| Play/Pause, Previous, Next | Your music, as everywhere on Q2 Pod. With Sound on GAME MUSIC or ALL EFFECTS they reach the game: then Play/Pause gives the music back |

Touch is not used.

## How to play

![A round of fishing](docs/gameplay.png)

1. **Pick a spot.** Start opens **Travel**. Sunset Lake and Lily Pond are open; Pine River opens at 6 unique catches, Coral Bay at 15 and Cypress Swamp at 25.
2. **Aim**, in two turns over the whole water. Turn the wheel to set **how far** (a dashed line moves out from the shore; clockwise is farther) and press **Centre**; then turn to slide the target **left or right** and press **Centre** to cast. Return goes back to the distance. The target slows down over a fish shadow and rings it, so it is easy to stop on one. Cast near a shadow, not on it: landing right on top scares it off. The last spot is kept, so Centre twice casts there again.
3. **Set the depth.** The hook sinks to the depth you last used (the **DEPTH** gauge on the right). Turn the wheel **anticlockwise to let line out** (deeper) or **clockwise to reel up** (shallower). Fish keep to their depth: shallow, mid-water or deep, and a deeper shadow looks fainter. The gauge's blips show each fish's depth like a fish finder; the red line is as deep as your weight can go.
4. **Wait.** A fish at your hook's depth swims over and nibbles (the bobber twitches). **Don't strike yet.** Move the hook out of its depth and it swims off.
5. **Strike.** On the real bite the bobber plunges and a **!** appears. Press **Centre** quickly.
6. **Reel.** Keep the fish icon inside the green bar by turning the wheel clockwise (stop and the bar sinks). Every few seconds the fish fights back with a challenge (below). The species stays hidden until you land it.
7. **Catch.** The fish leaps out on your line, then the card shows its name, size, rarity and coins. **NEW!** catches pay double.
8. **Stock up and upgrade** in the **Tackle Shop**: lures, bait balls, repairs and better gear. Equip in the **Tackle Box** and track your collection in the **Fishpedia**.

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

## Trash

Not everything on the end of your line is a fish. **Trash costs you coins**: hauling it in means paying to get rid of it, from 8 coins for an Old Sock to 90 for a Shopping Cart (a little more for a bigger one; your coins never go below 0). Trash snags on any bait, drags in without any reeling challenges, uses up the hook and bait like a fish, and never counts for the Fishpedia, unlocking places, daily challenges or rewards.

**There is always more trash about than rare fish.** The game sets trash's share of the spawns from the rare fish's share (1.25 times it, after every lure, bobber and bait-ball boost), so better gear finds more rare fish *and* more trash. With starter gear about 6 to 10% of shadows are trash; with the best gear, 13 to 26%. Its shadow looks like a fish's until it's reeled up.

| Trash | Where | Costs |
| --- | --- | ---: |
| Old Sock | lake, river, pond, swamp | 8 |
| Soggy Newspaper | lake, pond, swamp | 8 |
| Rusty Can | everywhere | 10 |
| Plastic Bag | everywhere | 12 |
| Empty Bottle | lake, river, sea, pond | 15 |
| Old Boot | everywhere | 25 |
| Broken Umbrella | lake, river, pond | 30 |
| Rusty Bucket | lake, sea, pond, swamp | 35 |
| Tangled Net | river, sea | 45 |
| Old Tire | lake, river, sea, swamp | 60 |
| Shopping Cart | lake, river | 90 |

Old Boot, Rusty Can and Empty Bottle used to be 1-coin Fishpedia entries; older saves keep their catch counts, but they no longer count as found.

![Trash on the catch card](docs/screenshots/22c-trash.png)

## Locations

Five locations: Sunset Lake, Pine River, Coral Bay, Lily Pond and Cypress Swamp. Lily Pond is open immediately; Cypress Swamp unlocks at 25 unique catches. 157 Fishpedia entries (156 creatures and kelp), plus 11 kinds of trash, with capacity for 256. Shared catches have one Fishpedia record across eligible habitats. New catches include betta, guppy, molly, alligator, water snake, bullfrog, crayfish and mangrove snapper. Creature sprites are committed editable PNGs; scene art can still be generated at build time. Saves from older versions carry over; any retired Yellowfin Tuna records merge into Tuna, leaving Nessy undiscovered.

Each location has its own painted scene and its own fish.

![Location backgrounds](docs/scenes.png)

In play:

![Locations in play](docs/locations.png)

## Time of day and seasons

The game follows the Q2's clock and time zone (the same local time as the daily challenges). Each location is painted for **dawn** (5–8), **day** (8–17), **dusk** (17–20) and **night** (20–5), and the bar under the HUD shows the time of day and the season. Seasons are spring (Mar–May), summer (Jun–Aug), autumn (Sep–Nov) and winter (Dec–Feb), flipped when the Q2's time zone is south of the equator (Sydney, Auckland, Buenos Aires…).

| Dawn | Day | Dusk | Night |
| --- | --- | --- | --- |
| ![Dawn](docs/screenshots/26-dawn.png) | ![Day](docs/screenshots/27-day.png) | ![Dusk](docs/screenshots/28-dusk.png) | ![Night](docs/screenshots/29-night.png) |

About 80 fish keep hours or seasons, loosely after the real animals: catfish, eels, crayfish, lobsters, octopus and the Nautilus feed at night; reef fish, turtles and penguins come out by day; pike, otters, platypus and Nessy show up at dawn and dusk; salmon run in autumn, tadpoles appear in spring, walrus, narwhal and King Crab in winter. Every location always has at least five common fish about. The catalogue's **When** column and the Fishpedia show when each fish is around (green while it is about right now). Daily challenges only ask for fish that are about all day and in season. Mythic fish come at any time.

![Fishpedia showing when a fish is about](docs/screenshots/30-fishpedia-when.png)

## Catch catalogue (157 Fishpedia entries)

Shadow size hints at the fish: a tiny shadow might be a Bitterling or a Killifish, a fin means a shark or an Ocean Sunfish. Rarer fish favour deeper water (cast farther out). **Every fish only bites on certain baits** (last column): with no lure only common fish bite, and the Golden Lure works on everything. Caught fish show their baits in the Fishpedia.

**Sunset Lake** (15)

| Fish | Shadow | Size | Rarity | Value | Bites on | When |
| --- | --- | --- | --- | --- | --- | --- |
| Bluegill | Small | 10–24 cm | Common | 8 | no lure, worm | any time |
| Yellow Perch | Small | 12–30 cm | Common | 10 | no lure, worm, spinner | any time |
| Crappie | Medium | 15–32 cm | Common | 14 | worm, spinner | any time |
| Common Carp | Large | 35–80 cm | Common | 24 | no lure, dough | any time |
| Largemouth Bass | Large | 25–60 cm | Uncommon | 40 | worm, spinner | any time |
| Golden Koi | Large | 40–90 cm | Epic | 500 | dough | any time |
| Bitterling | Tiny | 4–9 cm | Common | 9 | no lure, worm | any time |
| Goldfish | Tiny | 5–15 cm | Uncommon | 13 | no lure, dough | any time |
| Pop-eyed Goldfish | Tiny | 8–16 cm | Rare | 130 | dough, worm | any time |
| Ranchu Goldfish | Small | 10–20 cm | Rare | 450 | dough | any time |
| Crucian Carp | Small | 15–35 cm | Common | 16 | no lure, dough, worm | any time |
| Killifish | Tiny | 2–5 cm | Uncommon | 30 | no lure, worm | any time |
| Giant Snakehead | Very large | 50–100 cm | Rare | 550 | spinner | dawn, dusk · spring, summer, autumn |
| Magical Carp | Large | 35–65 cm | **Legendary** (4★, every location) | 2500 | worm dough shrimp | any time |
| Pond Turtle | Medium | 15–35 cm | Uncommon | 130 | worm, dough | day · spring, summer, autumn |

**Pine River** (18)

| Fish | Shadow | Size | Rarity | Value | Bites on | When |
| --- | --- | --- | --- | --- | --- | --- |
| Rainbow Trout | Medium | 25–65 cm | Uncommon | 55 | worm, spinner | any time · autumn, winter, spring |
| Channel Catfish | Large | 40–95 cm | Uncommon | 60 | dough, worm | dusk, night |
| Northern Pike | Very large | 50–120 cm | Rare | 160 | spinner | dawn, dusk · autumn, winter, spring |
| Pale Chub | Tiny | 8–15 cm | Common | 20 | no lure, worm | any time |
| Dace | Medium | 12–25 cm | Common | 24 | no lure, worm | any time |
| Loach | Small | 10–25 cm | Common | 40 | worm, dough | any time |
| Freshwater Goby | Small | 5–12 cm | Common | 40 | no lure, worm | any time |
| Cherry Salmon | Medium | 25–50 cm | Uncommon | 100 | worm, spinner | any time · spring, summer |
| Char | Medium | 30–60 cm | Rare | 380 | spinner | any time · autumn, winter |
| Golden Trout | Medium | 30–60 cm | Epic | 1500 | spinner | dawn, day · spring |
| Salmon | Large | 60–100 cm | Uncommon | 70 | spinner, shrimp | any time · autumn |
| King Salmon | Huge | 80–150 cm | Rare | 180 | spinner, big game | any time · summer, autumn |
| Piranha | Small | 15–30 cm | Rare | 250 | spinner | any time · summer |
| Angelfish | Small | 8–15 cm | Uncommon | 300 | worm | any time |
| Arowana | Large | 50–100 cm | Epic | 1000 | spinner | any time · summer, autumn |
| Sturgeon | Huge | 100–250 cm | Rare | 1000 | dough, big game | dawn, dusk, night |
| Gar | Huge | 100–200 cm | Rare | 600 | spinner, big game | dawn, day, dusk |
| Dorado | Very large | 50–100 cm | Epic | 1500 | spinner | day · summer |

**Coral Bay** (24)

| Fish | Shadow | Size | Rarity | Value | Bites on | When |
| --- | --- | --- | --- | --- | --- | --- |
| Anchovy | Small | 8–20 cm | Common | 20 | no lure, shrimp | any time |
| Horse Mackerel | Small | 15–35 cm | Common | 15 | no lure, shrimp, jig | any time · spring, summer, autumn |
| Clownfish | Tiny | 6–11 cm | Uncommon | 65 | shrimp | dawn, day |
| Seahorse | Tiny | 5–15 cm | Uncommon | 110 | shrimp | day |
| Butterfly Fish | Small | 10–20 cm | Uncommon | 100 | shrimp | day |
| Surgeonfish | Small | 15–30 cm | Uncommon | 100 | shrimp | day |
| Puffer Fish | Medium | 15–40 cm | Uncommon | 250 | shrimp, jig | any time |
| Sea Bass | Very large | 40–100 cm | Common | 40 | no lure, shrimp, jig | any time |
| Red Snapper | Large | 30–80 cm | Uncommon | 300 | shrimp, jig | any time |
| Olive Flounder | Very large | 30–80 cm | Common | 80 | shrimp, jig | any time |
| Squid | Medium | 20–50 cm | Common | 50 | jig | dusk, night |
| Moray Eel | Narrow | 60–150 cm | Rare | 200 | jig | dusk, night |
| Ribbon Eel | Narrow | 70–130 cm | Uncommon | 60 | shrimp | any time |
| Tuna | Huge | 100–250 cm | Rare | 700 | jig, big game | dawn, day · summer, autumn |
| Blue Marlin | Huge | 150–400 cm | Epic | 1000 | big game | dawn, day · summer |
| Ocean Sunfish | Fin | 100–300 cm | Rare | 400 | jig, big game | day · summer |
| Hammerhead Shark | Fin | 200–400 cm | Rare | 800 | big game | any time · summer |
| Great White Shark | Fin | 300–600 cm | Epic | 1500 | big game | any time · autumn |
| Oarfish | Huge | 300–800 cm | Epic | 900 | big game | night · winter |
| Blue Tang | Small | 12–30 cm | Uncommon | 110 | shrimp | day |
| Red Crab | Small | 8–22 cm | Uncommon | 125 | shrimp, jig | any time |
| Moon Jellyfish | Medium | 12–40 cm | Uncommon | 90 | no lure, shrimp | dusk, night · summer, autumn |
| Starfish | Small | 8–24 cm | Common | 35 | no lure, shrimp | any time |
| Kelp | Medium | 20–80 cm | Common | 4 | no lure, jig | any time |

Kelp can be hooked too. Trash is no longer a catch: see [Trash](#trash).


### Additional aquatic animals (40 new entries)

Shared habitats use a single Fishpedia record. Mammals, reptiles and birds are fantasy collect-and-release encounters, not realistic angling targets. Values, rarity, size ranges and lure compatibility are game balance settings.

| Catch | Locations | Rarity | Coins | Bait |
| --- | --- | --- | ---: | --- |
| Tadpole | pond, swamp | Common | 8 | plain worm |
| Tree Frog | pond, swamp | Uncommon | 70 | worm |
| Common Toad | pond, swamp | Common | 32 | plain worm |
| Pond Snail | pond, lake, swamp | Common | 9 | plain dough |
| Ramshorn Snail | pond, lake | Uncommon | 30 | dough |
| Freshwater Shrimp | pond, river, swamp | Common | 22 | plain worm shrimp |
| Freshwater Clam | pond, river, lake | Common | 18 | plain dough |
| Freshwater Mussel | river, lake, pond | Uncommon | 55 | dough |
| Axolotl | pond, lake | Rare | 350 | worm shrimp |
| Newt | pond, swamp | Uncommon | 85 | worm |
| Red-eared Slider | pond, lake, swamp | Uncommon | 125 | worm dough |
| Platypus | river, pond | Epic | 1200 | shrimp spinner |
| River Otter | river, lake, swamp | Rare | 600 | spinner shrimp |
| Nile Crocodile | swamp, river | Epic | 2500 | biggame |
| Hippopotamus | swamp, river | Epic | 3000 | biggame |
| Spectacled Caiman | swamp, river | Rare | 850 | biggame |
| Mudpuppy | lake, river, swamp | Uncommon | 115 | worm shrimp |
| Electric Eel | river, swamp | Epic | 1800 | biggame spinner |
| Freshwater Eel | river, lake, swamp | Rare | 300 | worm spinner |
| Mudskipper | swamp, sea | Uncommon | 110 | worm shrimp |
| Bottlenose Dolphin | sea | Epic | 1700 | biggame |
| Orca | sea | Epic | 4500 | biggame |
| Common Octopus | sea | Uncommon | 230 | jig shrimp |
| Giant Pacific Octopus | sea | Epic | 2500 | jig biggame |
| Pink Shrimp | sea | Common | 25 | plain shrimp |
| American Lobster | sea | Rare | 450 | shrimp jig |
| Oyster | sea | Uncommon | 65 | plain shrimp |
| Hard Clam | sea | Common | 25 | plain shrimp |
| Harbor Seal | sea | Rare | 700 | biggame |
| Little Penguin | sea | Rare | 550 | shrimp jig |
| Nessy | lake | Epic | 2800 | biggame |
| Sea Otter | sea | Rare | 800 | shrimp jig |
| Banded Sea Snake | sea | Rare | 500 | jig shrimp |
| Conger Eel | sea | Rare | 550 | jig biggame |
| Mantis Shrimp | sea | Rare | 380 | shrimp jig |
| Scallop | sea | Uncommon | 90 | plain shrimp |
| Green Sea Turtle | sea | Rare | 600 | shrimp jig |
| Walrus | sea | Epic | 2500 | biggame |
| Manatee | sea, swamp | Epic | 1900 | biggame |
| Narwhal | sea | Epic | 2900 | biggame |


### Freshwater and marine expansion (32 new entries)

| Catch | Locations | Rarity | Coins | Bait |
| --- | --- | --- | ---: | --- |
| Red Swamp Crawfish | swamp, pond, river | Uncommon | 70 | worm shrimp |
| Signal Crayfish | river, lake | Uncommon | 75 | worm shrimp |
| Blue Crayfish | swamp, pond | Rare | 250 | worm shrimp |
| Fathead Minnow | pond, lake, river | Common | 10 | plain worm |
| White Cloud Minnow | pond, river | Uncommon | 35 | plain worm |
| Cherry Barb | pond | Uncommon | 40 | worm |
| Harlequin Rasbora | pond, swamp | Uncommon | 40 | worm |
| Japanese Ricefish | pond, swamp | Common | 12 | plain worm |
| Glass Catfish | pond, river | Rare | 160 | worm shrimp |
| Hillstream Loach | river | Uncommon | 85 | worm dough |
| Mud Crab | swamp, sea | Rare | 240 | shrimp jig |
| Fiddler Crab | swamp, sea | Common | 22 | plain shrimp |
| Blue Crab | river, swamp, sea | Uncommon | 120 | shrimp jig |
| Hermit Crab | sea | Common | 30 | plain shrimp |
| Red King Crab | sea | Epic | 1800 | jig biggame |
| Spiny Lobster | sea | Rare | 400 | shrimp jig |
| Horseshoe Crab | sea | Rare | 320 | shrimp jig |
| Krill | sea | Common | 9 | plain shrimp |
| Cherry Shrimp | pond | Uncommon | 35 | plain worm |
| Bamboo Shrimp | river, pond | Uncommon | 65 | worm shrimp |
| Sea Cucumber | sea | Common | 32 | plain shrimp |
| Sea Urchin | sea | Uncommon | 95 | shrimp jig |
| Sand Dollar | sea | Common | 15 | plain shrimp |
| Sea Slug | sea | Rare | 180 | shrimp |
| Abalone | sea | Rare | 230 | shrimp jig |
| Queen Conch | sea | Uncommon | 110 | shrimp |
| Cuttlefish | sea | Rare | 300 | jig shrimp |
| Chambered Nautilus | sea | Epic | 850 | jig shrimp |
| Stingray | sea, river | Rare | 540 | shrimp jig |
| Manta Ray | sea | Epic | 2300 | biggame |
| Giant Salamander | river | Epic | 1200 | worm biggame |
| Greater Siren | swamp, pond | Rare | 310 | worm shrimp |

Magical Carp replaces Balloon Fish at the same save index, retaining catch counts and size records. It is the roaming legendary (see below).

### Nessy, the lake monster

**Nessy** is exclusive to Sunset Lake: a four-star epic catch with a massive shadow, 4–8 m length, a base reward of 2,800 coins, and Big Game Plug or Golden Lure compatibility. Nessy is the rarest encounter in Sunset Lake, despite its four-star Legendary label: its special roll is 1 in 10,000 eligible spawn attempts (0.01%), after the normal mythic roll, versus Ghost Koi's 4 in 1,000 base roll (0.4%). Mythic-boosting lures and bait balls also multiply Nessy's special roll, up to 9 in 10,000 (0.09%). Only one Nessy shadow may exist at a time. Nessy replaces the redundant Yellowfin Tuna entry; the existing Tuna remains in the catalogue.

### Legendaries

Six legendaries: one five-star legendary for each location, and the **Magical Carp**, a four-star legendary that can turn up **anywhere**. They come as special spawns, one at a time: a glinting golden shadow. Landing one plays the legendary fanfare. They're the hardest fights in the game; a Golden Lure and a Golden Ball each make them about three times more likely. The five-stars swim at any depth and need Big-Game Hooks. The Magical Carp is about as likely as each location's five-star, so it is the one you will meet most.

| Legendary | Stars | Where | Size | Value | Bites on |
| --- | --- | --- | --- | --- | --- |
| Ghost Koi | ★★★★★ | Sunset Lake | 80–120 cm | 3000 | dough, golden |
| Old Whiskers | ★★★★★ | Pine River | 250–400 cm | 4000 | dough, big game, golden |
| Kraken | ★★★★★ | Coral Bay | 800–1500 cm | 6000 | jig, big game, golden |
| Lotus Dragon | ★★★★★ | Lily Pond | 90–220 cm | 4000 | spinner, big game, golden |
| Swamp Guardian | ★★★★★ | Cypress Swamp | 250–600 cm | 7000 | big game, golden |
| Magical Carp | ★★★★ | every location | 35–65 cm | 2500 | worm, dough, shrimp, golden |

Rarity tiers: Common ★, Uncommon ★★, Rare ★★★, Epic ★★★★, Legendary ★★★★★ (and the Magical Carp). **Moby Dick** is now an epic: a rare 4-star whale of Coral Bay's deep water (5000 coins, big game, Deep-Sea Lead to reach it).

![The six legendaries](docs/mythic-fish.png)
![Legendary shadow and catches](docs/mythic.png)

Every sprite, the 157 Fishpedia entries and the 11 trash items (refresh with `make sprites`):

![Fish sprites](docs/fish-sheet.png)

## Menus

![Title, travel, pause, Fishpedia and shop](docs/menus.png)

## Fishpedia

All fish in a grid, grouped by location. Fish you've caught show in colour with their longest size, catch count, value and catch line. Fish you haven't caught show as a silhouette with where to look and their shadow size. Centre opens the [rewards](#fishpedia-rewards) list.

## Fishpedia rewards

Filling in the Fishpedia pays. Press **Centre** in the Fishpedia to see the rewards and how close each one is; Return goes back to the fish. A reward is paid the moment it is earned, with a banner, and a save from before this feature gets what it had already earned when the game starts.

| Reward | Earned by | Pays |
| --- | --- | --- |
| Sunset Lake page | every Sunset Lake fish (16) | 1,500 coins, 1 Golden Lure |
| Lily Pond page | every Lily Pond fish (28) | 2,000 coins, 1 Golden Ball |
| Pine River page | every Pine River fish (29) | 3,000 coins, 1 Golden Lure, 1 Golden Ball |
| Cypress Swamp page | every Cypress Swamp fish (20) | 4,000 coins, 2 Golden Lures, 1 Golden Ball |
| Coral Bay page | every Coral Bay fish (60) | 6,000 coins, 2 Golden Lures, 2 Golden Balls |
| 25 / 50 / 75 species | species found | 500 / 1,500 (+1 Golden Ball) / 3,000 (+1 Golden Lure, +1 Golden Ball) coins |
| 100 / 125 / 150 species | species found | 6,000 / 10,000 / 20,000 coins, with Golden Lures and Balls |
| Complete Fishpedia | all 157 entries, legendaries and Nessy included | 50,000 coins, 5 Golden Lures, 5 Golden Balls, and the Master Angler crown in the Fishpedia |

A location's page counts the fish listed under it in the Fishpedia, leaving out the legendaries and Nessy (they only arrive as special spawns); the complete Fishpedia needs them too.

| Rewards list | Reward banner |
| --- | --- |
| ![Fishpedia rewards](docs/screenshots/31-fishpedia-rewards.png) | ![Reward banner](docs/screenshots/32-fishpedia-reward-banner.png) |

## Tackle shop

![The five rods](docs/rods.png)

Each reel is its own kind and turns with the wheel: the Old Reel is a vintage round reel whose drum spins, the Spin and Pro reels are spinning reels hanging under the rod (bail, line on the spool, crank), the Baitcaster sits on top with a star drag and two paddles, and the Golden Reel is a big-game reel on top with a lever drag.

![The five reels](docs/reels.png)

| Gear | Upgrade effect | Tiers (price) |
| --- | --- | --- |
| Rod | Bigger green catch bar (300 → 480) | Bamboo, Fiberglass (120), Graphite (450), Carbon (1400), Legend (4000) |
| Reel | Gauge fills faster while the fish is in the bar | Old, Spin (90), Baitcaster (350), Pro (1100), Golden (3200) |
| Line | Longer strike window (you feel the bite sooner); from Braided up, the gauge also drains slower | Old Mono, Mono (70), Braided (280), Fluoro (900), Kevlar (2600) |
| Bobber | Fish notice it from farther and bite sooner; from Glow up, rare fish are more common | Cork, Red (60), Glow (240), Feather (800), Golden (2400) |
| Weight | How deep the hook can go: 2, 3, 6, 15 and 30 m | Split Shot, Egg Sinker (100), Bank Sinker (450), Pyramid Sinker (1600), Deep-Sea Lead (5200) |

**Weights and depth.** The water is 2 m deep in Lily Pond, 3 m in Cypress Swamp, 4 m in Pine River, 6 m in Sunset Lake and 30 m in Coral Bay, so the starter split shot reaches the whole pond but only the top third of the lake, and the bay's deep water needs the Deep-Sea Lead. **Each rod carries only so heavy a weight**: Bamboo up to the Egg Sinker, Fiberglass the Bank Sinker, Graphite the Pyramid Sinker, Carbon and Legend the Deep-Sea Lead. The shop says ROD TOO LIGHT until your rod can take the next one.

### Hooks (one per strike)

| Hook | Price | Fits |
| --- | --- | --- |
| Bent Pin | free, endless | light fish only |
| Small Hooks | 30 for 10 | light and medium fish |
| Large Hooks | 90 for 10 | medium and heavy fish |
| Big-Game Hooks | 300 for 5 | heavy fish, giants and every five-star legendary |
| Treble Hooks | 900 for 3 | light to heavy fish; 40% of catches bring up a second fish |

**Every strike uses a hook**, landed or not. A fish too heavy for the hook **bends it** and gets away; a fish too small for it won't take it. The shadow's size tells you which hook to put on, and the Fishpedia shows each fish's depth and weight class. Out of hooks, you're back to the bent pin. You start with 10 small hooks; pick the hook in the **Tackle Box**.

Each rod looks like its material: Bamboo is split cane with nodes and red silk wraps; Fiberglass is chunky translucent amber glass with white wraps; Graphite is slim matte charcoal with gold-trimmed wraps; Carbon shows the woven carbon-fibre pattern with red wraps and a black foam split grip; Legend is polished metallic blue with gold wraps, gold guides and a glowing tip.

**Rods wear out.** Every fight costs a rod durability: one point, more for big fish, failed runs and a snapped line. Better rods last longer: Bamboo 25, Fiberglass 50, Graphite 90, Carbon 140, Legend 250. A broken rod still fishes, but like a stick (small catch bar), until you **repair** it in the shop (5 / 40 / 120 / 350 / 900 coins). The bar in the top-right corner shows what's left.

### Lures and bait balls (one-time use)

| Lure | Price | Works on | Rare-fish boost |
| --- | --- | --- | --- |
| Worm | 4 | small lake and river fish | – |
| Dough Ball | 6 | carp, catfish, goldfish, sturgeon | – |
| Shrimp | 10 | small sea fish | +10% |
| Spinner | 25 | bass, trout, pike, salmon, piranha... | +25% |
| Squid Jig | 40 | sea predators | +30% |
| Big Game Plug | 120 | tuna, marlin, sharks, oarfish | +40%, legendary ×2 |
| Golden Lure | 300 | every fish | +150%, legendary ×3 |

**Every cast uses one bait**, whether a fish bites or not, so choose before you cast. Run out and you're back to a bare hook (common fish only). You start with 5 worms.

| Bait ball | Price | Effect for 90 seconds |
| --- | --- | --- |
| Bread Ball | 15 | more fish in the water, faster bites |
| Chum Ball | 40 | the same, plus +50% rare fish |
| Golden Ball | 250 | the same, plus +150% rare fish, legendary ×3 |

Bait balls are **used up when thrown**. Equip lures and throw bait balls from the **Tackle Box** (pause menu). The top bar shows your lure, how many are left, and the bait ball timer.

![Lures, bait balls and the tackle box](docs/items.png)

A catch pays its fish's value, 0.6× for a small one up to 1.5× for a trophy. Prices and stats are in `gear_table` in `src/game.c`.

## Daily challenges

Every day brings three new challenges, picked from your local date and only for the locations you've unlocked. They're the same if you restart the game that day. For example:

- Catch 4 fish at Pine River
- Catch a Bluegill / catch 2 of a kind
- Catch 4 different kinds of fish
- Catch a fish with a large shadow
- Land a fish over 60 cm
- Get 3 Perfects while reeling
- Earn 300 coins from catches
- Catch 2 uncommon or rarer fish
- Catch 3 fish on a Spinner

Each challenge pays the moment it's done, with a banner under the top bar. Rewards are coins about half the time; otherwise lures (sometimes a Golden Lure), bait balls or a free rod repair. Finish all three for a bonus that rotates by day: a Golden Lure, a Golden Ball or 500 coins. **Pause → Daily Challenges** shows progress, rewards and the time until the next set. The pause menu marks how many are still open.

New challenges arrive at your local midnight. The Q2's clock runs in UTC and Q2 Pod saves your time zone as an index (`TIMEZONE=` in `/mnt/data/config.ini`). `src/clock.c` maps that index to its offset, with US, European, Australian and New Zealand daylight saving, so set the time zone and clock in the Q2's settings. If the clock was never set, challenges still change once a day, just not at midnight.

![Daily challenges](docs/daily.png)

## Effects

Every sound has a picture too, whatever the Sound setting:

- **Water**: droplets fly up when the bobber lands, on a nibble and a bite, at the strike, when a fish jumps or leaps out, and when one gets away; the hook trails bubbles as it sinks or rises
- **Screen shake**: the strike, a snapped line, a broken rod (splinters fly), a missed challenge, line strain, a legendary landed
- **Celebrations**: confetti for a new species, a new record, a reward or a new location; a star burst on Perfect; a gold burst and flash for a legendary; coins fly from the catch card into your coin counter
- **Trouble**: the snapped line whips back and falls slack; a bent hook glints; the bobber jiggles when the hook can't go deeper
- **A legendary shows up**: the water darkens and a band of light runs across it
- **Menus**: the selected row hops as you move; it shakes red when you can't afford something or can't do it; coins pop out of the price when you buy; a locked place's padlock rattles

The effects have their own random numbers, so they never change how the game plays (a test checks this).

![Effects](docs/effects.png)

## Sound

Fishing has its own soundtrack (12 loops) and 66 sound effects, one for every action: aiming ticks and the lock-on ping, the cast, the plop, line out and line in as you set the depth, the hook settling, nibbles and the bite, the strike, reel clicks, line strain, each fight challenge (leap, run, reel now, tug-of-war), the leap out of the water, jingles for a catch, a new entry, a new record, a treble bonus, a legendary, a reward and a new location, and every shop, tackle box, travel and menu action.

Every sound is a WAV file in [`sound/`](sound/) and on the card in `.fish/sound/`, so any of them can be replaced: drop in your own WAV with the same name (8, 16, 24 or 32-bit PCM or 32-bit float, mono or stereo, any sample rate; effects up to a minute). Nothing needs rebuilding.

| Music (`sound/music/`) | Plays |
| --- | --- |
| `title.wav` | title screen and its Options |
| `sunset-lake.wav`, `pine-river.wav`, `coral-bay.wav`, `lily-pond.wav`, `cypress-swamp.wav` | fishing at each location by day |
| `night.wav` | fishing anywhere at night |
| `fight.wav` | reeling a fish in |
| `legendary-fight.wav` | reeling a legendary in |
| `tackle-shop.wav`, `fishpedia.wav`, `travel-map.wav` | those screens |

The pause menu, tackle box and daily challenges keep the track that was playing. Each track picks up where it left off when you come back to it, crossfades on a change, loops at its end, and dips under a jingle. The effects' names are listed in [`src/sfx.h`](src/sfx.h) with when each plays.

| Options → Sound | What happens |
| --- | --- |
| **JINGLES** (default) | Your music keeps playing and Play/Pause/Prev/Next keep controlling it. For the big moments (a catch, a new Fishpedia entry, a record, a legendary showing up or landed, a daily challenge, a reward, a new location) the game takes the sound, plays the jingle and gives it straight back: the music pauses for a second or two and carries on from where it was. Other effects are skipped. |
| **GAME MUSIC** | The game keeps the sound and plays its soundtrack and every effect. Your music pauses; Play/Pause brings it back and switches to JINGLES. |
| **ALL EFFECTS** | Every effect, no soundtrack. Your music pauses; Play/Pause brings it back and switches to JINGLES. |
| **OFF** | No sound; your music is never touched. |

JINGLES, GAME MUSIC and ALL EFFECTS need a Q2 Pod with the `audio2` capability; on older firmware Options says so and the game stays silent. Leaving the game always gives the sound back.

Why not effects over the music? The music player holds the output (jack, Bluetooth or USB), and none of them takes a second stream, so a game can only play by pausing the music. JINGLES does what QUIIZ does for its cues, but only for the few moments worth the pause.

How it works: `q2app` has `audio=2`, so the game starts without the sound. To play, the game writes `game` to `/tmp/q2-fish.audio`; Q2 Pod pauses the music and answers with the output device (and the volume on Bluetooth/USB). The game then starts `.fish/q2-fish-sfx`, a small worker linked against the Q2's own glibc and alsa-lib, and sends it one byte per effect (and one per music change) over a socket. The worker loads the effects' WAVs into memory, streams the music from its WAV, and mixes up to eight effects and two tracks (for the crossfade) at a time, resampled to 44.1 kHz; jingles queue so two never play over each other. In GAME MUSIC and ALL EFFECTS it runs until the game closes the socket; in JINGLES (`jFD`) it exits 0.4 s after the last jingle, and any jingle that comes while the game is asking or playing joins it. The game then writes `music`, and Q2 Pod resumes the music from its place. The worker and its mixer are written from scratch against Q2 Pod's documented contract (`docs/internals.md`), so the project stays MIT.

## Roadmap

Done

- [x] Core fishing: shadows, nibbles, strike, wheel-reel catch meter, pull-up reveal
- [x] Reeling challenges: jump, run, reel and tug-of-war QTEs
- [x] Gear progression: fish values, tackle shop, five rod materials
- [x] Catalogue: 157 catches, five locations with unlocks, Fishpedia
- [x] Trash: 11 kinds, more common than rare fish, each costs coins
- [x] Rod durability and repair, one-use lures and bait balls, legendaries and Nessy
- [x] Six legendaries: a five-star one per location and the roaming four-star Magical Carp; Epic and Legendary tiers
- [x] Daily challenges with coin and item rewards, local-midnight reset
- [x] Sound: Q2 Pod's `audio=2` hand-over; JINGLES pauses the music only for the big moments
- [x] Soundtrack (12 loops) and 66 effects as replaceable WAV files, made by `tools/sound.py`; GAME MUSIC mode
- [x] Visual effects: splashes, bubbles, screen shake, confetti, stars, flying coins, menu nudges
- [x] Time of day and seasons: graded scenes, night/dawn/dusk fish, seasonal fish
- [x] Fishpedia completion rewards
- [x] Depth: set the hook's depth with the wheel; fish keep to shallow, mid or deep water; weights (rod-limited) decide how deep you can go
- [x] Hooks used up per strike, sized for light to giant fish, treble hooks for double catches; bait used up per cast

Next

- [ ] **Play-test on a Q2**: wheel feel, catch-meter and QTE difficulty, rod wear, prices, time-of-day colours, effect levels
- [x] Release pipeline: `VERSION` on main publishes `v<VERSION>` with the zip; a dashed version is a pre-release
- [x] Beta builds (v0.9.0-beta.1 to beta.10) , **v1.0.0**, v1.0.1 and **v1.1.0** (trash, new reels)
- [ ] Keep play-testing on the Q2 and tuning (reports: [TESTING.md](TESTING.md))

Later

- [ ] **Effects over music** (parked until gameplay is done): a Q2 Pod firmware feature, as a PR to DiamondBond/q2-pod, that mixes a game's short sounds into the music player's output on every output (jack, Bluetooth, USB), modelled on Q2 Pod's Crossfade mixing. Fishing would then play every effect over the music, with no pauses
- [ ] Ambient sound per location (water, wind, gulls, frogs at night), once effects over music work

## Adding a fish

Every species lives in [`data/species.py`](data/species.py): name, location, rarity, spawn weight, size range, shadow class, meter behaviour, difficulty, value, the baits it bites on, catch line and historical sprite design metadata (not used to render sprites). Legendaries (`LEGENDARIES` in the file) have weight 0: they only arrive as special spawns. Nessy is a special exception: rarity 4 and weight 0, with its own rarer spawn roll. Append new fish at the end: saves store records by position.

The sprites are small, chunky pixel art (about 16 to 48 px across), drawn at the biggest whole scale that fits, so every pixel stays square: up to 4x on the catch card and in the Fishpedia. The PNGs in `art/fish/` are what the game builds from; a hand-made PNG can replace any of them (Magical Carp is one). A sprite too big for its Fishpedia grid cell uses a smoothed build-time thumbnail there.

A 16-bit-style set (finer detail, 30 to 130 px) was tried in the betas and is kept in `art/fish-16bit/` with its drawing tools ([`tools/fish16.py`](tools/fish16.py), [`fish16_specs.py`](tools/fish16_specs.py), [`fish16_critters.py`](tools/fish16_critters.py)); the game doesn't use it. Copying a file from there into `art/fish/` swaps that one fish.

```sh
make fish16          # redraw the unused 16-bit set in art/fish-16bit/ (all, or: python3 tools/fish16.py ID...)
make sprites         # refresh docs/fish-sheet.png from the editable PNGs
make scenes          # repaint the location backgrounds
make check && make   # regenerate C assets, test and build
```

## Install

1. Use a Q2 running Q2 Pod with SD-card game support.
2. Download `q2-fish.zip` from the [Releases page](https://github.com/lampsonlnguyen/q2-fish/releases). Beta builds are marked pre-release; testers, see [TESTING.md](TESTING.md). (Every commit's build is also on [GitHub Actions](https://github.com/lampsonlnguyen/q2-fish/actions/workflows/build.yml) as `q2-fish-card-app`.)
3. Extract `q2-fish.zip` to the root of the microSD card. This creates the hidden `.fish/` folder.
4. Open **Library → Games → Fishing**.

Progress (coins, gear, the Sound setting, Fishpedia rewards paid, rod wear, lures and bait balls, catches, last location, today's challenges) is saved to `.fish/state` (version 8, checksummed, written via temp file + rename). Older saves carry over.

## Build from source

```sh
sudo apt-get install -y git clang lld gcc make python3 python3-pil zip unzip file
make check         # host gameplay tests
make               # dist/q2-fish.zip (game + sound worker when a Q2 sysroot is present)
                   # releases: set VERSION (0.9.0-beta.2, 1.0.0...) on main; CI tags and publishes it
make sounds        # remake every WAV in sound/ (python3 tools/sound.py NAME... for just those; needs numpy, scipy)
make screenshots   # docs/screenshots/*.png from the host renderer
make docs          # README sheets: docs/gameplay.png, challenges.png, daily.png, items.png, mythic*.png, scenes.png, locations.png, menus.png, rods.png, reels.png, fish-sheet.png
```

The sound worker links the Q2's glibc and alsa-lib, so it needs a sysroot made from the firmware's rootfs at `~/.cache/q2/sysroot` (override with `SYSROOT=`). CI builds one from the pinned V1.36 firmware with q2-rockbox's `tools/shanlingq2/mksysroot.sh`; see `.github/workflows/build.yml`. Without it `make` packages the game alone, which then keeps the music.

## Technical notes

| Component | Implementation |
| --- | --- |
| Language | C11, freestanding MIPS32r2 static executable (no libc) |
| Display | 375 × 320 logical, rotated 32-bit framebuffer, page-flipped when available |
| Simulation | Fixed 30 Hz tick |
| Input | Q2 Pod datagrams on `/tmp/q2-fish.input.sock`: wheel, Centre (218), Return (170); Play (171) while the game has the sound |
| Clock | Q2 RTC (UTC) + `TIMEZONE=` index from `/mnt/data/config.ini`, mapped with DST rules in `src/clock.c`: daily challenges, time of day, seasons |
| Save | `.fish/state`, version 8, checksummed, temp file + rename |
| Sound | `audio=2` hand-over (per jingle, or for the whole game); `q2-fish-sfx` worker (dynamic, Q2 glibc + alsa-lib), 44.1 kHz stereo; 8 effect voices plus streamed, crossfaded music from the WAVs in `sound/` (`src/mixer.c`, `src/wav.c`) |
| Art | PNGs converted at build time by `tools/gen_assets.py` (palette + RLE for full screens) |

```text
data/species.py     species table (single source of truth)
art/                title, scenes, fish sprites (PNG)
tools/              sprite sheet, scene painter, asset converter, icons
src/game.c          rules: menus, shadows, bites, catch meter, QTEs, shop, travel, records, time of day
src/fx.c            visual effects: particles, shake, flashes (drawn in render.c)
src/daily.c         daily challenges
src/dexreward.c     Fishpedia completion rewards
src/clock.c         time zone index -> local day, DST, hemisphere
src/render.c        renderer, pixel font, UI, time-of-day grading
src/platform_q2.c   startup, framebuffer, input socket, saves, sound hand-over
src/sfx.h           every effect and music track, by file name
src/mixer.c         the worker's mixer: effects, jingle queue, music streaming and crossfades
src/wav.c           WAV reader (PCM 8-32 bit, float, any rate)
src/sfx_worker.c    q2-fish-sfx: ALSA output
sound/sfx, music    the WAV files (replaceable)
tools/sound.py      makes them: soundlib.py (synth), songs.py (the 12 tracks), sfx_designs.py (effects)
src/sfx_crt.c       q2-fish-sfx program entry
tests/              host gameplay tests and screenshot renderer
.github/workflows/  CI: tests, Q2 build, V1.36 sysroot for the sound worker, package checks
```

**Status:** v1.1.0. Builds and passes host tests, and runs on the Q2; wheel feel, difficulty and sound levels are still being tuned from play on hardware.

## Credits and license

Q2 MIPS startup and syscall trampoline adapted from Diamond Bond's MIT-licensed Buddy platform; see [LICENSE.txt](LICENSE.txt). Title art supplied by the author.

### Editing creature sprites

Every catalogue entry has an individual transparent PNG in `art/fish/<id>.png`. Open these in Aseprite, Piskel, GIMP or any PNG editor. Preserve the filename and transparent background, use pixel art and at most 255 visible colors (palette index 0 is reserved for transparency). The build reads these exact files and fails if one is missing; it never generates or overwrites creature artwork. Run `make sprites` to refresh the labeled catalogue image. The sheet is for reference, not the source artwork. Existing procedural designs were exported once during the migration, not redrawn.
