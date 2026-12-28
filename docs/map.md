# The map of the original

What is in `Dan Dare III - The Escape.dsk`, where it is, and how the game uses it. Addresses are those of the 48K Spectrum. `tools/map/map.json` lists each item with its place in the file, `tools/map/check.py` decodes them all, and `tools/map/orig.py` turns an address into a place.

## The disk

An extended DSK. Track 0 has 9 sectors of 512 bytes with a Speedlock loader, scrambled in part. Tracks 1 to 9 have one sector of 6144 bytes each, and their data is plain. Joined, the 9 sectors are:

| Offset | Bytes | In memory |
|---|---|---|
| 0x0000 | 0x1B00 | the loading screen, 0x4000 |
| 0x1B00 | 0x5E58 | the game, 0x61A8 to 0xBFFF |
| 0x7958 | 0xA8 | zeros, not used |
| 0x7A00 | 0x4000 | the game, 0xC000 to 0xFFFF |
| 0xBA00 | the rest | the filler 0xE5 |

The game starts at 0xEE00. That code runs once and is then overwritten by the picture buffer. It ends at 0x85CA, the start of each new game.

## Pictures

All pictures have one bit for a pixel and no mask. Colours are attributes, one for each cell of 8x8.

| What | Where | Form |
|---|---|---|
| tiles | 0x6280 + 128 n, attributes 0x77F0 + 16 n | 41 of 32x32, 4 bytes a row |
| things | 0xA600 + 128 n, attributes 0xB800 + 16 n | 35 of 32x32, the same form |
| the player | table 0xBB00, attributes 0xE34A + 16 n | 4 frames in runs: stand, fly, dead, fall |
| glyphs | 0xBF7E + 8 n | 29 of 8x8: the codes below 0x20 of the print routine. 0xBF46 has 7 for the frame of a text, and 0xF41D 12 for the logo |
| menu icons | 0xFDFB + 72 n, attributes 0xFC1B + 9 n | 6 of 24x24 |
| panel | 0xEEE3 | packed: the whole screen |
| fuel digits | 0xA271 | one strip of 88 rows: 0 to 9 and 0 again |

**A run of the player's frame** is a byte with `rows << 2 | column`, a count, and that many bytes. The rows are how far the run is below the last one, and the first counts from the line above the picture. A 0 byte ends the frame. Bytes that no run has show what is behind. When he faces left, the frame is mirrored.

**The panel** starts with a marker byte. The marker, a value and a count make a run, and two markers end it. It unpacks to 768 cell numbers, 32 by 24, and then 123 cells of 9 bytes: the attribute and 8 rows.

The letters come from the ROM's font, and the print routine makes them bold: each row OR itself moved by one pixel.

## The screen

- The panel is rows 0 to 7, and columns 28 to 31 of the other rows.
- The view is 28 by 16 cells, at rows 8 to 23. The game draws it in a buffer and copies it.
- The energy is the tube at columns 30 and 31, rows 7 to 22. An empty row is dark. 9 bubbles rise in it, each with a random step of -1, 0 or 1 in X and 3 up in Y for a pass.
- Weapon: a name at row 1, column 1, a thing picture at rows 2 to 5, column 2, and a second text at row 6, column 1.
- Row 5, column 13 has the count of the weapon: 2 digits, or two dashes. Row 5, columns 17 and 18 have the fuel, on two digits that roll like wheels, 8 steps to a digit.
- Row 1, column 13 has the score, 4 digits and then two fixed zeros. Row 6, column 2 has the battery power when the weapon is the battery, with no zeros in front.
- Row 1, column 26 has the word above the 4 lives, at rows 2 to 5, columns 26 to 29.
- Row 7, columns 12 to 19 have the bar of the charge.
- Lamps beside the bars change colour with each pass.

**The stars** are 96 pixels, with their first places at 0xBB08. Each moves against the view. The step is the view's step in cells times 1, 2, 2 or 4 pixels, by the star's number modulo 4. X and Y wrap at 256 and 128. A star shows only where the picture is empty.

## Print strings

| Code | Meaning |
|---|---|
| 0x00 to 0x1C | a glyph. 0x20 leaves the cell as it is, 0x40 is a space |
| 0x20 to 0x5A | a letter of the ROM |
| 0x5B to 0x8B | row plus code minus 0x73 |
| 0x8C to 0xCC | column plus code minus 0xAC |
| 0xCD to 0xE5 | the next byte, code minus 0xCD times, one below the other |
| 0xE6 to 0xEC | colour code minus 0xA5: bright, black paper. 0xED to 0xF3: colour code minus 0xEC, not bright |
| 0xF4 n, 0xF5 | repeat what is between them n times |
| 0xF6 a a | the address of the glyphs, from code 0 on |
| 0xF7 a a | go on at an address |
| 0xF8 c | colour c |
| 0xF9 w h c | a box of w by h cells of one code |
| 0xFA n c | one code n times to the right |
| 0xFF | the end |

In the text of the shop and the ending, 0xF2 is a new line. That text is typed one letter at a time at row 23 and scrolls up. Each letter makes a click.

## The world

A map of 64 by 48 tiles at 0x9400, one byte each. At the start, each byte goes once through the table at 0xF500, which sets bit 7 for solid tiles. At each new game, the 100 entries at 0xE135, an address and a code, go in the map. Codes from 0x29 stand for things that appear.

X and Y of everything count cells of 8 pixels. The view's corner is X, Y, and starts at 0, 2. The player is always at column 12, row 6 of the view, and is 4 by 4 cells.

Codes with a meaning: 0x0A under the feet is a pad, 0x11 a fuel pump, 0x1B the terminal of the shop, 0x25 and 0x26 the lever of a door. The door is two cells with code 0x1D, and they are the last entries but one in the list of objects.

## Time

A pass is one turn of the main loop. It takes about 267,700 T-states, which is 76.5 ms, or 3.83 of its frames, and nothing but the work itself paces it. Everything moves by whole cells in a pass.

## A pass, in its order

1. **Down key.** At the terminal, the shop. At a lever, it turns over and the door changes. On a pad, the jump. At a pump, fuel: 8 units on every second pass below 90, and 4 extra steps of the fuel wheels. Anywhere else, the next weapon that is there, once for a press.
2. **Damage.** Each pending unit takes a pass, and on odd passes one row of energy. At the last row the player dies.
3. **Fuel.** The wheels move one unit toward the amount that is due.
4. Lamps and bubbles.
5. **Posture**, and dying: below.
6. **Fire.**
7. What is round the player: the tiles left, right, below and above, and at his middle.
8. **Falling**: one cell when nothing is below and he did not rise in the last pass. Two cells when he dies.
9. **Steering.** Up: one cell when nothing is above, and one unit of fuel on every eighth pass. Left, or else right: one cell. With no fuel at all he dies.
10. The jet's smoke: 16 puffs at most, 8 pictures each.
11. **Things**, 22 of them: 16 of the world and then 6 shots of the player.
12. The sparks of a boss or a kill: 75, for 24 passes, with a further blast near it on every second pass.
13. **Appearing**: when the tile at the player's middle has a code from 0x29, its thing starts and the code goes away.
14. One waiting point goes to the score. With no point waiting, CAPS and SPACE together end the game.
15. The pause key stops the game until another key.

**Dying.** 5 stages, one for each pass on the ground. At the third, a tune. After the last: 35 passes in which nothing hurts, fuel tens 8, ammunition 90, energy full, one life less. With no life left, the game is over at once.

## Weapons

7, in this order: battery, plasma rifle, bouncing bomb, nuke, fuel, pod to the store, pod to a level. 0xC750 has 20 bytes for each: a flag, the number, the addresses of picture and colours, and two texts. The bomb, the nuke and the level pod start as absent.

- **Plasma.** Fire charges, one step for a pass, to 8. Letting go shoots: strength 0 below 4, 1 from 4, 2 at 8. The strongest pushes the player back one cell. It uses one unit of ammunition. With the battery, fuel or a pod chosen, fire takes the rifle.
- **Bouncing bomb.** One for a press. The Y step of its script changes sign with each bomb.
- **Nuke.** One for a press. Everything in view that is not proof dies, and a boss with all its parts.

## Things

16 bytes for each, from 0x5E7C:

| Byte | Meaning |
|---|---|
| 0, 1 | X, Y |
| 2 | 0x01 live, 0x02 a blast, 0x04 X turned round, 0x08 Y turned round, 0x10 an item, 0x20 the player's shot, 0x40 follows the player, 0x80 an enemy shot |
| 3 | 0x01 shoots, 0x02 hidden, 0x04 proof against the nuke, 0x08 turns at walls, 0x10 not drawn, 0x20 deadly, 0x80 part of a boss |
| 5 | passes to live, 0 for ever |
| 6, 7 and 8, 9 | addresses of its picture script and its movement script |
| 10, 11 | points, strength |
| 12 | the item: 1 ammunition, 2 fuel, 3 level pod |
| 13 | the power of a shot, or the count of a loop |
| 14, 15 | the start of the loop |

0xBD00 has 4 bytes for each code from 0x29: the address of a template, X and Y. X 0 means a random column near the player, Y 0 the top or the bottom of the view. A template is bytes 2 to 15, at 0xCBD3 and after. The first four entries are the player's shots. Codes from 0x63 are bosses of 4 parts, and from 0x71 of 6 parts, with entries from the first of each group and templates of 11 bytes. A boss needs 4 free places.

**Scripts.** A movement script has pairs of X and Y steps, a picture script has picture numbers. 0x80 is a jump to an address. In movement scripts: 0x82 v does nothing that shows, 0x83 ends a loop, 0x84 and 0x85 turn X and Y round, 0x86 a a gives a picture script, 0x89 hides, 0x8A shows, 0x8B shoots to the left, 0x8C + n starts a loop of n more turns. In picture scripts: 0x87 ends the thing, 0x88 p keeps the picture before it until the pass's random number is p or more.

**Touching.** A thing touches the player when its X is 12 to 18 cells from the view's corner and its Y 11 to 17. An item is taken. A deadly thing kills. A shot gives 2 units of damage and ends, anything else 1. While he dies or is safe, nothing touches.

**Hits.** A shot of the player hits a thing at -2 to 1 cells in X and -4 to 3 in Y. It takes its power from the thing's strength, and below 0 the thing dies: its points, 125 units of battery, and sparks. A part of a boss gives 625 more and ends all parts. A boss that is proof leaves the level pod.

**Items.** Ammunition: 50 more, 99 at most. Fuel: 10 pounds and 50 points. Level pod: the next level, and the pod is chosen.

**Enemy shots.** A thing in view that shoots does it when a random number is below 20, one shot for all in a pass, toward the player's side.

## Pads and the tunnel

0x9122 has 6 entries of X, Y and the number of the next pad. The pod to the store goes to entry 0, the pod to a level to the entry of the level. The level digit goes from 0 to 4 and then to N, for the way back, which is entry 5. A jump to where he is does nothing.

He falls apart in random pixels and then flies through a tunnel of squares for 375 turns, about 44 ms each. A square starts at the vanishing point, 8 to 11 pixels wide, and grows by an eighth of its size in each turn. The keys move every square, and the near ones most. When a square is 88 pixels it passes the player, who is at 108, 124 on the screen. If he is not inside it, he gets 6 units of damage. There are 4 squares at most, a new one on every eighth turn. The vanishing point wanders with random steps and stays in the view. Up to 50 stars fly out from it.

After the tunnel he stands 2 cells right of the pad, and all things are gone.

## The shop

| Key | What | Units of battery |
|---|---|---|
| 1 | a nuke | 1000 |
| 2 | a life, 4 at most | 2000 |
| 3 | 10 bouncing bombs, 99 at most | 150 |
| 4 | ammunition, to 99 | 100 |
| 5 | the end of the game, with 50 pounds of fuel | |
| 6 | leave | |

A new game has 20000 units. From 94 bombs or 94 ammunition on, the shop sells no more. FIRE is not used here. The down key shows the next weapon.

## Random numbers

`seed = (seed * 254 + 253)` as 24 bits; the high byte is the result. The new seed is the low 16 bits less the high byte, plus 1 when that is below 0. The first seed is 0x13F3.

## Controls

| | Up | Down | Left | Right | Fire |
|---|---|---|---|---|---|
| keyboard | Q | A | O | P | M |
| Kempston | up | down | left | right | fire |
| Interface 2 | 9 | 8 | 6 | 7 | 0 |
| cursor | 7 | 6 | 5 | 8 | 0 |

Protek is the same as cursor. The first menu takes A to F, and F asks for keys of the player's own: left, right, up, down, fire and pause. The title takes 1 to 5, or fire. H is the pause key.

## Sound

Everything is the beeper, and the game waits for each sound.

**Tunes.** 0xEA41 has 6 tunes of 7 bytes: the tempo, and the addresses of the lists of patterns for two channels and the drums. Tune 0 is the title, 1 a buy, 2 an item, 3 a death or a door, 4 the end of a game, 5 a weapon. A pattern list has addresses. A 0 ends it, and the address after the tune's own entry says where it goes on. In a pattern: 0x80 to 0x86 are commands, and a smaller value is a note. A note counts from the table at 0xEA05. The two channels are short pulses that get thinner while a note lasts.

**Effects.** The original has a loop that is the same as the ROM's BEEPER, with a pitch and a length, and three that use bytes of the ROM as noise.

| Effect | Routine |
|---|---|
| shot | 0x9262: 11 tones of 6 half waves, pitch from 1 up in steps of 0x31 |
| blast | 0x913F: 16 pairs of noise from the ROM at 0x0000 |
| weapon, probe logo | 0x9135: the same, 70 pairs, from 0x03E8 |
| pump | 0x9233 |
| full charge | 0xE4E9: one tone at pitch 0x190 on each pass |
| safe after a death | 0x927B |
| pad | 0x920A: tones down and then up |
| square hit | 0x91DE |

## In the file, but not in the game

- A game of moving left and right for ammunition, at 0x8016, and one of stopping a bar for energy, at 0xC917. Nothing calls them, and nothing here plays them.
- The developers' downloader at 0x61A8.
- Jump tables, row addresses, a table of mirrored bytes at 0xA000 and unrolled loops, which the Next does not need. `check.py` lists the ranges that are in no item: they are these tables, zeros, and work space.

## Faults of the original

- A boss of 6 parts needs only 4 free places. With 4 or 5 free, the last parts take the place of the player's first shot.
- When the player dies in the tunnel, the pad is not reached, but the game already counts him as at the store.
- Fuel tens go back to 8 after a death, and the units stay.
