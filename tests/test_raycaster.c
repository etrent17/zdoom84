#include "renderer/raycaster.h"
#include "renderer/renderer.h"
#include "renderer/palette.h"
#include "platform/ce_platform.h"
#include "world/map.h"

#include <stdint.h>
#include <stdio.h>

static int failures;

static void check(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", name);
        ++failures;
    }
}

static void test_player_and_turning(void)
{
    raycaster_player player;

    raycaster_init_player(&player);
    check(player.position.x == 7 * COLLISION_UNITS_PER_TILE +
          COLLISION_UNITS_PER_TILE / 2, "player starts at a fixed-point position");
    check(player.angle == 0, "player starts facing east");

    raycaster_turn_player(&player, 16384);
    check(player.angle == 16384, "angle turns use a full-turn fixed range");
}

static void test_movement_collides(void)
{
    raycaster_player player;
    int32_t original_x;

    map_reset();
    raycaster_init_player(&player);
    original_x = player.position.x;
    raycaster_move_player(&player, COLLISION_UNITS_PER_TILE / 10);
    check(player.position.x > original_x, "forward movement advances the player");

    player.position.x = 2 * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    player.position.y = 4 * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    raycaster_move_player(&player, 4 * COLLISION_UNITS_PER_TILE);
    check(player.position.x < 3 * COLLISION_UNITS_PER_TILE,
          "forward movement respects map collision");
}

static void test_cached_vector_basis(void)
{
    raycaster_player player;
    int32_t original_x;

    raycaster_init_player(&player);
    check(player.forward.x != 0 && player.forward.y == 0,
          "player caches its forward vector");
    check(player.right.x == 0 && player.right.y == player.forward.x,
          "player caches its perpendicular right vector");
    original_x = player.position.x;
    raycaster_move_player_vector(&player, COLLISION_UNITS_PER_TILE / 10, 0);
    check(player.position.x > original_x,
          "vector movement advances along the cached basis");
    raycaster_turn_player(&player, 16384);
    check(player.forward.x == 0 && player.forward.y > 0,
          "turning refreshes the cached basis");
}

static void test_render_stats_and_frame(void)
{
    raycaster_player player;
    raycaster_stats stats;
    const uint8_t *frame;
    int i;
    int non_background = 0;

    map_reset();
    raycaster_init_player(&player);
    stats.frame = 0;
    raycaster_render(&player, 0, &stats);
    frame = renderer_framebuffer();

    check(stats.columns == ZDOOM84_RAYCASTER_COLUMNS, "ray count matches configured column detail");
    check(stats.wall_hits > 0, "raycaster finds walls in the built-in map");
    check(stats.dda_steps >= stats.wall_hits, "DDA profiling counts steps");
    check(stats.frame == 1, "render increments the frame counter");
    for (i = 0; i < ZDOOM84_LOGICAL_WIDTH * ZDOOM84_LOGICAL_HEIGHT; ++i)
    {
        non_background |= frame[i] != COLOR_FLOOR && frame[i] != COLOR_SKY;
    }
    check(non_background, "raycaster draws wall columns");
}

static void test_material_render(void)
{
    raycaster_player player;
    uint8_t metal, rust;
    map_reset();
    player.position.x = 2 * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    player.position.y = 4 * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    player.angle = 0;
    map_set_tile(3, 4, TILE_WALL_METAL);
    raycaster_render(&player, 0, 0);
    metal = renderer_framebuffer()[32 * ZDOOM84_LOGICAL_WIDTH + 48];
    map_set_tile(3, 4, TILE_WALL_RUST);
    raycaster_render(&player, 0, 0);
    rust = renderer_framebuffer()[32 * ZDOOM84_LOGICAL_WIDTH + 48];
    check(metal == COLOR_WALL_BASE + 4 && rust == COLOR_WALL_BASE + 8,
          "wall material changes visible center column");
}

int main(void)
{
    test_player_and_turning();
    test_movement_collides();
    test_cached_vector_basis();
    test_render_stats_and_frame();
    test_material_render();

    if (failures != 0)
    {
        fprintf(stderr, "%d raycaster test(s) failed\n", failures);
        return 1;
    }
    puts("raycaster host tests passed");
    return 0;
}
