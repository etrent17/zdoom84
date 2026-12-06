#ifndef ZDOOM84_RENDERER_H
#define ZDOOM84_RENDERER_H

#include <stdint.h>

void renderer_clear(uint8_t color);
void renderer_clear_sky_floor(int sky_height, uint8_t sky_color, uint8_t floor_color);
void renderer_draw_pixel(int x, int y, uint8_t color);
void renderer_draw_hspan(int x0, int x1, int y, uint8_t color);
void renderer_draw_vspan(int x, int y0, int y1, uint8_t color);
/* Fast path for callers that already clipped x, y0, and y1. */
void renderer_draw_vspan_unchecked(int x, int y0, int y1, uint8_t color);
void renderer_draw_rect(int x, int y, int width, int height, uint8_t color);
void renderer_draw_line(int x0, int y0, int x1, int y1, uint8_t color);
void renderer_draw_test_scene(int camera_offset);

/* Returns the renderer-owned 96x64 framebuffer for read-only presentation. */
const uint8_t *renderer_framebuffer(void);

#endif
