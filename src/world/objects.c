#include "objects.h"

#include "map.h"

#define FIXED_ONE COLLISION_UNITS_PER_TILE
#define PROJECTILE_SPEED (FIXED_ONE / 4)

/* Kept in sync with the raycaster's compact integer angle approximation. */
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

void objects_init(object_world *world)
{
    int i;

    if (world == 0)
    {
        return;
    }
    world->fire_cooldown = 0;
    for (i = 0; i < OBJECT_MAX_COUNT; ++i)
    {
        world->items[i].active = 0;
        world->items[i].type = OBJECT_NONE;
    }

    objects_spawn(world, OBJECT_ENEMY, 10 * FIXED_ONE, 4 * FIXED_ONE + FIXED_ONE / 2);
    objects_spawn(world, OBJECT_PICKUP, 5 * FIXED_ONE, 8 * FIXED_ONE);
}

int objects_spawn(object_world *world, object_type type, int32_t x, int32_t y)
{
    int i;

    if (world == 0 || type == OBJECT_NONE)
    {
        return -1;
    }
    for (i = 0; i < OBJECT_MAX_COUNT; ++i)
    {
        if (!world->items[i].active)
        {
            world->items[i].active = 1;
            world->items[i].type = (uint8_t)type;
            world->items[i].x = x;
            world->items[i].y = y;
            world->items[i].vx = 0;
            world->items[i].vy = 0;
            world->items[i].ttl = 0;
            return i;
        }
    }
    return -1;
}

void objects_fire(object_world *world, const raycaster_player *player)
{
    int i;

    if (world == 0 || player == 0 || world->fire_cooldown != 0)
    {
        return;
    }
    i = objects_spawn(world, OBJECT_PROJECTILE, player->position.x,
                      player->position.y);
    if (i >= 0)
    {
        world->items[i].vx = (int32_t)(((int64_t)cosine(player->angle) *
                                        PROJECTILE_SPEED) / FIXED_ONE);
        world->items[i].vy = (int32_t)(((int64_t)sine(player->angle) *
                                        PROJECTILE_SPEED) / FIXED_ONE);
        world->items[i].ttl = OBJECT_PROJECTILE_TTL;
        world->fire_cooldown = 4;
    }
}

void objects_update(object_world *world, const raycaster_player *player)
{
    int i;

    (void)player;
    if (world == 0)
    {
        return;
    }
    if (world->fire_cooldown != 0)
    {
        --world->fire_cooldown;
    }
    for (i = 0; i < OBJECT_MAX_COUNT; ++i)
    {
        game_object *object = &world->items[i];
        int tile_x;
        int tile_y;

        if (!object->active || object->type != OBJECT_PROJECTILE)
        {
            continue;
        }
        tile_x = (int)((object->x + object->vx) / FIXED_ONE);
        tile_y = (int)((object->y + object->vy) / FIXED_ONE);
        if (map_is_wall(tile_x, tile_y))
        {
            object->active = 0;
            object->type = OBJECT_NONE;
            continue;
        }
        object->x += object->vx;
        object->y += object->vy;
        if (object->ttl > 0)
        {
            --object->ttl;
        }
        if (object->ttl == 0)
        {
            object->active = 0;
            object->type = OBJECT_NONE;
        }
    }
}
