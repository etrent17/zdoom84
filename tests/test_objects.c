#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "../src/renderer/sprites.h"
#include "../src/world/map.h"
#include "../src/world/objects.h"

extern void zdoom84_step_world(game_object_t *enemies,
                               int enemy_count,
                               const world_map_t *map,
                               int32_t target_x,
                               int32_t target_y,
                               uint32_t elapsed_ms,
                               enemy_attack_event_t *attack_events,
                               int max_events,
                               int *out_event_count);

/* 6x6 test arena:
 * Row 0: ######
 * Row 1: #....#
 * Row 2: #.##.#
 * Row 3: #....#
 * Row 4: #....#
 * Row 5: ######
 */
static const uint8_t TEST_GRID[36] = {
    1, 1, 1, 1, 1, 1,
    1, 0, 0, 0, 0, 1,
    1, 0, 1, 1, 0, 1,
    1, 0, 0, 0, 0, 1,
    1, 0, 0, 0, 0, 1,
    1, 1, 1, 1, 1, 1
};

static world_map_t make_test_map(void) {
    world_map_t map;
    map.width = 6;
    map.height = 6;
    map.tiles = TEST_GRID;
    return map;
}

static int32_t tile_center(int tile) {
    return (tile << OBJECTS_FIXED_SHIFT) + (OBJECTS_FIXED_ONE / 2);
}

static void test_spawn_enemy_initial_values(void) {
    game_object_t enemy;
    int rc = objects_spawn_enemy(&enemy, 512, 768, 80, 24, 1);

    assert(rc == 0);
    assert(enemy.x == 512);
    assert(enemy.y == 768);
    assert(enemy.health == 80);
    assert(enemy.state == ENEMY_STATE_IDLE);
    assert(enemy.state_timer == 0);
    assert(enemy.attack_cooldown == 24);
    assert(enemy.target_id == 1);

    game_object_t fallback_enemy;
    rc = objects_spawn_enemy(&fallback_enemy, 0, 0, -5, -1, 0);
    assert(rc == 0);
    assert(fallback_enemy.health == OBJECTS_DEFAULT_ENEMY_HEALTH);
    assert(fallback_enemy.attack_cooldown == OBJECTS_DEFAULT_ATTACK_COOLDOWN_TICKS);
    assert(fallback_enemy.state == ENEMY_STATE_IDLE);
    assert(fallback_enemy.state_timer == 0);
}

static void test_enemy_state_transitions(void) {
    game_object_t enemy;
    assert(objects_spawn_enemy(&enemy, 256, 256, 100, 20, 1) == 0);

    assert(objects_transition_enemy_state(&enemy, ENEMY_STATE_CHASING, 0));
    assert(enemy.state == ENEMY_STATE_CHASING);
    assert(enemy.state_timer == 0);

    assert(objects_transition_enemy_state(&enemy, ENEMY_STATE_ATTACKING, 8));
    assert(enemy.state == ENEMY_STATE_ATTACKING);
    assert(enemy.state_timer == 8);

    assert(objects_transition_enemy_state(&enemy, ENEMY_STATE_CHASING, 0));
    assert(enemy.state == ENEMY_STATE_CHASING);
    assert(enemy.state_timer == 0);

    assert(objects_transition_enemy_state(&enemy, ENEMY_STATE_HURT, 6));
    assert(enemy.state == ENEMY_STATE_HURT);
    assert(enemy.state_timer == 6);

    assert(objects_transition_enemy_state(&enemy, ENEMY_STATE_DEAD, 12));
    assert(enemy.state == ENEMY_STATE_DEAD);
    assert(enemy.health == 0);
    assert(enemy.state_timer == 12);

    assert(objects_transition_enemy_state(&enemy, ENEMY_STATE_REMOVED, 0));
    assert(enemy.state == ENEMY_STATE_REMOVED);
    assert(enemy.state_timer == 0);
    assert(enemy.attack_cooldown == 0);

    assert(!objects_transition_enemy_state(&enemy, ENEMY_STATE_IDLE, 0));
    assert(enemy.state == ENEMY_STATE_REMOVED);
}

static void test_tick_timer_advancement_16ms(void) {
    game_object_t enemy;
    assert(objects_spawn_enemy(&enemy, 128, 128, 100, 10, 1) == 0);
    assert(objects_transition_enemy_state(&enemy, ENEMY_STATE_ATTACKING, 5));

    objects_tick_enemy_timers(&enemy, OBJECTS_FRAME_STEP_MS);
    assert(enemy.state_timer == 4);
    assert(enemy.attack_cooldown == 9);

    objects_tick_enemy_timers(&enemy, OBJECTS_FRAME_STEP_MS - 1u);
    assert(enemy.state_timer == 4);
    assert(enemy.attack_cooldown == 9);

    objects_tick_enemy_timers(&enemy, 3u * OBJECTS_FRAME_STEP_MS);
    assert(enemy.state_timer == 1);
    assert(enemy.attack_cooldown == 6);

    objects_step_enemy_tick(&enemy);
    assert(enemy.state_timer == 0);
    assert(enemy.attack_cooldown == 5);

    objects_step_enemy_tick(&enemy);
    assert(enemy.state_timer == 0);
    assert(enemy.attack_cooldown == 4);

    assert(objects_transition_enemy_state(&enemy, ENEMY_STATE_DEAD, 2));
    objects_tick_enemy_timers(&enemy, OBJECTS_FRAME_STEP_MS);
    assert(enemy.state == ENEMY_STATE_DEAD);
    assert(enemy.state_timer == 1);

    objects_tick_enemy_timers(&enemy, OBJECTS_FRAME_STEP_MS);
    assert(enemy.state == ENEMY_STATE_REMOVED);
    assert(enemy.state_timer == 0);
}

static void test_dda_line_of_sight(void) {
    world_map_t map = make_test_map();

    assert(objects_has_line_of_sight(&map,
                                     tile_center(1), tile_center(1),
                                     tile_center(4), tile_center(1)) == true);

    assert(objects_has_line_of_sight(&map,
                                     tile_center(1), tile_center(1),
                                     tile_center(1), tile_center(4)) == true);

    assert(objects_has_line_of_sight(&map,
                                     tile_center(2), tile_center(1),
                                     tile_center(2), tile_center(3)) == false);

    assert(objects_has_line_of_sight(&map,
                                     tile_center(1), tile_center(1),
                                     tile_center(3), tile_center(3)) == false);
}

static void test_idle_visibility_and_chase_collision(void) {
    world_map_t map = make_test_map();
    game_object_t enemy;

    assert(objects_spawn_enemy(&enemy, tile_center(1), tile_center(1), 100, 20, 1) == 0);
    int32_t start_x = enemy.x;
    int32_t start_y = enemy.y;

    objects_update_enemy_idle(&enemy, &map, tile_center(4), tile_center(1));
    assert(enemy.state == ENEMY_STATE_CHASING);
    assert(enemy.x == start_x);
    assert(enemy.y == start_y);

    for (int i = 0; i < 10; ++i) {
        objects_update_enemy_chase(&enemy, &map, tile_center(4), tile_center(1));
    }
    assert(enemy.x > start_x);
    assert(enemy.y == start_y);

    assert(objects_spawn_enemy(&enemy, tile_center(2), tile_center(1), 100, 20, 1) == 0);
    objects_transition_enemy_state(&enemy, ENEMY_STATE_CHASING, 0);

    for (int i = 0; i < 30; ++i) {
        objects_update_enemy_chase(&enemy, &map, tile_center(2), tile_center(4));
        int tile_x = enemy.x >> OBJECTS_FIXED_SHIFT;
        int tile_y = enemy.y >> OBJECTS_FIXED_SHIFT;
        assert(!map_is_solid(&map, tile_x, tile_y));
        assert(tile_y == 1);
    }
}

static void test_attack_range_and_visibility(void) {
    world_map_t map = make_test_map();
    game_object_t enemy;
    enemy_attack_event_t evt;

    assert(objects_spawn_enemy(&enemy, tile_center(1), tile_center(1), 100, 10, 1) == 0);
    enemy.attack_cooldown = 0;
    enemy.attack_range = OBJECTS_FIXED_ONE;
    objects_transition_enemy_state(&enemy, ENEMY_STATE_CHASING, 0);

    objects_update_enemy(&enemy, 7, &map, tile_center(3), tile_center(1), &evt);
    assert(evt.triggered == false);
    assert(enemy.state == ENEMY_STATE_CHASING);

    enemy.x = tile_center(1);
    enemy.y = tile_center(1);
    enemy.attack_cooldown = 0;
    objects_transition_enemy_state(&enemy, ENEMY_STATE_CHASING, 0);
    objects_update_enemy(&enemy, 7, &map,
                         tile_center(1) + (3 * OBJECTS_FIXED_ONE) / 4,
                         tile_center(1),
                         &evt);
    assert(evt.triggered == true);
    assert(evt.source_id == 7);
    assert(enemy.state == ENEMY_STATE_ATTACKING);

    enemy.x = tile_center(2);
    enemy.y = tile_center(1);
    enemy.attack_cooldown = 0;
    objects_transition_enemy_state(&enemy, ENEMY_STATE_CHASING, 0);
    objects_update_enemy(&enemy, 7, &map, tile_center(2), tile_center(2), &evt);
    assert(evt.triggered == false);
}

static void test_attack_cooldown_and_event_intervals(void) {
    world_map_t map = make_test_map();
    game_object_t enemy;
    enemy_attack_event_t evt;

    assert(objects_spawn_enemy(&enemy, tile_center(1), tile_center(1), 100, 5, 1) == 0);
    enemy.attack_cooldown = 0;
    enemy.attack_range = 2 * OBJECTS_FIXED_ONE;
    objects_transition_enemy_state(&enemy, ENEMY_STATE_CHASING, 0);

    objects_update_enemy(&enemy, 3, &map, tile_center(2), tile_center(1), &evt);
    assert(evt.triggered == true);
    assert(enemy.attack_cooldown == OBJECTS_DEFAULT_ATTACK_COOLDOWN_TICKS);

    for (int t = 0; t < OBJECTS_DEFAULT_ATTACK_COOLDOWN_TICKS; ++t) {
        objects_tick_enemy_timers(&enemy, OBJECTS_FRAME_STEP_MS);
        objects_update_enemy(&enemy, 3, &map, tile_center(2), tile_center(1), &evt);
        assert(evt.triggered == false);
    }

    assert(enemy.attack_cooldown == 0);
    objects_update_enemy(&enemy, 3, &map, tile_center(2), tile_center(1), &evt);
    assert(evt.triggered == true);
}

static void test_hurt_dead_and_removed_cleanup(void) {
    world_map_t map = make_test_map();
    game_object_t enemy;
    enemy_attack_event_t evt;

    assert(objects_spawn_enemy(&enemy, tile_center(1), tile_center(1), 100, 5, 1) == 0);
    enemy.attack_cooldown = 0;
    objects_transition_enemy_state(&enemy, ENEMY_STATE_CHASING, 0);

    int32_t hurt_x = enemy.x;
    objects_damage_enemy(&enemy, 25, 4, 3);
    assert(enemy.state == ENEMY_STATE_HURT);
    assert(enemy.health == 75);
    assert(enemy.state_timer == 4);

    for (int i = 0; i < 4; ++i) {
        objects_update_enemy(&enemy, 2, &map, tile_center(4), tile_center(1), &evt);
        assert(evt.triggered == false);
        assert(enemy.x == hurt_x);
        objects_tick_enemy_timers(&enemy, OBJECTS_FRAME_STEP_MS);
    }

    objects_damage_enemy(&enemy, 999, 4, 2);
    assert(enemy.state == ENEMY_STATE_DEAD);
    assert(enemy.health == 0);
    assert(objects_should_render_enemy(&enemy) == true);

    objects_update_enemy(&enemy, 2, &map, tile_center(1) + 10, tile_center(1), &evt);
    assert(evt.triggered == false);

    objects_tick_enemy_timers(&enemy, 2u * OBJECTS_FRAME_STEP_MS);
    assert(enemy.state == ENEMY_STATE_REMOVED);
    assert(objects_should_render_enemy(&enemy) == false);

    int32_t removed_x = enemy.x;
    int32_t removed_y = enemy.y;
    objects_update_enemy(&enemy, 2, &map, tile_center(4), tile_center(4), &evt);
    assert(evt.triggered == false);
    assert(enemy.x == removed_x);
    assert(enemy.y == removed_y);
}

static void test_world_loop_and_sprite_culling(void) {
    world_map_t map = make_test_map();
    game_object_t enemies[2];
    enemy_attack_event_t events[2];
    rendered_enemy_sprite_t sprites[2];
    int event_count = -1;

    assert(objects_spawn_enemy(&enemies[0], tile_center(1), tile_center(1), 100, 10, 1) == 0);
    enemies[0].attack_cooldown = 0;
    enemies[0].attack_range = 2 * OBJECTS_FIXED_ONE;
    objects_transition_enemy_state(&enemies[0], ENEMY_STATE_CHASING, 0);

    assert(objects_spawn_enemy(&enemies[1], tile_center(4), tile_center(4), 50, 10, 1) == 0);
    objects_damage_enemy(&enemies[1], 50, 4, 1);

    zdoom84_step_world(enemies, 2, &map, tile_center(2), tile_center(1),
                       OBJECTS_FRAME_STEP_MS, events, 2, &event_count);
    assert(event_count == 1);
    assert(events[0].triggered == true);
    assert(events[0].source_id == 0);

    /* Enemy 1 finished its 1-tick death timer and became REMOVED */
    assert(enemies[1].state == ENEMY_STATE_REMOVED);
    int visible_count = sprites_collect_visible_enemies(enemies, 2, sprites, 2);
    assert(visible_count == 1);
    assert(sprites[0].enemy_id == 0);
}

int main(void) {
    test_spawn_enemy_initial_values();
    test_enemy_state_transitions();
    test_tick_timer_advancement_16ms();
    test_dda_line_of_sight();
    test_idle_visibility_and_chase_collision();
    test_attack_range_and_visibility();
    test_attack_cooldown_and_event_intervals();
    test_hurt_dead_and_removed_cleanup();
    test_world_loop_and_sprite_culling();
    printf("test_objects passed\n");
    return 0;
}
