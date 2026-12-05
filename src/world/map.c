#include "map.h"

/*
 * Built-in test map: a solid border with a few interior walls and a
 * doorway gap. Row 0 is the top of the map.
 */
static const uint8_t builtin_map[MAP_HEIGHT][MAP_WIDTH] = {
    { 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u },
    { 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 1u, 1u, 1u, 0u, 0u, 0u, 1u, 1u, 1u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 0u, 0u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 0u, 0u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 1u, 1u, 1u, 0u, 0u, 0u, 1u, 1u, 1u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u },
    { 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u },
    { 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u },
};

static uint8_t active_map[MAP_HEIGHT][MAP_WIDTH];

static void copy_builtin_map(void)
{
    int y;
    int x;

    for (y = 0; y < MAP_HEIGHT; ++y)
    {
        for (x = 0; x < MAP_WIDTH; ++x)
        {
            active_map[y][x] = builtin_map[y][x];
        }
    }
}

int map_in_bounds(int x, int y)
{
    return x >= 0 && x < MAP_WIDTH && y >= 0 && y < MAP_HEIGHT;
}

uint8_t map_tile_at(int x, int y)
{
    if (!map_in_bounds(x, y))
    {
        return TILE_WALL;
    }
    return active_map[y][x];
}

int map_is_wall(int x, int y)
{
    return map_tile_at(x, y) == TILE_WALL;
}

int map_is_empty(int x, int y)
{
    return map_in_bounds(x, y) && active_map[y][x] == TILE_EMPTY;
}

int map_is_solid(const world_map_t *map, int x, int y)
{
    if (map == 0 || map->tiles == 0 || x < 0 || y < 0 ||
        x >= map->width || y >= map->height)
    {
        return 1;
    }
    return map->tiles[y * map->width + x] != TILE_EMPTY;
}

void map_reset(void)
{
    copy_builtin_map();
}

void map_set_tile(int x, int y, uint8_t tile)
{
    if (!map_in_bounds(x, y))
    {
        return;
    }
    active_map[y][x] = tile;
}
