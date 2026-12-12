# Testing Q2 Fishing

Thanks for testing. This is a beta: everything builds and passes its tests on a computer, but it has had little play on a real Q2, so feel, balance and sound are what we most need to hear about.

## Install

1. You need a Shanling Q2 running **Q2 Pod 2.0** or newer.
2. Download `q2-fish.zip` from the newest **pre-release** on the [Releases page](https://github.com/lampsonlnguyen/q2-fish/releases).
3. Extract it to the **root of the microSD card**. It makes a hidden `.fish/` folder (a newer build replaces the old files; your progress stays).
4. Open **Library → Games → Fishing**.

The version is in the bottom-right corner of the title screen and at the bottom of Options. Put it in every report.

## Controls

| Button | Does |
| --- | --- |
| Clickwheel | Move in menus, aim the cast, **reel** (clockwise) |
| Centre | Start, cast, strike, select |
| Return | Pause menu, back; hold to quit the game |
| Play/Pause, Prev, Next | Your music |

## Sound

Options → Sound has three settings. In this build **OVER MUSIC** (the default) keeps your music playing but the effects are **silent** (the Q2 can't mix them in yet). To hear the effects, choose **EFFECTS ONLY**: your music pauses, and Play/Pause brings it back.

## What to try

Play normally first; these are the things we can't check without a Q2:

1. **Reeling feel.** Is the wheel too fast, too slow, jumpy? Try Options → Wheel Speed. Are the challenges (Jump, Run, Reel, Tug) fair? Any fish that feels impossible?
2. **Difficulty and money.** How long until Pine River (6 species), Coral Bay (15) and Cypress Swamp (25) open? Do rods wear out too fast? Are prices fair?
3. **Time of day.** Does the label under the top bar (DAWN / DAY / DUSK / NIGHT and the season) match your local time? Do the night and dusk colours look right on the Q2's screen?
4. **Sound** (EFFECTS ONLY). Too loud or quiet? Does each effect fit what happened? Does your music come back properly with Play/Pause and when you leave the game? Which output: jack, Bluetooth or USB DAC?
5. **Daily challenges** (Pause → Daily Challenges). Do they change at your midnight?
6. **Fishpedia rewards** (Centre in the Fishpedia). Do the banners and payouts come once each?
7. **Anything odd**: freezes, wrong text, things drawn in the wrong place, progress lost after quitting.

## Reporting

Open an issue with the **Play-test report** template: https://github.com/lampsonlnguyen/q2-fish/issues/new/choose (or just send the same details to Lam). A photo of the screen helps a lot.

If the game gets stuck, hold Return to quit it. Progress is saved in `.fish/state` on the card; if something goes wrong with a save, please attach that file.
