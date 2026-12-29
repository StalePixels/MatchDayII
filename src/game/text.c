#include <stdint.h>
#include <arch/zxn.h>
#include "game/game.h"
#include "game/text.h"

#define AT(a)   ((uint8_t *)((a) - 0xC000))

uint8_t text_x, text_y, text_ink, text_tall;
static uint8_t wants;                   /* what the next characters are for */

void tile_put(uint8_t x, uint8_t y, uint8_t tile, uint8_t ink)
{
    uint8_t *p = TMAP + ((uint16_t)y * 40 + x) * 2;

    if (x < 40 && y < 32) {
        *p = tile;
        p[1] = ink << 4;
    }
}

void text_clear(void)
{
    uint8_t *p = TMAP;
    uint16_t n;

    for (n = 40 * 32; n; --n) {
        *p++ = 0;
        *p++ = 0;
    }
    text_x = text_y = 0;
}

void say_at(uint8_t x, uint8_t y)
{
    text_x = x;
    text_y = y;
}

static void character(uint8_t c)
{
    c -= 0x20;
    if (c >= 5) {
        c -= 0x0A;
        if (c >= 0x10)
            c -= 7;
    }
    if (text_tall) {
        c = 42 + (c << 1);
        tile_put(text_x + 4, text_y + 4, c, text_ink);
        tile_put(text_x + 4, text_y + 5, c + 1, text_ink);
    } else
        tile_put(text_x + 4, text_y + 4, c, text_ink);
    ++text_x;
}

uint8_t *text_find(uint8_t code)
{
    uint8_t *p;

    ZXN_WRITE_MMU0(PAGE_HIGH);
    ZXN_WRITE_MMU1(PAGE_HIGH + 1);
    if (code >= 0x7E) {
        p = AT(0xC57B);
        code -= 0x7E;
    } else if (code >= 0x60) {
        p = AT(0xF14E);
        code -= 0x60;
    } else {
        p = AT(0xC997);
        code -= 8;
    }
    do
        while (*p++ != 0xFF)
            ;
    while (code--);
    return p;
}

void say_char(uint8_t c)
{
    switch (wants) {
    case 1:
        text_ink = c;
        wants = 0;
        return;
    case 2:
        text_x = c;
        wants = 3;
        return;
    case 3:
        text_y = c;
        wants = 0;
        return;
    case 4:
        wants = 0;
        return;
    }
    if (c >= 0x20 && c < 0x60) {
        character(c);
        return;
    }
    switch (c) {
    case 0:
        text_clear();
        return;
    case 1:
        text_y += text_tall ? 2 : 1;
        text_x = 0;
        return;
    case 2:
        while (text_x < 32)
            character(' ');
        return;
    case 3:
        text_tall = 0;
        return;
    case 4:
        text_tall = 1;
        return;
    case 5:
        wants = 1;
        return;
    case 6:
        wants = 2;
        return;
    case 7:                             /* the colours of the whole screen */
        wants = 4;
        return;
    }
    say(c);
}

void say(uint8_t code)
{
    uint8_t *p = text_find(code);

    while (*p != 0xFF)
        say_char(*p++);
}

void say_bcd(uint8_t n)
{
    say_char(n >> 4 ? '0' + (n >> 4) : ' ');
    say_char('0' + (n & 0x0F));
}
