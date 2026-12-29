/* The cup and the league: who plays, who wins, and the codes that keep them. */
#include "rules/rules.h"
#include "cup.h"

extern uint8_t fixtures[28];            /* the original's: two teams in a byte */

uint8_t cup_teams[8], cup_scores[14], cup_open = 1;
uint8_t league[16], league_round, league_match, league_open = 1;
uint8_t home, away;

/* ---- the cup ----
 * The scores are in pairs: four quarter finals, two semi finals, the final.
 * The second of a pair is that of the first team. A pair of equal numbers has
 * no winner yet. */

uint8_t cup_left(void)
{
    uint8_t n;

    for (n = 0; n < 7 && cup_scores[n << 1] != cup_scores[(n << 1) + 1]; ++n)
        ;
    return 7 - n;
}

/* The teams of match n. Semi finals: the winners of 3 and 1, and of 2 and 4. */
void cup_match(uint8_t n, uint8_t *a, uint8_t *b)
{
    static const uint8_t from[3][2] = { { 2, 0 }, { 1, 3 }, { 4, 5 } };
    uint8_t k, m, t[2], c, d;

    if (n < 4) {
        *a = cup_teams[n << 1];
        *b = cup_teams[(n << 1) + 1];
        return;
    }
    for (k = 0; k < 2; ++k) {
        m = from[n - 4][k];
        cup_match(m, &c, &d);
        t[k] = cup_scores[(m << 1) + 1] < cup_scores[m << 1] ? d : c;
    }
    *a = t[0];
    *b = t[1];
}

void cup_next(void)
{
    uint8_t n = cup_left();

    cup_open = n != 0;
    if (n)
        cup_match(7 - n, &home, &away);
}

void cup_new(void)
{
    uint8_t n, used = 0, t;

    for (n = 0; n < 8; ) {
        t = (uint8_t)rnd() & 7;
        if (used & (1 << t))
            continue;
        used |= 1 << t;
        cup_teams[n++] = t;
    }
    for (n = 0; n < 14; ++n)
        cup_scores[n] = 0;
    cup_next();
}

void cup_result(void)
{
    uint8_t n = (7 - cup_left()) << 1;

    cup_scores[n + 1] = score[0];
    cup_scores[n] = score[1];
    cup_next();
}

/* ---- the league ----
 * Each team has its wins and its draws. There are 14 rounds of 4 matches. */

static void league_teams(uint8_t round, uint8_t match, uint8_t *a, uint8_t *b)
{
    uint8_t second = round >= 7, f;

    if (second)
        round -= 7;
    f = fixtures[(round << 2) + match];
    *a = second ? f >> 4 : f & 0x0F;
    *b = second ? f & 0x0F : f >> 4;
}

void league_next(void)
{
    league_open = league_round != 14;
    league_teams(league_round, league_match, &home, &away);
}

void league_new(void)
{
    uint8_t n;

    for (n = 0; n < 16; ++n)
        league[n] = 0;
    league_round = league_match = 0;
    league_next();
}

void league_result(void)
{
    if (score[1] < score[0])
        ++league[home << 1];
    else if (score[0] < score[1])
        ++league[away << 1];
    else {
        ++league[(home << 1) + 1];
        ++league[(away << 1) + 1];
    }
    if (++league_match == 4) {
        league_match = 0;
        ++league_round;
    }
    league_next();
}

uint8_t league_played(uint8_t team)
{
    uint8_t n, a, b;

    for (n = 0; n < league_match; ++n) {
        league_teams(league_round, n, &a, &b);
        if (a == team || b == team)
            return league_round + 1;
    }
    return league_round;
}

void league_rank(uint8_t *order)
{
    uint8_t points[8], n, k, best, low;

    for (n = 0; n < 8; ++n)
        points[n] = league[n << 1] * 3 + league[(n << 1) + 1];
    for (n = 8; n; --n) {               /* the last place first */
        low = 0xFF;
        best = 0;
        for (k = 0; k < 8; ++k)
            if (points[k] <= low && points[k] != 0xFF) {
                low = points[k];
                best = k;
            }
        points[best] = 0xFF;
        order[n - 1] = best;
    }
}

/* ---- codes ----
 * The numbers go in as bits, the lowest first, five for each character. Each
 * character depends on the one before it. The last one makes the exclusive or
 * of all fives 0. */

static uint8_t five, count, sum, chain;
static uint8_t *out;
static const uint8_t *in;

static void five_out(void)
{
    uint8_t c;

    sum ^= five;
    chain = ((chain + 7) & 0x1F) ^ five;
    five = 0;
    count = 0;
    c = chain + '0';
    if (c > '9')
        c += 7;
    if (c >= 'I')                       /* I, O and V are not in a code */
        ++c;
    if (c >= 'O')
        ++c;
    if (c >= 'V')
        ++c;
    *out++ = c;
}

static void bits_out(uint8_t v, uint8_t n)
{
    for (; n; --n, v >>= 1) {
        five = five << 1 | (v & 1);
        if (++count == 5)
            five_out();
    }
}

void code_make(uint8_t cup, uint8_t *to)
{
    uint8_t n;

    out = to;
    five = count = sum = 0;
    chain = 0x0E;
    if (cup) {
        for (n = 0; n < 8; ++n)
            bits_out(cup_teams[n], 3);
        for (n = 0; n < 14; ++n)
            bits_out(cup_scores[n], 8);
        bits_out(0, 4);
    } else {
        for (n = 0; n < 16; ++n)
            bits_out(league[n], 4);
        bits_out(league_round, 4);
        bits_out(league_match, 2);
    }
    five = sum;
    five_out();
}

static uint8_t fives[CODE_CUP];

static uint8_t bits_in(uint8_t n)
{
    uint8_t v = 0, k;

    for (k = 0; k < n; ++k) {
        if (!count) {
            five = *in++;
            count = 5;
        }
        if (five & 0x10)
            v |= 1 << k;
        five <<= 1;
        --count;
    }
    return v;
}

uint8_t code_take(uint8_t cup, const uint8_t *from)
{
    uint8_t n, c, x = 0;

    chain = 0x0E;
    for (n = 0; n < (cup ? CODE_CUP : CODE_LEAGUE); ++n) {
        c = from[n];
        if (c == 'I')
            c = '1';
        else if (c == 'O')
            c = '0';
        else if (c == 'V')
            c = 'U';
        if (c > '9') {
            c -= 7;
            if (c >= 'I' - 7)
                --c;
            if (c >= 'O' - 8)
                --c;
            if (c >= 'V' - 9)
                --c;
        }
        c -= '0';
        fives[n] = ((chain + 7) & 0x1F) ^ c;
        chain = c;
        x ^= fives[n];
    }
    if (x)
        return 0;
    in = fives;
    count = 0;
    if (cup) {
        for (n = 0; n < 8; ++n)
            cup_teams[n] = bits_in(3);
        for (n = 0; n < 14; ++n)
            cup_scores[n] = bits_in(8);
        cup_next();
    } else {
        for (n = 0; n < 16; ++n)
            league[n] = bits_in(4);
        league_round = bits_in(4);
        league_match = bits_in(2);
        league_next();
    }
    return 1;
}
