#ifndef GFX_PRIMITIVES
#define GFX_PRIMITIVES
#include <stdint.h>

typedef void (*make_point)(const uint16_t x1, const uint16_t y1, const uint16_t x2, const uint16_t y2);

void draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, make_point point);
void draw_bezier(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t x3, uint16_t y3, make_point point);

#endif