#ifndef ZDOOM84_WORLD_MAP_H
#define ZDOOM84_WORLD_MAP_H

#include <stdint.h>

#define MAP_WIDTH 16
#define MAP_HEIGHT 16
#define TILE_EMPTY 0u
#define TILE_WALL 1u
#define TILE_WALL_METAL 2u
#define TILE_WALL_RUST 3u

typedef struct { int width; int height; const uint8_t *tiles; } world_map_t;

int map_in_bounds(int x, int y);
uint8_t map_tile_at(int x, int y);
int map_is_wall(int x, int y);
int map_is_empty(int x, int y);
int map_is_solid(const world_map_t *map, int x, int y);
int map_load(const world_map_t *source);
void map_reset(void);
void map_set_tile(int x, int y, uint8_t tile);

#endif
