/* The ball: its flight, what stops it, where it will be. And how things move. */
#include "parts.h"


#define ball_ (&thing[T_BALL])

/* ---- what stops a thing ---- */

#define GO 0                    /* nothing */
#define STOP 1
#define BOUNCE 2                /* the ball comes back from a post or a net */

static thing_t *mover;
static uint16_t at_x;           /* where the move is judged */
static uint8_t way;             /* it can change along an edge */

static int16_t absolute(int16_t v)
{
    return v < 0 ? -v : v;
}

static uint8_t is_ball(void)
{
    return mover->f1 & F1_BALL;
}

static void halve_y(int16_t v)
{
    vy = v;
    sound_ask(0x85);
}

/* The ball from the slanting front of a goal. */
static uint8_t off_front(void)
{
    vx = -((int16_t)(mover->x & 0x800 ? vx - (vy << 1) : vx + (vy << 1)) >> 1);
    halve_y(vy >> 1);
    return BOUNCE;
}

/* From a side of a goal. */
static uint8_t off_side(void)
{
    if (!is_ball())
        return STOP;
    if (mover->z >= BAR)
        return GO;
    halve_y(-vy);
    return BOUNCE;
}

/* The net stops the ball dead. */
static uint8_t in_net(void)
{
    if (is_ball()) {
        if (mover->z >= BAR)
            return GO;
        vx = vy = vz = 0;
        sound_ask(0x82);
    }
    return STOP;
}

static uint8_t off_post(void)
{
    if (!is_ball())
        return STOP;
    return mover->z >= BAR ? GO : off_front();
}

/* The ball under or at the bar. */
static uint8_t at_bar(void)
{
    return mover->z >= 0x1D && mover->z < BAR;
}

/* x along the left goal line from row a: 0x707 is the line, 0x6FB the net. */
static uint16_t left_line(uint8_t a)
{
    return (at_x + a) | 1;
}

/* And along the right one: 0x8F9 the line, 0x905 the net. */
static uint16_t right_line(uint8_t a)
{
    return (at_x + 1 - a) | 1;
}

/* The net behind, for a move across the pitch. */
static uint8_t back_net(uint8_t a)
{
    if (at_x & 0x800 ? right_line(a) != 0x905 : left_line(a) != 0x6FB)
        return GO;
    return in_net();
}

/* A side of a goal, at its near or its reach end. */
static uint8_t goal_side_at(uint16_t left, uint16_t right, uint8_t deep)
{
    uint8_t r = mover->rad;
    int16_t t;

    if (at_x & 0x800) {
        t = right - (r << 1) - at_x;
        if (!t)
            return off_side();
        if (t > 0 || t + (r << 2) + deep < 0)
            return GO;
    } else {
        t = left + (r << 1) - at_x;
        if (!t)
            return off_side();
        if (t < 0 || t - (r << 2) - deep >= 0)
            return GO;
    }
    return in_net();
}

/* At the edge of the pitch a move across becomes a move along it. */
static uint8_t slide(uint8_t straight, uint8_t right)
{
    if (is_ball())
        vy = 0;
    if (way == straight)
        return STOP;
    way = right ? 2 : 6;
    return GO;
}

static uint8_t edge_down(void)
{
    uint8_t r = mover->rad, a = mover->y + r;

    if (a == 0x7C)
        return goal_side_at(0x68A, 0x974, 0x0C);
    if (a > 0x7C)
        return mover->y < 0xBE ? GO : slide(0, way < 2);
    if (a == 0x50)
        return goal_side_at(0x6B6, 0x948, 0x0C);
    return a < 0x50 ? GO : back_net(a + (r << 1));
}

static uint8_t edge_up(void)
{
    uint8_t r = mover->rad, a = mover->y - r;

    if (a == 0x50)
        return goal_side_at(0x6B6, 0x948, 0x0C);
    if (a < 0x50)
        return mover->y > (is_ball() ? 0x1B : 0x22) ? GO : slide(4, way < 4);
    if (a == 0x7C)
        return goal_side_at(0x68A, 0x974, 0x0C);
    if (a > 0x7C)
        return GO;
    a -= r << 1;
    if (is_ball() && at_bar() && (at_x & 0x800 ? right_line(a) == 0x8F9 : left_line(a) == 0x707))
        return off_front();
    return back_net(a);
}

/* The front of a goal: its posts, its bar, and between them the way in. */
static uint8_t front(void)
{
    uint8_t r = mover->rad, a = mover->y + r;

    if (a <= 0x50)
        return GO;
    a = mover->y - r;
    if (a >= 0x7C)
        return GO;
    if (a < 0x50 || (uint8_t)(mover->y + r) > 0x7C)
        return off_post();
    return is_ball() && at_bar() ? off_front() : GO;
}

static uint8_t net_ahead(void)
{
    return mover->y < 0x50 || mover->y >= 0x7C ? GO : in_net();
}

/* Behind a goal line of the other half of the pitch: out through the front. */
static uint8_t from_behind(void)
{
    uint8_t r = mover->rad, a = mover->y + r;

    if ((uint8_t)(mover->y - r) >= 0x7C)
        return GO;
    if (a >= 0x7D)
        return goal_side_at(0x68A, 0x974, 0x0E);
    return a <= 0x50 ? GO : back_net(a + (r << 1));
}

static uint8_t edge_left(void)
{
    uint16_t u;

    if (at_x & 0x800)
        return from_behind();
    u = left_line(mover->y - mover->rad * 3);
    if (u > 0x707 || u < 0x6FB)
        return GO;
    return u == 0x6FB ? net_ahead() : front();
}

static uint8_t edge_right(void)
{
    uint16_t u;

    if (!(at_x & 0x800))
        return from_behind();
    u = right_line(mover->y - mover->rad * 3);
    if (u < 0x8F9 || u > 0x905)
        return GO;
    return u == 0x905 ? net_ahead() : front();
}

static uint8_t edges(void)
{
    uint8_t w = way, r;

    if (w & 3) {
        r = w < 4 ? edge_right() : edge_left();
        if (r || !(w & 1))
            return r;
        at_x += w < 4 ? 2 : -2;
    }
    r = w == 7 || w < 2 ? edge_down() : edge_up();
    at_x = mover->x;
    return r;
}

/* Is another thing in the way? It is when the two overlap after the move. An edge
 * that they share counts only in the direction of the move. */
static uint8_t in_way(const thing_t *q, uint8_t d)
{
    int8_t r = q->rad + mover->rad;
    int16_t dx = q->x - at_x, w = (int16_t)r << 1;
    int16_t dy = (int16_t)q->y - mover->y;

    if (dx > w || dx < -w || dy > r || dy < -r)
        return 0;
    switch (d) {
    case 0:
        return dy > 0 && dx < w && dx > -w;
    case 4:
        return dy <= 0 && dx < w && dx > -w;
    case 2:
        return dx >= 0 && dy < r && dy > -r;
    case 6:
        return dx < 0 && dy < r && dy > -r;
    case 1:
        return dy >= 0 ? dx > -w : dy > -r && dx >= 0;
    case 3:
        return dy < 0 ? dx > -w : dy < r && dx >= 0;
    case 7:
        return dy >= 0 ? dx < w : dy > -r && dx < 0;
    default:
        return dy < 0 ? dx < w : dy < r && dx < 0;
    }
}

/* What a body adds to the speed of the ball, by the way that it goes. */
static void pushed(uint8_t set, uint8_t d)
{
    const int8_t *t = &tab.push[set][(d & 0x0F) << 1];

    vx += (int16_t)t[0] << 2;
    vy += (int16_t)t[1] << 2;
}

/* The ball bounces off a player who faces along an axis. */
static void bounce_straight(const thing_t *q)
{
    int16_t dx = q->x - at_x, dy = (int16_t)mover->y - q->y;
    uint8_t up;

    if ((absolute(dx) >> 1) < absolute(dy)) {
        up = (vy < 0) ^ (dy < 0) ^ (is_ball() ? 1 : 0);
        if (!up)
            vy = -vy;
        vy >>= 1;
    } else {
        up = (vx < 0) ^ (dx < 0) ^ (is_ball() ? 1 : 0);
        if (up)
            vx = -vx;
        vx >>= 1;
    }
}

/* Off one who faces along a diagonal: along and across change places. */
static void bounce_diagonal(const thing_t *p)
{
    int16_t dx = ball_->x - p->x, dy = (int16_t)ball_->y - p->y, y2 = vy << 1;
    uint32_t t = (uint32_t)(uint16_t)vx + (uint16_t)y2;
    int16_t a = (int16_t)t, x = vx - (int16_t)(t >> 16), b = x - y2;
    uint8_t flip = b < 0;

    if ((a < 0) == (b < 0))
        flip ^= 1 ^ (dy < 0);
    else
        flip ^= dx < 0;
    if (!flip) {
        x = -x;
        y2 = -y2;
    }
    vx = y2 >> 1;
    vy = x >> 2;
}

/* The mover meets q. Returns 0 when the ball flies over or past. */
static uint8_t meet(thing_t *q, uint8_t mask)
{
    thing_t *p;
    uint8_t h;

    if (q->f1 & F1_BALL)
        p = mover;
    else if (is_ball())
        p = q;
    else {
        q->open &= mask;
        return STOP;
    }
    if (zone >= Z_KICKOFF)
        return GO;
    if ((uint8_t)(p->z + 0x17) < ball_->z)
        return GO;
    h = p->z + 0x17 - ball_->z;
    if (h >= 0x1C)
        return GO;
    if (h < 4)
        vz &= 0x00FF;
    if (p->f1 & F1_JUMP)
        vz += 0x34;
    if (!(p->f1 & F1_PAST)) {
        last_side = form_side = p->id;
        if ((p->id & 0x7F) && (uint8_t)(ball_->z - p->z) < 5) {
            holder = p->id;
            first_touch = 0;
            ball_stop();
            sound_ask(0x81);
            q->open &= mask;
            return STOP;
        }
        holder = NOBODY;
    }
    if (p->dir & 0x10)
        bounce_diagonal(p);
    else
        bounce_straight(q);
    pushed(0, p->dir);
    sound_ask(0x81);
    q->open &= mask;
    return STOP;
}

/* The goalkeeper's hands, body and feet turn the ball away. */
static uint8_t saved(void)
{
    const thing_t *g = &thing[((half << 3) ^ (mover->x >> 8)) & 8 ? KEEPER_B : KEEPER_A];
    const uint8_t *t;
    uint8_t a = g->pic - 0x82, z = ball_->z;
    int16_t d, v;

    if (g->pic < 0x82 || a == 0x0B)
        return 0;
    t = &tab.reach[a * 7];
    a = ball_->y - g->y + 0x80;
    if (a >= t[0])
        return 0;
    if (a >= t[1])
        t += 3;
    else if (a >= t[2])
        t += 5;
    else
        return 0;
    if (z >= t[0] || (uint8_t)(z + 5) < t[1])
        return 0;
    if (g->x & 0x800) {
        d = (g->x - g->y) - (mover->x - ball_->y);
        v = vx - vy;
        return d >= 0 && d < 8 && v >= 0;
    }
    d = (g->x + g->y) - (mover->x + ball_->y);
    v = vx + vy;
    return d < 0 && d >= -8 && v < 0;
}

void step_on(thing_t *p, uint8_t d)
{
    p->x += tab.step[d][0];
    p->y += tab.step[d][1];
}

/* Moves a thing one step, or finds what stops it. */
uint8_t move(thing_t *p, uint8_t d)
{
    thing_t *q;
    uint8_t n, shut;

    if (d != D_NONE && piece_wait) {
        shut = tab.collide[d][2];
        mover = p;
        at_x = p->x;
        way = d;
        n = edges();
        if (n)
            goto stop;
        d = way;
        p->f1 |= F1_PASS;
        for (q = ball_, n = PLAYERS + 1; n; ++q, --n)
            if (!(q->f1 & F1_PASS) && in_way(q, d) && meet(q, shut)) {
                p->f1 &= ~F1_PASS;
                goto stop;
            }
        p->f1 &= ~F1_PASS;
        if (zone < Z_KICKOFF && is_ball() && saved()) {
            off_front();
            goto stop;
        }
    }
    p->dir = (p->dir & 0xF0) | d;
    if (d == D_NONE)
        return 0;
    step_on(p, d);
    return 1;
stop:
    p->dir = (p->dir & 0xF0) | D_NONE;
    return 0;
}

/* ---- the flight ---- */

void ball_stop(void)
{
    ball_glide = 0;
    vz = vy = vx = 0;
    pxf = 0;
    px = ball_->x;
    py = (uint16_t)ball_->y << 8;
    pz = (uint16_t)ball_->z << 8;
}

/* The ground takes a quarter of a speed. */
static int16_t slower(int16_t v)
{
    return v < 0 ? v - (v >> 2) : (v >> 1) + (v >> 2);
}

/* Does the ball touch a head? It then loses half of its speed along the pitch. */
static uint8_t on_head(const thing_t *q)
{
    uint8_t r = q->rad + 1;
    int16_t d = q->x - ball_->x, w = (int16_t)r << 1;

    if (absolute((int16_t)ball_->y - q->y) >= r || d >= w || d <= -w || zone >= Z_KICKOFF)
        return 0;
    vz = absolute(vz);
    vx >>= 1;
    vy >>= 1;
    return 1;
}

static void headed(thing_t *q)
{
    if (q->f1 & F1_JUMP) {
        q->f1 &= ~F1_JUMP;
        if (vz < 0x200)
            vz += 0x40;
    }
    pushed(1, q->dir);
    sound_ask(0x83);
    last_side = q->id;
}

uint8_t head(const thing_t *p)
{
    if (zone >= Z_KICKOFF || ball_->z < 0x18)
        return 1;
    if ((uint8_t)(p->z + 0x18) < ball_->z || !on_head(p))
        return 1;
    headed((thing_t *)p);
    return 0;
}

/* Is the ball at the height of a bar on the bar? */
static uint8_t on_bar(void)
{
    uint8_t y = ball_->y;

    if ((uint8_t)(y - 1) >= 0x7C || (uint8_t)(y + 1) <= 0x50)
        return 0;
    at_x = ball_->x;
    if (at_x & 0x800)
        return right_line(y - 3) > 0x8F9 && right_line(y + 3) < 0x905;
    return left_line(y - 3) < 0x707 && left_line(y + 3) > 0x6FB;
}

/* One step down. Returns 0 when something is there. */
static uint8_t fall(void)
{
    thing_t *q;
    uint8_t n;

    if (ball_->z < 0x18)
        return 1;
    for (q = &thing[T_PLAYERS], n = PLAYERS; n; ++q, --n)
        if ((uint8_t)(q->z + 0x18) >= ball_->z && on_head(q)) {
            headed(q);
            return 0;
        }
    if (ball_->z != BAR || !on_bar())
        return 1;
    vz = -vz;
    sound_ask(0x83);
    return 0;
}

static void up_down(void)
{
    uint8_t h, n;

    if (!(vz & 0xFFC0) && !(pz >> 8)) {
        pz = 0;
        vz = 0;
        ball_->z = 0;
        return;
    }
    vz -= 0x14;
    pz += vz;
    if (pz & 0x8000) {
        sound_ask(0x80);
        pz = -pz;
        vz = (uint16_t)-vz >> 1;
    }
    h = pz >> 8;
    n = ball_->z;
    if (n == h)
        return;
    if (n > h) {
        for (n -= h; n; --n) {
            if (!fall())
                goto stay;
            --ball_->z;
        }
        return;
    }
    for (n = h - n; n; --n) {
        if (ball_->z + 4 == BAR && on_bar()) {
            vx = vy = vz = 0;
            goto stay;
        }
        ++ball_->z;
    }
    return;
stay:
    pz = (uint16_t)ball_->z << 8;
}

/* Along and across: single steps on the line from where it is to where it goes. */
static void along(void)
{
    uint8_t g = ball_glide, x, dx, dy, left, up, main_way, both, major, minor, n, y;
    uint16_t to;
    int8_t e;
    int16_t d;
    int32_t p;

    if (g)
        --ball_glide;
    else if (!ball_->z)
        vx = slower(vx);
    p = ((int32_t)px << 8 | pxf) + vx;
    pxf = p;
    px = (uint32_t)p >> 8;
    to = px + (pxf >> 7);
    ball_odd = to;
    to &= ~1;
    d = to - ball_->x;
    left = d < 0;
    dx = (uint8_t)(left ? -(uint8_t)d : (uint8_t)d) >> 1;
    if (!g && !ball_->z)
        vy = slower(vy);
    py += vy;
    y = (py + 0x80) >> 8;
    up = y < ball_->y;
    dy = up ? ball_->y - y : y - ball_->y;
    if (dy >= dx) {
        if (!dy)
            return;
        major = dy;
        minor = dx;
        main_way = up ? 4 : 0;
        if (dy < (uint8_t)(dx << 1))
            ball_->f2 &= ~F2_TURN;
    } else {
        major = dx;
        minor = dy;
        main_way = left ? 6 : 2;
        if ((uint8_t)(dy << 1) >= dx)
            ball_->f2 &= ~F2_TURN;
    }
    both = up ? (left ? 5 : 3) : left ? 7 : 1;
    e = (int8_t)-major >> 1;
    for (n = major; n; --n) {
        x = (uint8_t)e + minor > 0xFF;
        e += minor;
        if (x)
            e -= major;
        if (!move(ball_, x ? both : main_way)) {
            px = ball_->x;
            pxf = 0;
            py = (uint16_t)ball_->y << 8;
            return;
        }
        ball_out();
    }
}

void ball(void)
{
    if (zone >= Z_KICKOFF) {
        if (piece_done) {
            if (((uint16_t)vz | (uint16_t)vy | (uint16_t)vx | pz) & 0xFF00)
                goto fly;
            camera_reset();
            ball_->z = 0;
        }
        if (zone != Z_KICKOFF) {
            ball_->x = piece_x;
            ball_->y = piece_y;
            ball_stop();
        }
        piece_done = 0;
        ball_odd = 0;
        cam_on = 0xFF;
        return;
    }
    find_zone();
fly:
    if (holder != NOBODY) {
        ball_out();
        if (cam_mode == 1)
            cam_on = 0xFF;
        return;
    }
    cam_on = 0xFF;
    ball_->f2 |= F2_TURN;
    along();
    up_down();
}

/* The same flight without the players, to know where the ball comes low enough
 * to play, where it first hits the ground, and where it crosses a goal line. */
void foresee(void)
{
    uint8_t wait, low, t = 0, y, x_f;
    int16_t v = vz, v_y = vy, v_x = vx;
    uint16_t z, yy, x, u;
    int32_t p;

    fly_flags = 0;
    if (holder != NOBODY) {
        land_y = hit_y = ball_->y;
        land_x = hit_x = ball_->x;
        land_t = 0;
        return;
    }
    wait = ball_glide;
    low = wait >= 0x20 ? wait - 0x1F : wait;
    z = pz;
    yy = py;
    x = px;
    x_f = pxf;
    for (;;) {
        if (wait)
            --wait;
        else if (!(z >> 8)) {
            v_y = slower(v_y);
            v_x = slower(v_x);
        }
        ++t;
        yy += v_y;
        y = yy >> 8;
        if (y < 0x29 || y >= 0xB4)
            break;
        p = ((int32_t)x << 8 | x_f) + v_x;
        x_f = p;
        x = (uint32_t)p >> 8;
        if (x & 0x800) {
            u = x - y;
            if ((fly_flags & 4) || y < 0x30 || y >= 0x9C) {
                if (u >= 0x8F8)
                    break;
            } else if (u >= 0x8E5)
                goto line;
        } else {
            u = x + y;
            if ((fly_flags & 4) || y < 0x30 || y >= 0x9C) {
                if (u < 0x707)
                    break;
            } else if (u < 0x71A) {
line:
                fly_flags |= 4;
                line_y = y;
                line_z = z >> 8;
                line_t = t;
            }
        }
        if ((v & 0xFFC0) || (z >> 8)) {
            v -= 0x14;
            z += v;
            if (z & 0x8000) {
                v = (uint16_t)-v >> 1;
                z = -z;
                if (fly_flags & 2)
                    continue;
                fly_flags |= 2;
                hit_y = y;
                hit_x = x & ~1;
                hit_t = t;
                if (fly_flags & 1)
                    continue;
                goto lands;
            }
        } else if (!wait)
            break;
        if (--low || (fly_flags & 1) || (z >> 8) >= 0x1E)
            continue;
lands:
        fly_flags |= 1;
        land_y = y;
        land_x = x & ~1;
        land_t = t;
    }
    if (!(fly_flags & 2)) {
        hit_y = y;
        hit_x = x & ~1;
        hit_t = t;
    }
    if (!(fly_flags & 1)) {
        land_y = y;
        land_x = x & ~1;
        land_t = t;
    }
}

/* ---- the original's camera, which the rules ask about ---- */

void camera_reset(void)
{
    cam_lo = 0x60;
    cam_hi = 0x81;
    cam_mode = 0;
}

static void camera_step(uint8_t right)
{
    if (right) {
        if (cam + 0xFF > 0x9BE)
            return;
        cam += 2;
    } else {
        if (cam + 0xFF <= 0x73E)
            return;
        cam -= 2;
    }
    cam_moved = 0xFF;
}

/* Keeps the ball between two edges, and goes faster when it is far out. */
void camera(void)
{
    int16_t d = ball_->x - cam - 0x10;
    uint8_t was = cam_mode, right;

    cam_moved = 0;
    if (d < 0) {
        cam_mode = 1;
        right = 0;
    } else if (d >= 0xE0) {
        cam_mode = 1;
        right = 1;
    } else if ((uint8_t)d < cam_lo) {
        cam_lo = 0x70;
        right = 0;
    } else if ((uint8_t)d < cam_hi) {
        camera_reset();
        return;
    } else {
        cam_hi = 0x71;
        right = 1;
    }
    if (was == 1)
        camera_step(right);
    camera_step(right);
}

/* The camera goes to the ball at once. */
void camera_begin(void)
{
    uint8_t n;

    camera_reset();
    cam = 0x680;
    for (n = 0x80; n; --n)
        camera_step(1);
    do
        camera();
    while (cam_moved);
}
