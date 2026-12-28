# Dan Dare III: The Escape

Dan Dare III: The Escape, Virgin Mastertronic, 1990, on the ZX Spectrum Next. This is an enhancer: an engine that plays your own copy of the game, with 256-colour pictures, smooth scrolling over a moving starfield, hardware sprites, AY music and a new picture in each video frame. The rules, the speed, the texts and the tunes are those of the original.

Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

You need the original game as `Dan Dare III - The Escape.dsk`, the +3 disk of 62720 bytes. The program reads its map, pictures, texts and tunes from that file, and has none of them itself.

<img src="docs/screenshots/title.png" width="256" height="192" alt="The loading screen: Dan Dare, the Mekon and a rocket in front of a nebula"> <img src="docs/screenshots/fight.png" width="256" height="192" alt="Dan fires his strongest shot at the Mekon"> <img src="docs/screenshots/pad.png" width="256" height="192" alt="Dan stands on a pad under its lamp, and a bird comes at him">

## Get the game

The game is on SPUN, the Next's package manager: [Dan Dare III: The Escape Enhancer](https://spun.nextbestnetwork.com/catalogue/nao50t). On a Next with SPUN:

```
.spun get nao50t
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/nao50t/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/dan_dare_iii_the_escape](https://www.stalepixels.com/dev/spooge/dan_dare_iii_the_escape/).

## Play

Put `DanDareIIITheEscape.nex` in a folder on the SD card and start it from the NextZXOS Browser. If the disk file is not in the same folder, the program downloads it once, over WiFi.

You are Dan Dare, in a station of the Treens. Your ship needs 50 pounds of fuel to leave. Find the fuel in the levels, come back to the store, and choose BLAST OFF at the terminal.

- Your jet pack burns fuel, and with none left you die. Hold down at a pump to fill it.
- Fire charges the plasma rifle. Hold it longer for a stronger shot. The strongest pushes you back.
- Down takes the next thing that you carry. It also uses what you stand at: a pump, a lever, the terminal, a pad.
- On a pad, choose POD TO STORE or POD TO LEVEL, then press down. Fly through the squares on the way.
- The boss of a level leaves the pod to the next one.
- Kills charge your battery, and the shop takes that as money.
- CAPS SHIFT and SPACE together end the game.

At the start, choose the controls:

| | Up | Down | Left | Right | Fire |
|---|---|---|---|---|---|
| Keyboard | Q | A | O | P | M |
| Kempston | joystick | | | | button |
| Interface 2 | 9 | 8 | 6 | 7 | 0 |
| Cursor, Protek | 7 | 6 | 5 | 8 | 0 |

Or choose your own keys. H is the pause, and any key goes on.

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/DanDareIIITheEscape.nex
make release    build/release/DanDareIIITheEscape.nex
```

The build does not need the original. The tools for the pictures and the tests do: put the disk file in `original/`.

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): where everything is in the original, and its rules.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
