#ifndef PARTS_H
#define PARTS_H

/* What rules.c and ball.c take from each other. */

#include "rules.h"

#define NEAR_BALL 0x50          /* the goal mouth goes from here */
#define FAR_BALL 0x7C           /* to here */
#define BAR 0x21                /* and is so high */

extern uint8_t rest_wait, pressed, keeper_wait, dive_wait, dive_step, weave;
extern uint8_t mode_a, mode_b, near_limit;
extern uint8_t roar_now, roar_next, roar_same, roar_wait, roar_kind;
extern uint16_t seed_lo, seed_hi;

/* common.c */
#define PUSH(way) ((uint8_t)((way) << 1 | 1))   /* a way with the button up */
#define bit(v) ((v) ? 1 : 0)

extern uint16_t aim_x;
extern uint8_t aim_y;
uint8_t spot_of(uint8_t id);
thing_t *player_of(uint8_t id);
thing_t *other_keeper(const thing_t *p);
uint8_t leftward(const thing_t *p);
uint8_t gap(uint8_t a, uint8_t b);
uint8_t toward(const thing_t *p, uint16_t x, uint8_t y, uint8_t straight);
uint8_t around(thing_t *p);

/* foe.c, in a bank of its own */
uint8_t computer(thing_t *p);
#ifdef __SDCC
#include "mem/mem.h"
void *computer_far(void *p);
#define COMPUTER(p) ((uint8_t)(uint16_t)sp_far16_ptr(computer_far, p, SP_BANK16(22)))
#else
#define COMPUTER(p) computer(p)
#endif

/* ball.c */
void ball_stop(void);
void step_on(thing_t *p, uint8_t d);
uint8_t move(thing_t *p, uint8_t d);    /* 0: it did not move */
uint8_t head(const thing_t *p);         /* 0: the ball hit this player */
void camera_begin(void);

/* rules.c */
void ball_out(void);
void find_zone(void);

#endif
