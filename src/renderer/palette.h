#ifndef ZDOOM84_PALETTE_H
#define ZDOOM84_PALETTE_H
#include <stdint.h>

/* Palette indices shared by the world, sprites, and overlays. */
enum {
    COLOR_BLACK = 0, COLOR_TEXT, COLOR_SKY, COLOR_FLOOR,
    COLOR_PANEL_EDGE, COLOR_ALERT, COLOR_ACCENT, COLOR_CROSSHAIR,
    COLOR_WALL_BASE, COLOR_SPRITE_BASE = 20, COLOR_COUNT = 44
};
#define COLOR_SHADE_LEVELS 4
#define COLOR_WALL_MATERIALS 3
#define COLOR_SPRITE_GROUPS 6

extern const uint16_t game_palette[COLOR_COUNT];
uint8_t palette_wall_color(uint8_t tile, int x, int y, int side, int32_t depth);
uint8_t palette_sprite_color(uint16_t rgb565, int32_t depth);
#endif
