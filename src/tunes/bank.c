/* The way into the bank from main memory, and out to the AY. */
#include <stdint.h>
#include <z80.h>
#include "game/game.h"
#include "tunes.h"

void *tunes_start(void)
{
    orig_get(tune_data, 0x983A, TUNE_BYTES);
    return 0;
}

/* From the frame interrupt. It takes what the game asked for since the last one. */
void *tunes_step(void)
{
    uint8_t n;

    if (tune_mute) {
        tune_silence();
        tune_mute = 0;
    }
    while (asked_out != asked_in)
        tune_ask(asked[asked_out++ & 7]);
    tune_step();
    z80_outp(0xFFFD, 0xFF);             /* the first of the three chips, on both sides */
    for (n = 0; n < 11; ++n) {
        z80_outp(0xFFFD, n);
        z80_outp(0xBFFD, ay_reg[n]);
    }
    return 0;
}
