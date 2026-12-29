/* The way into the bank from main memory. */
#include "parts.h"
#include "game/game.h"

/* The tables of the original, by its own addresses. The formations are in the
 * part that its start-up moves down. */
static const struct {
    void *to;
    uint16_t from, n;
} tables[] = {
    { tab.form, 0x5C00 + 0x1CFB, sizeof tab.form },
    { tab.crowd, 0xA20D, sizeof tab.crowd },
    { tab.keeper, 0xA9EF, sizeof tab.keeper },
    { tab.shouts, 0xA207, sizeof tab.shouts },
    { tab.collide, 0xD19E, sizeof tab.collide },
    { tab.kick, 0xCE4B, sizeof tab.kick },
    { tab.divetime, 0xCFFA, sizeof tab.divetime },
    { tab.divex, 0xD016, sizeof tab.divex },
    { tab.jumpz, 0xD034, sizeof tab.jumpz },
    { tab.joydir, 0xD0CB, sizeof tab.joydir },
    { tab.step, 0xD117, sizeof tab.step },
    { tab.pic0, 0xD127, sizeof tab.pic0 },
    { tab.reach, 0xD2DB, sizeof tab.reach },
    { tab.passes, 0xD9D2, sizeof tab.passes },
    { tab.order, 0xD9DD, sizeof tab.order },
    { tab.dive, 0xDBAB, sizeof tab.dive },
    { tab.near, 0xDF7A, sizeof tab.near },
    { tab.dirjoy, 0xE376, sizeof tab.dirjoy },
    { tab.push, 0xE451, sizeof tab.push },
    { tab.piece, 0xE514, sizeof tab.piece },
};

void *rules_start(void)
{
    uint8_t i;

    for (i = 0; i < sizeof tables / sizeof *tables; ++i)
        orig_get(tables[i].to, tables[i].from, tables[i].n);
    for (i = 0; i < THINGS; ++i)
        orig_get(&thing[i], 0xA24A + 27 * i, sizeof(thing_t));
    rotate[0] = 0xD5;
    rotate[1] = 0x55;
    meter_wait = 1;
    rest_wait = cam_on = 3;
    keeper_wait = 3;
    dive_wait = 2;
    roar_now = roar_next = 1;
    roar_same = 7;
    roar_wait = 8;
    return 0;
}

void *rules_pass(void)
{
    return RET(pass());
}

void *rules_goal(void)
{
    after_goal();
    return 0;
}

void *rules_half(void)
{
    half_begin(arg_stop);
    return 0;
}

void *rules_mode(void)
{
    control_mode(arg_mode);
    return 0;
}
