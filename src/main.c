#include "platform/ce_platform.h"
#include "renderer/renderer.h"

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
    int camera_offset = 0;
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
            camera_offset -= 1;
        }
        else if (key == sk_Right)
        {
            camera_offset += 1;
        }

        camera_offset = clamp(camera_offset, -24, 24);

        ce_platform_clear(255);
        renderer_draw_test_scene(camera_offset);
        ce_platform_present_logical(renderer_framebuffer());

        delay(16);
    }

    ce_platform_end();
    return 0;
}
