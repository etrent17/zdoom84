#include "ce_platform.h"

#include <graphx.h>
#include <ti/getcsc.h>

void ce_platform_begin(void)
{
    gfx_Begin();
    gfx_SetDrawBuffer();
}

void ce_platform_end(void)
{
    gfx_End();
}

void ce_platform_clear(uint8_t color)
{
    gfx_FillScreen(color);
}

void ce_platform_draw_text(const char *text, int x, int y)
{
    /* GraphX uses 255 as the default transparent/text-background index. */
    gfx_SetTextFGColor(0);
    gfx_PrintStringXY(text, x, y);
}

void ce_platform_fill_rect(int x, int y, int width, int height, uint8_t color)
{
    gfx_SetColor(color);
    gfx_FillRectangle(x, y, width, height);
}

void ce_platform_present(void)
{
    gfx_SwapDraw();
}

uint8_t ce_platform_poll_key(void)
{
    return os_GetCSC();
}

uint8_t ce_platform_wait_key(void)
{
    uint8_t key;

    do
    {
        key = ce_platform_poll_key();
    } while (!key);

    return key;
}
