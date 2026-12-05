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
int main(void) {
    return 0;
}
#endif
