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
    if (pos == 0)
    {
        return;
    }

    /* Slide: try the full X move, then the full Y move independently. */
    if (dx != 0)
    {
        int32_t new_x = pos->x + dx;

        if (collision_position_valid(new_x, pos->y))
        {
            pos->x = new_x;
        }
    }

    if (dy != 0)
    {
        int32_t new_y = pos->y + dy;

        if (collision_position_valid(pos->x, new_y))
        {
            pos->y = new_y;
        }
    }
}
