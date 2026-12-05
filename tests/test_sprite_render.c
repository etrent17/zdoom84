#include "renderer/raycaster.h"
#include "renderer/renderer.h"
#include "platform/ce_platform.h"
#include "world/map.h"
#include "world/objects.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    raycaster_player player;
    object_world world;
    uint8_t background[ZDOOM84_LOGICAL_WIDTH * ZDOOM84_LOGICAL_HEIGHT];
    const uint8_t *frame;
    int i, changed = 0, same = 0;
    map_reset();
    memset(&world, 0, sizeof(world));
    player.position.x = 2 * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    player.position.y = 10 * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    player.angle = 0;
    world.items[0].active = 1;
    world.items[0].type = OBJECT_PICKUP;
    world.items[0].x = 4 * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    world.items[0].y = player.position.y;
    raycaster_render(&player, 0, 0);
    memcpy(background, renderer_framebuffer(), sizeof(background));
    raycaster_render(&player, &world, 0);
    frame = renderer_framebuffer();
    for (i = 0; i < (int)sizeof(background); ++i) {
        if (frame[i] != background[i]) {
            if (frame[i] != 64) { fputs("unexpected sprite color\n", stderr); return 1; }
            ++changed;
        } else ++same;
    }
    if (!changed || !same) { fputs("sprite or transparent background missing\n", stderr); return 1; }
    map_set_tile(3, 10, TILE_WALL);
    raycaster_render(&player, 0, 0);
    memcpy(background, renderer_framebuffer(), sizeof(background));
    raycaster_render(&player, &world, 0);
    if (memcmp(background, renderer_framebuffer(), sizeof(background)) != 0) {
        fputs("wall failed to occlude sprite\n", stderr); return 1;
    }
    puts("sprite rendering tests passed");
    return 0;
}
