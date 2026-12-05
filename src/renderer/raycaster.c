#include "raycaster.h"

#include "renderer.h"
#include "platform/ce_platform.h"
#include "world/map.h"

#include <stdint.h>

#define FIXED_ONE COLLISION_UNITS_PER_TILE
#define MAX_DDA_STEPS 64

static int32_t absolute_fixed(int32_t value)
{
    return value < 0 ? -value : value;
}

/* A smooth, integer-only parabolic approximation of sine. */
static int32_t sine(uint16_t angle)
{
    uint32_t phase = angle;
    uint32_t half;
    int32_t value;

    if (phase >= 32768u)
    {
        half = phase - 32768u;
        value = (int32_t)(half * (32768u - half) / 4096u);
        return -value;
    }

    return (int32_t)(phase * (32768u - phase) / 4096u);
}

static int32_t cosine(uint16_t angle)
{
    return sine((uint16_t)(angle + 16384u));
}

static int32_t fixed_divide(int32_t numerator, int32_t denominator)
{
    if (denominator == 0)
    {
        return INT32_MAX;
    }
    return (int32_t)(((int64_t)numerator << COLLISION_FRACTION_BITS) /
                     denominator);
}

void raycaster_init_player(raycaster_player *player)
{
    if (player == 0)
    {
        return;
    }

    player->position.x = 7 * FIXED_ONE + FIXED_ONE / 2;
    player->position.y = 4 * FIXED_ONE + FIXED_ONE / 2;
    player->angle = 0;
}

void raycaster_turn_player(raycaster_player *player, int16_t turns)
{
    if (player != 0)
    {
        player->angle = (uint16_t)(player->angle + turns);
    }
}

void raycaster_move_player(raycaster_player *player, int32_t distance)
{
    int32_t dx;
    int32_t dy;

    if (player == 0)
    {
        return;
    }

    dx = (int32_t)(((int64_t)cosine(player->angle) * distance) / FIXED_ONE);
    dy = (int32_t)(((int64_t)sine(player->angle) * distance) / FIXED_ONE);
    collision_move_player(&player->position, dx, dy);
}

void raycaster_render(const raycaster_player *player, raycaster_stats *stats)
{
    int column;
    raycaster_stats local;
    int32_t forward_x;
    int32_t forward_y;

    local.columns = ZDOOM84_LOGICAL_WIDTH;
    local.wall_hits = 0;
    local.dda_steps = 0;
    local.max_steps = 0;
    local.frame = stats == 0 ? 0 : stats->frame + 1u;

    renderer_clear(245);
    renderer_draw_rect(0, 0, ZDOOM84_LOGICAL_WIDTH,
                       ZDOOM84_LOGICAL_HEIGHT / 2, 255);

    if (player == 0)
    {
        if (stats != 0)
        {
            *stats = local;
        }
        return;
    }

    forward_x = cosine(player->angle);
    forward_y = sine(player->angle);

    for (column = 0; column < ZDOOM84_LOGICAL_WIDTH; ++column)
    {
        int32_t ray_angle_offset;
        uint16_t ray_angle;
        int32_t ray_x;
        int32_t ray_y;
        int map_x;
        int map_y;
        int step_x;
        int step_y;
        int32_t delta_x;
        int32_t delta_y;
        int32_t side_x;
        int32_t side_y;
        int side;
        int steps = 0;
        int hit = 0;
        int32_t distance;
        int32_t perpendicular;
        int wall_height;
        int top;
        int bottom;

        ray_angle_offset = ((column - (ZDOOM84_LOGICAL_WIDTH / 2)) *
                            (int32_t)RAYCASTER_FOV) /
                           ZDOOM84_LOGICAL_WIDTH;
        ray_angle = (uint16_t)(player->angle + ray_angle_offset);
        ray_x = cosine(ray_angle);
        ray_y = sine(ray_angle);
        map_x = player->position.x / FIXED_ONE;
        map_y = player->position.y / FIXED_ONE;
        step_x = ray_x < 0 ? -1 : 1;
        step_y = ray_y < 0 ? -1 : 1;
        delta_x = ray_x == 0 ? INT32_MAX : fixed_divide(FIXED_ONE,
                                                        absolute_fixed(ray_x));
        delta_y = ray_y == 0 ? INT32_MAX : fixed_divide(FIXED_ONE,
                                                        absolute_fixed(ray_y));
        side_x = ray_x < 0 ?
            fixed_divide(player->position.x - map_x * FIXED_ONE,
                         absolute_fixed(ray_x)) :
            fixed_divide((map_x + 1) * FIXED_ONE - player->position.x,
                         absolute_fixed(ray_x));
        side_y = ray_y < 0 ?
            fixed_divide(player->position.y - map_y * FIXED_ONE,
                         absolute_fixed(ray_y)) :
            fixed_divide((map_y + 1) * FIXED_ONE - player->position.y,
                         absolute_fixed(ray_y));
        side = 0;

        while (!hit && steps < MAX_DDA_STEPS)
        {
            if (side_x < side_y)
            {
                side_x += delta_x;
                map_x += step_x;
                side = 0;
            }
            else
            {
                side_y += delta_y;
                map_y += step_y;
                side = 1;
            }
            ++steps;
            hit = map_is_wall(map_x, map_y);
        }

        local.dda_steps = (uint16_t)(local.dda_steps + steps);
        if (steps > local.max_steps)
        {
            local.max_steps = (uint16_t)steps;
        }
        if (!hit)
        {
            continue;
        }

        ++local.wall_hits;
        distance = side == 0 ? side_x - delta_x : side_y - delta_y;
        perpendicular = (int32_t)(((int64_t)distance *
                                   (side == 0 ? forward_x : forward_y)) /
                                  FIXED_ONE);
        if (perpendicular < FIXED_ONE / 16)
        {
            perpendicular = FIXED_ONE / 16;
        }

        wall_height = (int)(((int64_t)ZDOOM84_LOGICAL_HEIGHT * FIXED_ONE) /
                            perpendicular);
        top = (ZDOOM84_LOGICAL_HEIGHT - wall_height) / 2;
        bottom = top + wall_height - 1;
        renderer_draw_vspan(column, top, bottom, side == 0 ? 0 : 32);
    }

    if (stats != 0)
    {
        *stats = local;
    }
}
