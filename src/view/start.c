/* The hardware, the colours, and the pictures as sprite patterns and tiles. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "sprite/sprite.h"
#include "game/game.h"
#include "game/text.h"
#include "rules/rules.h"
#include "view/inside.h"

extern const uint8_t small_bin[], panel_bin[], world_nxp[];

/* A colour with 3 bits for each of red, green and blue, as a palette takes it. */
#define C(r, g, b)  (uint8_t)((r) << 5 | (g) << 2 | (b) >> 1), (b) & 1

const uint8_t wave_colours[WAVE_COUNT] = {
    0xE0, 0x0B, 0xFF, 0xF8, 0xE0, 0x0B, 0xFF, 0xF8, 0xE0, 0x0B, 0xFF, 0xF8, 0xE0, 0x0B, 0xFF, 0xF8
};

/* The ground of each colour scheme of the original: grass for its green
 * paper, floodlight for its black, snow for its white, blue for its blue.
 * Entries 1 to 6 of the ground, then the lines 7 to 9, then the net 10 to 13. */
#define DAY     C(0,3,0), C(0,4,0), C(1,4,0), C(1,5,0), C(1,5,1), C(2,6,1), C(4,6,4), C(6,7,6), C(7,7,7), \
                C(2,5,2), C(3,5,3), C(4,6,4), C(5,6,5)
#define DRY     C(1,3,0), C(2,4,0), C(2,4,1), C(3,5,0), C(3,5,1), C(4,6,2), C(5,6,4), C(6,7,6), C(7,7,7), \
                C(3,5,2), C(4,5,3), C(5,6,4), C(6,6,5)
#define NIGHT   C(0,1,0), C(0,2,1), C(0,2,0), C(0,3,1), C(0,3,0), C(1,4,1), C(4,5,4), C(6,7,6), C(7,7,7), \
                C(1,3,2), C(2,4,3), C(3,5,4), C(4,6,5)
#define SNOW    C(4,5,6), C(5,6,7), C(6,6,7), C(7,7,7), C(6,7,7), C(7,7,6), C(5,2,2), C(6,2,1), C(6,1,0), \
                C(4,4,5), C(3,4,5), C(3,3,5), C(2,3,4)
#define SEA     C(0,1,3), C(0,1,4), C(0,2,4), C(0,2,5), C(0,3,5), C(1,3,6), C(4,5,6), C(6,6,7), C(7,7,7), \
                C(1,3,5), C(2,4,5), C(3,4,6), C(4,5,6)

static const uint8_t grounds[6][26] = { { DAY }, { DRY }, { NIGHT }, { NIGHT }, { SNOW }, { SEA } };

/* The part of a kit that a team has for itself: entries 6 to 12 and 15 of the
 * pictures. Shirt light, middle and dark, shorts and their shade, socks and
 * their shade, trim. The first team has the ink of the scheme, the other one
 * the ink of the original's second team. */
#define WHITE   C(7,7,7), C(5,6,7), C(3,4,6), C(2,3,7), C(1,1,4), C(7,7,7), C(4,5,7), C(7,2,1)
#define YELLOW  C(7,7,1), C(7,6,0), C(5,4,0), C(1,2,7), C(0,1,4), C(7,7,7), C(5,5,6), C(0,1,5)
#define DARK    C(3,3,3), C(2,2,2), C(1,1,1), C(7,7,7), C(4,4,5), C(2,2,2), C(6,6,6), C(7,7,7)
#define BLUE    C(2,4,7), C(1,2,7), C(0,1,4), C(7,7,7), C(4,5,6), C(1,2,7), C(0,1,4), C(7,7,7)
#define CYAN    C(3,7,7), C(1,6,7), C(0,4,5), C(1,1,3), C(0,0,2), C(1,6,7), C(0,4,5), C(7,7,7)
#define RED     C(7,2,2), C(7,0,0), C(4,0,0), C(7,7,7), C(5,5,5), C(7,0,0), C(4,0,0), C(7,7,7)

static const uint8_t kits[6][2][16] = {
    { { WHITE }, { YELLOW } }, { { DARK }, { BLUE } }, { { WHITE }, { YELLOW } },
    { { WHITE }, { CYAN } }, { { DARK }, { RED } }, { { WHITE }, { YELLOW } },
};
static const uint8_t keeper_kits[2][16] = {
    { C(7,5,2), C(7,3,0), C(5,2,0), C(1,1,1), C(0,0,0), C(7,3,0), C(5,2,0), C(7,7,7) },
    { C(7,4,7), C(6,2,6), C(4,1,4), C(1,1,1), C(0,0,0), C(6,2,6), C(4,1,4), C(7,7,7) },
};
/* Hair, skin, boots of each side. */
static const uint8_t heads[2][8] = {
    { C(2,1,0), C(4,2,0), C(7,5,3), C(5,3,2) }, { C(1,0,0), C(3,1,1), C(6,4,2), C(4,2,1) }
};

static const uint8_t small_colours[32] = {      /* the ball and the shadows */
    C(1,1,1), C(4,4,5), C(7,7,7), 0, 0, C(0,2,0), C(0,2,0), 0, 0, 0, 0, 0, 0, 0, 0, 0
};
static const uint8_t aim_colours[2][8] = {      /* entries 8 to 10 */
    { C(7,2,0), C(7,5,0), C(7,7,2) }, { C(0,3,7), C(1,5,7), C(5,7,7) }
};
static const uint8_t under_shade[6] = { 0x08, 0x08, 0x04, 0x04, 0x92, 0x01 };

/* Entries 4 to 8 of each ink of the texts, from the top of a letter down. */
static const uint8_t inks[4][10] = {
    { C(5,7,4), C(3,7,2), C(1,6,1), C(1,5,1), C(0,4,1) },
    { C(6,7,7), C(3,7,7), C(1,6,7), C(0,5,6), C(0,4,6) },
    { C(7,7,5), C(7,7,2), C(7,6,0), C(7,5,0), C(6,4,0) },
    { C(7,7,7), C(7,7,7), C(6,6,7), C(5,5,7), C(4,5,6) }
};
static const uint8_t lamps[4][6] = {            /* entries 5 to 7 of a lamp */
    { C(0,2,5), C(1,4,7), C(5,7,7) }, { C(0,4,0), C(1,6,1), C(5,7,4) },
    { C(5,4,0), C(7,6,0), C(7,7,4) }, { C(5,0,0), C(7,1,0), C(7,5,3) }
};

static const uint8_t dark[6] = { C(0,0,1), C(1,1,2), C(1,1,3) };

static void colours(uint8_t first, const uint8_t *p, uint8_t n)
{
    ZXN_NEXTREGA(REG_PALETTE_INDEX, first);
    for (; n; --n) {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *p++);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *p++);
    }
}

static void body(uint8_t slice, const uint8_t *kit, const uint8_t *top)
{
    static const uint8_t boots[4] = { C(1,1,1), C(3,3,3) };

    ZXN_NEXTREGA(REG_PALETTE_INDEX, slice);
    ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0);
    colours(slice + 1, top, 2);
    colours(slice + 4, top + 4, 2);
    colours(slice + 6, kit, 7);
    colours(slice + 13, boots, 2);
    colours(slice + 15, kit + 14, 1);
}

/* All the colours of a scheme. */
void *view_colours(void)
{
    uint8_t n;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    colours(0, world_nxp, 128);
    colours(1, grounds[scheme], 13);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_SPRITES_PALETTE_0);
    body(0, kits[scheme][0], heads[0]);
    body(16, kits[scheme][1], heads[1]);
    body(32, keeper_kits[0], heads[0]);
    body(48, keeper_kits[1], heads[1]);
    colours(64, small_colours, 16);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 69);
    ZXN_NEXTREGA(REG_PALETTE_VALUE_8, under_shade[scheme]);
    for (n = 0; n < 2; ++n) {
        ZXN_NEXTREGA(REG_PALETTE_INDEX, (5 + n) << 4);
        ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0);
        colours(((5 + n) << 4) + 8, aim_colours[n], 3);
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_TILEMAP_PALETTE_0);
    for (n = 0; n < 8; ++n) {
        ZXN_NEXTREGA(REG_PALETTE_INDEX, n << 4);
        ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0);
        colours((n << 4) + 4, inks[n & 3], 5);
    }
    colours(128, dark, 1);
    colours(132, inks[3], 5);
    for (n = 0; n < 4; ++n) {
        colours((9 + n) << 4, dark, 3);
        colours(((9 + n) << 4) + 5, lamps[n], 3);
        colours(((9 + n) << 4) + 9, inks[3] + 4, 1);
    }
    return 0;
}

/* The ground with a third of its light, so that the texts stand out. */
void menu_colours(void)
{
    uint8_t n, c;

    view_colours();
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    for (n = 0; n < 128; ++n) {
        c = n && n < 14 ? grounds[scheme][(n - 1) << 1] : world_nxp[n << 1];
        ZXN_NEXTREGA(REG_PALETTE_VALUE_8, (c >> 6) << 5 | ((c >> 3) & 3) << 2 | (c & 3) >> 1);
    }
}

/* One tile of 16 by 16 from a picture with its columns of 8 pixels one under
 * the other, the last column first. Column c, row y of the picture. */
static uint8_t bits[128];

static void cut(const pic_t *pic, uint8_t h, uint8_t col, uint8_t row)
{
    uint8_t cols = pic->h / h, c, x, y;
    const uint8_t *p;
    uint8_t *to;

    for (y = 0; y < 128; ++y)
        bits[y] = 0x33;
    ZXN_WRITE_MMU0(pic->page);
    for (c = col; c < col + 2 && c < cols; ++c)
        for (y = row; y < row + 16 && y < h; ++y) {
            p = (const uint8_t *)(pic->off + ((uint16_t)((uint8_t)(cols - 1 - c) * h + y) << 3));
            to = bits + ((uint8_t)(y - row) << 3) + (c != col ? 4 : 0);
            for (x = 4; x; --x) {
                *to++ = (*p & 15) << 4 | (p[1] & 15);
                p += 2;
            }
        }
}

static void patterns(void)
{
    static pic_t pic;
    uint8_t n, c, r, k, *to;

    z80_outp(__IO_SPRITE_SLOT, 0);
    for (n = 0; n < 42; ++n) {
        pic_get(PIC_PLAYER_F00 + n, &pic);
        cut(&pic, 26, 0, 0);
        z80_otir(bits, __IO_SPRITE_PATTERN, 128);
        cut(&pic, 26, 0, 16);
        z80_otir(bits, __IO_SPRITE_PATTERN, 128);
    }
    z80_outp(__IO_SPRITE_SLOT, 96 >> 1);
    for (n = 0; n < 11; ++n)
        z80_otir((void *)((uint16_t)small_bin + ((uint16_t)n << 7)), __IO_SPRITE_PATTERN, 128);
    for (n = 0; n < 14; ++n) {
        pic_get(PIC_KEEPER_F00 + n, &pic);
        r = pic.h / tab.keeper[n][1];
        for (c = 0; c < 6; ++c) {
            cut(&pic, r, c & 6, c & 1 ? 16 : 0);
            to = (uint8_t *)(0x2000 + (((uint16_t)n * 6 + c << 7) & 0x1FFF));
            ZXN_WRITE_MMU1(PAGE_KEEPERS + (n * 6 + c >= 64));
            for (k = 0; k < 128; ++k)
                *to++ = bits[k];
        }
    }
}

/* The characters, and each again two rows for one. */
static void tiles(void)
{
    static pic_t pic;
    const uint8_t *p;
    uint8_t *to = TILES, *tall = TILES + 42 * 32, n, y, x, b;
    uint16_t i;

    pic_get(PIC_FONT_CHARS, &pic);
    ZXN_WRITE_MMU0(pic.page);
    p = (const uint8_t *)pic.off;
    for (n = 42; n; --n)
        for (y = 8; y; --y)
            for (x = 4; x; --x) {
                b = (*p & 15) << 4 | (p[1] & 15);
                p += 2;
                *to++ = b;
                *tall = b;
                tall[4] = b;
                ++tall;
                if (x == 1)
                    tall += 4;
            }
    to = TILES + TILE_PANEL * 32;
    for (i = 0; i < 7 * 32; ++i)
        *to++ = panel_bin[i];
    /* The tall digits on the ground of the panel: entry 0 where they are clear. */
    p = TILES + (42 + 12) * 32;
    for (i = 0; i < 20 * 32; ++i) {
        b = *p++;
        if ((b & 0xF0) == 0x30)
            b &= 0x0F;
        if ((b & 0x0F) == 0x03)
            b &= 0xF0;
        *to++ = b;
    }
}

void *view_start(void)
{
    patterns();
    tiles();
    text_clear();
    view_colours();
    /* The original's window: columns 32 to 287, in twos, and rows 32 to 223. */
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 0x0F);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 16);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 143);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 32);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 223);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 16);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 143);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 32);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 223);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 16);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 143);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 32);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 223);
    ZXN_NEXTREG(REG_LAYER_2_OFFSET_X, 0);
    ZXN_NEXTREG(REG_LAYER_2_OFFSET_X_MSB, 0);
    ZXN_NEXTREG(REG_LAYER_2_OFFSET_Y, 8);          /* row 40 of the ground is the first one */
    ZXN_NEXTREG(REG_LAYER_2_CONTROL, 0x10);         /* 320 by 256, for its scroll and its columns */
    ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, SPO_L2_BANK);
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, 0xE3);
    ZXN_NEXTREG(REG_TILEMAP_TRANSPARENCY_INDEX, 3);
    ZXN_NEXTREG(REG_TILEMAP_BASE_ADDRESS, 0x00);
    ZXN_NEXTREG(REG_TILE_DEFINITIONS_BASE_ADDRESS, 0x0A);
    ZXN_NEXTREG(REG_TILEMAP_CONTROL, 0x81);         /* on, over the ULA, 40 columns */
    sp_spr_hide_all(0, 0);
    /* Sprites by the coordinates of the 320 by 256, cut by the window, the first one on top. The tilemap is over
     * the sprites, and they are over Layer 2: USL. */
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x73);
    z80_outp(__IO_LAYER_2_CONFIG, 0x02);
    return 0;
}
