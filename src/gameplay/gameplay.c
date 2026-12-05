#include "gameplay.h"

#include <string.h>

#define AMMO_BULLETS 0u
#define AMMO_MACHINEGUN 1u
#define DEFAULT_HEALTH 100
#define DEFAULT_AMMO 50u
#define DEFAULT_MAX_AMMO 200u
#define DEFAULT_WEAPON_COOLDOWN 4u

static uint32_t checksum_bytes(const uint8_t *bytes, size_t length)
{
    uint32_t hash = 2166136261u;
    size_t i;
    for (i = 0; i < length; ++i) { hash ^= bytes[i]; hash *= 16777619u; }
    return hash;
}
static uint16_t weapon_ammo(weapon_id weapon) { return weapon == WEAPON_MACHINEGUN ? AMMO_MACHINEGUN : AMMO_BULLETS; }
static uint8_t weapon_damage(weapon_id weapon) { return weapon == WEAPON_MACHINEGUN ? 12u : 25u; }
static uint8_t weapon_cooldown(weapon_id weapon) { return weapon == WEAPON_MACHINEGUN ? 2u : DEFAULT_WEAPON_COOLDOWN; }

void gameplay_config_defaults(gameplay_config *config)
{
    if (config == 0) return;
    config->movement_speed = 4; config->turn_speed = 4; config->difficulty = 1; config->sound_enabled = 1;
}

void gameplay_load_level(gameplay_state *state, uint8_t level_id)
{
    int i;
    if (state == 0) return;
    state->level_id = (uint8_t)(level_id % GAMEPLAY_MAX_LEVELS);
    state->transition_pending = 0; state->enemy_count = 0;
    for (i = 0; i < GAMEPLAY_MAX_ENEMIES; ++i) { memset(&state->enemies[i], 0, sizeof(state->enemies[i])); state->enemies[i].state = ENEMY_STATE_REMOVED; }
    if (state->level_id == 0) { objects_spawn_enemy(&state->enemies[0], 10 * OBJECTS_FIXED_ONE, 4 * OBJECTS_FIXED_ONE, 100, 0, 0); state->enemy_count = 1; }
}

void gameplay_init(gameplay_state *state)
{
    if (state == 0) return;
    memset(state, 0, sizeof(*state)); gameplay_config_defaults(&state->config);
    state->player.health = DEFAULT_HEALTH; state->player.max_health = DEFAULT_HEALTH;
    state->player.ammo[AMMO_BULLETS] = DEFAULT_AMMO; state->player.max_ammo[AMMO_BULLETS] = DEFAULT_MAX_AMMO; state->player.max_ammo[AMMO_MACHINEGUN] = DEFAULT_MAX_AMMO;
    state->player.owned_weapons = (uint8_t)(1u << WEAPON_PISTOL); state->player.current_weapon = WEAPON_PISTOL;
    gameplay_load_level(state, 0);
}

void gameplay_damage_player(gameplay_state *state, int damage)
{
    if (state == 0 || damage <= 0 || state->player.dead) return;
    state->player.health -= (int16_t)damage;
    if (state->player.health <= 0) { state->player.health = 0; state->player.dead = 1; gameplay_open_menu(state, MENU_DEAD); }
}
void gameplay_heal_player(gameplay_state *state, int amount)
{
    if (state == 0 || amount <= 0 || state->player.dead) return;
    state->player.health += (int16_t)amount; if (state->player.health > state->player.max_health) state->player.health = state->player.max_health;
}
bool gameplay_add_ammo(gameplay_state *state, uint8_t ammo_type, uint16_t amount)
{
    uint32_t total;
    if (state == 0 || ammo_type >= GAMEPLAY_AMMO_TYPES || amount == 0) return false;
    total = (uint32_t)state->player.ammo[ammo_type] + amount; if (total > state->player.max_ammo[ammo_type]) total = state->player.max_ammo[ammo_type];
    if (total == state->player.ammo[ammo_type]) return false;
    state->player.ammo[ammo_type] = (uint16_t)total;
    return true;
}
bool gameplay_unlock_weapon(gameplay_state *state, weapon_id weapon)
{
    uint8_t bit;
    if (state == 0 || weapon >= WEAPON_COUNT) return false;
    bit = (uint8_t)(1u << weapon);
    if ((state->player.owned_weapons & bit) != 0) return false;
    state->player.owned_weapons |= bit;
    return true;
}
bool gameplay_select_weapon(gameplay_state *state, weapon_id weapon)
{
    if (state == 0 || weapon >= WEAPON_COUNT || (state->player.owned_weapons & (uint8_t)(1u << weapon)) == 0) return false;
    state->player.current_weapon = (uint8_t)weapon; return true;
}
bool gameplay_fire_weapon(gameplay_state *state, int enemy_index)
{
    weapon_id weapon; uint16_t ammo_type;
    if (state == 0 || state->player.dead || state->player.weapon_cooldown != 0 || enemy_index < -1 || enemy_index >= state->enemy_count) return false;
    weapon = (weapon_id)state->player.current_weapon; if (weapon >= WEAPON_COUNT || (state->player.owned_weapons & (uint8_t)(1u << weapon)) == 0) return false;
    ammo_type = weapon_ammo(weapon);
    if (state->player.ammo[ammo_type] == 0 || (enemy_index >= 0 && (state->enemies[enemy_index].state == ENEMY_STATE_DEAD || state->enemies[enemy_index].state == ENEMY_STATE_REMOVED))) return false;
    --state->player.ammo[ammo_type]; state->player.weapon_cooldown = weapon_cooldown(weapon);
    if (enemy_index >= 0) objects_damage_enemy(&state->enemies[enemy_index], weapon_damage(weapon), OBJECTS_DEFAULT_HURT_TICKS, OBJECTS_DEFAULT_DEAD_TICKS);
    return true;
}
void gameplay_tick(gameplay_state *state)
{
    int i;
    if (state == 0) return;
    ++state->tick;
    if (state->player.weapon_cooldown != 0) --state->player.weapon_cooldown;
    if (state->player.dead) return;
    for (i = 0; i < state->enemy_count; ++i) objects_step_enemy_tick(&state->enemies[i]);
}
bool gameplay_reach_exit(gameplay_state *state)
{
    if (state == 0 || state->player.dead || state->transition_pending) return false;
    state->transition_pending = 1; gameplay_load_level(state, (uint8_t)(state->level_id + 1u)); return true;
}
void gameplay_open_menu(gameplay_state *state, menu_id menu) { if (state != 0) { state->menu = (uint8_t)menu; state->menu_cursor = 0; } }
void gameplay_move_menu_cursor(gameplay_state *state, int direction, uint8_t item_count)
{
    int cursor;
    if (state == 0 || item_count == 0 || direction == 0) return;
    cursor = state->menu_cursor + direction;
    while (cursor < 0) cursor += item_count;
    while (cursor >= item_count) cursor -= item_count;
    state->menu_cursor = (uint8_t)cursor;
}
void gameplay_close_menu(gameplay_state *state) { if (state != 0) { state->menu = MENU_NONE; state->menu_cursor = 0; } }
void gameplay_memory_storage_init(gameplay_memory_storage *storage, uint8_t *bytes, size_t capacity) { if (storage != 0) { storage->bytes = bytes; storage->capacity = capacity; storage->size = 0; } }

int gameplay_save(const gameplay_state *state, gameplay_memory_storage *storage)
{
    gameplay_save_record record;
    if (state == 0 || storage == 0 || storage->bytes == 0 || storage->capacity < sizeof(record)) return -1;
    memset(&record, 0, sizeof(record)); record.magic = GAMEPLAY_SAVE_MAGIC; record.version = GAMEPLAY_SAVE_VERSION; record.payload_size = (uint16_t)(sizeof(record) - sizeof(record.checksum)); record.player = state->player; record.config = state->config; memcpy(record.enemies, state->enemies, sizeof(record.enemies)); record.enemy_count = state->enemy_count; record.level_id = state->level_id; record.transition_pending = state->transition_pending; record.tick = state->tick; record.checksum = checksum_bytes((const uint8_t *)&record, sizeof(record) - sizeof(record.checksum)); memcpy(storage->bytes, &record, sizeof(record)); storage->size = sizeof(record); return 0;
}
int gameplay_load(gameplay_state *state, const gameplay_memory_storage *storage)
{
    gameplay_save_record record; uint32_t expected;
    if (state == 0 || storage == 0 || storage->bytes == 0 || storage->size != sizeof(record) || storage->capacity < storage->size) return -1;
    memcpy(&record, storage->bytes, sizeof(record)); expected = checksum_bytes((const uint8_t *)&record, sizeof(record) - sizeof(record.checksum));
    if (record.magic != GAMEPLAY_SAVE_MAGIC || record.version != GAMEPLAY_SAVE_VERSION || record.payload_size != sizeof(record) - sizeof(record.checksum) || record.checksum != expected || record.enemy_count > GAMEPLAY_MAX_ENEMIES || record.level_id >= GAMEPLAY_MAX_LEVELS) return -2;
    state->player = record.player; state->config = record.config; memcpy(state->enemies, record.enemies, sizeof(state->enemies)); state->enemy_count = record.enemy_count; state->level_id = record.level_id; state->transition_pending = record.transition_pending; state->menu = MENU_NONE; state->menu_cursor = 0; state->tick = record.tick; return 0;
}
