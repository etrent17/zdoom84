#ifndef ZDOOM84_OBJECTS_H
#define ZDOOM84_OBJECTS_H

#include <stdbool.h>
#include <stdint.h>

#include "map.h"

#define OBJECTS_FIXED_SHIFT 8
#define OBJECTS_FIXED_ONE (1 << OBJECTS_FIXED_SHIFT)
#define OBJECTS_FRAME_STEP_MS 16u
#define OBJECTS_DEFAULT_ENEMY_HEALTH 100
#define OBJECTS_DEFAULT_ATTACK_COOLDOWN_TICKS 30
#define OBJECTS_DEFAULT_ATTACK_RANGE (OBJECTS_FIXED_ONE + (OBJECTS_FIXED_ONE / 2))
#define OBJECTS_DEFAULT_HURT_TICKS 8
#define OBJECTS_DEFAULT_DEAD_TICKS 20
#define OBJECTS_IDLE_LOS_INTERVAL_TICKS 15
#define OBJECTS_DEFAULT_CHASE_SPEED 16
#define OBJECTS_DEFAULT_ENEMY_RADIUS 48

typedef enum {
    ENEMY_STATE_IDLE = 0,
    ENEMY_STATE_CHASING,
    ENEMY_STATE_ATTACKING,
    ENEMY_STATE_HURT,
    ENEMY_STATE_DEAD,
    ENEMY_STATE_REMOVED
} enemy_state_t;

typedef enum {
    OBJECT_NONE = 0,
    OBJECT_ENEMY,
    OBJECT_PICKUP,
    OBJECT_PROJECTILE
} object_type;

typedef struct game_object_t {
    uint8_t active;
    uint8_t type;
    int32_t x;
    int32_t y;
    int32_t vx;
    int32_t vy;
    uint8_t ttl;
    int32_t radius;
    int32_t move_speed;
    int32_t attack_range;
    int health;
    enemy_state_t state;
    int state_timer;
    int attack_cooldown;
    int target_id;
} game_object_t;

typedef game_object_t game_object;

#define OBJECT_MAX_COUNT 8

typedef struct object_world {
    game_object items[OBJECT_MAX_COUNT];
    uint8_t fire_cooldown;
} object_world;

typedef struct {
    bool triggered;
    int source_id;
    int target_id;
    int32_t x;
    int32_t y;
} enemy_attack_event_t;

int objects_spawn_enemy(game_object_t *obj,
                        int32_t x,
                        int32_t y,
                        int health,
                        int attack_cooldown,
                        int target_id);

bool objects_transition_enemy_state(game_object_t *obj,
                                    enemy_state_t next_state,
                                    int state_timer);

void objects_step_enemy_tick(game_object_t *obj);
void objects_tick_enemy_timers(game_object_t *obj, uint32_t elapsed_ms);

bool objects_has_line_of_sight(const world_map_t *map,
                               int32_t x0,
                               int32_t y0,
                               int32_t x1,
                               int32_t y1);

void objects_update_enemy_idle(game_object_t *obj,
                               const world_map_t *map,
                               int32_t target_x,
                               int32_t target_y);

void objects_update_enemy_chase(game_object_t *obj,
                                const world_map_t *map,
                                int32_t target_x,
                                int32_t target_y);

bool objects_enemy_in_attack_range(const game_object_t *obj,
                                   int32_t target_x,
                                   int32_t target_y);

void objects_damage_enemy(game_object_t *obj, int damage, int hurt_ticks, int dead_ticks);

void objects_update_enemy(game_object_t *obj,
                          int enemy_id,
                          const world_map_t *map,
                          int32_t target_x,
                          int32_t target_y,
                          enemy_attack_event_t *attack_event);

bool objects_should_render_enemy(const game_object_t *obj);

#endif /* ZDOOM84_OBJECTS_H */
