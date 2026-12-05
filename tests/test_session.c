#include "gameplay/session.h"
#include "gameplay/level_selection.h"
#include "renderer/renderer.h"
#include "world/levels.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); return 1; } } while (0)
int main(void) {
    game_session s;
    player_pos initial;
    uint8_t frame[96 * 64];
    const level_definition_t *level;
    session_init(&s);
    CHECK(s.running && s.game.menu == MENU_TITLE);
    session_render(&s);
    memcpy(frame, renderer_framebuffer(), sizeof(frame));
    session_input_event(&s, SESSION_SELECT);
    CHECK(s.game.menu == MENU_NONE);
    CHECK(s.game.enemy_count > 0);
    CHECK(collision_position_valid(s.player.position.x, s.player.position.y));
    session_render(&s);
    CHECK(memcmp(frame, renderer_framebuffer(), sizeof(frame)) != 0);
    s.game.enemies[0].x = (int32_t)(s.player.position.x / 256) + OBJECTS_FIXED_ONE;
    s.game.enemies[0].y = (int32_t)(s.player.position.y / 256);
    session_input_event(&s, SESSION_FIRE);
    CHECK(s.game.player.ammo[0] == 49);
    CHECK(s.game.enemies[0].health < 100);
    initial = s.player.position;
    session_input_event(&s, SESSION_UP);
    CHECK(s.player.position.x > initial.x);
    session_input_event(&s, SESSION_BACK);
    CHECK(s.game.menu == MENU_PAUSE);
    initial = s.player.position;
    session_input_event(&s, SESSION_UP);
    CHECK(s.player.position.x == initial.x && s.player.position.y == initial.y);
    session_input_event(&s, SESSION_DOWN);
    session_input_event(&s, SESSION_SELECT);
    CHECK(s.game.menu == MENU_NONE);
    level = gameplay_current_level(&s.game);
    CHECK(level != 0);
    s.player.position.x = level->exit_x * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    s.player.position.y = level->exit_y * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    session_input_event(&s, SESSION_RIGHT);
    CHECK(s.game.level_id == 1 && s.game.enemy_count == 2);
    CHECK(collision_position_valid(s.player.position.x, s.player.position.y));
    session_input_event(&s, SESSION_BACK);
    session_input_event(&s, SESSION_DOWN);
    session_input_event(&s, SESSION_DOWN);
    session_input_event(&s, SESSION_SELECT);
    CHECK(!s.running);
    puts("game session tests passed");
    return 0;
}
