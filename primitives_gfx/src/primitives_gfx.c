#include "primitives_gfx.h"
#include <stdlib.h>
void draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, make_point point)
{
    // Handle single point
    if (x1 == x2 && y1 == y2) {
        point(x1, y1, x2, y2);
        return;
    }

    int16_t width = abs(x2 - x1);
    int16_t height = abs(y2 - y1);
    int8_t step_X = (x1 < x2) ? 1 : -1;
    int8_t step_Y = (y1 < y2) ? 1 : -1;
    int16_t current_X = x1;
    int16_t current_Y = y1;

    // for long lines
    if (width > height) {
        int32_t Err = 2 * height - width;

        // main Bresenham algorithm
        for (int i = 0; i <= width; i++) {
            point(x1, y1, x2, y2);
            current_X += step_X;
            if (Err >= 0) {
                current_Y += step_Y;
                Err -= 2 * width;
            }
            Err += 2 * height;
        }
    } 

    // for tall lines
    else {
        int32_t Err = 2 * width - height;
        
        // main Bresenham algorithm
        for (int i = 0; i <= height; i++) {
            point(x1, y1, x2, y2);
            current_Y += step_Y;
            if (Err >= 0) {
                current_X += step_X;
                Err -= 2 * height;
            }
            Err += 2 * width;
        }
    }
}

void draw_bezier(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t x3, uint16_t y3, make_point point)
{
    int32_t x2_magn = ((int32_t)x2 << 1) - (((int32_t)x1 + x3) >> 1);
    int32_t y2_magn = ((int32_t)y2 << 1) - (((int32_t)y1 + y3) >> 1);

    // p1 - p2
    int32_t dx1 = abs(x2_magn - (int32_t)x1);
    int32_t dy1 = abs(y2_magn - (int32_t)y1);
    int32_t dist1 = (dx1 > dy1) ? (dx1 + (dy1 >> 1)) : (dy1 + (dx1 >> 1));

    // // p2 - p3
    int32_t dx2 = abs((int32_t)x3 - x2_magn);
    int32_t dy2 = abs((int32_t)y3 - y2_magn);
    int32_t dist2 = (dx2 > dy2) ? (dx2 + (dy2 >> 1)) : (dy2 + (dx2 >> 1));

    uint32_t steps  = dist1 + dist2; 
    

    if (steps < 8)   steps = 8;
    if (steps > 255) steps = 255;

    int16_t last_x = -1;
    int16_t last_y = -1;

    // proportion: 16384 = 100%
    int32_t t_step = 16384 / steps;

    for (uint32_t i = 0; i <= steps; i++) {
        
        int32_t t = i * t_step;

        if (t > 16384) t = 16384;

        int32_t mt = 16384 - t; //(1 - t)

        // formula for coefficients
        int32_t c0 = (mt * mt) >> 14;    // (1-t)^2
        int32_t c1 = (2 * mt * t) >> 14; // 2*(1-t)*t
        int32_t c2 = (t * t) >> 14;      // t^2

        // coordinates
        int16_t x = (c0 * x1 + c1 * x2_magn + c2 * x3) >> 14;
        int16_t y = (c0 * y1 + c1 * y2_magn + c2 * y3) >> 14;

        if (x != last_x || y != last_y) {
            
            point(last_x, last_y, x, y);

            last_x = x;
            last_y = y;
        }
    }
}

