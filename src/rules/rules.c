/* The match: whose control goes where, the players, the goalkeepers, set pieces. */
#include "parts.h"


uint8_t rest_wait, pressed, keeper_wait, dive_wait, dive_step;
uint8_t mode_a, mode_b;
static kick_t *kick_now;

#define ball_ (&thing[T_BALL])

/* ---- whose control ---- */

/* How far a player is from a point: the larger of the way across and half of the
 * way along. 0xFFFF is too far to count. */
static uint16_t distance(const thing_t *p, uint16_t x, uint8_t y)
{
    uint8_t a = gap(p->y, y);
    int16_t d = p->x - x;
    uint16_t h;

    if (d < 0) {
        h = (uint16_t)(-d + 1) >> 1;
        if (h > 0xFF)
            return 0xFFFF;
    } else {
        h = (uint16_t)d >> 1;
        if (h > 0xFF)
            return 0xFFFF;
    }
    return h > a ? h : a;
}

uint8_t near_limit;      /* the farthest that can still get the ball low */
static uint8_t best_id, best_far;

/* The player of a team, without `not`, who is nearest to the ball when it is low
 * enough to play, or else to where it first hits the ground. */
static void nearest(uint8_t team, uint8_t not)
{
    thing_t *p;
    uint8_t n, low = 0xFF, hit = 0xFF;
    uint16_t d;

    for (p = &thing[T_PLAYERS], n = PLAYERS; n; ++p, --n) {
        if (p->id == not || (p->id & 0x80) != team || !(p->id & 0x7F))
            continue;
        d = distance(p, land_x, land_y);
        if (d < low && d < near_limit) {
            low = d;
            best_id = p->id;
        }
        if (low == 0xFF && d != 0xFF) {
            d = distance(p, hit_x, hit_y);
            if (d < hit) {
                hit = d;
                best_id = p->id;
            }
        }
    }
    best_far = low;
}

/* Two people in one team: both nearest players, and each person keeps a player
 * as long as possible. */
static void two_nearest(uint8_t team, uint8_t first)
{
    uint8_t e = first, d;

    nearest(team, first);
    d = zone < Z_KICKOFF ? best_id : NOBODY;
    if (e != control[0] && (e == control[1] || d == control[0]
            || (d != control[1] && !(control_swap & 1)))) {
        control[0] = d;
        control[1] = e;
        control_swap = 0xFF;
    } else {
        control[0] = e;
        control[1] = d;
        control_swap = 0;
    }
}

/* What each value of a mode does with a team's nearest player. */
#define M_COMPUTER 0
#define M_FIRST 1
#define M_SECOND 2
#define M_BOTH 3

/* Bit 1 is a person in team A, bit 0 one in team B. 4 and 5 have two people in
 * team A or B against the computer. */
void control_mode(uint8_t mode)
{
    if (mode == 4)
        mode = 6;
    control[0] = control[1] = control[2] = control[3] = NOBODY;
    mode_a = !(mode & 2) ? M_COMPUTER : mode & 4 ? M_BOTH : M_FIRST;
    mode_b = !(mode & 1) ? M_COMPUTER : mode & 4 ? M_BOTH : mode_a == M_FIRST ? M_SECOND : M_FIRST;
    thing[T_AIM + 1].f2 = mode_a == M_BOTH || mode_b == M_BOTH ? 0x10 : 0;
}

static void give(uint8_t mode, uint8_t team)
{
    uint8_t n = team ? 1 : 0;

    if (holder != NOBODY && (holder & 0x80) == team) {
        best_id = holder;
        best_far = 0xFF;
    } else {
        near_limit = (land_t >> 1) + 0x10;
        nearest(team, 0x7F);
    }
    if (mode == M_BOTH)
        two_nearest(team, best_id);
    else if (mode == M_COMPUTER) {
        control[2 + n] = best_id;
        control_far[n] = best_far;
    } else
        control[mode - M_FIRST] = best_id;
}

void choose(void)
{
    give(mode_a, 0);
    give(mode_b, 0x80);
}

/* ---- the joystick of a computer player ---- */

/* A person's joystick, or what the computer presses. */
static uint8_t stick(thing_t *p, uint8_t n)
{
    return n < 2 ? joy[n] : COMPUTER(p);
}

/* ---- set pieces ---- */

/* The formation zones of both teams. A team sees the pitch from its own end. */
static void formations(uint8_t a, uint8_t b)
{
    uint8_t n = !(form_side & 0x80) ? (opt_tactics[0] ? 2 : 1) : 0;

    form[0] = &tab.form[n][a * 6];
    n = form_side & 0x80 ? (opt_tactics[1] ? 2 : 1) : 0;
    form[1] = &tab.form[n][b * 6];
}

static void set_zone(uint8_t a, uint8_t b)
{
    zone = a;
    if (half & 1)
        formations(b, a);
    else
        formations(a, b);
}

/* The zone of the pitch where the ball comes down. */
void find_zone(void)
{
    uint8_t c = hit_y < NEAR_BALL ? 0 : hit_y < FAR_BALL ? 5 : 10, b = c + 4;

    if (hit_x >= 0x700) {
        --b, ++c;
        if (hit_x >= 0x7A0) {
            --b, ++c;
            if (hit_x >= 0x860) {
                --b, ++c;
                if (hit_x >= 0x900)
                    --b, ++c;
            }
        }
    }
    set_zone(c, b);
}

/* Speeds of a corner, a throw-in or a goal kick. */
static void piece_kick(uint8_t joystick)
{
    uint8_t d = tab.joydir[joystick], k, turned = 0;
    const int8_t *t;

    if (zone < Z_THROW) {
        turned = bit(last_side & 0x80) ^ (half & 1);
        if (turned && d != 8)
            d = (8 - d) & 7;
        k = zone;
    } else
        k = zone < Z_THROW + 3 ? Z_THROW : Z_THROW + 1;
    t = &tab.piece[(k - Z_KICKOFF) * 27 + d * 3];
    vx = (int16_t)t[0] << 3;
    if (turned)
        vx = -vx;
    vy = (int16_t)t[1] << 3;
    vz = (int16_t)(uint8_t)t[2] << 2;
    ball_glide = 0x30;
}

/* The player who takes it goes to the ball, waits for the picture to stand, and
 * kicks when `n` presses the button. */
static uint8_t take_piece(thing_t *p, uint8_t n)
{
    uint8_t a, d, y = piece_y;
    uint16_t x = piece_x;

    if (goal_wait)
        return 0xFF;
    if (piece_wait)
        --piece_wait;
    a = around(p);
    if (a)
        return a;
    if (piece_dir & 3) {
        d = (piece_dir + 4) & 7;
        x += tab.step[d][0] << 2;
        y += tab.step[d][1] << 2;
    }
    a = toward(p, x, y, 0);
    if (a != 0xFF)
        return PUSH(a);
    if (!piece_wait)
        piece_wait = 1;
    p->dir = piece_dir << 4;
    if (piece_done)
        return piece_done;
    if (cam_moved == 0xFF)
        return 0xFF;
    if (zone >= Z_THROW) {
        p->f2 |= F2_READY;
        ball_->z = 0x17;
        ball_stop();
    }
    a = stick(p, n);
    if (a & J_FIRE)
        return 0xFF;
    last_side = p->id | (zone >= Z_THROW ? 0x40 : 0);
    if (ball_->z)
        ++ball_->z;
    ball_stop();
    piece_kick((a >> 1) & 0x0F);
    kick[0].hold |= 1;
    kick[1].hold |= 1;
    kick[2].hold |= 1;
    kick[3].hold |= 1;
    find_zone();
    p->f2 |= F2_REST;
    piece_wait = 0x40;
    piece_done = 0xFF;
    return 0xFE;
}

/* A new set piece. The team that did not touch the ball last has it. */
static void piece_begin(uint16_t x, uint8_t y, uint8_t way)
{
    piece_x = x;
    piece_y = y;
    piece_dir = way;
}

static void piece_go(uint8_t noise)
{
    uint8_t h = holder;

    sound_ask(noise);
    thing[T_AIM].f1 = (thing[T_AIM].f1 & ~F1_PASS) | F1_HIDDEN;
    thing[T_AIM + 1].f1 = (thing[T_AIM + 1].f1 & ~F1_PASS) | F1_HIDDEN;
    piece_wait = 0x40;
    holder = NOBODY;
    if (h != NOBODY)
        ball_stop();
}

static void piece_at_end(uint8_t z, uint16_t x, uint8_t y, uint8_t left, uint8_t right, uint8_t noise)
{
    if (ball_->x & 0x800)
        piece_begin(0xFFE - x, y, right);
    else
        piece_begin(x, y, left);
    form_side = ~last_side;
    zone = z;
    formations(z, z);
    piece_go(noise);
}

/* Is the ball out, or in a goal? */
void ball_out(void)
{
    uint16_t x = ball_->x;
    uint8_t y = ball_->y, z, m, s;

    if (zone >= Z_KICKOFF)
        return;
    if ((x >> 8) == 9 ? x - y >= 0x8F6 : (x >> 8) == 6 && x + y < 0x708) {
        s = bit(x & 0x800) ^ (half & 1);
        if (y >= NEAR_BALL && y < FAR_BALL && ball_->z < BAR
                && (s == bit(last_side & 0x80) || !(last_side & 0x40))) {
            /* A goal. A throw-in cannot go in the goal that it is thrown to. */
            last_side = s ? 0 : 0x80;
            goal_side = s ? 1 : 2;
            goal_wait = 0x80;
            piece_at_end(Z_KICKOFF, 0x800, 0x64, 2, 6, 0xC2);
        } else if (s ^ bit(last_side & 0x80)) {
            if (y < 0x64)
                piece_at_end(18, 0x6D8, 0x47, 2, 6, 0x44);
            else
                piece_at_end(19, 0x698, 0x87, 2, 6, 0x44);
        } else if (y < 0x64)
            piece_at_end(16, 0x6E2, 0x27, 1, 7, 0x44);
        else
            piece_at_end(17, 0x652, 0xB7, 3, 5, 0x44);
        return;
    }
    if (y < 0x27) {
        z = 0x14;
        m = 0x16;
        piece_begin(x & ~1, 0x27, 0);
    } else if (y < 0xB8)
        return;
    else {
        z = 0x17;
        m = 0x19;
        piece_begin(x & ~1, 0xB7, 4);
    }
    if (piece_x >= 0x740) {
        ++z, --m;
        if (piece_x >= 0x8C0)
            ++z, --m;
    }
    form_side = ~last_side;
    set_zone(z, m);
    piece_go(0x44);
}

/* ---- a player ---- */

/* Puts the ball in front of a player. */
static void ball_to(thing_t *p, uint8_t dir)
{
    uint8_t d = (dir >> 4) & 7;

    if (ball_->y != (uint8_t)(p->y + tab.step[d][1] * 4)
            || ball_->x != (uint16_t)(p->x + tab.step[d][0] * 4)) {
        ball_->x = p->x;
        ball_->y = p->y;
        p->f1 |= F1_PASS;
        step_on(ball_, d);
        step_on(ball_, d);
        move(ball_, d);
        move(ball_, d);
        p->f1 &= ~F1_PASS;
    }
    ball_odd = 0;
}

/* Reads a joystick for the direction of a thing, and takes away the ways that the
 * last pass found closed. */
static uint8_t steer(thing_t *p, uint8_t j)
{
    uint8_t d = tab.joydir[j & 0x0F];

    p->dir = d == D_NONE ? (p->dir & 0xF0) | 0x88 : d << 4 | d;
    d = tab.joydir[j & 0x0F & p->open];
    p->open = 0xFF;
    return d;
}

static void walk(thing_t *p)
{
    uint8_t base, s;

    if (p->f2 & F2_READY) {
        p->f2 &= ~F2_READY;
        p->pic = p->y >= 0xB5 ? 0x2D : 0x2C;
        return;
    }
    base = tab.pic0[(p->dir >> 4) & 7];
    if (p->dir & D_STILL) {
        s = p->f1 & F1_FOOT;
        p->f1 &= ~F1_FOOT;
        if (!s) {
            p->step = 6;
            p->pic = base;
            if (holder != p->id || !pressed)
                return;
            p->f1 |= F1_FOOT;
        }
    }
    s = p->step + 1;
    if (s >= 6)
        s = 0;
    p->step = s;
    p->pic = base + (s < 2 ? s + 1 : s == 2 ? 1 : s == 5 ? 3 : s);
}

static void shoot_ball(thing_t *p, const int8_t *t)
{
    uint8_t power = kick_now->power, s = ((uint8_t)(power + 2) >> 1) & 3, d = p->dir;
    int16_t v;

    holder = NOBODY;
    if (power & 0x80)
        ball_to(p, d + 0x40);
    ball_stop();
    t += s * 3;
    vz = (int16_t)(uint8_t)t[0] << 3;
    if (d & 0x10) {
        v = (int16_t)t[2] << 2;
        vx = (d & 0x40) ? -(v << 1) : v << 1;
        d = (d >> 4) & 7;
        vy = d == 1 || d == 7 ? v : -v;
    } else {
        v = (int16_t)t[1] << 2;
        if (d & 0x20)
            v <<= 1;
        if (d & 0x40)
            v = -v;
        vx = vy = 0;
        if (d & 0x20)
            vx = v;
        else
            vy = v;
    }
    sound_ask(0x84);
    ball_glide = s < 2 ? 0x28 : s == 2 ? 0x38 : 0x40;
}

/* The ball leaves the player, or stays with him. */
static void touch(thing_t *p, const int8_t *t)
{
    cam_on = 0xFF;
    if (kick_now->hold)
        shoot_ball(p, t);
    else {
        ball_->z = p->z;
        pz = (uint16_t)p->z << 8;
    }
}

static void touch_ground(thing_t *p)
{
    uint8_t t = first_touch & 1;

    first_touch = 0xFF;
    touch(p, tab.kick[!t ? 2 : p->dir & D_STILL ? 1 : 0]);
}

static void mark(thing_t *m, const thing_t *p)
{
    m->f1 |= F1_PASS;
    m->x = p->x;
    m->y = p->y;
}

static void unmark(const thing_t *p)
{
    thing_t *m = &thing[T_MARK + bit(p->id & 0x80)];

    m->f1 = (m->f1 & ~F1_PASS) | F1_HIDDEN;
}

static void run_or_play(thing_t *p, uint8_t d)
{
    int16_t dx;
    uint8_t moved;

    if (holder != p->id) {
        move(p, d);
        if (holder == p->id) {
            ball_to(p, p->dir);
            touch(p, tab.kick[2]);
            return;
        }
        if (!pressed || ball_->z < 0x0D || p->z || gap(ball_->y, p->y) >= 0x18)
            return;
        dx = ball_->x - p->x - 1;
        if (dx >= -0x30 && dx < 0x30)
            p->f1 |= F1_JUMP;
        return;
    }
    ball_->z = 0;
    ball_to(p, p->dir);
    if (d == D_NONE) {
        move(p, d);
        touch_ground(p);
        return;
    }
    p->f1 |= F1_PASS;
    ball_->open = 0xFF;
    move(ball_, d);
    p->f1 &= ~F1_PASS;
    if (holder == p->id) {
        moved = move(p, d);
        if (moved || kick_now->hold)
            touch_ground(p);
        else {
            ball_stop();
            holder = NOBODY;
        }
        return;
    }
    if (holder != NOBODY)
        p->f1 |= F1_PAST;
    move(p, d);
    p->f1 &= ~F1_PAST;
}

/* The spot of a player for the passes of the computer: 8 rows, columns of 32. */
static void note_spot(const thing_t *p)
{
    uint8_t c = p->y < 0x32 ? 0 : (uint8_t)(p->y - 0x32) >> 4, low = c < 8;
    int16_t d;

    if (!low)
        c = 7;
    d = p->x - 0x650 - low;
    if (d >= 0)
        c |= (uint8_t)((uint16_t)d >> 2) & 0xF8;
    spots[spot_of(p->id)] = c;
}

static void outfield(thing_t *p, uint8_t j)
{
    uint8_t in_air = 0, down = 0, n;

    if (p->f1 & F1_JUMP) {
        in_air = 1;
        for (n = 2; n; --n)
            if (!head(p) || ++p->z == 0x0A) {
                p->f1 &= ~F1_JUMP;
                if (!p->z)
                    down = 1;
                break;
            }
    } else if (p->z) {
        in_air = 1;
        if (!--p->z || !--p->z) {
            down = 1;
            in_air = 0;
        }
    }
    if (in_air)
        run_or_play(p, p->dir & 0x0F);
    else {
        j = steer(p, j);
        walk(p);
        run_or_play(p, j);
    }
    if (in_air)
        mark(&thing[T_MARK + bit(p->id & 0x80)], p);
    if (down)
        unmark(p);
    note_spot(p);
}

/* ---- a goalkeeper ---- */

static void dive_on(thing_t *p)
{
    uint8_t i = p->pic - 0x80, right = p->x & 0x800 ? 1 : 0;
    int8_t dy;

    p->xoff = tab.divex[right][i];
    keeper_wait = tab.divetime[i << 1];
    dy = tab.divetime[(i << 1) + 1];
    p->y += dy;
    p->x += right ? dy : -dy;
}

static void jump_on(thing_t *p)
{
    p->z = tab.jumpz[dive_step++];
    if (!p->z) {
        p->pic = 0x80;
        p->f1 &= ~F1_PASS;
    }
}

static void keeper(thing_t *p, uint8_t j)
{
    uint8_t d, n;

    if (p->pic >= 0x82) {
        if (--keeper_wait)
            return;
        d = p->pic + 1;
        if (d == 0x87 || d == 0x8D) {
            p->pic = 0x80;
            p->f1 &= ~F1_PASS;
        } else if (d == 0x8E)
            jump_on(p);
        else
            p->pic = d;
        dive_on(p);
        return;
    }
    d = steer(p, j);
    p->pic = d == D_NONE ? 0x80 : p->pic ^ 1;
    move(p, d);
    p->dir = (p->dir & 0x0F) | 0xA0;
    if (!(fly_flags & 4)) {
        dive_wait = 9 - (skill << 2);
        return;
    }
    if (((hit_x ^ p->x) & 0x800) || zone >= Z_KICKOFF)
        return;
    for (n = 0; (control[n] & 0xC0) != (p->id & 0x80);)
        if (++n == 4)
            return;
    if (n >= 2) {
        if (--dive_wait)
            return;
        ++dive_wait;
    } else if (!(p->f1 & F1_SEEN) || opt_keeper[n] != 1)
        n += 2;
    j = stick(p, n);
    if (j & J_FIRE)
        return;
    d = tab.joydir[(j >> 1) & 0x0F];
    if (d == D_NONE) {
        p->pic = 0x8D;
        dive_step = 0;
        jump_on(p);
    } else {
        d = (d - 2) & 7;
        if (d & 3)
            d = d & 4;
        else
            d = (d << 1) ^ ((p->x >> 8) & 8);
        p->pic = d ? 0x87 : 0x82;
        p->f1 |= F1_PASS;
    }
    dive_on(p);
}

/* ---- one player for one pass ---- */

/* A player whom nobody controls goes to his place in the formation. */
static uint8_t place(const thing_t *p)
{
    uint8_t a = p->id & 0x7F, c;

    if (a) {
        c = form[bit(p->id & 0x80)][a - 1];
        aim_x = (uint16_t)(c & 0xF8) << 2;
        aim_x = leftward(p) ? 0x9B0 - aim_x : 0x650 + aim_x;
        aim_y = ((c & 7) << 4) + 0x32;
        return PUSH(toward(p, aim_x, aim_y, 0));
    }
    c = fly_flags & 4 ? line_y : hit_y;
    if (c < NEAR_BALL)
        c = NEAR_BALL;
    else if (c >= FAR_BALL)
        c = FAR_BALL;
    a = p->y;
    if (c < a)
        --a;
    else if (c != a)
        ++a;
    aim_y = a;
    aim_x = (leftward(p) ? 0x8EC + a : 0x713 - a) & ~1;
    return PUSH(toward(p, aim_x, aim_y, 0));
}

static uint8_t go_home(thing_t *p)
{
    uint8_t a;

    if (goal_wait) {
        if (!(goal_wait & 8) && !((last_side ^ p->id) & 0x80)) {
            p->dir = 0x88;
            p->f2 |= F2_READY;
        }
        return 0xFF;
    }
    a = around(p);
    return a ? a : place(p);
}

static void hide_aim(uint8_t n)
{
    if (n < 2)
        thing[T_AIM + n].f1 = (thing[T_AIM + n].f1 & ~F1_PASS) | F1_HIDDEN;
}

void player(uint8_t i)
{
    thing_t *p = &thing[i], *aim = 0;
    uint8_t n, j;

    if (!(rotate[holder == p->id ? 1 : 0] & 1))
        return;
    if (p->f2 & F2_REST) {
        if (!--rest_wait) {
            rest_wait = 3;
            p->f2 &= ~F2_REST;
        }
        return;
    }
    kick_now = &kick[4];
    for (n = 3; n != 0xFF && control[n] != p->id; --n)
        ;
    if (n != 0xFF) {
        if (zone >= Z_KICKOFF && ((last_side ^ p->id) & 0x80)) {
            p->slot = n << 6 | (n < 2 ? 0x14 : 8);
            hide_aim(n);
            j = take_piece(p, n);
            kick_now = &kick[n];
        } else if (zone >= Z_KICKOFF && zone < Z_THROW)
            j = go_home(p);
        else {
            p->slot = n << 6 | (n < 2 ? 0x14 : 8);
            if (n < 2) {
                aim = &thing[T_AIM + n];
                if (!(p->f1 & F1_SEEN))
                    n += 2;
            }
            j = stick(p, n);
            kick_now = &kick[n];
        }
    } else if (p->slot & 0x3F) {
        --p->slot;
        n = p->slot >> 6;
        j = stick(p, n);
        kick_now = &kick[n];
    } else
        j = go_home(p);
    pressed = 0;
    if (j & J_FIRE)
        kick_now->hold = 0;
    else if (!(kick_now->hold & 1)) {
        kick_now->hold |= 2;
        kick_now->power = meter;
        pressed = 0xFF;
    }
    j >>= 1;
    if (p->id & 0x7F)
        outfield(p, j);
    else
        keeper(p, j);
    if (aim) {
        mark(aim, p);
        aim->z = p->z + 0x1B;
        aim->step = kick_now->hold ? kick_now->power : meter;
    }
}

/* ---- the match ---- */

/* The kickometer goes up and down between two ends that the option gives. */
void kickometer(void)
{
    static const uint8_t low[5] = { 0xFE, 0, 2, 2, 2 }, end[5] = { 0x10, 0x10, 0x10, 3, 5 };

    if (meter == end[opt_meter])
        return;
    meter += meter_step;
    if (meter == low[opt_meter])
        meter_step = 1;
    else if (meter == 5)
        meter_step = -1;
}

/* Everybody to his place for a kick-off by the team of last_side ^ 0x80. */
static void line_up(uint8_t left)
{
    thing_t *p;
    uint8_t n;

    form_side = left ? 0xFF : 0;
    last_side = ~form_side;
    piece_dir = ((last_side ^ half) & 1 ? 4 : 0) ^ 6;
    holder = NOBODY;
    ball_->x = piece_x = 0x800;
    ball_->y = piece_y = 0x64;
    ball_->z = 0;
    ball_stop();
    foresee();
    zone = Z_KICKOFF;
    formations(Z_KICKOFF, Z_KICKOFF);
    for (p = &thing[T_PLAYERS], n = PLAYERS; n; ++p, --n) {
        if (p->id & 0x7F) {
            p->dir = leftward(p) ? 0x66 : 0x22;
            place(p);
            p->x = aim_x;
            p->y = aim_y;
        } else {
            p->x = leftward(p) ? 0x95E : 0x6A0;
            p->y = 0x64;
        }
        p->z = 0;
        p->slot = 0;
        p->f1 &= ~F1_JUMP;
    }
}

/* The first picture before a whistle. The whistle waits for a key. */
static void whistle(void)
{
    uint8_t n;

    camera_begin();
    meter = 0;
    meter_step = 1;
    for (n = T_MARK; n < T_BALL; ++n) {
        thing[n].f1 = F1_HIDDEN;
        thing[n].sx |= 0xFF00;          /* it has no place yet */
    }
    for (n = T_PLAYERS; n < THINGS; ++n)
        thing[n].f1 &= ~F1_SEEN;
    shot_of_things();
}

/* The kick-off after a goal. */
void after_goal(void)
{
    line_up(!(last_side & 0x80));
    whistle();
}

/* A minute of the match is opt_time + 1 times 80 passes. */
static void minute(void)
{
    clock_wait = ((uint8_t)((opt_time + 1) * 5) & 0x0F) << 4 | clock_wait >> 4;
}

/* `stop`: the minute at which this half ends, in BCD. */
void half_begin(uint8_t stop)
{
    clock_stop = stop;
    minute();
    goal_wait = 0;
    sound_ask(0xC1);
    line_up(half & 1);
    whistle();
}

/* A place on the original's screen, for the rules that ask about it. */
static uint8_t seen(const thing_t *p)
{
    int16_t d = p->sx + p->sxoff - cam;
    uint8_t w = p->spic >= 0x80 ? tab.keeper[p->spic - 0x80][0] : 1;

    if ((uint8_t)(p->sy - p->sz + w) >= 192)
        return 0;
    if (d < 0) {
        if (d < -32)
            return 0;
        w = p->spic >= 0x80 ? tab.keeper[p->spic - 0x80][1] : d & 6 ? 3 : 2;
        return w + (d >> 3) > 0;
    }
    return d < 256;
}

static void show(thing_t *t)
{
    t->sx = t->x;
    t->sy = t->y;
    t->sz = t->z;
    t->spic = t->pic;
    t->sxoff = t->xoff;
}

/* Gives the drawing its copy of the things. */
void shot_of_things(void)
{
    thing_t *t = &thing[T_SHADOW];
    uint8_t n, z = ball_->z;

    t->f1 |= F1_HIDDEN;
    t->sx = ball_->x;
    t->sy = ball_->y;
    if (z) {
        t->spic = z < 5 ? 0 : z < 0x0C ? 1 : 2;
        t->f1 &= ~F1_HIDDEN;
    }
    show(ball_);
    for (t = &thing[T_MARK], n = 4; n; ++t, --n)
        if (t->f1 & F1_PASS) {
            t->f1 &= ~F1_HIDDEN;
            show(t);
        }
    for (t = &thing[T_PLAYERS], n = PLAYERS; n; ++t, --n) {
        show(t);
        t->f1 = seen(t) ? t->f1 | F1_SEEN : t->f1 & ~F1_SEEN;
    }
}

uint8_t roar_now, roar_next, roar_same, roar_wait, roar_kind;

/* A shout, one of three, when play goes on. */
static void shout(void)
{
    roar_wait = 0x20;
    if (zone >= Z_KICKOFF)
        return;
    if (roar_kind-- == 0)
        roar_kind = 5;
    sound_ask(tab.shouts[roar_kind]);
}

/* The crowd: louder near the goal of the team without the ball. */
void crowd(void)
{
    uint8_t a;

    if ((!roar_wait || !--roar_wait) && !(rnd() & 0x3F))
        shout();
    a = tab.crowd[zone];
    if (holder == NOBODY) {
        if (zone < Z_KICKOFF)
            a &= 3;
    } else
        a = (((holder ^ (half & 1 ? 0x80 : 0)) & 0x80) ? a >> 5 : a >> 2) & 7;
    if (a != roar_now) {
        if (a == roar_next) {
            if (--roar_same) {
                sound_ask(roar_now);
                return;
            }
            roar_now = a;
        }
        roar_next = a;
        roar_same = 0x10;
        sound_ask(roar_now);
        shout();
        return;
    }
    roar_same = 0x10;
    sound_ask(roar_now);
}

/* The next number in BCD, after 99 again 0. */
static uint8_t bcd_next(uint8_t n)
{
    if ((n & 0x0F) != 9)
        return n + 1;
    return n == 0x99 ? 0 : n + 7;
}

uint8_t pass(void)
{
    uint8_t n;

    if (!opt_sound)
        crowd();
    rotate[0] = rotate[0] << 1 | rotate[0] >> 7;
    rotate[1] = rotate[1] << 1 | rotate[1] >> 7;
    choose();
    for (n = T_PLAYERS; n < THINGS; ++n)
        player(n);
    for (n = 0; n < 4; ++n)
        kick[n].hold |= (int8_t)kick[n].hold >> 1;
    ball();
    foresee();
    n = !++cam_on;
    cam_on = 0;
    if (n)
        camera();
    if (!--meter_wait) {
        meter_wait = opt_meter ? 4 : 3;
        kickometer();
    }
    if (zone < Z_KICKOFF && !--clock_wait) {
        minute();
        clock = bcd_next(clock);
        if (clock == clock_stop) {
            sound_ask(0xC3);
            return PASS_END;
        }
    }
    if (goal_wait) {
        if (!--goal_wait)
            return PASS_GOAL;
        if (goal_side) {
            if (!--goal_side)
                score[0] = bcd_next(score[0]);
            else {
                goal_side = 0;
                score[1] = bcd_next(score[1]);
            }
        }
    }
    shot_of_things();
    return PASS_PLAY;
}
