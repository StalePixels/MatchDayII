#ifndef TUNES_H
#define TUNES_H

#include <stdint.h>

/* The music of the 128K version, by the addresses of its bank 1. */
#define TUNE_BASE   0xC000
#define TUNE_BYTES  0x77A

extern uint8_t tune_data[TUNE_BYTES];
extern uint8_t ay_reg[11];              /* what goes to the AY: periods, noise, mixer, volumes */
extern uint8_t tune_on;

void tune_ask(uint8_t n);               /* bits 6 and 7 the voice, 3 is a tune for all of them */
void tune_step(void);                   /* 1/50 of a second */
void tune_silence(void);

#endif
