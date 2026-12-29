/* The original's texts, from the player's own file, on the tilemap.
 *
 * A text is bytes that end with 0xFF. 0x20 to 0x5F is a character, other
 * bytes from 8 on stand for another text, and 0 to 7 are commands. The screen
 * of the original is 32 by 24 cells. Here it is in the middle of 40 by 32. */
#ifndef TEXT_H
#define TEXT_H

#include <stdint.h>

#define TEXT_CELLS      126             /* 42 characters, then their tall forms */
#define TILE_PANEL      126

extern uint8_t text_x, text_y, text_ink, text_tall;

void say(uint8_t code);
void say_char(uint8_t c);
void say_at(uint8_t x, uint8_t y);
void say_bcd(uint8_t n);                /* two digits, a space for a leading 0 */
uint8_t *text_find(uint8_t code);       /* at 0x0000 to 0x3FFF, to change it */
void text_clear(void);
void tile_put(uint8_t x, uint8_t y, uint8_t tile, uint8_t ink);  /* in 40 by 32 */

#endif
