#ifndef VIEW_INSIDE_H
#define VIEW_INSIDE_H

#include <stdint.h>

#define WAVE_FIRST  54                  /* the coats of the crowd that move */
#define WAVE_COUNT  16

void menu_colours(void);
extern const uint8_t wave_colours[WAVE_COUNT];

#endif
