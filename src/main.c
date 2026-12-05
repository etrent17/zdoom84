#include <stdbool.h>
#include <stdint.h>

#include "renderer/sprites.h"
#include "world/map.h"
#include "world/objects.h"

void zdoom84_step_world(game_object_t *enemies,
                        int enemy_count,
                        const world_map_t *map,
                        int32_t target_x,
                        int32_t target_y,
                        uint32_t elapsed_ms,
                        enemy_attack_event_t *attack_events,
                        int max_events,
                        int *out_event_count) {
    int event_count = 0;

    if (out_event_count != 0) {
        *out_event_count = 0;
    }

    if (enemies == 0 || enemy_count <= 0) {
        return;
    }

    for (int i = 0; i < enemy_count; ++i) {
        enemy_attack_event_t evt;
        objects_tick_enemy_timers(&enemies[i], elapsed_ms);
        objects_update_enemy(&enemies[i], i, map, target_x, target_y, &evt);

        if (evt.triggered && attack_events != 0 && event_count < max_events) {
            attack_events[event_count++] = evt;
        }
    }

    if (out_event_count != 0) {
        *out_event_count = event_count;
    }
}

#ifndef ZDOOM84_HOST_TEST
#include "gameplay/session.h"
#include "platform/ce_platform.h"
#include "renderer/renderer.h"
#include <ti/getcsc.h>

static session_input translate_key(uint8_t key) {
    switch (key) {
    case sk_Up: return SESSION_UP;
    case sk_Down: return SESSION_DOWN;
    case sk_Left: return SESSION_LEFT;
    case sk_Right: return SESSION_RIGHT;
    case sk_Enter: return SESSION_SELECT;
    case sk_2nd: return SESSION_FIRE;
    case sk_Clear: return SESSION_BACK;
    default: return SESSION_NONE;
    }
}
int main(void) {
    static game_session session;
    session_init(&session);
    ce_platform_begin();
    while (session.running) {
        session_render(&session);
        ce_platform_present_logical(renderer_framebuffer());
        session_input_event(&session, translate_key(ce_platform_wait_key()));
    }
    ce_platform_end();
    return 0;
}
#endif
