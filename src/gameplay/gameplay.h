#ifndef ZDOOM84_GAMEPLAY_H
#define ZDOOM84_GAMEPLAY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "world/objects.h"

#define GAMEPLAY_MAX_ENEMIES 8
#define GAMEPLAY_AMMO_TYPES 2
#define GAMEPLAY_MAX_LEVELS 2
#define GAMEPLAY_SAVE_MAGIC 0x5A443834u
#define GAMEPLAY_SAVE_VERSION 1u
#define GAMEPLAY_STORAGE_BYTES 2048u

typedef enum { WEAPON_PISTOL = 0, WEAPON_MACHINEGUN, WEAPON_COUNT } weapon_id;
typedef enum { MENU_NONE = 0, MENU_TITLE, MENU_PAUSE, MENU_OPTIONS, MENU_SAVE, MENU_LOAD, MENU_DEAD, MENU_LEVEL_COMPLETE, MENU_CAMPAIGN_COMPLETE } menu_id;

typedef struct { uint8_t movement_speed; uint8_t turn_speed; uint8_t difficulty; uint8_t sound_enabled; } gameplay_config;
typedef struct {
    int16_t health;
    int16_t max_health;
    uint16_t ammo[GAMEPLAY_AMMO_TYPES];
    uint16_t max_ammo[GAMEPLAY_AMMO_TYPES];
    uint8_t owned_weapons;
    uint8_t current_weapon;
    uint8_t weapon_cooldown;
    uint8_t dead;
} gameplay_player;
typedef struct {
    gameplay_player player;
    gameplay_config config;
    game_object_t enemies[GAMEPLAY_MAX_ENEMIES];
    uint8_t enemy_count;
    uint8_t level_id;
    uint8_t transition_pending;
    uint8_t menu;
    uint8_t menu_cursor;
    uint32_t tick;
} gameplay_state;
typedef struct { uint8_t *bytes; size_t capacity; size_t size; } gameplay_memory_storage;
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t payload_size;
    gameplay_player player;
    gameplay_config config;
    game_object_t enemies[GAMEPLAY_MAX_ENEMIES];
    uint8_t enemy_count;
    uint8_t level_id;
    uint8_t transition_pending;
    uint8_t reserved;
    uint32_t tick;
    uint32_t checksum;
} gameplay_save_record;

void gameplay_config_defaults(gameplay_config *config);
void gameplay_init(gameplay_state *state);
void gameplay_load_level(gameplay_state *state, uint8_t level_id);
void gameplay_damage_player(gameplay_state *state, int damage);
void gameplay_heal_player(gameplay_state *state, int amount);
bool gameplay_add_ammo(gameplay_state *state, uint8_t ammo_type, uint16_t amount);
bool gameplay_unlock_weapon(gameplay_state *state, weapon_id weapon);
bool gameplay_select_weapon(gameplay_state *state, weapon_id weapon);
bool gameplay_fire_weapon(gameplay_state *state, int enemy_index);
void gameplay_tick(gameplay_state *state);
bool gameplay_reach_exit(gameplay_state *state);
void gameplay_open_menu(gameplay_state *state, menu_id menu);
void gameplay_move_menu_cursor(gameplay_state *state, int direction, uint8_t item_count);
void gameplay_close_menu(gameplay_state *state);
void gameplay_memory_storage_init(gameplay_memory_storage *storage, uint8_t *bytes, size_t capacity);
int gameplay_save(const gameplay_state *state, gameplay_memory_storage *storage);
int gameplay_load(gameplay_state *state, const gameplay_memory_storage *storage);

#endif
