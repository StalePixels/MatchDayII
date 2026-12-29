#ifndef RULES_H
#define RULES_H

/* The rules of a match. They change the state and draw nothing. docs/map.md has
 * where each formula and table comes from. */

#include <stdint.h>

#ifdef __SDCC
#define PACKED
#else
#define PACKED __attribute__((packed))
#endif

typedef struct {
    uint8_t id;             /* bit 7 the team, 0 the goalkeeper, 1 to 6 the others */
    uint8_t f1, f2;         /* F1_ and F2_ */
    uint16_t x;             /* along the pitch, even */
    uint8_t y, z;           /* across the pitch, and the height */
    uint8_t pic;
    int8_t xoff;            /* from x to the left of the picture */
    uint8_t step;
    uint8_t rad;
    uint8_t open;           /* joystick bits of the ways that are free */
    uint8_t dir;            /* D_: move in bits 0-3, facing in bits 4-6 */
    uint8_t slot;           /* control slot in bits 6-7, passes left in bits 0-5 */
    uint8_t turn;
    uint16_t sx;            /* what the drawing sees of x to xoff */
    uint8_t sy, sz, spic;
    int8_t sxoff;
} PACKED thing_t;

#define F1_SEEN 0x01        /* on the original's screen, 256 pixels wide */
#define F1_HIDDEN 0x02
#define F1_BALL 0x04
#define F1_PASS 0x10        /* others do not hit it. In a marker: it is new */
#define F1_PAST 0x20        /* the ball gets away from the player who has it */
#define F1_JUMP 0x40
#define F1_FOOT 0x80

#define F2_READY 0x01       /* arms up, for a throw-in */
#define F2_NEAR 0x02        /* the way to the goal is short */
#define F2_TURN 0x04        /* the ball: moves mainly along one axis */
#define F2_REST 0x08
#define F2_SIDE 0x20

#define D_NONE 8
#define D_STILL 0x80

/* Things. The markers under the players are 1 and 2, the aims 3 and 4. */
#define T_SHADOW 0
#define T_MARK 1
#define T_AIM 3
#define T_BALL 5
#define T_PLAYERS 6
#define PLAYERS 14
#define THINGS 20
#define KEEPER_A (T_PLAYERS + 4)
#define KEEPER_B (T_PLAYERS + 9)

#define Z_KICKOFF 15
#define Z_CORNER 16
#define Z_THROW 20

#define NOBODY 0xFF

/* A joystick: a bit is 0 while it is pressed. */
#define J_FIRE 0x01
#define J_UP 0x02
#define J_DOWN 0x04
#define J_RIGHT 0x08
#define J_LEFT 0x10

typedef struct {
    uint8_t hold;           /* bit 0 the button was used, bit 1 it is down */
    uint8_t power;          /* the kickometer when it went down */
} kick_t;

/* The tables of the original, copied from the player's file by tables_load. */
typedef struct {
    uint8_t form[3][156];
    uint8_t crowd[26];
    uint8_t joydir[16];
    int8_t step[8][2];
    uint8_t pic0[8];
    uint8_t reach[77];
    uint8_t divetime[28];
    int8_t divex[2][14];
    uint8_t jumpz[8];
    int8_t kick[3][12];
    uint8_t dive[13][5];
    uint8_t ways[16];
    uint8_t near[8];
    uint8_t dirjoy[9];
    int8_t push[2][18];
    int8_t piece[189];
    uint8_t passes[12];
    uint8_t keeper[14][5];
    uint8_t collide[8][5];      /* byte 2: the ways that a meeting leaves open */
    uint8_t shouts[6];
    uint8_t order[9];
} tables_t;
extern tables_t tab;

/* The state. */
extern thing_t thing[THINGS];
extern uint8_t holder, last_side, form_side;
extern uint8_t control[4], control_far[2], control_swap;
extern kick_t kick[5];
extern uint8_t half;            /* 0 to 3 */
extern uint8_t skill;           /* 0 to 2, of this match */
extern uint8_t zone;
extern const uint8_t *form[2];
extern uint8_t meter;           /* the kickometer, -2 to 5 */
extern int8_t meter_step;
extern uint8_t meter_wait;
extern uint8_t rotate[2];
extern uint8_t piece_wait, piece_done, piece_dir, piece_y;
extern uint16_t piece_x;
extern uint8_t goal_wait, goal_side;
extern uint8_t ball_odd, ball_free, first_touch;
extern uint8_t ball_glide;
extern int16_t vz, vy, vx;
extern uint16_t pz, py, px;
extern uint8_t pxf;
extern uint16_t cam;            /* x of the left edge of the original's screen */
extern uint8_t cam_moved, cam_on, cam_mode, cam_lo, cam_hi;
extern uint8_t spots[12];
extern uint8_t fly_flags, land_t, hit_t, line_t, land_y, hit_y, line_y, line_z;
extern uint16_t land_x, hit_x;
extern uint8_t joy[2];          /* what players 1 and 2 press */
extern uint8_t score[2], clock, clock_wait;
extern uint8_t clock_stop;      /* and the minute at which the half ends, in BCD */

/* The options that the menus set. */
extern uint8_t opt_sound, opt_time, opt_meter, opt_skill, opt_keeper[2], opt_tactics[2];

/* What each pass gives to the sound. S_ */
extern void sound_ask(uint8_t n);
void control_mode(uint8_t mode);
void half_begin(uint8_t stop);
void after_goal(void);
void shot_of_things(void);

/* One pass. Returns 1 at the end of a half. */
#define PASS_PLAY 0
#define PASS_END 1
#define PASS_GOAL 2             /* the goal has been cheered: after_goal is next */
uint8_t pass(void);

uint16_t rnd(void);

/* The parts of a pass, for the tests. */
void crowd(void);
void choose(void);
void player(uint8_t n);
void ball(void);
void foresee(void);
void camera(void);
void kickometer(void);
void camera_reset(void);

#endif
