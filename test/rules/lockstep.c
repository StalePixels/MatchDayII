/* Runs the rules beside the original's code, on the same keys, and compares the
 * state after every pass. lockstep MEMORY SEED MATCHES PASSES */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "../../src/rules/parts.h"

static u8 port_in(u16 p) { (void)p; return 0xFF; }
static u8 read_r(void) { return 0; }
static void write_r(u8 v) { (void)v; }

static u8 start[65536], heard[256], asked[256];
static int nheard, nasked;
void sound_ask(uint8_t n) { asked[nasked++ & 255] = n; }

static void call(u16 a)
{
    long n = 0;
    Z.sp = 0xFFF0;
    push(0xFFF8);
    Z.pc = a;
    while (Z.pc != 0xFFF8) {
        if (Z.pc == 0xAAE3) { heard[nheard++ & 255] = Z.r[B]; Z.pc = pop(); continue; }
        step1();
        if (++n > 20000000) { printf("the original hangs at %04X from", Z.pc); for (n = 0; n < 8; ++n) printf(" %04X", rd16(Z.sp + 2 * n)); puts(""); exit(1); }
    }
}
/* Runs from a to b. */
static int run_to(u16 a, u16 b)
{
    long n = 0;
    Z.sp = 0xFFF0;
    push(0xFFF8);
    Z.pc = a;
    while (Z.pc != b) {
        if (Z.pc == 0xFFF8) return 0;
        if (Z.pc == 0xAAE3) { heard[nheard++ & 255] = Z.r[B]; Z.pc = pop(); continue; }
        step1();
        if (++n > 20000000) { printf("the original hangs at %04X from", Z.pc); for (n = 0; n < 8; ++n) printf(" %04X", rd16(Z.sp + 2 * n)); puts(""); exit(1); }
    }
    return 1;
}

static const struct { const char *name; void *p; u16 a; int n; } V[] = {
#define X(v, a) { #v, &v, a, sizeof v }
    X(holder, 0xD1C6), X(last_side, 0xD1CA), X(form_side, 0xE0CA), X(control, 0xCB60),
    X(control_far, 0xCB64), X(control_swap, 0xA605), { "kick0", &kick[0], 0xCB68, 2 }, { "kick1", &kick[1], 0xCB6C, 2 }, { "kick2", &kick[2], 0xCB70, 2 },
    { "kick3", &kick[3], 0xCB74, 2 }, { "kick4", &kick[4], 0xCB76, 2 }, X(half, 0xBB48),
    X(skill, 0xA0AF), X(zone, 0xE0C9), X(meter, 0xB75A), X(meter_step, 0xB75B),
    X(meter_wait, 0xA158), X(rotate, 0xA155), X(piece_wait, 0xE2A1), X(piece_done, 0xE29F),
    X(piece_dir, 0xE2A0), X(piece_y, 0xE9C2), X(piece_x, 0xE9C0), X(goal_wait, 0xE9C3),
    X(goal_side, 0xE9C4), X(ball_odd, 0xA490), X(first_touch, 0xCB78), X(ball_glide, 0xE7C8),
    X(vz, 0xE7C9), X(vy, 0xE7CB), X(vx, 0xE7CD), X(pz, 0xE7CF), X(py, 0xE7D1), X(pxf, 0xE7D3),
    X(px, 0xE7D4), X(cam, 0xADED), X(cam_moved, 0xADEC), X(cam_on, 0xCB5F), X(cam_mode, 0xAED7),
    X(cam_lo, 0xAED5), X(cam_hi, 0xAED6), X(spots, 0xDDAA), X(land_y, 0xE5DA), X(land_x, 0xE5D8),
    X(land_t, 0xE5D5), X(hit_y, 0xE5DD), X(hit_x, 0xE5DB), X(line_y, 0xE5DE), X(line_z, 0xE5DF),
    X(line_t, 0xE5D7), X(fly_flags, 0xE5D4), X(score, 0xB5D6), X(clock, 0xB619),
    X(clock_wait, 0xA157), X(clock_stop, 0xA236), X(rest_wait, 0xCBFD), X(pressed, 0xCCF8),
    X(keeper_wait, 0xCF84), X(dive_wait, 0xCF20), X(weave, 0xD8DB), X(near_limit, 0xA69C),
    X(seed_lo, 0xBFAE), X(seed_hi, 0xBFB0), X(roar_now, 0xA202), X(roar_next, 0xA203),
    X(roar_same, 0xA204), X(roar_wait, 0xA205), X(roar_kind, 0xA206),
    X(opt_sound, 0xBC6C), X(opt_time, 0xBC6F), X(opt_meter, 0xBC72), X(opt_skill, 0xBC78),
};
#define NV (int)(sizeof V / sizeof *V)

static void opts(void)
{
    opt_keeper[0] = M[0xBC7B]; opt_keeper[1] = M[0xBC7E];
    opt_tactics[0] = M[0xBCA0]; opt_tactics[1] = M[0xBCA3];
    dive_step = (u8)(rd16(0xD032) - 0xD034);
}
static void take(void)
{
    int i;
    for (i = 0; i < NV; ++i) memcpy(V[i].p, M + V[i].a, V[i].n);
    for (i = 0; i < THINGS; ++i) memcpy(&thing[i], M + 0xA24A + 27 * i, 21);
    form[0] = tab.form[0] + (rd16(0xE0C5) - 0x5C00);
    form[1] = tab.form[0] + (rd16(0xE0C7) - 0x5C00);
}
static void load(void)
{
    static const struct { void *p; u16 a; int n; } T[] = {
        { tab.form, 0x5C00, 468 }, { tab.crowd, 0xA20D, 26 }, { tab.joydir, 0xD0CB, 16 },
        { tab.step, 0xD117, 16 }, { tab.pic0, 0xD127, 8 }, { tab.reach, 0xD2DB, 77 },
        { tab.divetime, 0xCFFA, 28 }, { tab.divex, 0xD016, 28 }, { tab.jumpz, 0xD034, 8 },
        { tab.kick, 0xCE4B, 36 }, { tab.dive, 0xDBAB, 65 }, { tab.near, 0xDF7A, 8 },
        { tab.dirjoy, 0xE376, 9 }, { tab.push, 0xE451, 36 }, { tab.piece, 0xE514, 189 },
        { tab.passes, 0xD9D2, 12 }, { tab.order, 0xD9DD, 9 }, { tab.keeper, 0xA9EF, 70 },
        { tab.shouts, 0xA207, 6 }, { tab.collide, 0xD19E, 40 },
    };
    unsigned i;
    for (i = 0; i < sizeof T / sizeof *T; ++i) memcpy(T[i].p, start + T[i].a, T[i].n);
}

static int bad;
static long done;
static void differ(const char *w, int k, int theirs, int ours)
{
    if (bad++ < 24) printf("  %s+%d: original %02X, ours %02X\n", w, k, theirs, ours);
}
static int same(const thing_t *before)
{
    static const char *const F[21] = { "id", "f1", "f2", "x", "xh", "y", "z", "pic", "xoff", "step", "rad", "open",
        "dir", "slot", "turn", "sx", "sxh", "sy", "sz", "spic", "sxoff" };
    int i, k;
    char w[120];
    bad = 0;
    for (i = 0; i < NV; ++i)
        for (k = 0; k < V[i].n; ++k)
            if (((u8 *)V[i].p)[k] != M[V[i].a + k]) differ(V[i].name, k, M[V[i].a + k], ((u8 *)V[i].p)[k]);
    if (form[0] - tab.form[0] != rd16(0xE0C5) - 0x5C00) differ("form0", 0, rd16(0xE0C5) - 0x5C00, form[0] - tab.form[0]);
    if (form[1] - tab.form[0] != rd16(0xE0C7) - 0x5C00) differ("form1", 0, rd16(0xE0C7) - 0x5C00, form[1] - tab.form[0]);
    for (i = 0; i < THINGS; ++i)
        for (k = 0; k < 21; ++k) {
            u8 a = M[0xA24A + 27 * i + k], b = ((u8 *)&thing[i])[k];
            if (k == 1) { a &= ~8; b &= ~8; if (i < T_PLAYERS) { a &= ~1; b &= ~1; } }
            if (a != b) {
                sprintf(w, "thing %d (id %02X) %s, was x %X y %d dir %02X", i, thing[i].id, F[k], before[i].x, before[i].y, before[i].dir);
                differ(w, 0, a, b);
            }
        }
    if (nheard != nasked || memcmp(heard, asked, nheard)) {
        printf("  sounds:"); for (i = 0; i < nheard; ++i) printf(" %02X", heard[i]);
        printf(" / ours"); for (i = 0; i < nasked; ++i) printf(" %02X", asked[i]);
        printf("\n"); ++bad;
    }
    return !bad;
}

static u8 press(void)
{
    static const u8 way[9] = { 0x1E, 0x1C, 0x1A, 0x16, 0x0E, 0x14, 0x12, 0x0C, 0x0A };
    return (way[rand() % 9] | (rand() % 3 != 0)) | 0xE0;
}

int main(int argc, char **argv)
{
    static thing_t before[THINGS];
    int m, n, seed, matches, passes, wrong = 0, r;
    FILE *f;
    setvbuf(stdout, 0, _IOLBF, 0);
    if (argc != 5 || !(f = fopen(argv[1], "rb")) || fread(start, 1, 65536, f) != 65536) { puts("lockstep MEMORY SEED MATCHES PASSES"); return 2; }
    seed = atoi(argv[2]); matches = atoi(argv[3]); passes = atoi(argv[4]);
    load();
    for (m = 0; m < matches; ++m) {
        int goals = 0, ends = 0, mode;
        srand(seed + m);
        memcpy(M, start, 65536);
        /* The keys come from two bytes, and nothing waits. */
        memcpy(M + 0xF341, "\x3A\xF0\xA6\xC9", 4);
        memcpy(M + 0xF346, "\x3A\xF1\xA6\xC9", 4);
        memset(M + 0xF32A, 0xC9, 1);
        memset(M + 0xA142, 0xC9, 1);
        M[0xC1E7] = 0xC9;
        M[0xA6F8] = 0xFF;
        M[0xBB48] = rand() & 3;
        M[0xBC6C] = rand() % 3 ? 1 : 0;
        M[0xBC6F] = rand() % 3; M[0xBC72] = rand() % 5; M[0xBC78] = rand() % 3;
        M[0xBC7B] = rand() & 1; M[0xBC7E] = rand() & 1; M[0xBCA0] = rand() & 1; M[0xBCA3] = rand() & 1;
        wr16(0xBFAE, rand()); wr16(0xBFB0, rand() & 0x7FFF);
        mode = rand() % 6;
        Z.r[A] = mode; call(0xA534);
        M[0xB619] = rand() & 1 ? 0x45 : 0;
        Z.r[A] = M[0xB619] ? 0x90 : 0x45;
        nheard = nasked = 0;
        opts();
        take();
        clock_stop = Z.r[A];
        r = M[0xBC78];
        if (!run_to(0xA068, 0xA0BE)) return 1;
        call(0xADF6);
        skill = M[0xA0AF];
        half_begin(clock_stop);
        control_mode(mode);
        for (n = 0; n < NV; ++n) if (M[V[n].a] != *(u8 *)V[n].p) printf("start: %s original %02X ours %02X\n", V[n].name, M[V[n].a], *(u8 *)V[n].p);
        for (n = 0; n < 4; ++n) control[n] = M[0xCB60 + n];
        nheard = nasked = 0;
        M[0xA6F0] = M[0xA6F1] = joy[0] = joy[1] = 0xFF;
        for (n = 0; n < passes; ++n) {
            if (!(rand() % 9)) joy[0] = M[0xA6F0] = press();
            if (!(rand() % 9)) joy[1] = M[0xA6F1] = press();
            memcpy(before, thing, sizeof before);
            M[0xA159] = 0;
            memcpy(M + 0xF364, "\x3E\x01\xA7\xC9", 4);
            r = pass();
            if (!run_to(0xA0BE, r == PASS_GOAL ? 0xA126 : 0xA124)) {
                if (r != PASS_END) { printf("match %d pass %d: the half ends in the original only\n", m, n); ++wrong; }
                ++ends;
                break;
            }
            if (r == PASS_END) { printf("match %d pass %d: the half ends in ours only\n", m, n); ++wrong; break; }
            if (r == PASS_GOAL) {
                after_goal();
                sound_ask(0xC3);              /* main.c does it, after a key */
                if (!run_to(0xA126, 0xA0BE)) return 1;
                ++goals;
            }
            call(0xADF6);
            ++done;
            if (!same(before)) {
                printf("match %d (mode %d skill %d half %d meter %d) pass %d differs. Ball x %X y %d z %d, holder %02X zone %d\n", m, mode, skill, half, opt_meter, n,
                    before[T_BALL].x, before[T_BALL].y, before[T_BALL].z, holder, zone);
                ++wrong;
                break;
            }
            nheard = nasked = 0;
        }
        if (getenv("SHOW")) printf("match %d: mode %d, %d passes, %d goals, score %02X %02X\n", m, mode, n, goals, score[0], score[1]);
        if (wrong > 3) break;
    }
    printf("%ld passes the same, %d matches of %d with a difference\n", done, wrong, m);
    return wrong != 0;
}
