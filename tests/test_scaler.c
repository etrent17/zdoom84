#include "platform/ce_platform.h"
#include "platform/scaler.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define DISPLAY_WIDTH 320
#define DISPLAY_HEIGHT 240
#define BORDER_COLOR 0xEE

static uint8_t logical_buffer[ZDOOM84_LOGICAL_WIDTH * ZDOOM84_LOGICAL_HEIGHT];
static uint8_t display_buffer[DISPLAY_WIDTH * DISPLAY_HEIGHT];
static int failures;

static void check(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", name);
        failures += 1;
    }
}

static void test_scaling_pattern(void)
{
    int x;
    int y;
    int sx;
    int sy;
    const int offset_x = ZDOOM84_LOGICAL_OFFSET_X;
    const int offset_y = ZDOOM84_LOGICAL_OFFSET_Y;

    for (y = 0; y < ZDOOM84_LOGICAL_HEIGHT; ++y)
    {
        for (x = 0; x < ZDOOM84_LOGICAL_WIDTH; ++x)
        {
            logical_buffer[y * ZDOOM84_LOGICAL_WIDTH + x] =
                (uint8_t)((x + y * ZDOOM84_LOGICAL_WIDTH) % 251);
        }
    }

    memset(display_buffer, BORDER_COLOR, sizeof(display_buffer));
    ce_platform_scale_logical(
        logical_buffer,
        &display_buffer[offset_y * DISPLAY_WIDTH + offset_x],
        DISPLAY_WIDTH);

    for (y = 0; y < ZDOOM84_LOGICAL_HEIGHT; ++y)
    {
        for (x = 0; x < ZDOOM84_LOGICAL_WIDTH; ++x)
        {
            uint8_t expected =
                logical_buffer[y * ZDOOM84_LOGICAL_WIDTH + x];

            for (sy = 0; sy < ZDOOM84_LOGICAL_SCALE; ++sy)
            {
                for (sx = 0; sx < ZDOOM84_LOGICAL_SCALE; ++sx)
                {
                    int display_x = offset_x + x * ZDOOM84_LOGICAL_SCALE + sx;
                    int display_y = offset_y + y * ZDOOM84_LOGICAL_SCALE + sy;
                    uint8_t actual =
                        display_buffer[display_y * DISPLAY_WIDTH + display_x];

                    check(actual == expected,
                          "logical pixels expand to matching 3x3 blocks");
                }
            }
        }
    }

    for (y = 0; y < DISPLAY_HEIGHT; ++y)
    {
        for (x = 0; x < DISPLAY_WIDTH; ++x)
        {
            int inside = x >= offset_x &&
                         x < offset_x + ZDOOM84_LOGICAL_WIDTH *
                             ZDOOM84_LOGICAL_SCALE &&
                         y >= offset_y &&
                         y < offset_y + ZDOOM84_LOGICAL_HEIGHT *
                             ZDOOM84_LOGICAL_SCALE;

            if (!inside)
            {
                check(display_buffer[y * DISPLAY_WIDTH + x] == BORDER_COLOR,
                      "scaler leaves the display border untouched");
            }
        }
    }
}

static void test_source_is_unchanged(void)
{
    uint8_t before[ZDOOM84_LOGICAL_WIDTH * ZDOOM84_LOGICAL_HEIGHT];

    memcpy(before, logical_buffer, sizeof(before));
    ce_platform_scale_logical(logical_buffer, display_buffer, DISPLAY_WIDTH);
    check(memcmp(before, logical_buffer, sizeof(before)) == 0,
          "scaler treats the logical framebuffer as read-only");
}

int main(void)
{
    test_scaling_pattern();
    test_source_is_unchanged();

    if (failures != 0)
    {
        fprintf(stderr, "%d scaler test assertion(s) failed\n", failures);
        return 1;
    }

    puts("CE presentation scaler tests passed");
    return 0;
}
