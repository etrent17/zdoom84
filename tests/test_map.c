#include "world/map.h"

#include <stdint.h>
#include <stdio.h>

static int failures;

static void check(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", name);
        failures += 1;
    }
}

static void test_bounds(void)
{
    check(map_in_bounds(0, 0), "origin is inside the map");
    check(map_in_bounds(MAP_WIDTH - 1, MAP_HEIGHT - 1),
          "last tile is inside the map");
    check(!map_in_bounds(-1, 0), "negative x is outside the map");
    check(!map_in_bounds(0, -1), "negative y is outside the map");
    check(!map_in_bounds(MAP_WIDTH, 0), "x == MAP_WIDTH is outside the map");
    check(!map_in_bounds(0, MAP_HEIGHT), "y == MAP_HEIGHT is outside the map");
}

static void test_builtin_map(void)
{
    int x;
    int y;

    map_reset();

    check(map_is_wall(0, 0), "top-left corner is a wall");
    check(map_is_wall(MAP_WIDTH - 1, MAP_HEIGHT - 1),
          "bottom-right corner is a wall");
    check(map_is_wall(3, 3), "interior wall block is solid");
    check(map_is_empty(1, 1), "interior open tile is walkable");
    check(map_is_empty(7, 7), "central room is walkable");

    for (x = 0; x < MAP_WIDTH; ++x)
    {
        check(map_is_wall(x, 0) && map_is_wall(x, MAP_HEIGHT - 1),
              "map border rows are solid");
    }
    for (y = 0; y < MAP_HEIGHT; ++y)
    {
        check(map_is_wall(0, y) && map_is_wall(MAP_WIDTH - 1, y),
              "map border columns are solid");
    }
}

static void test_out_of_bounds_queries(void)
{
    map_reset();

    check(map_tile_at(-1, 5) == TILE_WALL,
          "out-of-bounds tile reads as a wall");
    check(map_tile_at(5, MAP_HEIGHT) == TILE_WALL,
          "tile past the bottom edge reads as a wall");
    check(map_is_wall(-5, -5), "far out-of-bounds position is a wall");
    check(!map_is_empty(-5, -5), "far out-of-bounds position is not walkable");
}

static void test_set_tile(void)
{
    map_reset();

    check(map_is_empty(5, 5), "tile starts empty");
    map_set_tile(5, 5, TILE_WALL);
    check(map_is_wall(5, 5), "tile becomes a wall after set");
    map_set_tile(5, 5, TILE_EMPTY);
    check(map_is_empty(5, 5), "tile becomes empty again after set");

    map_set_tile(-1, 0, TILE_WALL);
    map_set_tile(0, MAP_HEIGHT, TILE_WALL);
    check(map_is_empty(0, 0) == 0, "out-of-bounds set does not corrupt map");

    map_reset();
    check(map_is_empty(5, 5), "reset restores the built-in map");
}

static void test_material_tiles(void)
{
    uint8_t tiles[MAP_WIDTH * MAP_HEIGHT] = {0};
    world_map_t map = {MAP_WIDTH, MAP_HEIGHT, tiles};
    tiles[1] = TILE_WALL_METAL;
    tiles[2] = TILE_WALL_RUST;
    tiles[3] = '#';
    check(map_load(&map), "material map loads");
    check(map_tile_at(1, 0) == TILE_WALL_METAL && map_is_wall(1, 0), "metal stays solid and retains material");
    check(map_tile_at(2, 0) == TILE_WALL_RUST && map_is_wall(2, 0), "rust stays solid and retains material");
    check(map_tile_at(3, 0) == TILE_WALL && map_is_empty(0, 0), "legacy ASCII tiles retain behavior");
    map_reset();
}

int main(void)
{
    test_bounds();
    test_builtin_map();
    test_out_of_bounds_queries();
    test_set_tile();
    test_material_tiles();

    if (failures != 0)
    {
        fprintf(stderr, "%d map test group(s) failed\n", failures);
        return 1;
    }

    puts("map host tests passed");
    return 0;
}
