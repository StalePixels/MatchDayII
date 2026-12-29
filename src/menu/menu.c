/* The menus. A menu of the original has: the place of the cursor, the number
 * of lines, x, y, and its first text. Then three bytes for each option: its
 * value, how many it has, and the text of the first one.
 *
 * Bit 7 of the number: no line has a value. Of x: the first line is QUIT MENU.
 * Of y: the line at the cursor stays small. */
#include <stdint.h>
#include "game/game.h"
#include "game/text.h"
#include "rules/rules.h"
#include "menu.h"
#include "cup.h"

/* Texts of the original. */
#define T_MARK_OFF  0x7E
#define T_MARK_ON   0x7F
#define T_TEAMS     0x90                /* 8 names of 12 characters */
#define T_HOME      0x98                /* a text of one byte: the name of the team */
#define T_AWAY      0x99
#define T_QUIT      0xAD
#define T_LEAGUE    0x9A                /* and CUP after it */
#define T_KIND      0xED                /* a text of one byte: one of these two */
#define T_PART      0xAA                /* one byte: the name of the part of a match */

static uint8_t m_main[5], m_half[5], m_keys_options[5], m_options[26], m_tactics[11], m_colour[5];
static uint8_t m_cup[5], m_control[3], m_code[5], m_names[5], m_pause[5], m_keys[5];
uint8_t fixtures[28];

static const struct {
    void *to;
    uint16_t from;
    uint8_t n;
} parts[] = {
    { m_main, 0xBB3D, 5 }, { m_half, 0xBB42, 5 }, { m_keys_options, 0xBC42, 5 }, { m_options, 0xBC67, 26 },
    { m_tactics, 0xBC9B, 11 }, { m_colour, 0xBCAF, 5 }, { m_cup, 0xBCEE, 5 }, { m_control, 0xBD43, 3 },
    { m_code, 0xBFB2, 5 }, { m_names, 0xC11C, 5 }, { m_pause, 0xC1A3, 5 }, { m_keys, 0xC3EF, 5 },
    { fixtures, 0xC307, 28 }, { &people, 0xBD57, 1 },
    { cup_teams, 0xBF61, 8 },
};

static uint8_t mode;                    /* of the friendly match */
static uint8_t part;                    /* of the match, 0 to 3 */
static uint8_t people;                  /* a bit for each team that a person plays */

/* ---- keys ---- */

#define KEY_LETTERS 0xF1D4              /* the original's: a character for each key */

#define K_NONE  0xFF
#define K_ENTER 30
#define K_SPACE 35
#define K_FIRE  0xFE                    /* a joystick */
#define K_STICK 0xFD

/* The key that is down, 5 for each half row, or K_. */
static uint8_t key_now(void)
{
    uint8_t row, bit, m;

    keys_read();
    for (row = 0; row < 8; ++row)
        for (bit = 0, m = 1; bit < 5; ++bit, m <<= 1)
            if (key_down(row, m))
                return row * 5 + bit;
    if (stick_now & 1)
        return K_FIRE;
    return stick_now ? K_STICK : K_NONE;
}

static void release(void)
{
    do
        menu_frame();
    while (key_now() != K_NONE);
}

static uint8_t press(void)
{
    uint8_t k;

    do {
        menu_frame();
        rnd();
        k = key_now();
    } while (k == K_NONE);
    return k;
}

/* The character of a key: a letter, a digit or a space, or 0. */
static uint8_t key_letter(uint8_t k)
{
    uint8_t c;

    if (k == K_SPACE)
        return ' ';
    if (k >= 40)
        return 0;
    orig_get(&c, KEY_LETTERS + k, 1);
    return c >= '0' && c <= 'Z' ? c : 0;
}

/* ---- one menu ---- */

static uint8_t value_text(const uint8_t *m, uint8_t line)
{
    const uint8_t *v = m + 2 + line * 3;

    return v[2] + v[0];
}

static void menu_draw(const uint8_t *m)
{
    uint8_t n, x = m[2] & 0x7F, y = m[3] & 0x7F, small = m[3] & 0x80;

    for (n = 0; n < (m[1] & 0x7F); ++n) {
        say_at(x, y);
        say_char(n == m[0] && !small ? 4 : 3);
        say(n == m[0] ? T_MARK_ON : T_MARK_OFF);
        if (!(m[2] & 0x80))
            say(m[4] + n);
        else if (!n)
            say(T_QUIT);
        else {
            say(m[4] + n - 1);
            if (!(m[1] & 0x80)) {
                say(value_text(m, n));
                say_char(2);
            }
        }
        if (n == m[0] && !small)
            ++y;
        say_at(0, ++y);
        say_char(3);
        if (!small)
            say_char(2);
        ++y;
    }
}

/* Until ENTER. Any other key goes to the next line. Returns the line. */
static uint8_t menu_line(uint8_t *m)
{
    uint8_t k, n;

    menu_draw(m);
    for (;;) {
        k = press();
        if (k == K_ENTER || k == K_FIRE)
            break;
        if (++m[0] == (m[1] & 0x7F))
            m[0] = 0;
        sound_ask(0x80);
        menu_draw(m);
        for (n = 18; n && key_now() != K_NONE; --n)
            menu_frame();
    }
    release();
    return m[0];
}

/* A menu of values. It ends at QUIT MENU. */
static void menu_values(uint8_t *m)
{
    uint8_t n, *v;

    while ((n = menu_line(m)) != 0) {
        v = m + 2 + n * 3;
        if (++*v == v[1])
            *v = 0;
        sound_ask(0x80);
    }
}

/* ---- pages ---- */

static void name(uint8_t text)
{
    uint8_t *p = text_find(text), n = 12;

    if (*p >= 0x60)
        p = text_find(*p);
    while (n && p[n - 1] == ' ')
        --n;
    for (text = 12 - n; text; --text)
        say_char(' ');
    for (; n; --n)
        say_char(*p++);
}

/* A line with two teams and their scores. */
static void result(uint8_t y, uint8_t a, uint8_t b, uint8_t s, uint8_t t)
{
    say_at(0, y);
    say(0x83);
    name(a);
    say_at(13, y);
    say(0x82);
    say_bcd(s);
    say_at(17, y);
    say_bcd(t);
    say(0x83);
    say_char(' ');
    say(b);
}

static void teams_set(uint8_t a, uint8_t b)
{
    *text_find(T_HOME) = T_TEAMS + a;
    *text_find(T_AWAY) = T_TEAMS + b;
}

static void number(uint8_t n)
{
    say_bcd(n / 10 << 4 | n % 10);
}

static void league_page(void)
{
    uint8_t order[8], n, t, p, *r;

    say(0xF1);
    league_rank(order);
    for (n = 0; n < 8; ++n) {
        t = order[n];
        r = league + (t << 1);
        p = league_played(t);
        say_at(0, 6 + (n << 1));
        say(T_TEAMS + t);
        say_char(' ');
        say_char(' ');
        number(p);
        say_char(' ');
        number(r[0]);
        say_char(' ');
        number(r[1]);
        say_char(' ');
        number(p - r[0] - r[1]);
        say_char(' ');
        say_char(' ');
        say_char(' ');
        number(r[0] * 3 + r[1]);
    }
    release();
    press();
    release();
}

extern void cup_match(uint8_t n, uint8_t *a, uint8_t *b);

static void cup_page(void)
{
    static const uint8_t rows[7] = { 4, 6, 8, 10, 14, 16, 20 };
    uint8_t n, a, b, done = 7 - cup_left();

    say(0xF2);
    cup_next();
    for (n = 0; n < 7; ++n) {
        if ((n == 4 && done < 4) || (n == 6 && done < 6))
            break;
        cup_match(n, &a, &b);
        result(rows[n], T_TEAMS + a, T_TEAMS + b, cup_scores[(n << 1) + 1], cup_scores[n << 1]);
    }
    release();
    press();
    release();
}

static void table_page(void)
{
    if (competition == C_CUP)
        cup_page();
    else
        league_page();
}

/* Types n characters at the place of the cursor. Returns how many came. */
static uint8_t type(uint8_t *to, uint8_t n)
{
    uint8_t x = text_x, y = text_y, at = 0, k, c;

    for (k = 0; k < n; ++k)
        to[k] = ' ';
    for (;;) {
        say_at(x, y);
        for (k = 0; k < n; ++k) {
            say_char(5);
            say_char(k == at ? 3 : 2);
            say_char(k == at ? '#' : to[k]);
        }
        release();
        if (at == n)
            return n;
        k = press();
        if (k == K_ENTER || k == K_FIRE)
            break;
        c = key_letter(k);
        if (c)
            to[at++] = c;
    }
    release();
    say_at(x, y);
    for (k = 0; k < n; ++k)
        say_char(to[k]);
    return at;
}

static void names_page(void)
{
    static uint8_t typed[12];
    uint8_t n, k, *p;

    say(0xF7);
    while ((n = menu_line(m_names)) != 0) {
        say(0x1C);
        say_at((m_names[2] & 0x7F) + 5, (m_names[3] & 0x7F) + (n << 1));
        type(typed, 12);
        p = text_find(T_TEAMS + n - 1);
        for (k = 0; k < 12; ++k)
            p[k] = typed[k];
        say(0xF7);
    }
}

/* The keys of a player: any number for each action. */
static void key_names(uint8_t p, uint8_t action)
{
    uint8_t row, bit, m, n = 0, c;

    say_at(11, (m_keys[3] & 0x7F) + 2 + (action << 1));
    say_char(2);
    say_at(11, (m_keys[3] & 0x7F) + 2 + (action << 1));
    say(0x82);
    for (row = 0; row < 8; ++row)
        for (bit = 0, m = 1; bit < 5; ++bit, m <<= 1)
            if (!(keymap[p][row][action] & m) && n < 5) {
                orig_get(&c, KEY_LETTERS + row * 5 + bit, 1);
                say_char(c);
                say_char(' ');
                ++n;
            }
}

static void keys_page(uint8_t p)
{
    uint8_t n, k, row, a, m;

    for (;;) {
        say(0x1A);
        say(0xB2 + p);
        for (a = 0; a < 5; ++a)
            key_names(p, a);
        n = menu_line(m_keys);
        if (!n)
            return;
        a = n - 1;
        say(0x14);
        say(m_keys[4] + a);
        say_char(2);
        say(0x1B);
        for (row = 0; row < 9; ++row)
            keymap[p][row][a] = 0xFF;
        key_names(p, a);
        for (m = 0; ; ) {
            k = press();
            if (k == K_ENTER || k >= 40) {
                if (m)
                    break;
                continue;
            }
            keymap[p][k / 5][a] &= ~(1 << k % 5);
            ++m;
            key_names(p, a);
            release();
        }
        release();
    }
}

static void colour_page(void)
{
    say(0xE2);
    while (menu_line(m_colour)) {
        if (++scheme == 6)
            scheme = 0;
        menu_scheme();
        sound_ask(0x80);
    }
}

static void options_take(void)
{
    opt_sound = m_options[5];
    opt_time = m_options[8];
    opt_meter = m_options[11];
    opt_skill = m_options[17];
    opt_keeper[0] = m_options[20];
    opt_keeper[1] = m_options[23];
    opt_tactics[0] = m_tactics[5];
    opt_tactics[1] = m_tactics[8];
}

static void tactics_page(void)
{
    say(0xDD);
    menu_values(m_tactics);
    options_take();
}

static void options_page(void)
{
    uint8_t n;

    for (;;) {
        say(0xAE);
        n = menu_line(m_keys_options);
        switch (n) {
        case 0:
            return;
        case 1:
            say(0xB7);
            menu_values(m_options);
            options_take();
            if (opt_sound == 2)
                tune_mute = 1;
            break;
        case 2:
        case 3:
            keys_page(n - 2);
            break;
        case 4:
            names_page();
            break;
        case 5:
            tactics_page();
            break;
        default:
            colour_page();
        }
    }
}

/* ---- the cup and the league ---- */

static static void control_show(void)
{
    say_at(m_cup[2] + 13, m_cup[3] - 0x80 + 2);
    say(m_control[2] + m_control[0]);
    say_char(2);
}

/* Who plays the two teams of the match: from the people, or to them. */
static void control_get(void)
{
    m_control[0] = (people >> home & 1) << 1 | (people >> away & 1);
}

static void control_put(void)
{
    uint8_t c = m_control[0];

    if (c & 4)
        return;
    people &= ~(1 << home | 1 << away);
    if (c & 2)
        people |= 1 << home;
    if (c & 1)
        people |= 1 << away;
}

static void code_page(void)
{
    static uint8_t typed[CODE_CUP];
    uint8_t cup = competition == C_CUP, n = cup ? CODE_CUP : CODE_LEAGUE;

    say(0xF3);
    while (menu_line(m_code)) {
        say(0xF4);
        say_at(cup ? 2 : 8, 16);
        type(typed, n);
        if (code_take(cup, typed)) {
            table_page();
            return;
        }
        say(0xF5);
    }
}

static void fixture_draw(void)
{
    static uint8_t code[CODE_CUP];
    uint8_t cup = competition == C_CUP, n;

    say(cup ? 0xE6 : 0xE5);
    code_make(cup, code);
    for (n = 0; n < (cup ? CODE_CUP : CODE_LEAGUE); ++n)
        say_char(code[n]);
    if (cup ? cup_open : league_open) {
        say_at(2, 3);
        say(0x82);
        name(T_TEAMS + home);
        say(0x10);
        say(T_TEAMS + away);
    }
}

static void menu_result(void)
{
    if (competition == C_CUP)
        cup_result();
    else
        league_result();
    table_page();
}

/* Returns 1 when a match starts. */
static uint8_t fixture_page(void)
{
    uint8_t n;

    m_cup[0] = 0;
    *text_find(T_KIND) = T_LEAGUE + (competition == C_CUP);
    for (;;) {
        fixture_draw();
        control_get();
        for (;;) {
            control_show();
            n = menu_line(m_cup);
            if (n != 1)
                break;
            if (++m_control[0] == m_control[1])
                m_control[0] = 0;
            control_put();
            sound_ask(0x80);
        }
        switch (n) {
        case 0:
            if (!(competition == C_CUP ? cup_open : league_open))
                break;
            score[0] = score[1] = 0;
            teams_set(home, away);
            if (m_control[0] || !m_options[14])
                return 1;
            /* Nobody watches two computers: the score is a throw of the dice. */
            do {
                n = rnd();
                score[0] = n & 3;
                score[1] = (n >> 4) & 3;
            } while (competition == C_CUP && score[0] == score[1]);
            menu_result();
            break;
        case 2:
            table_page();
            break;
        case 3:
            if (competition == C_CUP)
                cup_new();
            else
                league_new();
            table_page();
            break;
        case 4:
            code_page();
            break;
        default:
            competition = C_FRIENDLY;
            return 0;
        }
    }
}

/* ---- the way through a match ---- */

/* The computer is better in the later matches of a cup, and by chance in a league. */
static void skill_set(void)
{
    uint8_t c = 0, n;

    if (competition != C_FRIENDLY) {
        n = competition == C_CUP ? cup_left() : 0;
        if (competition == C_CUP)
            c = n > 3 ? 0 : n > 1 ? 1 : 2;
        else {
            n = (uint8_t)rnd() & 3;
            c = n > 1 ? 0 : 2 - n;
        }
    }
    skill = opt_skill > c ? opt_skill : c;
}

void *menu_run(void)
{
    uint8_t n;

    part = 0;
    if (competition != C_FRIENDLY && fixture_page()) {
        arg_mode = m_control[0];
        return 0;
    }
    for (;;) {
        say(0xFB);
        result(19, T_HOME, T_AWAY, score[0], score[1]);
        m_main[0] = 0;
        n = menu_line(m_main);
        if (n < 3) {
            arg_mode = n + 2;
            teams_set(0, 1);
            score[0] = score[1] = 0;
            return 0;
        }
        if (n == 5)
            options_page();
        else {
            competition = n == 3 ? C_CUP : C_LEAGUE;
            if (competition == C_CUP)
                cup_next();
            else
                league_next();
            if (fixture_page()) {
                arg_mode = m_control[0];
                return 0;
            }
        }
    }
}

static void scores_draw(void)
{
    say(0x82);
    say_at(28, 11);
    say_bcd(score[0]);
    say_at(28, 13);
    say_bcd(score[1]);
}

/* Before a part of the match: its name, and the scores, which can be made
 * higher in a friendly match. */
void *menu_half(void)
{
    static const uint8_t ends[4] = { 0x45, 0x90, 0x15, 0x30 };
    uint8_t n;

    if (part == 4 || (part == 2 && (competition == C_LEAGUE || score[0] != score[1]))) {
        say(0xA2);
        if (part == 4 && competition == C_CUP && score[0] == score[1])
            say(0x12);
        say(0x13);
        result(12, T_HOME, T_AWAY, score[0], score[1]);
        release();
        press();
        release();
        if (competition != C_FRIENDLY)
            menu_result();
        arg_stop = 0;
        return 0;
    }
    *text_find(T_PART) = 0xA6 + part;
    say(0xFB);
    m_half[0] = 0;
    for (;;) {
        scores_draw();
        n = menu_line(m_half);
        if (!n)
            break;
        if (competition == C_FRIENDLY) {
            n = score[n - 1] + 1;
            score[m_half[0] - 1] = (n & 0x0F) == 0x0A ? n + 6 : n;
        }
        sound_ask(0x80);
    }
    if (!(part & 1))
        clock = 0;
    half = part;
    arg_stop = ends[part++];
    skill_set();
    return 0;
}

void *menu_pause(void)
{
    uint8_t n;

    sound_ask(0xC0);
    release();
    for (;;) {
        say(0xD7);
        result(17, T_HOME, T_AWAY, score[0], score[1]);
        m_pause[0] = 0;
        n = menu_line(m_pause);
        if (n < 2)
            return RET(n);
        tactics_page();
    }
}

void *menu_start(void)
{
    uint8_t i;

    for (i = 0; i < sizeof parts / sizeof *parts; ++i)
        orig_get(parts[i].to, parts[i].from, parts[i].n);
    /* The disk image has a damaged bit at 0xBC74, in the first text of the
     * kickometer's option. The tapes have 0xC9 there. */
    m_options[13] |= 0x40;
    options_take();
    return 0;
}
