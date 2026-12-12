# Q2 Fishing
An original, native C fishing game for Shanling Q2 running Q2 Pod. Initial prototype: a pixel-style lake, animated fish and water, casting, timed bites, line tension, reeling, four fish species, coins and persistent catch statistics.

## Controls
- Turn wheel to aim; Centre casts.
- When BITE appears, press Centre quickly.
- Rotate clockwise to reel and counterclockwise to release tension. Avoid 100% tension and the fight timeout.
- Centre after catch or loss to cast again. Return pauses; choose Resume, New Cast or Exit.
- Touch the water to cast; while reeling tap left to release or right to reel.

## Build
On Ubuntu/WSL install clang, lld, gcc, make, zip and python3. Run make check and make. CI uploads q2-fish.zip. Extract it at the SD card root, leaving .fish/q2app and .fish/q2-fish together. Requires Q2 Pod card game support; no firmware modification intended.

## Status
First prototype. Original procedural graphics, not the final concept artwork. Audio, upgrades, fish collection UI, firmware-configurable wheel sensitivity and additional scenes are not implemented. Hardware testing is required. Progress saves on catches to .fish/state via temporary file and rename. Native display is 375x320, using the Q2's rotated 32-bit framebuffer; simulation targets 20 Hz.
The Q2 MIPS startup and syscall trampoline are adapted from Diamond Bond's MIT-licensed Buddy platform; see LICENSE.txt.
