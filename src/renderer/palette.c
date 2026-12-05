#include "palette.h"
#include "world/collision.h"

/* GraphX uses 1:5:5:5 palette entries; use the same conversion as
 * gfx_RGBTo1555. The generated source palettes are ordinary RGB565. */
#define RGB(r,g,b) ((uint16_t)(((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3)))
const uint16_t game_palette[COLOR_COUNT] = {
    RGB(8,12,16), RGB(240,240,216), RGB(57,78,98), RGB(42,38,35),
    RGB(100,115,125), RGB(240,80,60), RGB(240,192,64), RGB(255,255,255),
    /* stone: near to far */
    RGB(154,137,113), RGB(126,113,97), RGB(99,91,81), RGB(75,72,67),
    /* blue metal */
    RGB(122,151,162), RGB(101,128,140), RGB(79,104,117), RGB(60,81,92),
    /* rusted panels */
    RGB(160,101,75), RGB(136,84,66), RGB(110,69,57), RGB(86,57,49),
    /* sprite outlines, light, red, grey, green, and gold */
    RGB(49,49,57), RGB(43,43,50), RGB(36,36,42), RGB(30,30,35),
    RGB(240,240,216), RGB(215,215,193), RGB(185,185,166), RGB(160,160,145),
    RGB(208,48,48), RGB(190,44,44), RGB(170,42,42), RGB(150,40,40),
    RGB(128,136,144), RGB(116,124,132), RGB(105,112,120), RGB(94,102,110),
    RGB(48,192,80), RGB(45,174,74), RGB(42,155,68), RGB(39,137,62),
    RGB(240,192,64), RGB(218,174,60), RGB(195,155,56), RGB(174,138,52)
};

static unsigned shade(int32_t depth)
{
    if (depth < 2 * COLLISION_UNITS_PER_TILE) return 0;
    if (depth < 4 * COLLISION_UNITS_PER_TILE) return 1;
    if (depth < 7 * COLLISION_UNITS_PER_TILE) return 2;
    return 3;
}

uint8_t palette_wall_color(uint8_t tile, int x, int y, int side, int32_t depth)
{
    /* Existing maps contain one wall ID. Use stable wall regions until
     * authored material IDs are available; explicit IDs 2 and 3 override. */
    unsigned material = tile >= 2 && tile <= 3 ? tile - 1u :
        ((unsigned)(x / 4 + y / 4) % COLOR_WALL_MATERIALS);
    unsigned band = shade(depth);
    if (side && band < COLOR_SHADE_LEVELS - 1) ++band;
    return (uint8_t)(COLOR_WALL_BASE + material * COLOR_SHADE_LEVELS + band);
}

uint8_t palette_sprite_color(uint16_t rgb565, int32_t depth)
{
    static const uint16_t anchors[COLOR_SPRITE_GROUPS] = {
        0x2105, 0xf79b, 0xd186, 0x8452, 0x360a, 0xf608
    };
    int r = (rgb565 >> 11) & 31, g = (rgb565 >> 5) & 63, b = rgb565 & 31;
    unsigned i, best = 0;
    unsigned long best_distance = ~0ul;
    for (i = 0; i < COLOR_SPRITE_GROUPS; ++i) {
        int dr = r - ((anchors[i] >> 11) & 31);
        int dg = (g - ((anchors[i] >> 5) & 63)) / 2;
        int db = b - (anchors[i] & 31);
        unsigned long distance = (unsigned long)(dr * dr + dg * dg + db * db);
        if (distance < best_distance) { best_distance = distance; best = i; }
    }
    return (uint8_t)(COLOR_SPRITE_BASE + best * COLOR_SHADE_LEVELS + shade(depth));
}
