# Testing Q2 Fishing

Thanks for testing. Everything builds and passes its tests on a computer, but it has had little play on a real Q2, so feel, balance and sound are what we most need to hear about.

## Install

1. You need a Shanling Q2 running **Q2 Pod 2.0** or newer.
2. Download `q2-fish.zip` from the newest release on the [Releases page](https://github.com/lampsonlnguyen/q2-fish/releases) (a pre-release, if there is a newer one, is the latest test build).
3. Extract it to the **root of the microSD card**. It makes a hidden `.fish/` folder (a newer build replaces the old files; your progress stays).
4. Open **Library → Games → Fishing**.

The version is in the bottom-right corner of the title screen and at the bottom of Options. Put it in every report.

## Controls

| Button | Does |
| --- | --- |
| Clickwheel | Move in menus, aim the cast (how far, Centre, then left/right, Centre), set the hook's **depth** while waiting (anticlockwise deeper), **reel** (clockwise) |
| Centre | Start, cast, strike, select |
| Return | Pause menu, back; hold to quit the game |
| Play/Pause, Prev, Next | Your music |

## Sound

Options → Sound:

- **JINGLES** (default): your music plays; when you land a fish, get a new Fishpedia entry, a legendary or a reward, the music pauses for a second or two for a jingle, then carries on.
- **GAME MUSIC**: the game's own soundtrack (a tune per location, night, fights, shop, Fishpedia, map) and every effect; your music stays paused; Play/Pause brings it back.
- **ALL EFFECTS**: every effect (reel clicks, splashes, menus), no soundtrack; your music stays paused; Play/Pause brings it back.
- **OFF**: silence, music untouched.

## What to try

Play normally first; these are the things we can't check without a Q2:

1. **Aiming.** Can you reach every part of the water? Does the target stopping on a fish feel helpful or sticky?
2. **Depth, weights and hooks.** Is the depth gauge clear? Do the hook sizes and weights make sense, and is it too hard or too slow to afford the gear for deeper water? Does using up a bait per cast and a hook per strike feel fair?
3. **Reeling feel.** Is the wheel too fast, too slow, jumpy? Try Options → Wheel Speed. Are the challenges (Jump, Run, Reel, Tug) fair? Any fish that feels impossible?
4. **Difficulty and money.** How long until Pine River (6 species), Coral Bay (15) and Cypress Swamp (25) open? Do rods wear out too fast? Are prices fair?
5. **Time of day.** Does the label under the top bar (DAWN / DAY / DUSK / NIGHT and the season) match your local time? Do the night and dusk colours look right on the Q2's screen?
6. **Sound.** With JINGLES: how long does the music pause for a catch, does it resume at the same spot, is the jingle late? With GAME MUSIC: does the music change with the screen (fishing, fights, shop, Fishpedia, map, night), is it too loud next to the effects, any stutter or click at a loop? With ALL EFFECTS: too loud or quiet, does each effect fit, does Play/Pause bring the music back? Does the music come back when you leave the game? Which output: jack, Bluetooth or USB DAC?
7. **Daily challenges** (Pause → Daily Challenges). Do they change at your midnight?
8. **Fishpedia rewards** (Centre in the Fishpedia). Do the banners and payouts come once each?
9. **Trash.** Does trash turn up about right (more than rare fish, not so much it's annoying), and do the fees feel fair?
10. **Effects.** Do the splashes, confetti, coins and screen shake look right on the Q2, and does the game stay smooth while they play (a legendary catch is the busiest moment)?
11. **Anything odd**: freezes, wrong text, things drawn in the wrong place, progress lost after quitting.

## Reporting

Open an issue with the **Play-test report** template: https://github.com/lampsonlnguyen/q2-fish/issues/new/choose (or just send the same details to Lam). A photo of the screen helps a lot.

If the game gets stuck, hold Return to quit it. Progress is saved in `.fish/state` on the card; if something goes wrong with a save, please attach that file.
