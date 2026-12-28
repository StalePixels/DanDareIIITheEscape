# Tests

They need Python 3 and `original/Dan Dare III - The Escape.dsk`.

| Test | What it does | What it needs |
|---|---|---|
| `rules/run.sh` | runs the rules on this computer beside the original's code in a simulated Z80, with the same random keys and the same random numbers. The whole state must be the same after each pass | a C compiler |
| `next/scenes.py` | plays scenes on the Next: the play at 50 and 60 Hz, a boss, items and the nuke, a door, the pads and the tunnel, the shop, the ending, deaths and the end of a game, a tour of the map, and the most that can be in view. It checks the state, the frame rate and the sprites | Pinesy |
| `next/same.py` | the rules on the Next against the same rules on this computer, for each pass | Pinesy, a C compiler |
| `next/sound.py` | the title tune on the AY, against the notes in the original | Pinesy |
| `next/next.py -p PLAN` | one run with a plan of your own: keys, changes and pictures by time. `next/next.lua` says what a plan has | Pinesy |
| `leaks.py` | looks for texts and bytes of the original in the NEX and in the files that git takes | the release build |

The tests of `next/` run `build/release`, or the folder of `build/` that `DARE_BUILD` names. They need two variables of the shell: `PINESY_HARNESS`, the folder of pinesy-harness, and `PINESY_HARNESS_IMAGES`, a folder for the copies of the SD card. They run without sound.

`tools/map/check.py` checks the map of the original, and `tools/masks.py check` the masks.
