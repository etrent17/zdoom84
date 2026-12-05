#ifndef ZDOOM84_CE_PLATFORM_H
#define ZDOOM84_CE_PLATFORM_H

#include <stdint.h>

#define ZDOOM84_LOGICAL_WIDTH 96
#define ZDOOM84_LOGICAL_HEIGHT 64
#define ZDOOM84_LOGICAL_SCALE 3
#define ZDOOM84_LOGICAL_OFFSET_X 16
#define ZDOOM84_LOGICAL_OFFSET_Y 24

void ce_platform_begin(void);
void ce_platform_end(void);
void ce_platform_clear(uint8_t color);
void ce_platform_draw_text(const char *text, int x, int y);
void ce_platform_fill_rect(int x, int y, int width, int height, uint8_t color);
void ce_platform_present(void);
uint8_t ce_platform_poll_key(void);
uint8_t ce_platform_wait_key(void);

void ce_platform_logical_clear(uint8_t color);
void ce_platform_logical_set_pixel(int x, int y, uint8_t color);
void ce_platform_logical_fill_rect(int x, int y, int width, int height, uint8_t color);
void ce_platform_logical_present(void);

#endif
