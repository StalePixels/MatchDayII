/* The sounds beside the original's player: the AY registers after each frame.
 * lockstep BANK1 : BANK1 is from tools/map/dump.py. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../rules/z80.h"
#include "../../src/tunes/tunes.h"

static u8 port_in(u16 p) { (void)p; return 0x5E; }
static u8 read_r(void) { return 0; }
static void write_r(u8 v) { (void)v; }
static void call(u16 a)
{
    Z.sp = 0xBFF0; push(0xBFF8); Z.pc = a;
    while (Z.pc != 0xBFF8) step1();
}
int main(int argc, char **argv)
{
    static const u8 one[] = { 0x40, 0x41, 0x42, 0x44, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0xC0, 0xC1, 0xC2, 0xC3,
        0, 1, 2, 3, 4, 5, 6, 7, 0x0F };
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : 0;
    long n, same = 0; int i, last = 0;
    if (!f) { puts("lockstep BANK1"); return 2; }
    fread(M + 0xC000, 1, 16384, f); fclose(f);
    memcpy(tune_data, M + 0xC000, TUNE_BYTES);
    M[0xAAC7] = 0x87; M[0xAAC4] = M[0xAAC5] = M[0xAAC6] = 0xFF;
    srand(7);
    for (n = 0; n < 60000; ++n) {
        if (n < (int)sizeof one * 400 ? n % 400 == 0 : rand() % 23 == 0) {
            last = n < (int)sizeof one * 400 ? one[n / 400] : one[rand() % sizeof one];
            if (n < (int)sizeof one * 400 && last < 0x40 && last != 0x0F) last = last;
            Z.r[B] = last; call(0xC225); tune_ask(last);
        }
        call(0xC044); tune_step();
        if (getenv("AT") && n >= atoi(getenv("AT")) && n < atoi(getenv("AT")) + 6) { for (i = 0; i < 11; ++i) printf(" %02X", M[0xC532 + i]); printf(" /"); for (i = 0; i < 11; ++i) printf(" %02X", ay_reg[i]); printf(" voice1 at"); for (i = 0; i < 19; ++i) printf(" %02X", M[0xC4F1 + 19 + i]); puts(""); }
        if (memcmp(M + 0xC532, ay_reg, 11)) {
            printf("frame %ld after %02X (%ld frames):\n original", n, last, n % 400);
            for (i = 0; i < 11; ++i) printf(" %02X", M[0xC532 + i]);
            printf("\n ours    "); for (i = 0; i < 11; ++i) printf(" %02X", ay_reg[i]);
            puts(""); return 1;
        }
        ++same;
    }
    printf("%ld frames the same\n", same);
    return 0;
}
