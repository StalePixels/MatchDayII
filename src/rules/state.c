/* The state of a match. It is in main memory, where the rules, the view and the sound read it. */
#include "rules.h"

tables_t tab;
thing_t thing[THINGS];
uint8_t holder, last_side, form_side;
uint8_t control[4], control_far[2], control_swap;
kick_t kick[5];
uint8_t half, skill, zone;
const uint8_t *form[2];
uint8_t meter, meter_wait;
int8_t meter_step;
uint8_t rotate[2];
uint8_t piece_wait, piece_done, piece_dir, piece_y;
uint16_t piece_x;
uint8_t goal_wait, goal_side;
uint8_t first_touch;
uint8_t spots[12];
uint8_t joy[2];
uint8_t score[2], clock, clock_wait, clock_stop;
uint8_t opt_sound, opt_time, opt_meter, opt_skill, opt_keeper[2], opt_tactics[2];

uint8_t ball_odd;               /* the bit of x that the things do not have */
uint8_t ball_glide;             /* passes in which nothing slows it */
int16_t vz, vy, vx;             /* 1/256 for each pass */
uint16_t pz, py, px;            /* z and y in 1/256. px and pxf are x */
uint8_t pxf;
uint16_t cam;
uint8_t cam_moved, cam_on, cam_mode, cam_lo, cam_hi;
uint8_t fly_flags, land_t, hit_t, line_t, land_y, hit_y, line_y, line_z;
uint16_t land_x, hit_x;
