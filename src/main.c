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
#include "platform/settings_ce.h"
#include "renderer/renderer.h"
#include "renderer/ui.h"
#include <keypadc.h>
#include <time.h>

#ifndef ZDOOM84_DEBUG_FRAME_TIME
#define ZDOOM84_DEBUG_FRAME_TIME 0
#endif

static uint16_t read_keys(void) {
    uint16_t keys = 0;
    kb_Scan();
    if (kb_Data[7] & kb_Up) keys |= PHYS_UP;
    if (kb_Data[7] & kb_Down) keys |= PHYS_DOWN;
    if (kb_Data[7] & kb_Left) keys |= PHYS_LEFT;
    if (kb_Data[7] & kb_Right) keys |= PHYS_RIGHT;
    if (kb_Data[6] & kb_Enter) keys |= PHYS_SELECT;
    if (kb_Data[1] & kb_2nd) keys |= PHYS_FIRE;
    if (kb_Data[6] & kb_Clear) keys |= PHYS_BACK;
    if (kb_Data[4] & kb_8) keys |= PHYS_8;
    if (kb_Data[4] & kb_2) keys |= PHYS_2;
    if (kb_Data[3] & kb_4) keys |= PHYS_4;
    if (kb_Data[5] & kb_6) keys |= PHYS_6;
    if (kb_Data[1] & kb_Yequ) keys |= PHYS_YEQU;
    if (kb_Data[1] & kb_Window) keys |= PHYS_WINDOW;
    if (kb_Data[3] & kb_7) keys |= PHYS_7;
    if (kb_Data[5] & kb_9) keys |= PHYS_9;
    return keys;
}
int main(void) {
    static game_session session;
    game_pacing pacing;
    const uint32_t quantum = (uint32_t)(((uint64_t)CLOCKS_PER_SEC * SESSION_TICK_MS) / 1000u);
#if ZDOOM84_DEBUG_FRAME_TIME
    uint32_t debug_frame_start;
    uint32_t debug_frame_ms = 0;
    unsigned debug_ticks = 0;
#endif
    session_init(&session);
    ce_settings_load(&session.settings);
    ce_platform_begin();
    pacing_init(&pacing, (uint32_t)clock(), quantum);
    session_render(&session);
    ce_platform_present_logical(renderer_framebuffer());
    while (session.running) {
#if ZDOOM84_DEBUG_FRAME_TIME
        debug_frame_start = (uint32_t)clock();
#endif
        uint32_t now = (uint32_t)clock();
        /* Poll input once per host-loop iteration, even when no game tick is due. */
        uint16_t latest_keys = read_keys();
        unsigned steps = 0;
        pacing_update(&pacing, now);
        while (steps < 4 && session.running) {
            if (!pacing_take_tick(&pacing)) break;
            session_tick(&session, settings_translate_keys(latest_keys,
                                                           session.settings.controls,
                                                           session.game.menu != MENU_NONE));
            ++steps;
        }
        if (session.settings_dirty && session.game.menu != MENU_OPTIONS) {
            session.settings_save_failed = !ce_settings_save(&session.settings);
            session.settings_dirty = 0;
        }
        if (!steps || !session.running) continue;
        session_render(&session);
#if ZDOOM84_DEBUG_FRAME_TIME
        ui_draw_debug_metrics(debug_frame_ms, debug_ticks);
#endif
        ce_platform_present_logical(renderer_framebuffer());
#if ZDOOM84_DEBUG_FRAME_TIME
        debug_frame_ms = (uint32_t)(((uint64_t)((uint32_t)clock() - debug_frame_start) * 1000u) /
                                    (uint32_t)CLOCKS_PER_SEC);
        debug_ticks = steps;
#endif
    }
    ce_platform_end();
    return 0;
}
#endif
