/* The picture of a match: the ground on Layer 2, everybody on hardware sprites, the panel on the tilemap.
 *
 * The picture is the original's window of 256 by 192, in the middle of the 320 by 256 that the hardware has.
 * The ground is wider. Layer 2 has 320 columns of it, and a column that comes in takes the
 * place of the one that goes out. A scroll register turns the ring. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>
#include <intrinsic.h>

#include "dma/dma.h"
#include "sprite/sprite.h"
#include "game/game.h"
#include "game/text.h"
#include "rules/rules.h"
#include "view/inside.h"

#define GROUND_X    0x610               /* x of column 0 of the ground */
#define GROUND_Y    32                  /* the row of y 0 on the screen */
#define BEFORE      32                  /* columns of Layer 2 to the left of the window */

/* Sprite patterns. The first 84 are the players, two each. */
#define P_KEEPER    84                  /* six for each goalkeeper */
#define P_BALL      96
#define P_BALL_LOW  98
#define P_UNDER     101
#define P_AIM       102
#define P_BACK      106

#define SPRITES     100

typedef struct {
    int16_t x, dx;
    uint8_t y, z;
    int8_t dy, dz;
} place_t;

static place_t place[THINGS];
static uint8_t order[PLAYERS + 1];      /* from the nearest to the farthest */
static uint8_t list[SPRITES * 5];
static uint8_t *put;
static uint8_t used, was_used;
static uint16_t column;                 /* the ground's column at the left edge */
static uint16_t cam_was;
static uint8_t keeper_has[2], keeper_wants[2];
static uint8_t part;                    /* 1/18 of the pass that the picture shows */
static uint8_t wave_at, wave_wait;
static uint8_t shown_meter, shown_clock, shown_score[2];

/* ---- the ground ---- */

static void ground_column(uint16_t c)
{
    uint16_t r = c % 320;

    ZXN_WRITE_MMU0(PAGE_WORLD + (uint8_t)(c >> 5));
    ZXN_WRITE_MMU1(18 + (uint8_t)(r >> 5));
    sp_dma_copy((void *)((c & 31) << 8), (void *)(0x2000 + ((r & 31) << 8)), 256);
}

/* Shows the ground from column c on. */
static void ground_show(uint16_t c)
{
    uint16_t n;

    if (c > column) {
        n = column + 320;
        if (c - column >= 320)
            n = c;
        for (; n < c + 320; ++n)
            ground_column(n);
    } else if (c < column) {
        n = column;
        if (column - c >= 320)
            n = c + 320;
        while (n > c)
            ground_column(--n);
    }
    column = c;
    n = c % 320;
    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_X, (uint8_t)n);
    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_X_MSB, (uint8_t)(n >> 8));
}

/* ---- sprites ---- */

static void sprite(int16_t x, uint8_t y, uint8_t pattern, uint8_t flags)
{
    if (x <= -16 || x >= 320 || used == SPRITES)
        return;
    *put++ = x;
    *put++ = y;
    *put++ = flags | ((uint8_t)(x >> 8) & 1);
    *put++ = 0xC0 | pattern >> 1;
    *put++ = pattern & 1 ? 0xC0 : 0x80;
    ++used;
}

/* Where a thing is in this part of the pass. */
static int16_t now_x;
static uint8_t now_y, now_z;
static uint8_t times;                   /* part / 18, in 1/64 */

static void now(uint8_t i)
{
    const place_t *p = &place[i];

    now_x = p->x - column - GROUND_X;
    now_y = p->y;
    now_z = p->z;
    if (part < 18) {
        if (p->dx)
            now_x += (p->dx * (int16_t)times) >> 6;
        if (p->dy)
            now_y += (p->dy * (int16_t)times) >> 6;
        if (p->dz)
            now_z += (p->dz * (int16_t)times) >> 6;
    } else {
        now_x += p->dx;
        now_y += p->dy;
        now_z += p->dz;
    }
}

static void keeper_put(const thing_t *t)
{
    uint8_t k = t->id >> 7, i = t->spic - 0x80, y, c, w, cols, flags = (2 + k) << 4, pat = P_KEEPER + 6 * k;
    const uint8_t *size = tab.keeper[i];
    int16_t x = now_x + t->sxoff;

    if (x <= -48 || x >= 320)
        return;
    keeper_wants[k] = i;
    w = size[1] << 3;
    cols = (size[1] + 1) >> 1;
    y = GROUND_Y + now_y - now_z + size[0] - size[2] + 1;
    if (t->sx & 0x800) {
        flags |= SP_SPR_XMIRROR;
        x += w - 16;
    }
    for (c = cols; c; --c) {
        sprite(x, y, pat, flags);
        if (size[2] > 16)
            sprite(x, y + 16, pat + 1, flags);
        pat += 2;
        x += flags & SP_SPR_XMIRROR ? -16 : 16;
    }
}

static void player_put(const thing_t *t)
{
    uint8_t y = GROUND_Y - 24 + now_y - now_z, pat = (t->spic - 4) << 1, flags = t->id & 0x80 ? 1 << 4 : 0;
    int16_t x = now_x + t->sxoff;

    sprite(x, y, pat, flags);
    sprite(x, y + 16, pat + 1, flags);
}

static void list_make(void)
{
    uint8_t n, i, s;
    const thing_t *t;

    put = list;
    used = 0;
    for (n = 0; n < 2; ++n) {
        t = &thing[T_AIM + n];
        if (t->f1 & F1_HIDDEN)
            continue;
        now(T_AIM + n);
        s = t->step & 0x80 ? P_BACK : P_AIM + ((uint8_t)(t->step + 2) >> 1 & 3);
        sprite(now_x - 6, GROUND_Y - 16 + now_y - now_z, s, (5 + n) << 4);
    }
    for (n = 0; n < PLAYERS + 1; ++n) {
        i = order[n];
        t = &thing[i];
        now(i);
        if (i == T_BALL)
            sprite(now_x + t->sxoff - 1 + ball_odd, GROUND_Y - 5 + now_y - now_z,
                    P_BALL + ((((uint8_t)now_x ^ now_y) >> 2) & 1), 4 << 4);
        else if (t->spic & 0x80)
            keeper_put(t);
        else
            player_put(t);
    }
    t = &thing[T_SHADOW];
    if (!(t->f1 & F1_HIDDEN)) {
        now(T_BALL);
        sprite(now_x - 2, GROUND_Y - 1 + now_y, P_BALL_LOW + t->spic, 4 << 4);
    }
    for (i = T_PLAYERS; i < THINGS; ++i) {
        now(i);
        sprite(now_x - 5, GROUND_Y - 1 + now_y, P_UNDER, 4 << 4);
    }
}

static void list_send(void)
{
    uint8_t n = used, k;
    uint16_t bytes;

    while (n < was_used) {              /* those that are gone */
        *put++ = 0;
        *put++ = 0;
        *put++ = 0;
        *put++ = 0x40;
        *put++ = 0;
        ++n;
    }
    was_used = used;
    z80_outp(__IO_SPRITE_SLOT, 0);
    put = list;
    for (bytes = (uint16_t)n * 5; bytes; bytes -= k) {
        k = bytes > 250 ? 250 : bytes;
        z80_otir(put, __IO_SPRITE_ATTRIBUTE, k);
        put += k;
    }
}

static void keepers_send(void)
{
    uint8_t k, n;
    uint8_t *p;

    for (k = 0; k < 2; ++k)
        if (keeper_wants[k] != keeper_has[k]) {
            keeper_has[k] = keeper_wants[k];
            ZXN_WRITE_MMU0(PAGE_KEEPERS);
            ZXN_WRITE_MMU1(PAGE_KEEPERS + 1);
            p = (uint8_t *)(keeper_has[k] * 768);
            z80_outp(__IO_SPRITE_SLOT, (P_KEEPER + 6 * k) >> 1);
            for (n = 6; n; --n, p += 128)
                z80_otir(p, __IO_SPRITE_PATTERN, 128);
        }
}

/* ---- the panel ---- */

#define PANEL_X     14                  /* where the original has it */
#define PANEL_Y     4
#define TILE_DIGITS (uint8_t)(TILE_PANEL + 7)   /* 0 to 9, two each */
#define PLAIN       (uint8_t)(TILE_PANEL + 2)

static void digit_show(uint8_t x, uint8_t digit)
{
    uint8_t c = TILE_DIGITS + (digit << 1);

    tile_put(x, PANEL_Y, c, 8);
    tile_put(x, PANEL_Y + 1, c + 1, 8);
}

static void panel_show(void)
{
    static const uint8_t ink[8] = { 9, 9, 10, 10, 11, 11, 12, 12 };
    uint8_t n;

    if (shown_meter != meter) {
        shown_meter = meter;
        for (n = 0; n < 8; ++n)
            tile_put(PANEL_X + 1 + n, PANEL_Y, TILE_PANEL + (n <= (uint8_t)(meter + 2)), ink[n]);
    }
    if (shown_clock != clock) {
        shown_clock = clock;
        digit_show(PANEL_X + 9, clock >> 4);
        digit_show(PANEL_X + 10, clock & 0x0F);
    }
    for (n = 0; n < 2; ++n)
        if (shown_score[n] != score[n ^ (half & 1)]) {
            shown_score[n] = score[n ^ (half & 1)];
            say_at(n ? 17 : 12, 23);
            text_ink = 3;
            say_bcd(shown_score[n]);
        }
}

/* The name on the left ends at the score: its spaces go before it. */
static void name_left(uint8_t text)
{
    uint8_t *p = text_find(*text_find(text)), n = 12;

    while (n && p[n - 1] == ' ')
        --n;
    say_at(12 - n, 23);
    for (; n; --n)
        say_char(*p++);
}

static void panel_start(void)
{
    static const uint8_t marks[8] = { 6, 2, 3, 2, 4, 2, 5, 2 };
    uint8_t n;

    text_clear();
    for (n = 0; n < 12; ++n) {
        tile_put(PANEL_X + n, PANEL_Y, PLAIN, 9);
        tile_put(PANEL_X + n, PANEL_Y + 1, PLAIN, 9);
    }
    for (n = 0; n < 8; ++n)
        tile_put(PANEL_X + 1 + n, PANEL_Y + 1, (uint8_t)(TILE_PANEL + marks[n]), 9);
    text_tall = 0;
    text_ink = 3;
    name_left(half & 1 ? 0x99 : 0x98);
    say_at(20, 23);
    say(half & 1 ? 0x98 : 0x99);
    shown_meter = 0x55;
    shown_clock = shown_score[0] = shown_score[1] = 0xEE;
    panel_show();
}

/* ---- pictures ---- */

static void sort(void)
{
    uint8_t n, k, i, y;

    for (n = 1; n < PLAYERS + 1; ++n) {
        i = order[n];
        y = thing[i].sy;
        for (k = n; k && thing[order[k - 1]].sy < y; --k)
            order[k] = order[k - 1];
        order[k] = i;
    }
}

/* Takes what the last pass left. `jump`: everybody is in a new place. */
static void take(uint8_t jump)
{
    uint8_t n;
    place_t *p = place + 1;
    const thing_t *t = thing + 1;

    for (n = THINGS - 1; n; --n, ++p, ++t) {
        p->x += p->dx;
        p->y += p->dy;
        p->z += p->dz;
        p->dx = t->sx - p->x;
        p->dy = t->sy - p->y;
        p->dz = t->sz - p->z;
        if (jump || p->dx > 40 || p->dx < -40) {
            p->x = t->sx;
            p->y = t->sy;
            p->z = t->sz;
            p->dx = p->dy = p->dz = 0;
        }
    }
    sort();
}

static void crowd_wave(void)
{
    uint8_t n;

    if (++wave_wait < (goal_wait ? 3 : 14))
        return;
    wave_wait = 0;
    ++wave_at;
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREG(REG_PALETTE_INDEX, WAVE_FIRST);
    for (n = 0; n < WAVE_COUNT; ++n)
        ZXN_NEXTREGA(REG_PALETTE_VALUE_8, wave_colours[(wave_at + n) & (WAVE_COUNT - 1)]);
}

static void picture(void)
{
    uint16_t c = cam_was;

    if (part < 18) {
        times = part == 6 ? 21 : part == 12 ? 43 : (uint8_t)((uint16_t)(part << 6) / 18);
        c += ((int16_t)(cam - cam_was) * (int16_t)times) >> 6;
    } else
        c = cam;
    c -= BEFORE + GROUND_X;
    {
        uint16_t old = column;

        column = c;                     /* the sprites are for the new place */
        list_make();
        column = old;
    }
    frame_wait();
    list_send();
    ground_show(c);
    keepers_send();
    panel_show();
    crowd_wave();
}

void *view_match(void)
{
    uint8_t n;

    for (n = 0; n < PLAYERS + 1; ++n)
        order[n] = T_BALL + n;
    panel_start();
    take(1);
    cam_was = cam;
    part = 18;
    picture();
    part = 0;
    return 0;
}

void *view_wait(void)
{
    frame_wait();
    crowd_wave();
    return 0;
}

void *view_pass(void)
{
    static uint8_t last;
    uint8_t n;

    take(0);
    do {
        n = frames - last;
        if (n > 6)
            n = 1;
        last += n;
        if (!n)
            n = 1;
        part += rate * n;
        n = part;
        if (part > 18)
            part = 18;
        picture();
        part = n;
    } while (part < 18);
    part -= 18;
    if (part >= 18)
        part = 0;
    cam_was = cam;
    return 0;
}

/* ---- behind the menus: the ground in the evening, and the camera walks along it ---- */

/* The two ends of the original's camera. */
#define WALK_LEFT   (0x63E - BEFORE - GROUND_X)
#define WALK_RIGHT  (0x8C0 - BEFORE - GROUND_X)

static uint8_t walk_back, filled;

void *view_menu(void)
{
    sp_spr_hide_all(0, 0);
    was_used = 0;
    keeper_has[0] = keeper_has[1] = 0xFF;
    menu_colours();
    if (!filled) {
        for (filled = 1, column = WALK_LEFT + 320; column > WALK_LEFT; )
            ground_column(--column);
        ground_show(column);
    }
    return 0;
}

void *view_menu_frame(void)
{
    static uint8_t slow;

    if (++slow & 1)
        return 0;
    if (walk_back ? column <= WALK_LEFT : column >= WALK_RIGHT)
        walk_back ^= 1;
    ground_show(walk_back ? column - 1 : column + 1);
    return 0;
}
