#include "ce_platform.h"

#include <graphx.h>
#include <string.h>
#include <ti/getcsc.h>

static uint8_t logical_buffer[ZDOOM84_LOGICAL_WIDTH * ZDOOM84_LOGICAL_HEIGHT];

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

void ce_platform_logical_clear(uint8_t color)
{
    memset(logical_buffer, color, sizeof(logical_buffer));
}

void ce_platform_logical_set_pixel(int x, int y, uint8_t color)
{
    if (x >= 0 && x < ZDOOM84_LOGICAL_WIDTH && y >= 0 && y < ZDOOM84_LOGICAL_HEIGHT)
    {
        logical_buffer[y * ZDOOM84_LOGICAL_WIDTH + x] = color;
    }
}

void ce_platform_logical_fill_rect(int x, int y, int width, int height, uint8_t color)
{
    int row;
    int column;

    for (row = y; row < y + height; ++row)
    {
        for (column = x; column < x + width; ++column)
        {
            ce_platform_logical_set_pixel(column, row, color);
        }
    }
}

void ce_platform_logical_present(void)
{
    int logical_y;
    int logical_x;

    for (logical_y = 0; logical_y < ZDOOM84_LOGICAL_HEIGHT; ++logical_y)
    {
        uint8_t *screen_row = &gfx_vbuffer[
            ZDOOM84_LOGICAL_OFFSET_Y + logical_y * ZDOOM84_LOGICAL_SCALE]
            [ZDOOM84_LOGICAL_OFFSET_X];
        const uint8_t *logical_row = &logical_buffer[
            logical_y * ZDOOM84_LOGICAL_WIDTH];

        /* Expand each logical pixel horizontally to three screen pixels. */
        for (logical_x = 0; logical_x < ZDOOM84_LOGICAL_WIDTH; ++logical_x)
        {
            uint8_t color = logical_row[logical_x];
            screen_row[logical_x * 3] = color;
            screen_row[logical_x * 3 + 1] = color;
            screen_row[logical_x * 3 + 2] = color;
        }

        /* Duplicate the expanded row vertically. */
        memcpy(screen_row + 320, screen_row, 288);
        memcpy(screen_row + 640, screen_row, 288);
    }

    gfx_SwapDraw();
}
