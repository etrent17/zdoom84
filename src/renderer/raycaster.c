#include "raycaster.h"

#include "renderer.h"
#include "platform/ce_platform.h"
#include "world/map.h"
#include "world/objects.h"
#include "sprites.h"
#include "palette.h"
#include "math/generated/math_tables.h"

#include <stdint.h>

#define FIXED_ONE COLLISION_UNITS_PER_TILE
#define MAX_DDA_STEPS 64
#define RECIPROCAL_TABLE_BITS 10u
#define RECIPROCAL_TABLE_SIZE (1u << RECIPROCAL_TABLE_BITS)
#define RECIPROCAL_TABLE_SHIFT 6u

static uint16_t wall_depth[ZDOOM84_LOGICAL_WIDTH];

/*
 * These are deliberately writable: CE flash reads are considerably slower
 * than RAM reads on the older calculator revisions.  The tables are built
 * once at startup and then reused by every frame.
 */
static int32_t camera_ray_x[ZDOOM84_RAYCASTER_COLUMNS];
static int32_t camera_ray_y[ZDOOM84_RAYCASTER_COLUMNS];
static uint8_t column_display_start[ZDOOM84_RAYCASTER_COLUMNS];
static uint8_t column_display_end[ZDOOM84_RAYCASTER_COLUMNS];
static uint32_t reciprocal_table[RECIPROCAL_TABLE_SIZE];
static uint8_t math_tables_ready;

static int32_t absolute_fixed(int32_t value)
{
    return value < 0 ? -value : value;
}

/* Interpolate the generated 256-entry table without runtime floating point. */
static int32_t sine(uint16_t angle)
{
    uint32_t index = (uint32_t)angle >> ZDOOM84_SINE_TABLE_BITS;
    uint32_t fraction = (uint32_t)angle & ZDOOM84_SINE_TABLE_MASK;
    int32_t lower = zdoom84_sine_table[index];
    int32_t upper = zdoom84_sine_table[index + 1u];

    return (lower * ((int32_t)ZDOOM84_SINE_TABLE_INTERPOLATION_SCALE - (int32_t)fraction) +
            upper * (int32_t)fraction +
            (int32_t)(ZDOOM84_SINE_TABLE_INTERPOLATION_SCALE / 2u)) /
           (int32_t)ZDOOM84_SINE_TABLE_INTERPOLATION_SCALE;
}

static int32_t cosine(uint16_t angle)
{
    return sine((uint16_t)(angle + 16384u));
}

void raycaster_direction(uint16_t angle, int32_t *x, int32_t *y)
{
    if (x) *x = cosine(angle);
    if (y) *y = sine(angle);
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

static void raycaster_build_math_tables(void)
{
    unsigned i;

    if (math_tables_ready)
    {
        return;
    }

    for (i = 0; i < RECIPROCAL_TABLE_SIZE; ++i)
    {
        uint32_t denominator = (i << RECIPROCAL_TABLE_SHIFT) +
                               (1u << (RECIPROCAL_TABLE_SHIFT - 1u));
        if (denominator == 0u)
        {
            denominator = 1u;
        }
        reciprocal_table[i] = (uint32_t)(((uint64_t)1u << 32) /
                                         denominator);
    }

    for (i = 0; i < ZDOOM84_RAYCASTER_COLUMNS; ++i)
    {
        column_display_start[i] = (uint8_t)((i * ZDOOM84_LOGICAL_WIDTH) /
                                            ZDOOM84_RAYCASTER_COLUMNS);
        column_display_end[i] = (uint8_t)(((i + 1u) * ZDOOM84_LOGICAL_WIDTH) /
                                          ZDOOM84_RAYCASTER_COLUMNS);
        int32_t offset = ((int32_t)i -
                          (ZDOOM84_RAYCASTER_COLUMNS / 2)) *
                         (int32_t)RAYCASTER_FOV /
                         ZDOOM84_RAYCASTER_COLUMNS;
        camera_ray_x[i] = cosine((uint16_t)offset);
        camera_ray_y[i] = sine((uint16_t)offset);
    }

    math_tables_ready = 1;
}

/* Approximate (numerator << 16) / denominator without a CE division. */
static int32_t reciprocal_divide(int32_t numerator, int32_t denominator)
{
#ifdef ZDOOM84_RAYCASTER_EXACT_MATH
    return fixed_divide(numerator, denominator);
#else
    uint32_t magnitude;
    uint32_t index;

    if (denominator <= 0)
    {
        return denominator == 0 ? INT32_MAX : -reciprocal_divide(numerator, -denominator);
    }
    magnitude = (uint32_t)denominator;
    if (magnitude < (1u << (RECIPROCAL_TABLE_SHIFT - 1u)))
    {
        return fixed_divide(numerator, denominator);
    }
    index = magnitude >> RECIPROCAL_TABLE_SHIFT;
    if (index >= RECIPROCAL_TABLE_SIZE)
    {
        index = RECIPROCAL_TABLE_SIZE - 1u;
    }
    return (int32_t)(((int64_t)numerator * reciprocal_table[index] + 32768) >> 16);
#endif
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
    raycaster_refresh_basis(player);
    raycaster_build_math_tables();
}

void raycaster_refresh_basis(raycaster_player *player)
{
    if (player == 0)
    {
        return;
    }

    player->forward.x = cosine(player->angle);
    player->forward.y = sine(player->angle);
    player->right.x = -player->forward.y;
    player->right.y = player->forward.x;
    player->basis_angle = player->angle;
    player->basis_valid = 1;
}

static void ensure_basis(raycaster_player *player)
{
    if (!player->basis_valid || player->basis_angle != player->angle)
    {
        raycaster_refresh_basis(player);
    }
}

void raycaster_turn_player(raycaster_player *player, int16_t turns)
{
    if (player != 0)
    {
        player->angle = (uint16_t)(player->angle + turns);
        raycaster_refresh_basis(player);
    }
}

void raycaster_move_player(raycaster_player *player, int32_t distance)
{
    raycaster_move_player_vector(player, distance, 0);
}

void raycaster_move_player_vector(raycaster_player *player,
                                  int32_t forward_distance,
                                  int32_t lateral_distance)
{
    int32_t dx;
    int32_t dy;

    if (player == 0)
    {
        return;
    }

    ensure_basis(player);
    dx = (int32_t)(((int64_t)player->forward.x * forward_distance +
                    (int64_t)player->right.x * lateral_distance) / FIXED_ONE);
    dy = (int32_t)(((int64_t)player->forward.y * forward_distance +
                    (int64_t)player->right.y * lateral_distance) / FIXED_ONE);
    collision_move_player(&player->position, dx, dy);
}

static void draw_objects(const raycaster_player *player,
                         const object_world *world, uint32_t frame_tick)
{
    int order[OBJECT_MAX_COUNT];
    int count = 0;
    int i;
    int32_t forward_x;
    int32_t forward_y;
    int32_t right_x;
    int32_t right_y;

    if (player->basis_valid && player->basis_angle == player->angle)
    {
        forward_x = player->forward.x;
        forward_y = player->forward.y;
        right_x = player->right.x;
        right_y = player->right.y;
    }
    else
    {
        /* Preserve the renderer's public-call contract for zero-initialized
         * or legacy callers that populate only position and angle. */
        forward_x = cosine(player->angle);
        forward_y = sine(player->angle);
        right_x = -forward_y;
        right_y = forward_x;
    }

    for (i = 0; i < OBJECT_MAX_COUNT; ++i)
    {
        if (world->items[i].active)
        {
            order[count++] = i;
        }
    }
    for (i = 1; i < count; ++i)
    {
        int value = order[i];
        int k = i;
        int32_t value_depth = ((int64_t)(world->items[value].x - player->position.x) *
                               forward_x +
                               (int64_t)(world->items[value].y - player->position.y) *
                               forward_y) / FIXED_ONE;
        while (k > 0)
        {
            int previous = order[k - 1];
            int32_t previous_depth = ((int64_t)(world->items[previous].x - player->position.x) *
                                      forward_x +
                                      (int64_t)(world->items[previous].y - player->position.y) *
                                      forward_y) / FIXED_ONE;
            if (previous_depth >= value_depth)
            {
                break;
            }
            order[k] = previous;
            --k;
        }
        order[k] = value;
    }

    for (i = 0; i < count; ++i)
    {
        const game_object *object = &world->items[order[i]];
        const sprite_bitmap *sprite;
        const sprite_frame *frame;
        int32_t dx = object->x - player->position.x;
        int32_t dy = object->y - player->position.y;
        int32_t depth = (int32_t)(((int64_t)dx * forward_x +
                                   (int64_t)dy * forward_y) / FIXED_ONE);
        int32_t lateral = (int32_t)(((int64_t)dx * right_x +
                                     (int64_t)dy * right_y) / FIXED_ONE);
        int size;
        int center_x;
        int top;
        int x, y, x_start, x_end, y_start, y_end;
        uint8_t colors[256];
        unsigned color_index;

        if (depth <= FIXED_ONE / 8)
        {
            continue;
        }
        if (object->type < OBJECT_ENEMY || object->type > OBJECT_PROJECTILE)
        {
            continue;
        }
        frame = sprites_select_frame(
            sprites_get_animation((sprite_id)(object->type - OBJECT_ENEMY)),
            object->type == OBJECT_ENEMY && object->state != ENEMY_STATE_CHASING ? 0 : frame_tick,
            object->type == OBJECT_ENEMY && ((int64_t)object->vx * dy - (int64_t)object->vy * dx) < 0 ? 1 : 0);
        sprite = frame ? frame->bitmap : 0;
        if (sprite == 0 || sprite->palette_size > 256)
        {
            continue;
        }
        for (color_index = 1; color_index < sprite->palette_size; ++color_index)
            colors[color_index] = palette_sprite_color(sprite->palette[color_index], depth);
        size = (int)(((int64_t)ZDOOM84_LOGICAL_HEIGHT * FIXED_ONE) / depth);
        center_x = ZDOOM84_LOGICAL_WIDTH / 2 +
                   (int)(((int64_t)lateral * ZDOOM84_LOGICAL_WIDTH) / depth);
        top = (ZDOOM84_LOGICAL_HEIGHT - size) / 2;
        x_start = center_x - size / 2;
        x_end = x_start + size;
        y_start = top;
        y_end = top + size;
        if (x_start < 0) x_start = 0;
        if (x_end > ZDOOM84_LOGICAL_WIDTH) x_end = ZDOOM84_LOGICAL_WIDTH;
        if (y_start < 0) y_start = 0;
        if (y_end > ZDOOM84_LOGICAL_HEIGHT) y_end = ZDOOM84_LOGICAL_HEIGHT;
        for (y = y_start; y < y_end; ++y)
        {
            int sprite_y = ((y - top) * sprite->height) / size;
            for (x = x_start; x < x_end; ++x)
            {
                int sprite_x = ((x - (center_x - size / 2)) * sprite->width) / size;
                uint16_t depth_byte = depth > 16776960 ? 65535u :
                    (uint16_t)(depth >> 8);
                uint8_t pixel = sprites_frame_index(frame, sprite_x, sprite_y);
                if (pixel && depth_byte < wall_depth[x])
                {
                    renderer_draw_pixel(x, y, object->type == OBJECT_ENEMY && object->state == ENEMY_STATE_HURT
                        ? COLOR_ALERT : colors[pixel]);
                }
            }
        }
    }
}

void raycaster_render(const raycaster_player *player,
                      const struct object_world *world,
                      raycaster_stats *stats)
{
    int column;
    raycaster_stats local;
    int32_t forward_x;
    int32_t forward_y;

    local.columns = ZDOOM84_RAYCASTER_COLUMNS;
    local.wall_hits = 0;
    local.dda_steps = 0;
    local.max_steps = 0;
    local.frame = stats == 0 ? 0 : stats->frame + 1u;

    renderer_clear_sky_floor(ZDOOM84_LOGICAL_HEIGHT / 2,
                             COLOR_SKY, COLOR_FLOOR);

    if (player == 0)
    {
        if (stats != 0)
        {
            *stats = local;
        }
        return;
    }

    raycaster_build_math_tables();
    if (player->basis_valid && player->basis_angle == player->angle)
    {
        forward_x = player->forward.x;
        forward_y = player->forward.y;
    }
    else
    {
        /* Attract mode and callers that edit angle directly can be stale. */
        forward_x = cosine(player->angle);
        forward_y = sine(player->angle);
    }

    for (column = 0; column < ZDOOM84_RAYCASTER_COLUMNS; ++column)
    {
        int display_start = column_display_start[column];
        int display_end = column_display_end[column];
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
        uint8_t wall_color;

        ray_x = (int32_t)(((int64_t)forward_x * camera_ray_x[column] -
                           (int64_t)forward_y * camera_ray_y[column]) /
                          FIXED_ONE);
        ray_y = (int32_t)(((int64_t)forward_y * camera_ray_x[column] +
                           (int64_t)forward_x * camera_ray_y[column]) /
                          FIXED_ONE);
        map_x = player->position.x / FIXED_ONE;
        map_y = player->position.y / FIXED_ONE;
        step_x = ray_x < 0 ? -1 : 1;
        step_y = ray_y < 0 ? -1 : 1;
        delta_x = ray_x == 0 ? INT32_MAX : reciprocal_divide(FIXED_ONE,
                                                             absolute_fixed(ray_x));
        delta_y = ray_y == 0 ? INT32_MAX : reciprocal_divide(FIXED_ONE,
                                                             absolute_fixed(ray_y));
        side_x = ray_x < 0 ?
            reciprocal_divide(player->position.x - map_x * FIXED_ONE,
                              absolute_fixed(ray_x)) :
            reciprocal_divide((map_x + 1) * FIXED_ONE - player->position.x,
                              absolute_fixed(ray_x));
        side_y = ray_y < 0 ?
            reciprocal_divide(player->position.y - map_y * FIXED_ONE,
                              absolute_fixed(ray_y)) :
            reciprocal_divide((map_y + 1) * FIXED_ONE - player->position.y,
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
            for (int x = display_start; x < display_end; ++x)
                wall_depth[x] = 65535u;
            continue;
        }

        ++local.wall_hits;
        distance = side == 0 ? side_x - delta_x : side_y - delta_y;
        /* Project ray distance onto the view direction for either wall side. */
        perpendicular = (int32_t)(((int64_t)distance *
                    (((int64_t)ray_x * forward_x + (int64_t)ray_y * forward_y) / FIXED_ONE)) /
                    FIXED_ONE);
        if (perpendicular < FIXED_ONE / 16)
        {
            perpendicular = FIXED_ONE / 16;
        }

        for (int x = display_start; x < display_end; ++x)
            wall_depth[x] = perpendicular > 16776960 ? 65535u :
                            (uint16_t)(perpendicular >> 8);

        wall_height = (int)(((int64_t)ZDOOM84_LOGICAL_HEIGHT * FIXED_ONE) /
                            perpendicular);
        top = (ZDOOM84_LOGICAL_HEIGHT - wall_height) / 2;
        bottom = top + wall_height - 1;
        if (top < 0) top = 0;
        if (bottom >= ZDOOM84_LOGICAL_HEIGHT) bottom = ZDOOM84_LOGICAL_HEIGHT - 1;
        wall_color = palette_wall_color(map_tile_at(map_x, map_y), map_x, map_y,
                                        side, perpendicular);
        for (int x = display_start; x < display_end; ++x)
            renderer_draw_vspan_unchecked(x, top, bottom, wall_color);
    }

    if (world != 0)
    {
        draw_objects(player, world, local.frame);
    }

    if (stats != 0)
    {
        *stats = local;
    }
}
