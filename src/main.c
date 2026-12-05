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
#include "gameplay/pacing.h"
#include "platform/ce_platform.h"
#include "renderer/renderer.h"
#include <keypadc.h>
#include <time.h>

static uint8_t read_keys(void) {
    uint8_t keys = 0;
    kb_Scan();
    if (kb_Data[7] & kb_Up) keys |= SESSION_KEY(SESSION_UP);
    if (kb_Data[7] & kb_Down) keys |= SESSION_KEY(SESSION_DOWN);
    if (kb_Data[7] & kb_Left) keys |= SESSION_KEY(SESSION_LEFT);
    if (kb_Data[7] & kb_Right) keys |= SESSION_KEY(SESSION_RIGHT);
    if (kb_Data[6] & kb_Enter) keys |= SESSION_KEY(SESSION_SELECT);
    if (kb_Data[1] & kb_2nd) keys |= SESSION_KEY(SESSION_FIRE);
    if (kb_Data[6] & kb_Clear) keys |= SESSION_KEY(SESSION_BACK);
    return keys;
}
int main(void) {
    static game_session session;
    game_pacing pacing;
    const uint32_t quantum = (uint32_t)(((uint64_t)CLOCKS_PER_SEC * SESSION_TICK_MS) / 1000u);
    session_init(&session);
    ce_platform_begin();
    pacing_init(&pacing, (uint32_t)clock(), quantum);
    session_render(&session);
    ce_platform_present_logical(renderer_framebuffer());
    while (session.running) {
        uint32_t now = (uint32_t)clock();
        uint8_t keys = read_keys();
        unsigned steps = 0;
        pacing_update(&pacing, now);
        while (steps < 4 && session.running && pacing_take_tick(&pacing)) {
            session_tick(&session, keys);
            ++steps;
        }
        if (!steps || !session.running) continue;
        session_render(&session);
        ce_platform_present_logical(renderer_framebuffer());
    }
    ce_platform_end();
    return 0;
}
#endif
