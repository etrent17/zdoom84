#include "platform/ce_platform.h"

#include <graphx.h>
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
    int player_x = 144;
    int player_y = 104;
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
            player_x -= 4;
        }
        else if (key == sk_Right)
        {
            player_x += 4;
        }
        else if (key == sk_Up)
        {
            player_y -= 4;
        }
        else if (key == sk_Down)
        {
            player_y += 4;
        }

        player_x = clamp(player_x, 4, GFX_LCD_WIDTH - 20);
        player_y = clamp(player_y, 28, GFX_LCD_HEIGHT - 20);

        ce_platform_clear(255);
        ce_platform_draw_text("zDoom84 CE frame loop", 88, 8);
        ce_platform_draw_text("Arrow keys move the test object", 56, 232);
        ce_platform_draw_text("CLEAR exits", 136, 220);
        ce_platform_fill_rect(player_x, player_y, 16, 16, 0);
        ce_platform_present();

        delay(16);
    }

    ce_platform_end();
    return 0;
}
