/* The computer: what it presses for a player. */
#include "rules/parts.h"

uint8_t weave = 0x20;

#define ball_ (&thing[T_BALL])

/* Goes to a point, and now and then changes how. */
static uint8_t weave_to(thing_t *p, uint16_t x, uint8_t y, uint8_t straight)
{
    uint8_t d = p->dir & 0x88;

    if (d == 0 || d == 0x88)
        weave = 0x18;
    else {
        straight ^= 1;
        if (!--weave) {
            p->turn |= 4;
            weave = 0x18;
        }
    }
    return toward(p, x, y, straight & 1);
}


/* Where the ball can be had. Returns a carry of the original, which decides
 * between a straight way and a diagonal in one place. */
static uint8_t where_ball(const thing_t *p)
{
    uint8_t v;
    uint16_t s;

    aim_x = land_x;
    aim_y = land_y;
    if (control_far[p->slot & 0x40 ? 1 : 0] == 0xFF) {
        aim_x = hit_x;
        aim_y = hit_y;
    }
    if (skill != 2)
        return skill < 2;
    if ((p->slot & 0x3F) != 8) {
        aim_x = ball_->x;
        aim_y = ball_->y;
    }
    if (!ball_->z)
        return 0;
    v = (uint16_t)vx >> 8;
    v += v >> 7;
    aim_x += (int8_t)(v << 1);
    v = (uint16_t)vy >> 8;
    v += v >> 7;
    s = (uint16_t)(uint8_t)(v << 1) + aim_y;
    aim_y = s;
    return s >> 8;
}

/* Is somebody of six within one row and one column of a spot? */
static uint8_t someone(const uint8_t *s, uint8_t row, uint8_t col)
{
    uint8_t n;
    int16_t d;

    for (n = 6; n; --n, ++s) {
        d = (int16_t)(*s & 7) - row;
        if (d < -1 || d > 1)
            continue;
        d = (int16_t)(*s & 0xF8) - col;
        if (d >= -8 && d <= 8)
            return 1;
    }
    return 0;
}

/* Can a pass go this way? */
static uint8_t pass_lands(const thing_t *p, uint8_t spot, uint8_t d)
{
    uint8_t col = spot & 0xF8, row = spot & 7, n, reach, c;
    const uint8_t *own = spots, *others = spots + 6;

    if (meter & 0x80)
        return 0;
    n = (meter & 0xFE) + 1;
    reach = n << 3;
    if (d & 3) {
        if (d & 4) {
            if (col < reach)
                return 0;
            col -= reach;
        } else {
            col += reach;
            if (col < reach || col >= 0xD1)
                return 0;
        }
    }
    c = d - 2;
    if (c & 3) {
        row = c & 4 ? row + n : row - n;
        if (row >= 8)
            return 0;
    }
    if (p->id & 0x80) {
        own = others;
        others = spots;
    }
    if (!someone(own, row, col))
        return 0;
    if ((p->f2 & (F2_TURN | F2_NEAR)) || skill < 2)
        return 1;
    return !someone(others, row, col);
}

/* The ways in which a neighbour stands, 0xFF for none. */
static uint8_t beside(const thing_t *p, const thing_t *q)
{
    uint8_t a = gap(p->y, q->y), i = p->y < q->y ? 4 : 0;
    int16_t d = p->x - q->x;
    uint8_t l = d;

    if (a >= 0x1C)
        return 0xFF;
    a <<= 1;
    if (d < 0) {
        if (l < 0xC8)
            return 0xFF;
        d += a;
        return tab.near[i + (d >= 0)];
    }
    if (l > 0x38)
        return 0xFF;
    return tab.near[i + 2 + (d < a)];
}

static uint8_t beside_all(const thing_t *p)
{
    uint8_t n, w;

    for (n = 0; n < 4; ++n) {
        if (control[n] == NOBODY || control[n] == p->id)
            continue;
        w = beside(p, player_of(control[n]));
        if (w != 0xFF)
            return w;
    }
    return 0xFF;
}

/* The ways in which a shot can go in. */
static uint8_t shots(thing_t *p)
{
    uint8_t left = leftward(p), a;
    uint16_t x = p->x, w = (uint16_t)p->y << 1;

    if (!((left >> 4) ^ ((x >> 8) & 8)))
        return 0;
    a = p->y >= NEAR_BALL && p->y < FAR_BALL;
    if (!(x & 0x800)) {
        if (x >= 0x72E)
            return 0;
        a <<= 1;
        if (x + w < 0x783) {
            if (x + w >= 0x783 - 0x28)
                a |= 1;
            else
                p->f2 |= F2_NEAR;
        }
        a <<= 1;
        if (x - w < 0x617 && x - w >= 0x617 - 0x84)
            a |= 1;
        a <<= 1;
        if (x < 0x6B7) {
            if (x >= 0x6B7 - 0x24)
                a |= 1;
            else
                p->f2 |= F2_NEAR;
        }
        return a << 4;
    }
    if (x < 0x8C0)
        return 0;
    a <<= 7;
    if (x >= 0x96C)
        p->f2 |= F2_NEAR;
    else if (x >= 0x96C - 0x24)
        a |= 0x08;
    if (x - w >= 0x8A4)
        p->f2 |= F2_NEAR;
    else if (x - w >= 0x8A4 - 0x28)
        a |= 0x02;
    if (x + w < 0xA6C && x + w >= 0xA6C - 0x84)
        a |= 0x01;
    return a << 1 | a >> 7;
}

/* Is the goalkeeper too far from the line of a shot along a diagonal? */
static uint8_t past_keeper(const thing_t *p, const thing_t *g)
{
    int16_t d = ball_->x - g->x - ((g->x >> 10) & 1);
    uint8_t l, a = p->y - g->y;
    uint16_t s;

    if (bit(g->x & 0x800) != bit(d < 0))
        return 1;
    if (d < 0)
        d = -d;
    l = d;
    if (l & 0x80)
        return meter < 4 || !first_touch ? 0 : 1;
    if (p->y >= g->y) {
        s = (uint16_t)a + l;
        return (uint8_t)(s >> 1) < a;
    }
    s = (uint16_t)((uint8_t)(a + l) >> 1) + a;
    return s < 0x100;
}

/* A shot at the goal, or 0. */
static uint8_t shoot(thing_t *p)
{
    uint8_t w, d;
    const thing_t *g;

    p->f2 &= ~F2_NEAR;
    if (!((meter + 2) & 0xFC))
        return 0;
    w = shots(p);
    if (!w)
        return 0;
    w &= beside_all(p);
    if (!w)
        return 0;
    g = other_keeper(p);
    if (w & 0x10) {
        d = gap((uint8_t)p->x, (uint8_t)g->x);
        if (d >= 6 && (p->y < g->y || (uint8_t)(p->y - g->y) < (uint8_t)(d - 6)))
            return 0xFC;
    }
    if (w & 0x20)
        return 0xEC;
    if (w & 0x02)
        return 0xF4;
    if ((w & 0x80) && past_keeper(p, g))
        return 0xEE;
    if ((w & 0x01) && past_keeper(p, g))
        return 0xF6;
    if (w & 0x40)
        return 0xEA;
    if (w & 0x04)
        return 0xF2;
    return 0;
}

static uint8_t way_out;

/* Runs with the ball toward the other goal, around one player. Returns 1 when
 * way_out is the answer. */
static uint8_t dodge(thing_t *p, const thing_t *q)
{
    uint8_t left = leftward(p), b = left ? 0xEF : 0xF7, l, a, behind, reach;
    int16_t d = p->x - q->x;

    way_out = b;
    if (p->f2 & F2_NEAR) {
        if (meter & 0x80)
            b &= 0xFE;
        else if (meter < 2)
            b = (b & 0xFE) ^ 0x18;
        else
            b = (ball_->y < 0x64 ? b & 0xE2 : b & 0xFC) ^ 0x18;
        way_out = b;
        return 1;
    }
    behind = p->y < q->y;
    a = gap(p->y, q->y);
    if (bit(left) == bit(d < 0)) {
        if (a >= 0x10)
            return 0;
        l = d;
        if (d < 0)
            l = -l;
        if (l >= 0x0C)
            return 0;
        reach = 1;
    } else {
        if (d < 0)
            d = -d;
        if (d >= 0x30)
            return 0;
        l = (uint8_t)d >> 1;
        if (a < l) {
            /* The other one is more in front than beside. */
            if (behind) {
                b &= 0xFD;
                a = 0x2F - p->y;
                if (p->y >= 0x2F)
                    goto open;
            } else {
                b &= 0xFB;
                a = p->y - 0xAF;
                if (p->y < 0xAF)
                    goto open;
            }
            if (a >= 3) {
                way_out = ((b | 0x18) ^ 0x06) & 0xFE;
                return 1;
            }
            if (bit(left) != (uint8_t)((p->x >> 8) & 1)) {
                /* An even number of bits in the high byte of x. */
                a = p->x >> 8;
                a ^= a >> 4;
                a ^= a >> 2;
                a ^= a >> 1;
                if (!(a & 1)) {
                    way_out = (b ^ 0x06) & 0xFE;
                    return 1;
                }
            }
            p->dir = tab.joydir[((b ^ 0x18) >> 1) & 0x0F] << 4;
            p->f2 |= F2_TURN;
            way_out = 0xFF;
            return 1;
open:
            way_out = b;
            if (l >= 9)
                return 1;
            way_out = b | 0x18;
            p->f2 |= F2_SIDE;
            return 1;
        }
        reach = a < 8;
    }
    if (behind ? p->y >= 0x2F : p->y < 0xAF)
        return reach;
    p->f2 |= F2_TURN;
    if (opt_meter < 2 && meter >= 2)
        return 0;
    way_out = b & 0xFE;
    return opt_meter < 2;
}

static uint8_t dribble(thing_t *p)
{
    uint8_t n;

    p->f2 &= ~(F2_TURN | F2_SIDE);
    for (n = 0; n < 4; ++n)
        if (control[n] != NOBODY && control[n] != p->id && dodge(p, player_of(control[n])))
            return way_out;
    dodge(p, other_keeper(p));
    return way_out;
}

/* The computer has the ball: shoot, pass or run. */
static uint8_t with_ball(thing_t *p)
{
    uint8_t side = leftward(p), w, spot, n, d, *s;

    w = shoot(p);
    if (w)
        return w;
    n = ((p->id & 0x7F) - 1) << 1 | bit(side);
    w = side ? 0xE0 : 0x07;
    d = tab.passes[n] & beside_all(p);
    if (!d)
        return dribble(p);
    if (!(p->f2 & (F2_TURN | F2_NEAR))) {
        if (p->f2 & F2_SIDE)
            w |= 0x18;
        d &= w;
        if (!d)
            return dribble(p);
    }
    s = &spots[spot_of(p->id)];
    spot = *s;
    *s = 0xFF;
    for (n = 0; n < 8; ++n) {
        w = side ? 0x80 >> n : 1 << n;
        if (!(d & w))
            continue;
        w = tab.order[side ? 1 + n : 8 - n];
        if (!pass_lands(p, spot, w))
            continue;
        if (((w - 2) & 3) && !(((w << 4) ^ p->dir) & 0x70))
            return 0xFE;
        return tab.dirjoy[w] << 1;
    }
    return dribble(p);
}

/* The computer's goalkeeper. */
static uint8_t keep(const thing_t *p)
{
    const uint8_t *t;
    uint8_t n, way, d;

    if (!((last_side ^ p->id) & 0x80) ? 0 : line_y < 0x4C || line_y >= 0x80)
        return 0xFF;
    d = line_y + 3;
    if (d < p->y) {
        t = tab.dive[1];
        n = 4;
        way = 0xFC;
    } else if ((uint8_t)(d - p->y) < 6) {
        t = tab.dive[0];
        n = 1;
        way = 0xFE;
    } else {
        t = tab.dive[5];
        n = 8;
        way = 0xFA;
    }
    d = line_y + 0x80 - p->y;
    for (; n; --n, t += 5)
        if (d < t[0] && d >= t[1] && line_z < t[2] && line_z >= t[3] && line_t < t[4])
            return way;
    return 0xFF;
}

/* The computer at a kick-off, a corner, a throw-in. */
static uint8_t at_piece(thing_t *p)
{
    uint8_t a, l;

    if (!((last_side ^ p->id) & 0x80)) {
        a = around(p);
        if (a)
            return a;
        return PUSH(toward(p, ball_->x, ball_->y & 0x80 ? 0x97 : 0x47, bit(ball_->y & 0x80)));
    }
    if (piece_wait != 1)
        return 0xFF;
    l = rnd();
    if (zone < Z_CORNER) {
        if (l & 1)
            return (uint8_t)(0xF8 | (l & 0x80 ? 4 : 2)) | 0;
        a = 0xE8 | (l & 0x80 ? 4 : 2);
        return p->x & 0x800 ? a ^ 0x18 : a;
    }
    if (zone < Z_THROW)
        l = (uint8_t)rnd() & 7;
    else if (!(l & 3))
        l &= 7;
    else
        l = (l & 3) | (leftward(p) ? 4 : 0);
    return tab.dirjoy[l] << 1;
}

/* Puts a loose player on the ball of somebody else. */
static uint8_t chase(thing_t *p)
{
    int16_t d = ball_->x - p->x;
    uint8_t behind = bit(leftward(p)) ^ bit(d < 0), a;
    const thing_t *h;

    if (d < 0)
        d = -d;
    if (!behind) {
        if (d >= 4) {
            where_ball(p);
            if (!skill) {
                h = player_of(holder);
                a = h->dir << 1;
                if (!(a & 0x60) || !((a ^ leftward(p)) & 0x80)) {
                    aim_x = h->x + (leftward(p) ? 0x12 : -0x12);
                    aim_y = h->y;
                }
            }
            return PUSH(weave_to(p, aim_x, aim_y, ball_->dir ^ 1));
        }
    } else if (d >= 0x12) {
        /* 4 to 6 stay back, 3 only when he is far, or on two parts of the pitch. */
        a = p->id & 0x7F;
        if (a > 3 || (a == 3 && d >= 0x25))
            goto retreat;
        if (a == 3) {
            a = (p->x >> 8) & 0x0F;
            a ^= a >> 2;
            if (!((a ^ a >> 1) & 1))
                goto retreat;
        }
        a = around(p);
        if (a) {
            p->turn &= ~4;
            return a;
        }
        where_ball(p);
        goto cut;
    }
    where_ball(p);
    a = ball_->dir;
    aim_x += a & 4 ? -0x12 : 0x12;
    if (!(a & 3))
        where_ball(p);
cut:
    return PUSH(weave_to(p, aim_x, aim_y, (uint8_t)(ball_->y - p->y + 6) < 0x0D));
retreat:
    a = around(p);
    if (a)
        return a;
    a = where_ball(p);
    return PUSH(toward(p, aim_x, aim_y, a) ^ 0x0F);
}

/* What the computer presses for a player. */
uint8_t computer(thing_t *p)
{
    uint8_t w;

    if (!(p->id & 0x7F))
        return keep(p);
    if (holder == p->id)
        return with_ball(p);
    if (holder == NOBODY && zone >= Z_KICKOFF)
        return at_piece(p);
    if (!skill || (p->turn & 7)) {
        w = around(p);
        if (w)
            return w;
    }
    if (holder != NOBODY)
        return chase(p);
    where_ball(p);
    w = weave_to(p, aim_x, aim_y, ball_->f2 & F2_TURN ? 0 : 1);
    if (w == 0xFF) {
        if (skill != 2)
            p->turn |= 6;
        else if (p->x == ball_->x && (uint8_t)(ball_->y - p->y + 2) < 4)
            p->turn |= 4;
    }
    return PUSH(w);
}

#ifdef __SDCC
/* From another bank, by sp_far16_ptr. */
void *computer_far(void *p)
{
    return (void *)(uint16_t)computer(p);
}
#endif
