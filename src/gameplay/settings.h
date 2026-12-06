#ifndef ZDOOM84_SETTINGS_H
#define ZDOOM84_SETTINGS_H
#include <stdint.h>
#define SETTINGS_BYTES 8u
typedef enum { DIFFICULTY_EASY, DIFFICULTY_NORMAL, DIFFICULTY_HARD, DIFFICULTY_COUNT } difficulty_id;
typedef enum { CONTROLS_ARROWS, CONTROLS_NUMBERS, CONTROLS_COUNT } controls_id;
typedef struct { uint8_t difficulty, controls; } game_settings;
typedef struct { uint8_t health, ammo, enemy_health_percent, enemy_damage, enemy_speed, pickup_percent; } difficulty_profile;
void settings_defaults(game_settings *s);
int settings_encode(const game_settings *s, uint8_t out[SETTINGS_BYTES]);
int settings_decode(game_settings *s, const uint8_t *data, unsigned size);
const difficulty_profile *settings_profile(uint8_t difficulty);
/* Physical input masks. Menu arrows always work in either preset. */
#define PHYS_UP     (1u << 0)
#define PHYS_DOWN   (1u << 1)
#define PHYS_LEFT   (1u << 2)
#define PHYS_RIGHT  (1u << 3)
#define PHYS_SELECT (1u << 4)
#define PHYS_FIRE   (1u << 5)
#define PHYS_BACK   (1u << 6)
#define PHYS_8      (1u << 7)
#define PHYS_2      (1u << 8)
#define PHYS_4      (1u << 9)
#define PHYS_6      (1u << 10)
#define PHYS_YEQU   (1u << 11)
#define PHYS_WINDOW (1u << 12)
#define PHYS_7      (1u << 13)
#define PHYS_9      (1u << 14)
uint16_t settings_translate_keys(uint16_t physical, uint8_t controls, int menu);
#endif
