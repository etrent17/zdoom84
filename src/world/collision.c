#include "collision.h"
#include "map.h"

static int32_t fixed_floor_div(int32_t value, int32_t divisor)
{
    int32_t quotient = value / divisor;
    int32_t remainder = value % divisor;

    if (remainder != 0 && ((value < 0) != (divisor < 0)))
    {
        quotient -= 1;
    }
    return quotient;
}

int collision_overlaps_wall(int32_t x, int32_t y)
{
    int32_t min_x;
    int32_t max_x;
    int32_t min_y;
    int32_t max_y;
    int tile_x;
    int tile_y;

    min_x = fixed_floor_div(x - COLLISION_RADIUS, COLLISION_UNITS_PER_TILE);
    max_x = fixed_floor_div(x + COLLISION_RADIUS, COLLISION_UNITS_PER_TILE);
    min_y = fixed_floor_div(y - COLLISION_RADIUS, COLLISION_UNITS_PER_TILE);
    max_y = fixed_floor_div(y + COLLISION_RADIUS, COLLISION_UNITS_PER_TILE);

    for (tile_y = (int)min_y; tile_y <= (int)max_y; ++tile_y)
    {
        for (tile_x = (int)min_x; tile_x <= (int)max_x; ++tile_x)
        {
            if (map_is_wall(tile_x, tile_y))
            {
                return 1;
            }
        }
    }
    return 0;
}

int collision_point_blocked(const world_map_t *map, int32_t x, int32_t y)
{
    /* Enemy state uses the compact 8.8 world representation. */
    int tile_x = x >> 8;
    int tile_y = y >> 8;
    return map_is_solid(map, tile_x, tile_y);
}

int collision_position_valid(int32_t x, int32_t y)
{
    int32_t tile_x;
    int32_t tile_y;

    tile_x = fixed_floor_div(x, COLLISION_UNITS_PER_TILE);
    tile_y = fixed_floor_div(y, COLLISION_UNITS_PER_TILE);

    if (!map_in_bounds((int)tile_x, (int)tile_y))
    {
        return 0;
    }
    return !collision_overlaps_wall(x, y);
}

void collision_move_player(player_pos *pos, int32_t dx, int32_t dy)
{
    int axis;
    if (pos == 0)
    {
        return;
    }

    /* Check the entire axis path before committing it. Half-tile samples
     * cannot skip a solid tile, and preserve the existing all-or-nothing
     * axis movement and wall-sliding behavior. */
    for (axis = 0; axis < 2; ++axis)
    {
        int32_t delta = axis == 0 ? dx : dy;
        int32_t start = axis == 0 ? pos->x : pos->y;
        int64_t target = (int64_t)start + delta;
        int64_t distance = delta < 0 ? -(int64_t)delta : (int64_t)delta;
        int32_t steps, i;
        int clear = 1;
        if (!delta) continue;
        /* The active map has fixed dimensions; reject outside targets before
         * narrowing or iterating, including extreme caller-supplied deltas. */
        if (target < 0 || target >= (int64_t)(axis == 0 ? MAP_WIDTH : MAP_HEIGHT) * COLLISION_UNITS_PER_TILE)
            continue;
        steps = (int32_t)((distance + COLLISION_UNITS_PER_TILE / 2 - 1) / (COLLISION_UNITS_PER_TILE / 2));
        for (i = 1; i <= steps; ++i)
        {
            int32_t sample = (int32_t)((int64_t)start + (int64_t)delta * i / steps);
            if (!collision_position_valid(axis == 0 ? sample : pos->x,
                                          axis == 0 ? pos->y : sample))
            {
                clear = 0;
                break;
            }
        }
        if (clear) { if (axis == 0) pos->x = (int32_t)target; else pos->y = (int32_t)target; }
    }
}
