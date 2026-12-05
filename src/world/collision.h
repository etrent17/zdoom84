#ifndef ZDOOM84_WORLD_COLLISION_H
#define ZDOOM84_WORLD_COLLISION_H

#include <stdint.h>

#include "map.h"

/*
 * Fixed-point player movement with circle-vs-tile collision.
 *
 * Player coordinates are 16.16 fixed-point: the low 16 bits are the
 * fraction and the value is in units of tiles. One tile equals
 * COLLISION_UNITS_PER_TILE fixed-point units.
 */

#define COLLISION_FRACTION_BITS 16
#define COLLISION_UNITS_PER_TILE (1 << COLLISION_FRACTION_BITS)

/* Player collision radius in tiles, expressed in fixed-point units. */
#define COLLISION_RADIUS ((2 * COLLISION_UNITS_PER_TILE) / 10)

typedef struct
{
    int32_t x;
    int32_t y;
} player_pos;

/*
 * Returns 1 when the circle centered at (x, y) with the fixed collision
 * radius overlaps any wall tile. Coordinates outside the map count as
 * walls, so the player can never leave the map.
 */
int collision_overlaps_wall(int32_t x, int32_t y);

int collision_point_blocked(const world_map_t *map, int32_t x, int32_t y);

/*
 * Returns 1 when the position is fully walkable: inside the map and
 * not overlapping a wall.
 */
int collision_position_valid(int32_t x, int32_t y);

/*
 * Moves the player by (dx, dy) fixed-point units, blocking against
 * walls. Movement is applied one axis at a time so the player slides
 * along walls instead of stopping completely. The position is never
 * changed to an invalid location.
 */
void collision_move_player(player_pos *pos, int32_t dx, int32_t dy);

#endif
