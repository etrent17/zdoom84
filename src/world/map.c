#include "map.h"

static const uint8_t builtin_map[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,1,0,0,0,1,1,1,0,0,0,1},
    {1,0,0,1,0,0,0,0,0,0,0,1,0,0,0,1},
    {1,0,0,1,0,0,0,0,0,0,0,1,0,0,0,1},
    {1,0,0,0,0,0,1,1,1,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,0,0,0,0,0,0,0,1,0,0,0,1},
    {1,0,0,1,1,1,0,0,0,1,1,1,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};
static uint8_t active_map[MAP_HEIGHT][MAP_WIDTH];

static int tile_empty(uint8_t tile) { return tile == TILE_EMPTY || tile == (uint8_t)'.'; }
static void copy_builtin_map(void) {
    int x, y;
    for (y = 0; y < MAP_HEIGHT; ++y) for (x = 0; x < MAP_WIDTH; ++x) active_map[y][x] = builtin_map[y][x];
}
int map_in_bounds(int x, int y) { return x >= 0 && x < MAP_WIDTH && y >= 0 && y < MAP_HEIGHT; }
uint8_t map_tile_at(int x, int y) { return map_in_bounds(x, y) ? active_map[y][x] : TILE_WALL; }
int map_is_wall(int x, int y) { return !tile_empty(map_tile_at(x, y)); }
int map_is_empty(int x, int y) { return map_in_bounds(x, y) && tile_empty(active_map[y][x]); }
int map_is_solid(const world_map_t *map, int x, int y) {
    if (map == 0 || map->tiles == 0 || x < 0 || y < 0 || x >= map->width || y >= map->height) return 1;
    return !tile_empty(map->tiles[y * map->width + x]);
}
int map_load(const world_map_t *source) {
    int x, y;
    if (source == 0 || source->tiles == 0 || source->width != MAP_WIDTH || source->height != MAP_HEIGHT) return 0;
    for (y = 0; y < MAP_HEIGHT; ++y) for (x = 0; x < MAP_WIDTH; ++x) {
        uint8_t tile = source->tiles[y * MAP_WIDTH + x];
        active_map[y][x] = tile_empty(tile) ? TILE_EMPTY :
            (tile == TILE_WALL_METAL || tile == TILE_WALL_RUST ? tile : TILE_WALL);
    }
    return 1;
}
void map_reset(void) { copy_builtin_map(); }
void map_set_tile(int x, int y, uint8_t tile) { if (map_in_bounds(x, y)) active_map[y][x] = tile; }
