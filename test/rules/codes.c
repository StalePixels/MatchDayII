/* The cup, the league and their codes beside the original's. codes MEMORY */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "../../src/rules/parts.h"
#include "../../src/menu/cup.h"

uint8_t fixtures[28];
void sound_ask(uint8_t n) { (void)n; }
static u8 port_in(u16 p) { (void)p; return 0xFF; }
static u8 read_r(void) { return 0; }
static void write_r(u8 v) { (void)v; }
static u8 said[4096];
static int nsaid;

/* Runs a routine. What it prints goes to `said`, and it waits for no key. */
static void call(u16 a)
{
    long n = 0;
    Z.sp = 0xFFF0; push(0xFFF8); Z.pc = a; nsaid = 0;
    while (Z.pc != 0xFFF8) {
        if (Z.pc == 0xCA60) { said[nsaid++ & 4095] = Z.r[A]; Z.pc = pop(); continue; }
        if (Z.pc == 0xC1E7 || Z.pc == 0xCAA0 || Z.pc == 0xCB1E) { Z.pc = pop(); continue; }
        step1();
        if (++n > 3000000) { printf("hangs at %04X\n", Z.pc); exit(1); }
    }
}
static int bad;
static void eq(const char *w, int i, int a, int b) { if (a != b && bad++ < 20) printf("%s %d: original %02X, ours %02X\n", w, i, a, b); }

static void put(int cup)
{
    M[0xBB47] = cup ? 1 : 2;
    memcpy(M + 0xBF61, cup_teams, 8); memcpy(M + 0xBF69, cup_scores, 14);
    memcpy(M + 0xC2F5, league, 16); M[0xC305] = league_round; M[0xC306] = league_match;
}
static void code(int cup)
{
    u8 mine[CODE_CUP]; int n = cup ? CODE_CUP : CODE_LEAGUE, i; u8 t[8], s[14], l[16], r, m;
    put(cup); call(0xBEBF); code_make(cup, mine);
    eq("length", 0, nsaid, n);
    for (i = 0; i < n; ++i) eq(cup ? "cup code" : "league code", i, said[i], mine[i]);
    memcpy(t, cup_teams, 8); memcpy(s, cup_scores, 14); memcpy(l, league, 16); r = league_round; m = league_match;
    memset(cup_teams, 0, 8); memset(cup_scores, 0, 14); memset(league, 0, 16);
    if (!cup) league_round = league_match = 0;
    eq("taken", 0, 1, code_take(cup, mine));
    if (cup) { eq("teams", 0, 0, !!memcmp(t, cup_teams, 8)); eq("scores", 0, 0, !!memcmp(s, cup_scores, 14)); memcpy(league, l, 16); }
    else { eq("league", 0, 0, !!memcmp(l, league, 16)); eq("round", 0, r, league_round); eq("match", 0, m, league_match); memcpy(cup_teams, t, 8); memcpy(cup_scores, s, 14); }
    mine[rand() % n] ^= 1; code_take(cup, mine);
    memcpy(cup_teams, t, 8); memcpy(cup_scores, s, 14); memcpy(league, l, 16); league_round = r; league_match = m;
    if (cup) cup_next(); else league_next();
}
int main(int argc, char **argv)
{
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : 0; int g, i, n; u8 order[8];
    if (!f) { puts("codes MEMORY"); return 2; }
    fread(M, 1, 65536, f); fclose(f); memcpy(fixtures, M + 0xC307, 28); srand(3);
    for (g = 0; g < 200 && !bad; ++g) {
        cup_new();
        for (n = 0; n < 7; ++n) {
            code(1); put(1); call(0xC333); cup_next();
            eq("home", n, M[0xBF78] - 0x90, home); eq("away", n, M[0xBF77] - 0x90, away); eq("left", n, M[0xBF79] != 0, cup_open);
            do { score[0] = rand() % 4; score[1] = rand() % 4; } while (score[0] == score[1]);
            cup_result();
        }
        put(1); call(0xC333); eq("over", 0, M[0xBF79] != 0, cup_open);
        league_new();
        for (n = 0; n < 56; ++n) {
            code(0); put(0);
            Z.r[B] = league_match; Z.r[C] = league_round; call(0xC2D4);
            eq("league home", n, Z.r[D], home); eq("league away", n, Z.r[E], away);
            call(0xC26C); league_rank(order);
            for (i = 0; i < 8; ++i) eq("rank", i, M[0xC323 + i], order[i]);
            for (i = 0; i < 8; ++i) { Z.r[A] = i; call(0xC2AE); eq("played", i, Z.r[A], league_played(i)); }
            score[0] = rand() % 4; score[1] = rand() % 4;
            league_result();
        }
        eq("league over", 0, 0, league_open);
    }
    printf("%d cups and leagues, %d differences\n", g, bad);
    return bad != 0;
}
