#include "ce_platform.h"
#include "scaler.h"
#include "renderer/palette.h"

#include <graphx.h>
#include <ti/getcsc.h>

void ce_platform_begin(void)
{
    gfx_Begin();
    gfx_SetPalette(game_palette, sizeof(game_palette), 0);
    gfx_SetDrawBuffer();
    gfx_FillScreen(COLOR_BLACK);
    gfx_SwapDraw();
    gfx_FillScreen(COLOR_BLACK);
}

void ce_platform_end(void)
{
    gfx_End();
}

void ce_platform_clear(uint8_t color)
{
    gfx_FillScreen(color);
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

void ce_platform_present_logical(const uint8_t *logical_buffer)
{
    ce_platform_scale_logical(
        logical_buffer,
        &gfx_vbuffer[ZDOOM84_LOGICAL_OFFSET_Y][ZDOOM84_LOGICAL_OFFSET_X],
        320);
    gfx_SwapDraw();
}
