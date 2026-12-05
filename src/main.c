#include "platform/ce_platform.h"

int main(void)
{
    ce_platform_begin();

    ce_platform_clear(255);
    ce_platform_draw_text("zDoom84 CE platform", 88, 104);
    ce_platform_draw_text("Press any key", 112, 120);
    ce_platform_present();

    ce_platform_wait_key();

    ce_platform_clear(255);
    ce_platform_draw_text("Keyboard input works", 88, 112);
    ce_platform_draw_text("Press any key to exit", 88, 128);
    ce_platform_present();

    ce_platform_wait_key();
    ce_platform_end();
    return 0;
}
