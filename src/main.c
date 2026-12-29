/* The start-up, then the game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "file/file.h"
#include "spooge.h"
#include "game/game.h"
#include "rules/rules.h"
#include "menu/menu.h"

volatile uint8_t frames;
uint8_t rate, scheme, arg_stop, arg_mode;
static uint8_t seen_frame;

/* Room for the table of 32 bytes, which starts at a multiple of 32. */
static uint8_t vectors[63];

uint8_t asked[8];
volatile uint8_t asked_in, asked_out, tune_mute;
static uint8_t beat;

void sound_ask(uint8_t n)
{
    if (opt_sound == 2)
        return;
    asked[asked_in & 7] = n;
    ++asked_in;
}

/* The frame interrupt. The music has 50 steps a second, also at 60 Hz. */
static void frame(void)
{
    ++frames;
    beat += rate;
    if (beat < 6)
        return;
    beat -= 6;
    sp_far16(tunes_step, SP_BANK16(BANK_TUNES));
}

void frame_wait(void)
{
    while (seen_frame == frames)
        ;
    seen_frame = frames;
}

void orig_get(void *to, uint16_t from, uint16_t n)
{
    uint8_t *p = to, page = from >= 0xC000 ? PAGE_HIGH : PAGE_LOW;
    uint16_t at = from - (from >= 0xC000 ? 0xC000 : 0x7800);

    for (; n; --n, ++at)
        *p++ = sp_peek(at & 0x1FFF, page + (uint8_t)(at >> 13));
}

/* The keys of each player: for the 8 half rows and the joystick, a mask for
 * each of left, right, down, up and kick. A bit that is 0 is a key. */
uint8_t keymap[2][9][5];
uint8_t stick_now, competition;
static uint8_t rows[9];

uint8_t key_down(uint8_t row, uint8_t mask)
{
    return (rows[row] & mask) != mask;
}

void keys_read(void)
{
    uint8_t n, k, i, line = 0xFE, b, down, *p;

    for (n = 0; n < 8; ++n) {
        rows[n] = z80_inp((uint16_t)line << 8 | 0xFE) | 0xE0;
        line = line << 1 | 1;
    }
    rows[8] = 0xFF;
    stick_now = 0;
    for (i = 0; i < 2; ++i) {
        /* Player 1 can always use the first joystick, player 2 the other one. */
        b = z80_inp(i ? 0x37 : 0x1F);
        down = 0;
        if (b & 0x70)
            down = J_FIRE;
        if (b & 8)
            down |= J_UP;
        if (b & 4)
            down |= J_DOWN;
        if (b & 1)
            down |= J_RIGHT;
        if (b & 2)
            down |= J_LEFT;
        stick_now |= down;
        p = keymap[i][0];
        for (n = 0; n < 8; ++n)
            for (k = 0x10; k; k >>= 1)
                if ((*p++ | rows[n]) != 0xFF)
                    down |= k;
        joy[i] = ~down;
    }
}

/* The ground is in this NEX, before the data of SPO/OGE. */
static uint8_t ground_load(void)
{
    uint8_t n;
    uint8_t old = sp_mmu_slot_get(3);

    if (sp_nex_data_seek(0UL - (uint32_t)WORLD_PAGES * 8192))
        return 1;
    for (n = 0; n < WORLD_PAGES; ++n) {
        sp_mmu_slot_map(3, PAGE_WORLD + n);
        if (sp_nex_data_read((void *)0x6000, 8192) != 8192)
            return 1;
    }
    sp_mmu_slot_map(3, old);
    return 0;
}

void menu_frame(void)
{
    frame_wait();
    FAR(view_menu_frame, BANK_VIEW);
}

void menu_scheme(void)
{
    FAR(view_menu, BANK_VIEW);
}

/* Shows the ground, and waits for a key, as the original does. */
static void ready(void)
{
    uint8_t n;

    FAR(view_colours, BANK_VIEW);
    FAR(view_match, BANK_VIEW);
    for (;;) {
        FAR(view_wait, BANK_VIEW);
        keys_read();
        if (stick_now)
            return;
        for (n = 0; n < 8; ++n)
            if (key_down(n, 0x1F))
                return;
    }
}

/* One part of a match. Returns 1 when somebody stops the match. */
static uint8_t play(void)
{
    uint8_t r;

    tune_mute = 1;
    FAR(rules_half, BANK_RULES);
    ready();
    sound_ask(0xC3);
    for (;;) {
        keys_read();
        if (key_down(6, 0x10)) {        /* H */
            FAR(view_menu, BANK_VIEW);
            if (FAR(menu_pause, BANK_MENU))
                return 1;
            ready();
        }
        r = FAR(rules_pass, BANK_RULES);
        if (r == PASS_END)
            return 0;
        if (r == PASS_GOAL) {
            FAR(rules_goal, BANK_RULES);
            ready();
            sound_ask(0xC3);
        }
        FAR(view_pass, BANK_VIEW);
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_HIGH);
    load_group(GROUP_PEOPLE);
    ground_load();

    /* No more from the card: the low 16K are the game's. */
    orig_get(keymap, 0x9FB4, sizeof keymap);
    FAR(tunes_start, BANK_TUNES);
    FAR(rules_start, BANK_RULES);
    FAR(menu_start, BANK_MENU);
    FAR(view_start, BANK_VIEW);
    rate = sp_video_is_60hz() ? 5 : 6;
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame);

    for (;;) {
        FAR(view_menu, BANK_VIEW);
        FAR(menu_run, BANK_MENU);
        FAR(rules_mode, BANK_RULES);
        for (;;) {
            FAR(menu_half, BANK_MENU);
            if (!arg_stop || play())
                break;
            FAR(view_menu, BANK_VIEW);
        }
    }
}
