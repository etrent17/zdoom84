#include "renderer/raycaster.h"
#include "renderer/renderer.h"
#include "renderer/palette.h"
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
    uint8_t first_color = 0;
    int multiple_colors = 0;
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
            if (frame[i] < COLOR_SPRITE_BASE || frame[i] >= COLOR_COUNT) { fputs("unexpected sprite color\n", stderr); return 1; }
            if (!first_color) first_color = frame[i];
            else if (first_color != frame[i]) multiple_colors = 1;
            ++changed;
        } else ++same;
    }
    if (!changed || !same || !multiple_colors) { fputs("sprite colors or transparent background missing\n", stderr); return 1; }
    map_set_tile(3, 10, TILE_WALL);
    raycaster_render(&player, 0, 0);
    memcpy(background, renderer_framebuffer(), sizeof(background));
    raycaster_render(&player, &world, 0);
    if (memcmp(background, renderer_framebuffer(), sizeof(background)) != 0) {
        fputs("wall failed to occlude sprite\n", stderr); return 1;
    }
    map_reset();
    world.items[0].y = player.position.y + 3 * COLLISION_UNITS_PER_TILE / 4;
    raycaster_render(&player, 0, 0);
    memcpy(background, renderer_framebuffer(), sizeof(background));
    raycaster_render(&player, &world, 0);
    if (memcmp(background, renderer_framebuffer(), sizeof(background)) == 0) {
        fputs("visible sprite incorrectly occluded by side wall\n", stderr); return 1;
    }
    for (i = 1; i < MAP_WIDTH - 1; ++i) {
        int row;
        for (row = 1; row < MAP_HEIGHT - 1; ++row) map_set_tile(i, row, TILE_EMPTY);
    }
    player.position.x = 7 * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    player.position.y = 7 * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    world.items[0].x = player.position.x + COLLISION_UNITS_PER_TILE / 4;
    world.items[0].y = player.position.y;
    raycaster_render(&player, 0, 0);
    memcpy(background, renderer_framebuffer(), sizeof(background));
    raycaster_render(&player, &world, 0);
    if (memcmp(background, renderer_framebuffer(), sizeof(background)) == 0) {
        fputs("near sprite missing after clipping\n", stderr); return 1;
    }
    world.items[0].x = player.position.x + 2 * COLLISION_UNITS_PER_TILE;
    world.items[0].y = player.position.y + 3 * COLLISION_UNITS_PER_TILE / 4;
    raycaster_render(&player, 0, 0);
    memcpy(background, renderer_framebuffer(), sizeof(background));
    raycaster_render(&player, &world, 0);
    changed = 0;
    for (i = 0; i < (int)sizeof(background); ++i)
        if (renderer_framebuffer()[i] != background[i]) ++changed;
    if (!changed) { fputs("edge-clipped sprite missing\n", stderr); return 1; }
    world.items[0].x = player.position.x - COLLISION_UNITS_PER_TILE;
    raycaster_render(&player, &world, 0);
    if (memcmp(background, renderer_framebuffer(), sizeof(background)) != 0) {
        fputs("sprite behind camera was visible\n", stderr); return 1;
    }
    {
        raycaster_stats stats;
        memset(&stats, 0, sizeof(stats));
        world.items[0].type = OBJECT_ENEMY;
        world.items[0].state = ENEMY_STATE_CHASING;
        world.items[0].x = player.position.x + 2 * COLLISION_UNITS_PER_TILE;
        world.items[0].y = player.position.y;
        world.items[0].vy = 1;
        stats.frame = 7;
        raycaster_render(&player, &world, &stats);
        memcpy(background, renderer_framebuffer(), sizeof(background));
        world.items[0].vy = -1;
        stats.frame = 7;
        raycaster_render(&player, &world, &stats);
        if (!memcmp(background, renderer_framebuffer(), sizeof(background))) {
            fputs("directional sprite was not mirrored\n", stderr); return 1;
        }
    }
    puts("sprite rendering tests passed");
    return 0;
}
