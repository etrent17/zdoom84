/*
 * Exhaustive host-side renderer tests.
 *
 * These tests only run on the host. The reference model buffers below exist
 * purely inside this test binary and never reach the CE build, so they do not
 * change the renderer's 96x64 framebuffer or the CE RAM footprint.
 *
 * Coverage:
 *   - compile-time resolution / presentation-geometry assertions
 *   - framebuffer identity and read-only contract
 *   - every primitive compared against an independent reference model over
 *     a sweep that reaches well past all four framebuffer edges
 *   - line invariants (endpoints, connectivity, bounding box, clipping
 *     equivalence against a larger virtual canvas)
 *   - test scene: clamping, palette, determinism and golden checksums
 */

#include "renderer/renderer.h"
#include "platform/ce_platform.h"

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define W ZDOOM84_LOGICAL_WIDTH
#define H ZDOOM84_LOGICAL_HEIGHT
#define FRAME_BYTES (W * H)

/* ------------------------------------------------------------------ */
/* Compile-time resolution and memory contract (C99-compatible)        */
/* ------------------------------------------------------------------ */

#define STATIC_ASSERT(cond, name) typedef char static_assert_##name[(cond) ? 1 : -1]

STATIC_ASSERT(W == 96, logical_width_is_96);
STATIC_ASSERT(H == 64, logical_height_is_64);
STATIC_ASSERT(FRAME_BYTES == 6144, framebuffer_is_6144_bytes);
STATIC_ASSERT(sizeof(uint8_t) == 1, pixels_are_one_byte);
STATIC_ASSERT(ZDOOM84_LOGICAL_SCALE == 2, default_scale_is_2);
/* The scaled image must fit the 320x240 CE LCD ... */
STATIC_ASSERT(W * ZDOOM84_LOGICAL_SCALE <= 320, scaled_width_fits_lcd);
STATIC_ASSERT(H * ZDOOM84_LOGICAL_SCALE <= 240, scaled_height_fits_lcd);
STATIC_ASSERT(ZDOOM84_LOGICAL_OFFSET_X >= 0, offset_x_non_negative);
STATIC_ASSERT(ZDOOM84_LOGICAL_OFFSET_Y >= 0, offset_y_non_negative);
STATIC_ASSERT(ZDOOM84_LOGICAL_OFFSET_X + W * ZDOOM84_LOGICAL_SCALE <= 320,
              presented_right_edge_fits_lcd);
STATIC_ASSERT(ZDOOM84_LOGICAL_OFFSET_Y + H * ZDOOM84_LOGICAL_SCALE <= 240,
              presented_bottom_edge_fits_lcd);
/* ... and be centred on it. */
STATIC_ASSERT(ZDOOM84_LOGICAL_OFFSET_X * 2 + W * ZDOOM84_LOGICAL_SCALE == 320,
              presentation_centred_horizontally);
STATIC_ASSERT(ZDOOM84_LOGICAL_OFFSET_Y * 2 + H * ZDOOM84_LOGICAL_SCALE == 240,
              presentation_centred_vertically);
/* The logical frame is far smaller than a 320x240 software backbuffer. */
STATIC_ASSERT(FRAME_BYTES * 12 < 320 * 240, logical_frame_is_not_a_backbuffer);
/* Index arithmetic stays inside a 24-bit CE int. */
STATIC_ASSERT(FRAME_BYTES < (1 << 23), frame_index_fits_ce_int);

/* ------------------------------------------------------------------ */
/* Helpers                                                             */
/* ------------------------------------------------------------------ */

static long failures;
static long checks_run;

static void check(int condition, const char *name)
{
    checks_run += 1;
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", name);
        failures += 1;
    }
}

/* Reference model: a plain host-only copy of the expected frame. */
static uint8_t model[FRAME_BYTES];

static int min_int(int a, int b) { return a < b ? a : b; }
static int max_int(int a, int b) { return a > b ? a : b; }
static int abs_int(int v) { return v < 0 ? -v : v; }

static void model_clear(uint8_t color)
{
    int i;
    for (i = 0; i < FRAME_BYTES; ++i)
    {
        model[i] = color;
    }
}

static void model_pixel(int x, int y, uint8_t color)
{
    if (x >= 0 && x < W && y >= 0 && y < H)
    {
        model[y * W + x] = color;
    }
}

static void model_hspan(int x0, int x1, int y, uint8_t color)
{
    int x;
    for (x = min_int(x0, x1); x <= max_int(x0, x1); ++x)
    {
        model_pixel(x, y, color);
    }
}

static void model_vspan(int x, int y0, int y1, uint8_t color)
{
    int y;
    for (y = min_int(y0, y1); y <= max_int(y0, y1); ++y)
    {
        model_pixel(x, y, color);
    }
}

static void model_rect(int x, int y, int w, int h, uint8_t color)
{
    int px;
    int py;
    for (py = y; py < y + h; ++py)
    {
        for (px = x; px < x + w; ++px)
        {
            model_pixel(px, py, color);
        }
    }
}

static int frame_matches_model(void)
{
    return memcmp(renderer_framebuffer(), model, FRAME_BYTES) == 0;
}

static void reset_both(uint8_t color)
{
    renderer_clear(color);
    model_clear(color);
}

static int frame_is_uniform(uint8_t color)
{
    int i;
    const uint8_t *fb = renderer_framebuffer();
    for (i = 0; i < FRAME_BYTES; ++i)
    {
        if (fb[i] != color)
        {
            return 0;
        }
    }
    return 1;
}

static int count_pixels(uint8_t color)
{
    int i;
    int n = 0;
    const uint8_t *fb = renderer_framebuffer();
    for (i = 0; i < FRAME_BYTES; ++i)
    {
        n += fb[i] == color;
    }
    return n;
}

static uint32_t fnv1a(const uint8_t *data, int length)
{
    uint32_t hash = 2166136261u;
    int i;
    for (i = 0; i < length; ++i)
    {
        hash ^= data[i];
        hash *= 16777619u;
    }
    return hash;
}

/* ------------------------------------------------------------------ */
/* Framebuffer identity and clear                                      */
/* ------------------------------------------------------------------ */

static void test_framebuffer_identity(void)
{
    const uint8_t *first = renderer_framebuffer();
    int color;

    check(first != NULL, "framebuffer pointer is non-null");

    renderer_clear(1);
    renderer_draw_pixel(0, 0, 2);
    renderer_draw_hspan(0, 95, 3, 4);
    renderer_draw_rect(5, 5, 10, 10, 6);
    renderer_draw_line(0, 0, 95, 63, 7);
    renderer_draw_test_scene(0);
    check(renderer_framebuffer() == first,
          "framebuffer pointer is stable across every primitive");

    /* Every colour value round-trips through clear. */
    for (color = 0; color < 256; ++color)
    {
        renderer_clear((uint8_t)color);
        check(frame_is_uniform((uint8_t)color), "clear fills with every colour");
    }
}

static void test_pixel_sweep(void)
{
    int x;
    int y;

    /* Every position from 3 beyond each edge, including the four corners. */
    for (y = -3; y < H + 3; ++y)
    {
        for (x = -3; x < W + 3; ++x)
        {
            reset_both(0x11);
            renderer_draw_pixel(x, y, 0xEE);
            model_pixel(x, y, 0xEE);
            if (!frame_matches_model())
            {
                fprintf(stderr, "FAIL: pixel sweep at (%d,%d)\n", x, y);
                failures += 1;
                return;
            }
        }
    }
    checks_run += 1;

    /* Exactly one pixel changes for in-bounds writes; none for outside. */
    reset_both(0);
    renderer_draw_pixel(0, 0, 9);
    renderer_draw_pixel(W - 1, 0, 9);
    renderer_draw_pixel(0, H - 1, 9);
    renderer_draw_pixel(W - 1, H - 1, 9);
    check(count_pixels(9) == 4, "all four corner pixels are writable");

    renderer_clear(0);
    renderer_draw_pixel(INT_MIN, 0, 9);
    renderer_draw_pixel(INT_MAX, 0, 9);
    renderer_draw_pixel(0, INT_MIN, 9);
    renderer_draw_pixel(0, INT_MAX, 9);
    renderer_draw_pixel(INT_MIN, INT_MIN, 9);
    renderer_draw_pixel(INT_MAX, INT_MAX, 9);
    check(frame_is_uniform(0), "extreme-coordinate pixels are clipped");

    /* Row-major layout: neighbours are distinct framebuffer bytes. */
    renderer_clear(0);
    renderer_draw_pixel(W - 1, 0, 1);
    check(renderer_framebuffer()[W - 1] == 1, "last pixel of row 0 is index 95");
    renderer_draw_pixel(0, 1, 2);
    check(renderer_framebuffer()[W] == 2, "first pixel of row 1 is index 96");
    renderer_draw_pixel(W - 1, H - 1, 3);
    check(renderer_framebuffer()[FRAME_BYTES - 1] == 3,
          "bottom-right pixel is the final framebuffer byte");
}

/* ------------------------------------------------------------------ */
/* Spans                                                               */
/* ------------------------------------------------------------------ */

static void test_hspan_sweep(void)
{
    int x0;
    int x1;
    int y;

    for (y = -2; y < H + 2; ++y)
    {
        for (x0 = -4; x0 < W + 4; ++x0)
        {
            for (x1 = -4; x1 < W + 4; ++x1)
            {
                reset_both(0);
                renderer_draw_hspan(x0, x1, y, 0xA5);
                model_hspan(x0, x1, y, 0xA5);
                if (!frame_matches_model())
                {
                    fprintf(stderr, "FAIL: hspan sweep (%d,%d,%d)\n", x0, x1, y);
                    failures += 1;
                    return;
                }
            }
        }
    }
    checks_run += 1;

    renderer_clear(0);
    renderer_draw_hspan(INT_MIN, INT_MAX, 10, 5);
    {
        int n = count_pixels(5);
        check(n == W, "full-range hspan fills exactly one row");
    }

    renderer_clear(0);
    renderer_draw_hspan(INT_MIN, -1, 10, 5);
    renderer_draw_hspan(W, INT_MAX, 10, 5);
    check(frame_is_uniform(0), "hspans fully outside left/right draw nothing");

    renderer_clear(0);
    renderer_draw_hspan(7, 7, 7, 5);
    check(count_pixels(5) == 1, "single-pixel hspan draws exactly one pixel");
}

static void test_vspan_sweep(void)
{
    int x;
    int y0;
    int y1;

    for (x = -2; x < W + 2; ++x)
    {
        for (y0 = -4; y0 < H + 4; ++y0)
        {
            for (y1 = -4; y1 < H + 4; ++y1)
            {
                reset_both(0);
                renderer_draw_vspan(x, y0, y1, 0x5A);
                model_vspan(x, y0, y1, 0x5A);
                if (!frame_matches_model())
                {
                    fprintf(stderr, "FAIL: vspan sweep (%d,%d,%d)\n", x, y0, y1);
                    failures += 1;
                    return;
                }
            }
        }
    }
    checks_run += 1;

    renderer_clear(0);
    renderer_draw_vspan(10, INT_MIN, INT_MAX, 5);
    check(count_pixels(5) == H, "full-range vspan fills exactly one column");

    renderer_clear(0);
    renderer_draw_vspan(10, INT_MIN, -1, 5);
    renderer_draw_vspan(10, H, INT_MAX, 5);
    check(frame_is_uniform(0), "vspans fully above/below draw nothing");
}

/* ------------------------------------------------------------------ */
/* Rectangles                                                          */
/* ------------------------------------------------------------------ */

static void test_rect_sweep(void)
{
    static const int sizes_w[] = {-5, -1, 0, 1, 2, 3, 7, 95, 96, 97, 200};
    static const int sizes_h[] = {-5, -1, 0, 1, 2, 3, 7, 63, 64, 65, 200};
    int x;
    int y;
    unsigned wi;
    unsigned hi;

    for (y = -4; y < H + 4; ++y)
    {
        for (x = -4; x < W + 4; ++x)
        {
            for (wi = 0; wi < sizeof(sizes_w) / sizeof(sizes_w[0]); ++wi)
            {
                for (hi = 0; hi < sizeof(sizes_h) / sizeof(sizes_h[0]); ++hi)
                {
                    reset_both(0);
                    renderer_draw_rect(x, y, sizes_w[wi], sizes_h[hi], 0xC3);
                    model_rect(x, y, sizes_w[wi], sizes_h[hi], 0xC3);
                    if (!frame_matches_model())
                    {
                        fprintf(stderr, "FAIL: rect sweep (%d,%d,%d,%d)\n",
                                x, y, sizes_w[wi], sizes_h[hi]);
                        failures += 1;
                        return;
                    }
                }
            }
        }
    }
    checks_run += 1;

    renderer_clear(0);
    renderer_draw_rect(0, 0, W, H, 8);
    check(frame_is_uniform(8), "full-frame rect covers the whole framebuffer");

    renderer_clear(0);
    renderer_draw_rect(-1000, -1000, 5000, 5000, 8);
    check(frame_is_uniform(8), "oversized rect is clipped to the framebuffer");

    renderer_clear(0);
    renderer_draw_rect(W - 1, H - 1, 50, 50, 8);
    check(count_pixels(8) == 1, "rect overlapping only the corner draws one pixel");

    renderer_clear(0);
    renderer_draw_rect(W, 0, 10, 10, 8);
    renderer_draw_rect(0, H, 10, 10, 8);
    renderer_draw_rect(-10, 0, 10, 10, 8);
    renderer_draw_rect(0, -10, 10, 10, 8);
    check(frame_is_uniform(0), "rects touching but outside each edge draw nothing");
}

/* ------------------------------------------------------------------ */
/* Lines                                                               */
/* ------------------------------------------------------------------ */

/* Virtual canvas large enough to hold a line before it is clipped. */
#define MARGIN 64
#define VW (W + 2 * MARGIN)
#define VH (H + 2 * MARGIN)

static uint8_t virtual_canvas[VW * VH];

static void virtual_line(int x0, int y0, int x1, int y1, uint8_t color)
{
    int dx = abs_int(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -abs_int(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    int twice;

    for (;;)
    {
        virtual_canvas[(y0 + MARGIN) * VW + (x0 + MARGIN)] = color;

        if (x0 == x1 && y0 == y1)
        {
            break;
        }

        twice = 2 * error;
        if (twice >= dy)
        {
            error += dy;
            x0 += sx;
        }
        if (twice <= dx)
        {
            error += dx;
            y0 += sy;
        }
    }
}

static int line_matches_cropped_canvas(void)
{
    int x;
    int y;
    const uint8_t *fb = renderer_framebuffer();

    for (y = 0; y < H; ++y)
    {
        for (x = 0; x < W; ++x)
        {
            if (fb[y * W + x] != virtual_canvas[(y + MARGIN) * VW + (x + MARGIN)])
            {
                return 0;
            }
        }
    }
    return 1;
}

static void test_line_invariants_in_bounds(void)
{
    static const int xs[] = {0, 1, 2, 47, 48, 93, 94, 95};
    static const int ys[] = {0, 1, 2, 31, 32, 61, 62, 63};
    unsigned ax;
    unsigned ay;
    unsigned bx;
    unsigned by;
    int bad = 0;

    for (ax = 0; ax < 8 && !bad; ++ax)
    for (ay = 0; ay < 8 && !bad; ++ay)
    for (bx = 0; bx < 8 && !bad; ++bx)
    for (by = 0; by < 8 && !bad; ++by)
    {
        int x0 = xs[ax];
        int y0 = ys[ay];
        int x1 = xs[bx];
        int y1 = ys[by];
        int expected_pixels = max_int(abs_int(x1 - x0), abs_int(y1 - y0)) + 1;
        int x;
        int y;
        int minx = W;
        int maxx = -1;
        int miny = H;
        int maxy = -1;
        const uint8_t *fb;

        renderer_clear(0);
        renderer_draw_line(x0, y0, x1, y1, 0x77);
        fb = renderer_framebuffer();

        for (y = 0; y < H; ++y)
        {
            for (x = 0; x < W; ++x)
            {
                if (fb[y * W + x] == 0x77)
                {
                    minx = min_int(minx, x);
                    maxx = max_int(maxx, x);
                    miny = min_int(miny, y);
                    maxy = max_int(maxy, y);
                }
            }
        }

        if (fb[y0 * W + x0] != 0x77 || fb[y1 * W + x1] != 0x77)
        {
            fprintf(stderr, "FAIL: line endpoints (%d,%d)-(%d,%d)\n", x0, y0, x1, y1);
            bad = 1;
        }
        else if (count_pixels(0x77) != expected_pixels)
        {
            fprintf(stderr, "FAIL: line pixel count (%d,%d)-(%d,%d): %d != %d\n",
                    x0, y0, x1, y1, count_pixels(0x77), expected_pixels);
            bad = 1;
        }
        else if (minx != min_int(x0, x1) || maxx != max_int(x0, x1) ||
                 miny != min_int(y0, y1) || maxy != max_int(y0, y1))
        {
            fprintf(stderr, "FAIL: line bounding box (%d,%d)-(%d,%d)\n", x0, y0, x1, y1);
            bad = 1;
        }
    }

    check(!bad, "in-bounds lines: endpoints, pixel count and bounding box");
}

static void test_line_degenerate_and_axis(void)
{
    int i;

    renderer_clear(0);
    renderer_draw_line(10, 10, 10, 10, 9);
    check(count_pixels(9) == 1 && renderer_framebuffer()[10 * W + 10] == 9,
          "zero-length line draws exactly its single pixel");

    renderer_clear(0);
    renderer_draw_line(0, 0, W - 1, 0, 9);
    check(count_pixels(9) == W, "full-width top-edge line covers one row");

    renderer_clear(0);
    renderer_draw_line(0, H - 1, W - 1, H - 1, 9);
    check(count_pixels(9) == W, "full-width bottom-edge line covers one row");

    renderer_clear(0);
    renderer_draw_line(0, 0, 0, H - 1, 9);
    check(count_pixels(9) == H, "full-height left-edge line covers one column");

    renderer_clear(0);
    renderer_draw_line(W - 1, H - 1, W - 1, 0, 9);
    check(count_pixels(9) == H, "reversed full-height right-edge line covers one column");

    renderer_clear(0);
    renderer_draw_line(0, 0, W - 1, H - 1, 9);
    check(renderer_framebuffer()[0] == 9 &&
          renderer_framebuffer()[FRAME_BYTES - 1] == 9,
          "corner-to-corner line includes both corners");

    renderer_clear(0);
    renderer_draw_line(0, H - 1, W - 1, 0, 9);
    check(renderer_framebuffer()[(H - 1) * W] == 9 &&
          renderer_framebuffer()[W - 1] == 9,
          "anti-diagonal corner-to-corner line includes both corners");

    /* A perfect 45-degree line touches exactly one pixel per row. */
    renderer_clear(0);
    renderer_draw_line(0, 0, H - 1, H - 1, 9);
    for (i = 0; i < H; ++i)
    {
        if (renderer_framebuffer()[i * W + i] != 9)
        {
            check(0, "45-degree line passes through every (i,i)");
            break;
        }
    }
    check(count_pixels(9) == H, "45-degree line has exactly one pixel per row");

    /* Reversed endpoints draw the same endpoints and pixel count. */
    renderer_clear(0);
    renderer_draw_line(3, 5, 60, 40, 9);
    {
        int forward = count_pixels(9);
        renderer_clear(0);
        renderer_draw_line(60, 40, 3, 5, 9);
        check(count_pixels(9) == forward, "reversed line has the same pixel count");
        check(renderer_framebuffer()[5 * W + 3] == 9 &&
              renderer_framebuffer()[40 * W + 60] == 9,
              "reversed line still includes both endpoints");
    }
}

static void test_line_clipping_equivalence(void)
{
    /* Endpoints that start, end or cross entirely outside the frame. */
    static const int xs[] = {-60, -20, -1, 0, 30, 95, 96, 130};
    static const int ys[] = {-60, -20, -1, 0, 20, 63, 64, 120};
    unsigned ax;
    unsigned ay;
    unsigned bx;
    unsigned by;
    int bad = 0;

    for (ax = 0; ax < 8 && !bad; ++ax)
    for (ay = 0; ay < 8 && !bad; ++ay)
    for (bx = 0; bx < 8 && !bad; ++bx)
    for (by = 0; by < 8 && !bad; ++by)
    {
        int x0 = xs[ax];
        int y0 = ys[ay];
        int x1 = xs[bx];
        int y1 = ys[by];

        memset(virtual_canvas, 0, sizeof(virtual_canvas));
        virtual_line(x0, y0, x1, y1, 0x42);

        renderer_clear(0);
        renderer_draw_line(x0, y0, x1, y1, 0x42);

        if (!line_matches_cropped_canvas())
        {
            fprintf(stderr, "FAIL: clipped line differs from cropped canvas "
                    "(%d,%d)-(%d,%d)\n", x0, y0, x1, y1);
            bad = 1;
        }
    }

    check(!bad, "clipped lines match the visible part of an unclipped line");
}

static void test_line_fully_outside(void)
{
    renderer_clear(0);
    renderer_draw_line(-50, -50, -1, -1, 9);
    renderer_draw_line(W, H, W + 50, H + 50, 9);
    renderer_draw_line(-50, 10, -1, 10, 9);
    renderer_draw_line(W, 10, W + 50, 10, 9);
    renderer_draw_line(10, -50, 10, -1, 9);
    renderer_draw_line(10, H, 10, H + 50, 9);
    check(frame_is_uniform(0), "lines fully outside every edge draw nothing");
}

/* ------------------------------------------------------------------ */
/* Cross-primitive consistency                                         */
/* ------------------------------------------------------------------ */

static void test_primitive_consistency(void)
{
    int y;
    int x;

    /* A rect equals the union of its hspans. */
    renderer_clear(0);
    renderer_draw_rect(10, 12, 20, 9, 5);
    model_clear(0);
    for (y = 12; y < 21; ++y)
    {
        model_hspan(10, 29, y, 5);
    }
    check(frame_matches_model(), "rect equals the union of its hspans");

    /* A rect equals the union of its vspans. */
    renderer_clear(0);
    renderer_draw_rect(10, 12, 20, 9, 5);
    model_clear(0);
    for (x = 10; x < 30; ++x)
    {
        model_vspan(x, 12, 20, 5);
    }
    check(frame_matches_model(), "rect equals the union of its vspans");

    /* Axis-aligned lines match the equivalent spans. */
    renderer_clear(0);
    renderer_draw_line(4, 9, 80, 9, 6);
    model_clear(0);
    model_hspan(4, 80, 9, 6);
    check(frame_matches_model(), "horizontal line equals an hspan");

    renderer_clear(0);
    renderer_draw_line(9, 3, 9, 60, 6);
    model_clear(0);
    model_vspan(9, 3, 60, 6);
    check(frame_matches_model(), "vertical line equals a vspan");

    /* Later draws overwrite earlier ones; colour 0 is a real colour. */
    renderer_clear(7);
    renderer_draw_rect(0, 0, 10, 10, 0);
    check(renderer_framebuffer()[0] == 0 && renderer_framebuffer()[10] == 7,
          "colour 0 is drawn as a real colour, not treated as transparent");
}

/* ------------------------------------------------------------------ */
/* Test scene                                                          */
/* ------------------------------------------------------------------ */

static uint32_t scene_hash(int offset)
{
    renderer_draw_test_scene(offset);
    return fnv1a(renderer_framebuffer(), FRAME_BYTES);
}

static void test_scene_properties(void)
{
    int offset;
    int x;
    int y;
    const uint8_t *fb;

    /* Palette, horizon, corners and fixed geometry hold at every offset. */
    for (offset = -60; offset <= 60; ++offset)
    {
        int vx = 48 + offset;
        int clamped_vx = vx < 8 ? 8 : (vx > 87 ? 87 : vx);
        int bad = 0;

        renderer_draw_test_scene(offset);
        fb = renderer_framebuffer();

        for (y = 0; y < H && !bad; ++y)
        {
            for (x = 0; x < W; ++x)
            {
                uint8_t c = fb[y * W + x];
                if (c != 0 && c != 245 && c != 255)
                {
                    bad = 1;
                    break;
                }
            }
        }
        check(!bad, "scene uses only colours 0, 245 and 255");

        for (x = 0; x < W; ++x)
        {
            if (fb[29 * W + x] != 0)
            {
                bad = 1;
            }
        }
        check(!bad, "scene horizon row is solid at every offset");

        check(fb[0] == 255 && fb[W - 1] == 255,
              "scene top corners are sky");
        check(fb[28 * W + clamped_vx] == 0 && fb[26 * W + clamped_vx] == 0 &&
              fb[30 * W + clamped_vx] == 0,
              "scene vanishing marker follows the clamped vanishing point");
        check(fb[24 * W + 8] == 0 && fb[42 * W + 8] == 0 &&
              fb[24 * W + 87] == 0 && fb[42 * W + 87] == 0,
              "scene fixed side posts are present at every offset");
        check(count_pixels(0) > W, "scene draws geometry beyond the horizon");
    }
}

static void test_scene_clamping_and_determinism(void)
{
    int offset;

    /* Camera offsets clamp to [-40, +39] (vanishing x in [8, 87]). */
    check(scene_hash(-40) == scene_hash(-41), "offset -41 clamps to -40");
    check(scene_hash(-40) == scene_hash(-1000), "offset -1000 clamps to -40");
    check(scene_hash(-40) == scene_hash(-(INT_MAX - 48)),
          "most negative safe offset clamps to -40");
    check(scene_hash(39) == scene_hash(40), "offset 40 clamps to 39");
    check(scene_hash(39) == scene_hash(1000), "offset 1000 clamps to 39");
    check(scene_hash(39) == scene_hash(INT_MAX - 48),
          "largest safe offset clamps to 39");

    /* Inside the range every offset gives a distinct frame. */
    {
        uint32_t previous = scene_hash(-40);
        int distinct = 1;
        for (offset = -39; offset <= 39; ++offset)
        {
            uint32_t current = scene_hash(offset);
            if (current == previous)
            {
                distinct = 0;
            }
            previous = current;
        }
        check(distinct, "adjacent in-range camera offsets render different frames");
    }

    /* Drawing is deterministic and independent of prior framebuffer state. */
    for (offset = -45; offset <= 45; offset += 9)
    {
        uint32_t clean;
        uint32_t dirty;

        renderer_clear(0);
        clean = scene_hash(offset);

        renderer_clear(123);
        renderer_draw_rect(0, 0, W, H, 77);
        dirty = scene_hash(offset);

        check(clean == dirty, "scene output does not depend on prior frame contents");
        check(scene_hash(offset) == clean, "scene is idempotent when redrawn");
    }
}

static void test_scene_golden_checksums(void)
{
    /*
     * FNV-1a checksums of the full 96x64 frame. If the test scene is changed
     * on purpose, regenerate these values; an unexpected change here means
     * rendering output regressed.
     */
    check(scene_hash(-40) == 0x8fbf620fu, "golden checksum at offset -40");
    check(scene_hash(0) == 0x6017301cu, "golden checksum at offset 0");
    check(scene_hash(39) == 0x3b55c079u, "golden checksum at offset 39");

    /* The checksum covers exactly 6,144 bytes: one logical frame. */
    check(FRAME_BYTES == 6144, "golden checksum covers one 96x64 frame");
}

/* ------------------------------------------------------------------ */

int main(void)
{
    test_framebuffer_identity();
    test_pixel_sweep();
    test_hspan_sweep();
    test_vspan_sweep();
    test_rect_sweep();
    test_line_invariants_in_bounds();
    test_line_degenerate_and_axis();
    test_line_clipping_equivalence();
    test_line_fully_outside();
    test_primitive_consistency();
    test_scene_properties();
    test_scene_clamping_and_determinism();
    test_scene_golden_checksums();

    if (failures != 0)
    {
        fprintf(stderr, "%ld of %ld exhaustive renderer check(s) failed\n",
                failures, checks_run);
        return 1;
    }

    printf("renderer exhaustive host tests passed (%ld checks)\n", checks_run);
    return 0;
}
