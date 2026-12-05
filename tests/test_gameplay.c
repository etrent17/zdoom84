#include "gameplay/gameplay.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_player_weapons_and_damage(void)
{
    gameplay_state state; gameplay_init(&state);
    assert(state.player.health == 100 && state.player.ammo[0] == 50);
    assert(!gameplay_select_weapon(&state, WEAPON_MACHINEGUN)); assert(gameplay_unlock_weapon(&state, WEAPON_MACHINEGUN)); assert(gameplay_select_weapon(&state, WEAPON_MACHINEGUN)); assert(gameplay_add_ammo(&state, 1, 10));
    assert(gameplay_fire_weapon(&state, 0)); assert(state.player.ammo[1] == 9);
    gameplay_damage_player(&state, 200); assert(state.player.health == 0 && state.player.dead && state.menu == MENU_DEAD);
}
static void test_health_ammo_and_tick(void)
{
    gameplay_state state; gameplay_init(&state); gameplay_damage_player(&state, 30); gameplay_heal_player(&state, 1000); assert(state.player.health == state.player.max_health);
    assert(gameplay_add_ammo(&state, 0, 1000)); assert(state.player.ammo[0] == state.player.max_ammo[0]); assert(!gameplay_add_ammo(&state, 0, 1));
    assert(gameplay_fire_weapon(&state, 0)); gameplay_tick(&state); assert(state.tick == 1 && state.player.weapon_cooldown != 0);
}
static void test_menu_and_level_transition(void)
{
    gameplay_state state; gameplay_init(&state); gameplay_open_menu(&state, MENU_PAUSE); gameplay_move_menu_cursor(&state, 1, 3); assert(state.menu_cursor == 1); gameplay_move_menu_cursor(&state, -2, 3); assert(state.menu_cursor == 2); gameplay_close_menu(&state); assert(state.menu == MENU_NONE); assert(gameplay_reach_exit(&state)); assert(state.level_id == 1);
}
static void test_save_and_load(void)
{
    gameplay_state original; gameplay_state restored; gameplay_memory_storage storage; uint8_t bytes[GAMEPLAY_STORAGE_BYTES];
    gameplay_init(&original); original.player.health = 37; original.player.ammo[0] = 9; original.config.difficulty = 3; original.level_id = 1; original.tick = 1234; gameplay_memory_storage_init(&storage, bytes, sizeof(bytes));
    assert(gameplay_save(&original, &storage) == 0); memset(&restored, 0, sizeof(restored)); assert(gameplay_load(&restored, &storage) == 0); assert(restored.player.health == 37 && restored.player.ammo[0] == 9 && restored.config.difficulty == 3 && restored.level_id == 1 && restored.tick == 1234);
    bytes[0] ^= 1; assert(gameplay_load(&restored, &storage) == -2);
}
int main(void) { test_player_weapons_and_damage(); test_health_ammo_and_tick(); test_menu_and_level_transition(); test_save_and_load(); puts("gameplay host tests passed"); return 0; }
