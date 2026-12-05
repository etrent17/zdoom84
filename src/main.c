#include "platform/ce_platform.h"
#include "renderer/raycaster.h"
#include "renderer/renderer.h"
#include "world/objects.h"

#include <sys/timers.h>
#include <ti/getcsc.h>

static void draw_debug_bar(const raycaster_stats *stats)
{
    int width = stats->max_steps;

    if (width > ZDOOM84_LOGICAL_WIDTH)
    {
        width = ZDOOM84_LOGICAL_WIDTH;
    }
    renderer_draw_rect(0, 0, width, 1, 31);
}

int main(void)
{
    raycaster_player player;
    raycaster_stats stats;
    object_world world;
    int debug = 0;
    uint8_t key;

    ce_platform_begin();
    raycaster_init_player(&player);
    objects_init(&world);
    stats.frame = 0;

    for (;;)
    {
        key = ce_platform_poll_key();

        if (key == sk_Clear)
        {
            break;
        }
        if (key == sk_Left)
        {
            raycaster_turn_player(&player, -1024);
        }
        else if (key == sk_Right)
        {
            raycaster_turn_player(&player, 1024);
        }
        else if (key == sk_Up)
        {
            raycaster_move_player(&player, COLLISION_UNITS_PER_TILE / 12);
        }
        else if (key == sk_Down)
        {
            raycaster_move_player(&player, -COLLISION_UNITS_PER_TILE / 12);
        }
        else if (key == sk_Alpha)
        {
            debug = !debug;
        }
        else if (key == sk_Enter)
        {
            objects_fire(&world, &player);
        }

        objects_update(&world, &player);
        raycaster_render(&player, &world, &stats);
        if (debug)
        {
            draw_debug_bar(&stats);
        }
        ce_platform_present_logical(renderer_framebuffer());

        delay(RAYCASTER_FRAME_MS);
    }

    ce_platform_end();
    return 0;
}
