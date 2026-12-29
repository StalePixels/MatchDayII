/* The menus, the cup and the league. */
#ifndef MENU_H
#define MENU_H

#include <stdint.h>

#define C_FRIENDLY  0
#define C_CUP       1
#define C_LEAGUE    2

/* Main memory: what a match is for. */
extern uint8_t competition;
extern uint8_t keymap[2][9][5];
extern uint8_t stick_now;               /* what both joysticks press: bit 0 the button */
void menu_frame(void);                  /* waits for a frame, and moves the picture behind */
void menu_scheme(void);                 /* shows the colours of `scheme` */

void *menu_start(void);
void *menu_run(void);                   /* until somebody starts a match. menu_half is next */
void *menu_half(void);                  /* before each part. arg_stop is its end, 0: the match is over */
void *menu_pause(void);                 /* 1: the match is over */

#endif
