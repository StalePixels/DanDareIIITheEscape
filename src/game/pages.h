/* The game's 8K pages and 16K banks. src/spooge.h has those of the start-up. The
 * original's memory and the finished pictures are in gfx/pictures.json:
 *
 * 48 to 52  region `original`: 0x6000 to 0xFFFF
 * 53 to 58  group `tiles`
 * 59 to 63  group `things`
 * 64        group `menu`
 *
 * What is in neither list is free. */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES      16      /* pages 32, 33 */
#define BANK_VIEW       17      /* pages 34, 35 */
#define BANK_FLOW       18      /* pages 36, 37 */
#define PAGE_SOUND      38      /* a CODE page */
#define PAGE_WORLD      31      /* the map and the original's tables, at 0x0000 */
#define PAGE_PACKED     44      /* 44, 45: masks of the tube and of the player */
#define PAGE_SCRATCH    43      /* lists of the logo and of the tunnel, and the panel while it unpacks */
#define BANK_SPACE      33      /* pages 66 to 71: Layer 2 below the panel, and full screens */
#define PAGE_SPACE      66
#define BANK_PANEL      36      /* pages 72, 73: Layer 2, lines 0 to 63 */
#define PAGE_PANEL      72
#define PAGE_PATTERNS   74      /* 74 to 77: sprite patterns, 64 in a page */
#define PAGE_CLEAN      80      /* 80 to 85: space as it is with nothing drawn on it */
#define PAGE_TILES_A    10      /* 10, 11: 512 tiles, 4 bit */
#define PAGE_TMAP       14      /* the tilemap, 40 x 32 */

/* Two places where other pages come in, 8K each. The program needs no ROM once
 * everything is loaded. WIN_A has PAGE_WORLD except while somebody uses it. */
#define WIN_A           0x0000
#define WIN_B           0x2000
#define AT(address)     ((uint8_t *)(address))

/* The original's bytes in the region. */
#define ORIG_FIRST      0x6000
#define ORIG_PAGE(a)    ((uint8_t)(48 + (((a) - ORIG_FIRST) >> 13)))
#define ORIG_OFS(a)     ((a) & 0x1FFF)

/* The packed masks, in PAGE_PACKED on. */
#define PACKED_TUBE     0x0000  /* full, then empty: 32 x 128 each */
#define PACKED_PLAYER   0x2000  /* 4 frames of 32 x 32 */

#endif
