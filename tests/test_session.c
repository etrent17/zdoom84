#include "gameplay/session.h"
#include "gameplay/pacing.h"
#include "gameplay/level_selection.h"
#include "renderer/renderer.h"
#include "world/levels.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); return 1; } } while (0)
static int test_simulation(void) {
    game_session s;
    uint32_t tick;
    int health;
    unsigned i;
    session_init(&s);
    session_tick(&s, SESSION_KEY(SESSION_SELECT));
    session_tick(&s, 0);
    {
        int32_t start_x = s.player.position.x;
        session_tick(&s, SESSION_KEY(SESSION_UP));
        session_tick(&s, SESSION_KEY(SESSION_UP));
        CHECK(s.player.position.x > start_x + COLLISION_UNITS_PER_TILE / 8);
        start_x = s.player.position.x;
        session_tick(&s, 0);
        CHECK(s.player.position.x == start_x);
    }
    s.game.enemy_count = 1;
    s.player.position.x = 4 * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    s.player.position.y = COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    objects_spawn_enemy(&s.game.enemies[0], 3 * OBJECTS_FIXED_ONE + OBJECTS_FIXED_ONE / 2,
                        OBJECTS_FIXED_ONE + OBJECTS_FIXED_ONE / 2, 100, 0, 0);
    session_tick(&s, SESSION_KEY(SESSION_FIRE));
    CHECK(s.game.enemies[0].health == 100 && s.game.player.ammo[0] == 49 && s.shot_effect && !s.hit_effect);
    for (i = 0; i < 4; ++i) session_tick(&s, 0);
    s.game.enemies[0].x = 5 * OBJECTS_FIXED_ONE + OBJECTS_FIXED_ONE / 2;
    s.game.enemies[0].state = ENEMY_STATE_IDLE;
    session_tick(&s, SESSION_KEY(SESSION_FIRE));
    CHECK(s.game.enemies[0].health == 75 && s.game.player.ammo[0] == 48 && s.shot_effect && s.hit_effect);
    session_tick(&s, 0);
    for (i = 0; i < 4; ++i) session_tick(&s, 0);
    s.player.position.x = COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    s.player.position.y = 3 * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    s.game.enemies[0].x = 6 * OBJECTS_FIXED_ONE + OBJECTS_FIXED_ONE / 2;
    s.game.enemies[0].y = 3 * OBJECTS_FIXED_ONE + OBJECTS_FIXED_ONE / 2;
    s.game.enemies[0].state = ENEMY_STATE_IDLE;
    session_tick(&s, SESSION_KEY(SESSION_FIRE));
    CHECK(s.game.enemies[0].health == 75 && s.game.player.ammo[0] == 47);
    s.game.enemies[0].x = 2 * OBJECTS_FIXED_ONE + OBJECTS_FIXED_ONE / 2;
    session_tick(&s, SESSION_KEY(SESSION_BACK));
    tick = s.game.tick; health = s.game.player.health;
    s.shot_effect = 3;
    for (i = 0; i < 40; ++i) session_tick(&s, 0);
    CHECK(s.game.tick == tick && s.game.player.health == health && s.shot_effect == 3);
    session_tick(&s, SESSION_KEY(SESSION_BACK));
    CHECK(s.game.menu == MENU_NONE);
    s.game.enemies[0].state = ENEMY_STATE_CHASING;
    s.game.enemies[0].state_timer = 0;
    s.game.enemies[0].attack_cooldown = 0;
    session_tick(&s, 0);
    CHECK(s.game.tick == tick + 1 && s.game.player.health == health - 10);
    s.game.player.health = 10;
    s.game.enemies[0].state = ENEMY_STATE_CHASING;
    s.game.enemies[0].attack_cooldown = 0;
    session_tick(&s, 0);
    CHECK(s.game.player.dead && s.game.menu == MENU_DEAD);
    return 0;
}
int main(void) {
    game_session s;
    player_pos initial;
    uint8_t frame[96 * 64];
    const level_definition_t *level;
    game_pacing pacing;
    pacing_init(&pacing, UINT32_MAX - 5u, 10u);
    pacing_update(&pacing, 14u);
    CHECK(pacing_take_tick(&pacing));
    CHECK(pacing_take_tick(&pacing));
    CHECK(!pacing_take_tick(&pacing));
    pacing_update(&pacing, 64u);
    CHECK(pacing_take_tick(&pacing) && pacing_take_tick(&pacing));
    CHECK(pacing_take_tick(&pacing) && pacing_take_tick(&pacing));
    CHECK(pacing_take_tick(&pacing) && !pacing_take_tick(&pacing));
    session_init(&s);
    CHECK(s.running && s.game.menu == MENU_TITLE);
    session_render(&s);
    memcpy(frame, renderer_framebuffer(), sizeof(frame));
    session_tick(&s, SESSION_KEY(SESSION_SELECT)); session_tick(&s, 0);
    CHECK(s.game.menu == MENU_NONE);
    CHECK(s.game.enemy_count > 0);
    CHECK(collision_position_valid(s.player.position.x, s.player.position.y));
    session_render(&s);
    CHECK(memcmp(frame, renderer_framebuffer(), sizeof(frame)) != 0);
    memcpy(frame, renderer_framebuffer(), sizeof(frame));
    s.game.enemies[0].x = (int32_t)(s.player.position.x / 256) + OBJECTS_FIXED_ONE;
    s.game.enemies[0].y = (int32_t)(s.player.position.y / 256);
    session_tick(&s, SESSION_KEY(SESSION_FIRE)); session_tick(&s, 0);
    CHECK(s.game.player.ammo[0] == 49);
    CHECK(s.game.enemies[0].health < 100);
    CHECK(s.shot_effect && s.hit_effect);
    session_render(&s);
    CHECK(memcmp(frame, renderer_framebuffer(), sizeof(frame)) != 0);
    initial = s.player.position;
    session_tick(&s, SESSION_KEY(SESSION_UP)); session_tick(&s, 0);
    CHECK(s.player.position.x > initial.x);
    session_tick(&s, SESSION_KEY(SESSION_BACK)); session_tick(&s, 0);
    CHECK(s.game.menu == MENU_PAUSE);
    initial = s.player.position;
    session_tick(&s, SESSION_KEY(SESSION_UP)); session_tick(&s, 0);
    CHECK(s.player.position.x == initial.x && s.player.position.y == initial.y);
    session_tick(&s, SESSION_KEY(SESSION_DOWN)); session_tick(&s, 0);
    session_tick(&s, SESSION_KEY(SESSION_SELECT)); session_tick(&s, 0);
    CHECK(s.game.menu == MENU_NONE);
    level = gameplay_current_level(&s.game);
    CHECK(level != 0);
    s.player.position.x = level->exit_x * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    s.player.position.y = level->exit_y * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    session_tick(&s, SESSION_KEY(SESSION_RIGHT)); session_tick(&s, 0);
    CHECK(s.game.menu == MENU_LEVEL_COMPLETE && s.game.level_id == 0);
    session_tick(&s, SESSION_KEY(SESSION_SELECT)); session_tick(&s, 0);
    CHECK(s.game.level_id == 1 && s.game.enemy_count == 2);
    CHECK(collision_position_valid(s.player.position.x, s.player.position.y));
    session_tick(&s, SESSION_KEY(SESSION_BACK)); session_tick(&s, 0);
    session_tick(&s, SESSION_KEY(SESSION_DOWN)); session_tick(&s, 0);
    session_tick(&s, SESSION_KEY(SESSION_DOWN)); session_tick(&s, 0);
    session_tick(&s, SESSION_KEY(SESSION_DOWN)); session_tick(&s, 0);
    session_tick(&s, SESSION_KEY(SESSION_SELECT)); session_tick(&s, 0);
    CHECK(!s.running);
    CHECK(test_simulation() == 0);
    puts("game session tests passed");
    return 0;
}
