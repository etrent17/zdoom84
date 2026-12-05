#ifndef ZDOOM84_SESSION_H
#define ZDOOM84_SESSION_H
#include "gameplay.h"
#include "renderer/raycaster.h"
#include "world/objects.h"
#include "settings.h"
#include "audio/audio.h"

typedef enum { SESSION_NONE, SESSION_UP, SESSION_DOWN, SESSION_LEFT,
    SESSION_RIGHT, SESSION_SELECT, SESSION_FIRE, SESSION_BACK } session_input;
#define SESSION_KEY(input) ((uint8_t)(1u << ((input) - 1)))
#define SESSION_TICK_MS 16u
#define SESSION_ATTRACT_DELAY_TICKS 625u
typedef struct {
    gameplay_state game;
    raycaster_player player;
    raycaster_stats stats;
    object_world visible;
    uint8_t pickups_taken;
    uint8_t running;
    uint8_t previous_keys;
    uint8_t menu_repeat;
    uint16_t title_idle_ticks;
    uint8_t attract_active;
    uint8_t shot_effect;
    uint8_t hit_effect;
    uint8_t notice;
    uint8_t notice_ticks;
    game_settings settings;
    audio_state audio;
    uint8_t active_difficulty;
    uint8_t options_return;
    uint8_t settings_dirty;
    uint8_t settings_save_failed;
} game_session;

void session_init(game_session *session);
void session_tick(game_session *session, uint8_t keys);
void session_render(game_session *session);
#endif
