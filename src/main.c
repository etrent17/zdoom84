#include "platform/ce_platform.h"

#include <sys/timers.h>
#include <ti/getcsc.h>

static int clamp(int value, int minimum, int maximum)
{
    if (value < minimum)
    {
        return minimum;
    }
    if (value > maximum)
    {
        return maximum;
    }
    return value;
}

int main(void)
{
    int player_x = 44;
    int player_y = 28;
    uint8_t key;

    ce_platform_begin();

    for (;;)
    {
        key = ce_platform_poll_key();

        if (key == sk_Clear)
        {
            break;
        }
        if (key == sk_Left)
        {
            player_x -= 1;
        }
        else if (key == sk_Right)
        {
            player_x += 1;
        }
        else if (key == sk_Up)
        {
            player_y -= 1;
        }
        else if (key == sk_Down)
        {
            player_y += 1;
        }

        player_x = clamp(player_x, 1, ZDOOM84_LOGICAL_WIDTH - 5);
        player_y = clamp(player_y, 10, ZDOOM84_LOGICAL_HEIGHT - 5);

        ce_platform_clear(255);
        ce_platform_draw_text("zDoom84 96x64 logical buffer", 64, 8);
        ce_platform_draw_text("Arrow keys move the object", 72, 220);
        ce_platform_draw_text("CLEAR exits", 136, 232);

        ce_platform_logical_clear(255);
        ce_platform_logical_fill_rect(0, 0, ZDOOM84_LOGICAL_WIDTH, 1, 0);
        ce_platform_logical_fill_rect(0, ZDOOM84_LOGICAL_HEIGHT - 1, ZDOOM84_LOGICAL_WIDTH, 1, 0);
        ce_platform_logical_fill_rect(0, 0, 1, ZDOOM84_LOGICAL_HEIGHT, 0);
        ce_platform_logical_fill_rect(ZDOOM84_LOGICAL_WIDTH - 1, 0, 1, ZDOOM84_LOGICAL_HEIGHT, 0);
        ce_platform_logical_fill_rect(player_x, player_y, 4, 4, 0);
        ce_platform_logical_present();

        delay(16);
    }

    ce_platform_end();
    return 0;
}
