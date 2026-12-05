#include "renderer/palette.h"
#include "world/collision.h"
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "palette failure line %d: %s\n", __LINE__, #x); return 1; } } while (0)
static unsigned brightness(uint16_t c) {
    return ((c >> 10) & 31u) * 3u + ((c >> 5) & 31u) * 6u + (c & 31u);
}
int main(void) {
    unsigned material, i;
    uint8_t near, far, light, red;
    CHECK(COLOR_COUNT <= 256);
    CHECK(brightness(game_palette[COLOR_TEXT]) > brightness(game_palette[COLOR_BLACK]) + 170u);
    CHECK(brightness(game_palette[COLOR_ACCENT]) > brightness(game_palette[COLOR_BLACK]) + 100u);
    CHECK(game_palette[COLOR_ALERT] != game_palette[COLOR_ACCENT]);
    for (material = 0; material < COLOR_WALL_MATERIALS; ++material) {
        for (i = 1; i < COLOR_SHADE_LEVELS; ++i)
            CHECK(brightness(game_palette[COLOR_WALL_BASE + material * 4 + i - 1]) >
                  brightness(game_palette[COLOR_WALL_BASE + material * 4 + i]));
    }
    for (material = 0; material < COLOR_SPRITE_GROUPS; ++material) {
        for (i = 1; i < COLOR_SHADE_LEVELS; ++i)
            CHECK(brightness(game_palette[COLOR_SPRITE_BASE + material * 4 + i - 1]) >=
                  brightness(game_palette[COLOR_SPRITE_BASE + material * 4 + i]));
    }
    near = palette_wall_color(2, 1, 1, 0, COLLISION_UNITS_PER_TILE);
    far = palette_wall_color(2, 1, 1, 0, 8 * COLLISION_UNITS_PER_TILE);
    CHECK(near == COLOR_WALL_BASE + 4 && far == near + 3);
    CHECK(palette_wall_color(3, 1, 1, 0, COLLISION_UNITS_PER_TILE) != near);
    CHECK(palette_wall_color(2, 1, 1, 1, COLLISION_UNITS_PER_TILE) == near + 1);
    CHECK(palette_wall_color(1, 0, 0, 0, 0) != palette_wall_color(1, 4, 0, 0, 0));
    light = palette_sprite_color(0xf79b, COLLISION_UNITS_PER_TILE);
    red = palette_sprite_color(0xd186, COLLISION_UNITS_PER_TILE);
    CHECK(light != red && light >= COLOR_SPRITE_BASE && red < COLOR_COUNT);
    CHECK(palette_sprite_color(0xf79b, 8 * COLLISION_UNITS_PER_TILE) == light + 3);
    CHECK(brightness(game_palette[light + 3]) > brightness(game_palette[COLOR_FLOOR]) + 90u);
    puts("palette and contrast tests passed");
    return 0;
}
