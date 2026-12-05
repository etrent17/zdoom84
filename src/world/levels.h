#ifndef ZDOOM84_WORLD_LEVELS_H
#define ZDOOM84_WORLD_LEVELS_H

#include <stdint.h>

#include "map.h"

#define LEVEL_MAX_OBJECTS 8u
#define LEVEL_COUNT 2u

typedef enum {
    LEVEL_OBJECT_ENEMY = 0,
    LEVEL_OBJECT_HEALTH,
    LEVEL_OBJECT_AMMO
} level_object_type_t;

typedef struct {
    uint8_t type;
    uint8_t x;
    uint8_t y;
    uint8_t amount;
} level_object_spawn_t;

typedef struct {
    uint16_t asset_id;
    const char *name;
    const char *author;
    uint8_t difficulty;
    uint8_t next_level;
    world_map_t map;
    uint8_t spawn_x;
    uint8_t spawn_y;
    uint8_t exit_x;
    uint8_t exit_y;
    const level_object_spawn_t *objects;
    uint8_t object_count;
} level_definition_t;

const level_definition_t *levels_get(uint8_t level_id);
int levels_validate(const level_definition_t *level);
int levels_validate_all(void);
int levels_exit_reachable(const level_definition_t *level);

#endif
