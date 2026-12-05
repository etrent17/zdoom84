#ifndef ZDOOM84_WORLD_MAP_H
#define ZDOOM84_WORLD_MAP_H

#include <stdint.h>

/*
 * Compact built-in tile map for the world system.
 *
 * The map is a fixed-size grid of tile codes stored in a static array.
 * There is no heap allocation and no runtime map loading yet; the
 * built-in test map is compiled into the program.
 */

#define MAP_WIDTH 16
#define MAP_HEIGHT 16

/* Tile codes. */
#define TILE_EMPTY 0u
#define TILE_WALL 1u

typedef struct
{
    int width;
    int height;
    const uint8_t *tiles;
} world_map_t;

/*
 * Returns 1 when (x, y) is inside the map grid.
 * Out-of-range coordinates are never treated as walls.
 */
int map_in_bounds(int x, int y);

/*
 * Returns the tile code at (x, y).
 * Out-of-range coordinates return TILE_WALL so callers that treat
 * unknown space as solid fail safe.
 */
uint8_t map_tile_at(int x, int y);

/*
 * Returns 1 when (x, y) holds a wall tile.
 * Out-of-range coordinates count as walls.
 */
int map_is_wall(int x, int y);

/*
 * Returns 1 when (x, y) is an empty, walkable tile.
 * Out-of-range coordinates are not walkable.
 */
int map_is_empty(int x, int y);

int map_is_solid(const world_map_t *map, int x, int y);

/*
 * Resets the built-in map to its initial state.
 * Useful for host tests that mutate the map.
 */
void map_reset(void);

/*
 * Sets the tile code at (x, y).
 * Out-of-range coordinates are ignored.
 */
void map_set_tile(int x, int y, uint8_t tile);

#endif
