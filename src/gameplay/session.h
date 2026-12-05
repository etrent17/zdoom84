#ifndef ZDOOM84_SESSION_H
#define ZDOOM84_SESSION_H
#include "gameplay.h"
#include "renderer/raycaster.h"
#include "world/objects.h"

typedef enum { SESSION_NONE, SESSION_UP, SESSION_DOWN, SESSION_LEFT,
    SESSION_RIGHT, SESSION_SELECT, SESSION_FIRE, SESSION_BACK } session_input;
typedef struct {
    gameplay_state game;
    raycaster_player player;
    raycaster_stats stats;
    object_world visible;
    uint8_t pickups_taken;
    uint8_t running;
} game_session;

void session_init(game_session *session);
void session_input_event(game_session *session, session_input input);
void session_render(game_session *session);
#endif
