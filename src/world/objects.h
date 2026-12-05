#ifndef ZDOOM84_WORLD_OBJECTS_H
#define ZDOOM84_WORLD_OBJECTS_H

#include <stdint.h>

#include "collision.h"
#include "renderer/raycaster.h"

#define OBJECT_MAX_COUNT 8
#define OBJECT_PROJECTILE_TTL 20

typedef enum
{
    OBJECT_NONE = 0,
    OBJECT_ENEMY,
    OBJECT_PICKUP,
    OBJECT_PROJECTILE
} object_type;

typedef struct
{
    uint8_t active;
    uint8_t type;
    int32_t x;
    int32_t y;
    int32_t vx;
    int32_t vy;
    uint8_t ttl;
} game_object;

typedef struct object_world
{
    game_object items[OBJECT_MAX_COUNT];
    uint8_t fire_cooldown;
} object_world;

void objects_init(object_world *world);
int objects_spawn(object_world *world, object_type type, int32_t x, int32_t y);
void objects_fire(object_world *world, const raycaster_player *player);
void objects_update(object_world *world, const raycaster_player *player);

#endif
