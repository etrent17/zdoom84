#include "renderer/renderer.h"
#include "platform/ce_platform.h"

#include <stdint.h>
#include <stdio.h>

static int failures;

static uint8_t pixel_at(int x, int y)
{
    return renderer_framebuffer()[y * ZDOOM84_LOGICAL_WIDTH + x];
}

static void check(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", name);
        failures += 1;
    }
}

static void check_frame(uint8_t expected, const char *name)
{
    int x;
    int y;

    for (y = 0; y < ZDOOM84_LOGICAL_HEIGHT; ++y)
    {
        for (x = 0; x < ZDOOM84_LOGICAL_WIDTH; ++x)
        {
            if (pixel_at(x, y) != expected)
            {
                fprintf(stderr, "FAIL: %s at (%d,%d)\n", name, x, y);
                failures += 1;
                return;
            }
        }
    }
}

static void test_clear_and_pixel(void)
{
    renderer_clear(3);
    check_frame(3, "clear fills the logical framebuffer");

    renderer_draw_pixel(4, 5, 9);
    check(pixel_at(4, 5) == 9, "pixel is drawn at logical coordinates");

    renderer_draw_pixel(-1, 5, 7);
    renderer_draw_pixel(96, 5, 7);
    renderer_draw_pixel(4, -1, 7);
    renderer_draw_pixel(4, 64, 7);
    check(pixel_at(4, 5) == 9, "out-of-bounds pixels are clipped");
}

static void test_horizontal_spans(void)
{
    renderer_clear(0);
    renderer_draw_hspan(5, 2, 10, 4);

    check(pixel_at(1, 10) == 0, "horizontal span leaves pixels before its start");
    check(pixel_at(2, 10) == 4, "horizontal span supports reversed endpoints");
    check(pixel_at(5, 10) == 4, "horizontal span includes both endpoints");
    check(pixel_at(6, 10) == 0, "horizontal span leaves pixels after its end");

    renderer_draw_hspan(-4, 2, 11, 6);
    check(pixel_at(0, 11) == 6, "horizontal span clips its left edge");
    check(pixel_at(2, 11) == 6, "horizontal span keeps its visible right edge");

    renderer_draw_hspan(3, 8, -1, 7);
    renderer_draw_hspan(3, 8, 64, 7);
    check(pixel_at(3, 0) == 0 && pixel_at(3, 63) == 0,
          "horizontal span clips invalid rows");
}

static void test_vertical_spans(void)
{
    renderer_clear(0);
    renderer_draw_vspan(12, 7, 3, 5);

    check(pixel_at(12, 2) == 0, "vertical span leaves pixels before its start");
    check(pixel_at(12, 3) == 5, "vertical span supports reversed endpoints");
    check(pixel_at(12, 7) == 5, "vertical span includes both endpoints");
    check(pixel_at(12, 8) == 0, "vertical span leaves pixels after its end");

    renderer_draw_vspan(13, -4, 2, 6);
    check(pixel_at(13, 0) == 6, "vertical span clips its top edge");
    check(pixel_at(13, 2) == 6, "vertical span keeps its visible bottom edge");
}

static void test_rectangles(void)
{
    renderer_clear(0);
    renderer_draw_rect(2, 3, 4, 3, 8);

    check(pixel_at(2, 3) == 8 && pixel_at(5, 5) == 8,
          "rectangle includes both corners");
    check(pixel_at(1, 3) == 0 && pixel_at(6, 5) == 0,
          "rectangle does not draw outside its bounds");

    renderer_clear(0);\n    renderer_draw_rect(-2, -1, 5, 4, 9);
    check(pixel_at(0, 0) == 9 && pixel_at(2, 2) == 9,
          "rectangle clips to the logical framebuffer");
    check(pixel_at(3, 3) == 0, "clipped rectangle does not overrun its bounds");

    renderer_clear(0);
    renderer_draw_rect(1, 1, 0, 4, 7);
    renderer_draw_rect(1, 1, 4, 0, 7);
    check_frame(0, "empty rectangles draw nothing");
}

static void test_lines(void)
{
    renderer_clear(0);
    renderer_draw_line(2, 8, 6, 8, 10);
    check(pixel_at(2, 8) == 10 && pixel_at(6, 8) == 10,
          "horizontal line includes endpoints");

    renderer_draw_line(9, 2, 9, 6, 11);
    check(pixel_at(9, 2) == 11 && pixel_at(9, 6) == 11,
          "vertical line includes endpoints");

    renderer_clear(0);
    renderer_draw_line(1, 1, 4, 4, 12);
    check(pixel_at(1, 1) == 12 && pixel_at(2, 2) == 12 &&
          pixel_at(3, 3) == 12 && pixel_at(4, 4) == 12,
          "diagonal line follows Bresenham pixels");

    renderer_draw_line(-5, 20, 2, 20, 13);
    check(pixel_at(0, 20) == 13 && pixel_at(2, 20) == 13,
          "line clips through the logical framebuffer");
}

static void test_scene(void)
{
    int x;
    int y;
    int has_sky = 0;
    int has_floor = 0;
    int has_geometry = 0;

    renderer_draw_test_scene(0);

    for (y = 0; y < ZDOOM84_LOGICAL_HEIGHT; ++y)
    {
        for (x = 0; x < ZDOOM84_LOGICAL_WIDTH; ++x)
        {
            uint8_t color = pixel_at(x, y);

            has_sky |= color == 255;
            has_floor |= color == 245;
            has_geometry |= color == 0;
        }
    }

    check(has_sky, "test scene contains sky pixels");
    check(has_floor, "test scene contains floor pixels");
    check(has_geometry, "test scene contains drawn geometry");
}

int main(void)
{
    test_clear_and_pixel();
    test_horizontal_spans();
    test_vertical_spans();
    test_rectangles();
    test_lines();
    test_scene();

    if (failures != 0)
    {
        fprintf(stderr, "%d renderer test group(s) failed\n", failures);
        return 1;
    }

    puts("renderer host tests passed");
    return 0;
}
