#ifndef CUP_H
#define CUP_H

#include <stdint.h>

extern uint8_t cup_teams[8], cup_scores[14], cup_open;
extern uint8_t league[16], league_round, league_match, league_open;
extern uint8_t home, away;              /* the teams of the next match, 0 to 7 */

uint8_t cup_left(void);                 /* matches with no winner yet */
void cup_new(void);
void cup_next(void);                    /* finds home and away */
void cup_result(void);
void league_new(void);
void league_next(void);
void league_result(void);
uint8_t league_played(uint8_t team);
void league_rank(uint8_t *order);

/* The codes that keep a cup or a league. */
#define CODE_CUP    29
#define CODE_LEAGUE 15
void code_make(uint8_t cup, uint8_t *to);
uint8_t code_take(uint8_t cup, const uint8_t *from);    /* 0: it is not right */

#endif
