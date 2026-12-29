/* What the rules and the computer players both use, in main memory. */
#include "parts.h"

uint16_t seed_lo = 0x6F4A, seed_hi = 0x216E;
uint16_t aim_x;
uint8_t aim_y;

uint8_t spot_of(uint8_t id)
{
    return id & 0x80 ? (id & 7) + 5 : id - 1;
}

/* The thing of a player's number. */
thing_t *player_of(uint8_t id)
{
    thing_t *p = &thing[T_PLAYERS];

    while (p->id != id)
        ++p;
    return p;
}

thing_t *other_keeper(const thing_t *p)
{
    return &thing[p->id & 0x80 ? KEEPER_A : KEEPER_B];
}

/* 0x80 for a player who attacks the left goal in this half, or 0. */
uint8_t leftward(const thing_t *p)
{
    return (half & 1 ? 0x80 : 0) ^ (p->id & 0x80);
}

uint8_t gap(uint8_t a, uint8_t b)
{
    return a < b ? b - a : a - b;
}

uint16_t rnd(void)
{
    uint8_t h1 = seed_lo >> 8, l2 = seed_hi, c;
    uint32_t t;
    uint16_t bc, de;

    /* The two carries of the original's shift by two go in at its end. */
    t = ((uint32_t)(uint16_t)(seed_hi << 1) << 1) | (seed_hi >> 15);
    c = t >> 16;
    bc = (uint16_t)((uint8_t)(h1 << 1) | c) << 8 | (uint8_t)(t >> 8);
    de = (uint16_t)((uint8_t)(l2 << 1) | (h1 >> 7)) << 8 | (uint8_t)((h1 << 1) | (h1 >> 7));
    t = (uint32_t)seed_lo + bc;
    seed_lo = t;
    seed_hi += de + (uint16_t)(t >> 16);
    if (seed_hi & 0x8000)
        seed_hi &= 0x7FFF;
    else if (!++*(uint8_t *)&seed_lo) {
        seed_lo += 0x100;
        if (!(seed_lo & 0xFF00))
            ++seed_hi;
    }
    return seed_lo;
}

/* The way from a player to a point. 0xFF: it is there. With `straight` it goes
 * along the longer side first, and by a diagonal only when both are equal. */
uint8_t toward(const thing_t *p, uint16_t x, uint8_t y, uint8_t straight)
{
    int16_t d = p->x - x;
    uint8_t w = 0xFF, v, reach;

    if (d) {
        w = d > 0 ? 0xF7 : 0xFB;
        if (d < 0)
            d = -d;
        if ((d >> 8) & 0xFE)
            return w;
    }
    reach = (uint16_t)d >> 1;
    if (y == p->y)
        return w;
    v = y > p->y ? 0xFD : 0xFE;
    if (straight) {
        y = gap(y, p->y);
        if (y < reach)
            return w;
        if (y != reach)
            return v;
    }
    return w & v;
}

/* A player that something stops goes around it. Returns the joystick, or 0 when
 * nothing stops him. */
uint8_t around(thing_t *p)
{
    uint8_t a = p->dir, face = (a >> 4) & 7, t;

    if (!(a & 0x80) && ((a & 8) || (a & 7) != face)) {
        t = (p->turn & 0xF8) | 5;
        if (t < 0x10) {
            t = ((t - 0x10) & 0x0F) ^ 0x78;
            if (t & 8)
                t += 0x10;
        } else
            t -= 0x10;
        p->turn = t;
        face = (t & 8 ? face - 1 : face + 1) & 7;
    } else {
        if (!(p->turn & 7))
            return 0;
        --p->turn;
    }
    return PUSH(tab.dirjoy[face]);
}

