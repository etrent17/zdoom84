#include "objects.h"

#include <stddef.h>

#include "collision.h"

static int clamp_non_negative(int value) {
    return value < 0 ? 0 : value;
}

static int32_t abs_i32(int32_t v) {
    return v < 0 ? -v : v;
}

static uint32_t isqrt_u32(uint32_t n) {
    uint32_t root = 0;
    uint32_t bit = UINT32_C(0x40000000);

    while (bit > n) {
        bit >>= 2;
    }

    while (bit != 0) {
        if (n >= root + bit) {
            n -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }

    return root;
}

static bool map_tile_blocks_sight_or_move(const world_map_t *map, int tile_x, int tile_y) {
    if (map == NULL) {
        return true;
    }
    if (tile_x < 0 || tile_y < 0 || tile_x >= map->width || tile_y >= map->height) {
        return true;
    }
    return map_is_solid(map, tile_x, tile_y);
}

static bool can_occupy_position(const world_map_t *map,
                                int32_t x,
                                int32_t y,
                                int32_t radius) {
    int32_t r = radius > 0 ? radius : OBJECTS_DEFAULT_ENEMY_RADIUS;

    if (collision_point_blocked(map, x - r, y - r)) {
        return false;
    }
    if (collision_point_blocked(map, x + r, y - r)) {
        return false;
    }
    if (collision_point_blocked(map, x - r, y + r)) {
        return false;
    }
    if (collision_point_blocked(map, x + r, y + r)) {
        return false;
    }

    return true;
}

static void reset_attack_event(enemy_attack_event_t *evt,
                               int source_id,
                               int target_id,
                               int32_t x,
                               int32_t y) {
    if (evt == NULL) {
        return;
    }
    evt->triggered = false;
    evt->source_id = source_id;
    evt->target_id = target_id;
    evt->x = x;
    evt->y = y;
}

static void move_toward_target(game_object_t *obj,
                               const world_map_t *map,
                               int32_t target_x,
                               int32_t target_y) {
    int32_t old_x = obj->x, old_y = obj->y;
    int32_t dx = target_x - obj->x;
    int32_t dy = target_y - obj->y;
    if (dx == 0 && dy == 0) {
        return;
    }

    uint32_t dist_sq = (uint32_t)((int64_t)dx * dx + (int64_t)dy * dy);
    uint32_t dist = isqrt_u32(dist_sq);
    if (dist == 0) {
        return;
    }

    int32_t speed = obj->move_speed > 0 ? obj->move_speed : OBJECTS_DEFAULT_CHASE_SPEED;
    int32_t step = (dist < (uint32_t)speed) ? (int32_t)dist : speed;

    int32_t step_x = (int32_t)(((int64_t)dx * step) / (int64_t)dist);
    int32_t step_y = (int32_t)(((int64_t)dy * step) / (int64_t)dist);

    if (step_x == 0 && dx != 0) {
        step_x = (dx > 0) ? 1 : -1;
    }
    if (step_y == 0 && dy != 0) {
        step_y = (dy > 0) ? 1 : -1;
    }

    int32_t candidate_x = obj->x + step_x;
    if (can_occupy_position(map, candidate_x, obj->y, obj->radius)) {
        obj->x = candidate_x;
    }

    int32_t candidate_y = obj->y + step_y;
    if (can_occupy_position(map, obj->x, candidate_y, obj->radius)) {
        obj->y = candidate_y;
    }
    /* Keep the last successful direction for directional sprite selection. */
    if (obj->x != old_x || obj->y != old_y) {
        obj->vx = obj->x - old_x;
        obj->vy = obj->y - old_y;
    }
}

int objects_spawn_enemy(game_object_t *obj,
                        int32_t x,
                        int32_t y,
                        int health,
                        int attack_cooldown,
                        int target_id) {
    if (obj == NULL) {
        return -1;
    }

    obj->x = x;
    obj->y = y;
    obj->active = 1;
    obj->type = OBJECT_ENEMY;
    obj->vx = 0;
    obj->vy = 0;
    obj->ttl = 0;
    obj->radius = OBJECTS_DEFAULT_ENEMY_RADIUS;
    obj->move_speed = OBJECTS_DEFAULT_CHASE_SPEED;
    obj->attack_range = OBJECTS_DEFAULT_ATTACK_RANGE;
    obj->health = health > 0 ? health : OBJECTS_DEFAULT_ENEMY_HEALTH;
    obj->state = ENEMY_STATE_IDLE;
    obj->state_timer = 0;
    obj->attack_cooldown = attack_cooldown >= 0
                               ? attack_cooldown
                               : OBJECTS_DEFAULT_ATTACK_COOLDOWN_TICKS;
    obj->target_id = target_id;

    return 0;
}

bool objects_transition_enemy_state(game_object_t *obj,
                                    enemy_state_t next_state,
                                    int state_timer) {
    if (obj == NULL) {
        return false;
    }

    if (obj->state == ENEMY_STATE_REMOVED && next_state != ENEMY_STATE_REMOVED) {
        return false;
    }

    if (next_state == ENEMY_STATE_DEAD) {
        obj->health = 0;
    }

    obj->state = next_state;
    obj->state_timer = clamp_non_negative(state_timer);

    if (next_state == ENEMY_STATE_REMOVED) {
        obj->state_timer = 0;
        obj->attack_cooldown = 0;
    }

    return true;
}

void objects_step_enemy_tick(game_object_t *obj) {
    if (obj == NULL || obj->state == ENEMY_STATE_REMOVED) {
        return;
    }

    if (obj->state_timer > 0) {
        obj->state_timer -= 1;
    }

    if (obj->attack_cooldown > 0) {
        obj->attack_cooldown -= 1;
    }

    if (obj->state == ENEMY_STATE_DEAD && obj->state_timer == 0) {
        objects_transition_enemy_state(obj, ENEMY_STATE_REMOVED, 0);
    }
}

void objects_tick_enemy_timers(game_object_t *obj, uint32_t elapsed_ms) {
    uint32_t ticks = 0;

    if (obj == NULL || obj->state == ENEMY_STATE_REMOVED) {
        return;
    }

    ticks = elapsed_ms / OBJECTS_FRAME_STEP_MS;
    for (uint32_t i = 0; i < ticks; ++i) {
        objects_step_enemy_tick(obj);
        if (obj->state == ENEMY_STATE_REMOVED) {
            break;
        }
    }
}

bool objects_has_line_of_sight(const world_map_t *map,
                               int32_t x0,
                               int32_t y0,
                               int32_t x1,
                               int32_t y1) {
    int map_x = x0 >> OBJECTS_FIXED_SHIFT;
    int map_y = y0 >> OBJECTS_FIXED_SHIFT;
    int target_x = x1 >> OBJECTS_FIXED_SHIFT;
    int target_y = y1 >> OBJECTS_FIXED_SHIFT;

    if (map_tile_blocks_sight_or_move(map, map_x, map_y) ||
        map_tile_blocks_sight_or_move(map, target_x, target_y)) {
        return false;
    }

    if (map_x == target_x && map_y == target_y) {
        return true;
    }

    int32_t dx = x1 - x0;
    int32_t dy = y1 - y0;
    int32_t abs_dx = abs_i32(dx);
    int32_t abs_dy = abs_i32(dy);

    int step_x = (dx >= 0) ? 1 : -1;
    int step_y = (dy >= 0) ? 1 : -1;

    int32_t frac_x = x0 & (OBJECTS_FIXED_ONE - 1);
    int32_t frac_y = y0 & (OBJECTS_FIXED_ONE - 1);

    int64_t dist_to_next_x = (dx >= 0) ? (OBJECTS_FIXED_ONE - frac_x) : frac_x;
    int64_t dist_to_next_y = (dy >= 0) ? (OBJECTS_FIXED_ONE - frac_y) : frac_y;

    int64_t t_max_x = (abs_dx == 0) ? INT64_MAX : dist_to_next_x * (int64_t)abs_dy;
    int64_t t_max_y = (abs_dy == 0) ? INT64_MAX : dist_to_next_y * (int64_t)abs_dx;
    int64_t t_delta_x = (abs_dx == 0) ? INT64_MAX : (int64_t)OBJECTS_FIXED_ONE * (int64_t)abs_dy;
    int64_t t_delta_y = (abs_dy == 0) ? INT64_MAX : (int64_t)OBJECTS_FIXED_ONE * (int64_t)abs_dx;

    int max_steps = map->width + map->height + 2;
    for (int step = 0; step < max_steps; ++step) {
        if (t_max_x < t_max_y) {
            map_x += step_x;
            t_max_x += t_delta_x;
        } else if (t_max_y < t_max_x) {
            map_y += step_y;
            t_max_y += t_delta_y;
        } else {
            if (map_tile_blocks_sight_or_move(map, map_x + step_x, map_y) ||
                map_tile_blocks_sight_or_move(map, map_x, map_y + step_y)) {
                return false;
            }
            map_x += step_x;
            map_y += step_y;
            t_max_x += t_delta_x;
            t_max_y += t_delta_y;
        }

        if (map_tile_blocks_sight_or_move(map, map_x, map_y)) {
            return false;
        }

        if (map_x == target_x && map_y == target_y) {
            return true;
        }
    }

    return false;
}

void objects_update_enemy_idle(game_object_t *obj,
                               const world_map_t *map,
                               int32_t target_x,
                               int32_t target_y) {
    if (obj == NULL || obj->state != ENEMY_STATE_IDLE) {
        return;
    }

    if (obj->state_timer > 0) {
        return;
    }

    if (objects_has_line_of_sight(map, obj->x, obj->y, target_x, target_y)) {
        objects_transition_enemy_state(obj, ENEMY_STATE_CHASING, 0);
    } else {
        obj->state_timer = OBJECTS_IDLE_LOS_INTERVAL_TICKS;
    }
}

void objects_update_enemy_chase(game_object_t *obj,
                                const world_map_t *map,
                                int32_t target_x,
                                int32_t target_y) {
    if (obj == NULL || obj->state != ENEMY_STATE_CHASING) {
        return;
    }

    move_toward_target(obj, map, target_x, target_y);
}

bool objects_enemy_in_attack_range(const game_object_t *obj,
                                   int32_t target_x,
                                   int32_t target_y) {
    if (obj == NULL) {
        return false;
    }

    int32_t range = obj->attack_range > 0 ? obj->attack_range : OBJECTS_DEFAULT_ATTACK_RANGE;
    int64_t dx = (int64_t)target_x - (int64_t)obj->x;
    int64_t dy = (int64_t)target_y - (int64_t)obj->y;
    int64_t dist_sq = dx * dx + dy * dy;
    int64_t range_sq = (int64_t)range * (int64_t)range;

    return dist_sq <= range_sq;
}

void objects_damage_enemy(game_object_t *obj, int damage, int hurt_ticks, int dead_ticks) {
    if (obj == NULL || damage <= 0) {
        return;
    }

    if (obj->state == ENEMY_STATE_DEAD || obj->state == ENEMY_STATE_REMOVED) {
        return;
    }

    obj->health -= damage;
    if (obj->health <= 0) {
        int duration = dead_ticks > 0 ? dead_ticks : OBJECTS_DEFAULT_DEAD_TICKS;
        objects_transition_enemy_state(obj, ENEMY_STATE_DEAD, duration);
        return;
    }

    int pause_ticks = hurt_ticks > 0 ? hurt_ticks : OBJECTS_DEFAULT_HURT_TICKS;
    objects_transition_enemy_state(obj, ENEMY_STATE_HURT, pause_ticks);
}

void objects_update_enemy(game_object_t *obj,
                          int enemy_id,
                          const world_map_t *map,
                          int32_t target_x,
                          int32_t target_y,
                          enemy_attack_event_t *attack_event) {
    if (obj == NULL) {
        reset_attack_event(attack_event, enemy_id, -1, 0, 0);
        return;
    }

    reset_attack_event(attack_event, enemy_id, obj->target_id, obj->x, obj->y);

    if (obj->state == ENEMY_STATE_REMOVED) {
        return;
    }

    if (obj->state == ENEMY_STATE_DEAD) {
        if (obj->state_timer == 0) {
            objects_transition_enemy_state(obj, ENEMY_STATE_REMOVED, 0);
        }
        return;
    }

    if (obj->state == ENEMY_STATE_HURT) {
        if (obj->state_timer == 0) {
            bool visible = objects_has_line_of_sight(map, obj->x, obj->y, target_x, target_y);
            objects_transition_enemy_state(
                obj, visible ? ENEMY_STATE_CHASING : ENEMY_STATE_IDLE, 0);
        }
        return;
    }

    if (obj->state == ENEMY_STATE_IDLE) {
        objects_update_enemy_idle(obj, map, target_x, target_y);
        return;
    }

    if (obj->state == ENEMY_STATE_ATTACKING) {
        if (obj->state_timer == 0) {
            if (obj->attack_cooldown > 0) {
                return;
            }
            bool visible = objects_has_line_of_sight(map, obj->x, obj->y, target_x, target_y);
            objects_transition_enemy_state(
                obj, visible ? ENEMY_STATE_CHASING : ENEMY_STATE_IDLE, 0);
        }
        return;
    }

    /* ENEMY_STATE_CHASING */
    bool visible = objects_has_line_of_sight(map, obj->x, obj->y, target_x, target_y);
    bool in_range = objects_enemy_in_attack_range(obj, target_x, target_y);

    if (visible && in_range) {
        if (obj->attack_cooldown == 0) {
            int cooldown = OBJECTS_DEFAULT_ATTACK_COOLDOWN_TICKS;
            obj->attack_cooldown = cooldown;
            objects_transition_enemy_state(obj, ENEMY_STATE_ATTACKING, 4);

            if (attack_event != NULL) {
                attack_event->triggered = true;
                attack_event->source_id = enemy_id;
                attack_event->target_id = obj->target_id;
                attack_event->x = obj->x;
                attack_event->y = obj->y;
            }
        }
        return;
    }

    if (visible) {
        move_toward_target(obj, map, target_x, target_y);
    } else {
        objects_transition_enemy_state(obj, ENEMY_STATE_IDLE, OBJECTS_IDLE_LOS_INTERVAL_TICKS);
    }
}

bool objects_should_render_enemy(const game_object_t *obj) {
    if (obj == NULL) {
        return false;
    }
    return obj->state != ENEMY_STATE_REMOVED;
}
