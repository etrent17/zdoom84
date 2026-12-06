#include "renderer.h"

#include "platform/ce_platform.h"

#include <string.h>

static uint8_t logical_buffer[
    ZDOOM84_LOGICAL_WIDTH * ZDOOM84_LOGICAL_HEIGHT];

static int clamp_int(int value, int minimum, int maximum)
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

static int absolute_int(int value)
{
    return value < 0 ? -value : value;
}

const uint8_t *renderer_framebuffer(void)
{
    return logical_buffer;
}

void renderer_clear(uint8_t color)
{
    memset(logical_buffer, color, sizeof(logical_buffer));
}

void renderer_clear_sky_floor(int sky_height, uint8_t sky_color, uint8_t floor_color)
{
    int row;

    sky_height = clamp_int(sky_height, 0, ZDOOM84_LOGICAL_HEIGHT);
    for (row = 0; row < sky_height; ++row)
    {
        memset(&logical_buffer[row * ZDOOM84_LOGICAL_WIDTH],
               sky_color, ZDOOM84_LOGICAL_WIDTH);
    }
    for (; row < ZDOOM84_LOGICAL_HEIGHT; ++row)
    {
        memset(&logical_buffer[row * ZDOOM84_LOGICAL_WIDTH],
               floor_color, ZDOOM84_LOGICAL_WIDTH);
    }
}

void renderer_draw_pixel(int x, int y, uint8_t color)
{
    if (x >= 0 && x < ZDOOM84_LOGICAL_WIDTH &&
        y >= 0 && y < ZDOOM84_LOGICAL_HEIGHT)
    {
        logical_buffer[y * ZDOOM84_LOGICAL_WIDTH + x] = color;
    }
}

void renderer_draw_hspan(int x0, int x1, int y, uint8_t color)
{
    int left;
    int right;
    int x;

    if (y < 0 || y >= ZDOOM84_LOGICAL_HEIGHT)
    {
        return;
    }

    left = x0 < x1 ? x0 : x1;
    right = x0 < x1 ? x1 : x0;

    if (right < 0 || left >= ZDOOM84_LOGICAL_WIDTH)
    {
        return;
    }

    left = clamp_int(left, 0, ZDOOM84_LOGICAL_WIDTH - 1);
    right = clamp_int(right, 0, ZDOOM84_LOGICAL_WIDTH - 1);

    for (x = left; x <= right; ++x)
    {
        logical_buffer[y * ZDOOM84_LOGICAL_WIDTH + x] = color;
    }
}

void renderer_draw_vspan(int x, int y0, int y1, uint8_t color)
{
    int top;
    int bottom;

    if (x < 0 || x >= ZDOOM84_LOGICAL_WIDTH)
    {
        return;
    }

    top = y0 < y1 ? y0 : y1;
    bottom = y0 < y1 ? y1 : y0;

    if (bottom < 0 || top >= ZDOOM84_LOGICAL_HEIGHT)
    {
        return;
    }

    top = clamp_int(top, 0, ZDOOM84_LOGICAL_HEIGHT - 1);
    bottom = clamp_int(bottom, 0, ZDOOM84_LOGICAL_HEIGHT - 1);

    renderer_draw_vspan_unchecked(x, top, bottom, color);
}

void renderer_draw_vspan_unchecked(int x, int y0, int y1, uint8_t color)
{
    int y;

    for (y = y0; y <= y1; ++y)
    {
        logical_buffer[y * ZDOOM84_LOGICAL_WIDTH + x] = color;
    }
}

void renderer_draw_rect(int x, int y, int width, int height, uint8_t color)
{
    int right;
    int bottom;
    int row;

    if (width <= 0 || height <= 0)
    {
        return;
    }

    right = x + width - 1;
    bottom = y + height - 1;

    if (right < 0 || bottom < 0 ||
        x >= ZDOOM84_LOGICAL_WIDTH || y >= ZDOOM84_LOGICAL_HEIGHT)
    {
        return;
    }

    x = clamp_int(x, 0, ZDOOM84_LOGICAL_WIDTH - 1);
    y = clamp_int(y, 0, ZDOOM84_LOGICAL_HEIGHT - 1);
    right = clamp_int(right, 0, ZDOOM84_LOGICAL_WIDTH - 1);
    bottom = clamp_int(bottom, 0, ZDOOM84_LOGICAL_HEIGHT - 1);

    for (row = y; row <= bottom; ++row)
    {
        renderer_draw_hspan(x, right, row, color);
    }
}

void renderer_draw_line(int x0, int y0, int x1, int y1, uint8_t color)
{
    int dx = absolute_int(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -absolute_int(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    int twice_error;

    for (;;)
    {
        renderer_draw_pixel(x0, y0, color);

        if (x0 == x1 && y0 == y1)
        {
            break;
        }

        twice_error = 2 * error;

        if (twice_error >= dy)
        {
            error += dy;
            x0 += sx;
        }
        if (twice_error <= dx)
        {
            error += dx;
            y0 += sy;
        }
    }
}

void renderer_draw_test_scene(int camera_offset)
{
    int vanishing_x;
    int x;

    vanishing_x = clamp_int(48 + camera_offset, 8, 87);

    renderer_clear(255);
    renderer_draw_rect(0, 0, ZDOOM84_LOGICAL_WIDTH, 29, 255);
    renderer_draw_rect(0, 29, ZDOOM84_LOGICAL_WIDTH, 35, 245);

    renderer_draw_hspan(0, ZDOOM84_LOGICAL_WIDTH - 1, 29, 0);
    renderer_draw_line(vanishing_x, 29, 0, 63, 0);
    renderer_draw_line(vanishing_x, 29, 95, 63, 0);

    for (x = 0; x <= 95; x += 12)
    {
        renderer_draw_line(vanishing_x, 29, x, 63, 0);
    }

    renderer_draw_hspan(vanishing_x - 4, vanishing_x + 4, 34, 0);
    renderer_draw_hspan(vanishing_x - 9, vanishing_x + 9, 38, 0);
    renderer_draw_hspan(vanishing_x - 16, vanishing_x + 16, 44, 0);
    renderer_draw_hspan(vanishing_x - 27, vanishing_x + 27, 52, 0);
    renderer_draw_hspan(vanishing_x - 45, vanishing_x + 45, 62, 0);

    renderer_draw_vspan(8, 24, 42, 0);
    renderer_draw_vspan(87, 24, 42, 0);

    renderer_draw_hspan(vanishing_x - 2, vanishing_x + 2, 28, 0);
    renderer_draw_vspan(vanishing_x, 26, 30, 0);
}
