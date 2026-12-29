/* What main memory and the banks share, and the RAM of the game in 8K pages.
 *
 * 18 to 27    Layer 2, 320 columns of 256 pixels
 * 32 to 39    code banks rules, view, menu, tunes (banks.mk)
 * 44, 45      code bank foe
 * 48, 49      the original from 0xC000
 * 50 to 52    the original from 0x7800, as the loader leaves it
 * 53 to 57    the pictures (gfx/pictures.json)
 * 58, 59      the goalkeepers as sprite patterns of 4 bits
 * 60 to 90    the ground, 992 columns of 256 pixels (tools/art/world.py)
 *
 * After the start, the CPU sees data pages at 0x0000 to 0x3FFF, the tilemap
 * at 0x4000 to 0x7FFF, main memory at 0x8000 and a code bank at 0xC000. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "mem/mem.h"
#include "spooge.h"

#define BANK_RULES      16
#define BANK_VIEW       17
#define BANK_MENU       18
#define BANK_TUNES      19

#define PAGE_HIGH       48
#define PAGE_LOW        50
#define PAGE_KEEPERS    58
#define PAGE_WORLD      60
#define WORLD_PAGES     31

#define TMAP            ((uint8_t *)0x4000)
#define TILES           ((uint8_t *)0x4A00)

/* A value that a far function returns in its pointer. */
#define FAR(f, bank)        ((uint8_t)(uint16_t)sp_far16(f, SP_BANK16(bank)))
#define RET(v)              ((void *)(uint16_t)(uint8_t)(v))

/* main.c */
extern volatile uint8_t frames;         /* counts the frame interrupts */
extern uint8_t rate;                    /* 6 at 50 Hz, 5 at 60 Hz: 1/18 of a pass */
extern uint8_t scheme;                  /* the colours, 0 to 5 */
void frame_wait(void);                  /* until the next frame */
void keys_read(void);
uint8_t key_down(uint8_t row, uint8_t mask);
/* Bytes of the original by its own address, above 0x7800 as the loader leaves
 * them. */
void orig_get(void *to, uint16_t from, uint16_t n);

/* bank tunes */
extern uint8_t asked[8];
extern volatile uint8_t asked_in, asked_out;
extern volatile uint8_t tune_mute;
void *tunes_start(void);
void *tunes_step(void);

/* bank rules, bank.c */
void *rules_start(void);
void *rules_pass(void);
void *rules_goal(void);
void *rules_half(void);                 /* arg_stop */
extern uint8_t arg_stop, arg_mode;
void *rules_mode(void);                 /* arg_mode */
void *rules_choose(void);

/* bank view */
void *view_start(void);
void *view_colours(void);
void *view_match(void);                 /* the first picture of a kick-off */
void *view_wait(void);                  /* a frame in which nobody moves */
void *view_pass(void);                  /* all the frames of one pass */
void *view_menu(void);                  /* the ground behind the menus */
void *view_menu_frame(void);

#endif
