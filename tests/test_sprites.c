#include "renderer/sprites.h"
#include <stdio.h>

static int failures;
static void check(int condition, const char *name) {
    if (!condition) { fprintf(stderr, "FAIL: %s\n", name); ++failures; }
}

int main(void) {
    static const uint16_t palette[] = {0, 1};
    static const uint8_t pixels[] = {0, 1, 1, 1};
    static const uint8_t bad_pixels[] = {0, 2, 1, 1};
    const sprite_bitmap bitmap = {2, 2, 2, pixels, palette, 4};
    const sprite_bitmap bad_index = {2, 2, 2, bad_pixels, palette, 4};
    const sprite_bitmap bad_size = {2, 2, 2, pixels, palette, 3};
    const sprite_frame frames[] = {{&bitmap, 2, 0}, {&bitmap, 3, 1}};
    const sprite_sequence directions[] = {{frames, 2}, {frames + 1, 1}};
    const sprite_animation animation = {directions, 2};
    const sprite_frame bad_frame[] = {{&bitmap, 0, 0}};
    const sprite_sequence bad_sequence = {bad_frame, 1};
    const sprite_animation bad_animation = {&bad_sequence, 1};
    int id;

    for (id = 0; id < SPRITE_COUNT; ++id) {
        const sprite_animation *asset = sprites_get_animation((sprite_id)id);
        check(sprites_valid_animation(asset), "generated asset and metadata validate");
        check(sprites_select_frame(asset, 100, 0) != 0, "generated frame selects");
        check(!sprites_pixel(sprites_get((sprite_id)id), -1, 0), "negative coordinate is transparent");
        check(!sprites_pixel(sprites_get((sprite_id)id), 8, 0), "out of bounds is transparent");
    }
    check(!sprites_get((sprite_id)-1) && !sprites_get_animation(SPRITE_COUNT), "invalid ID rejected");
    check(sprites_valid_bitmap(sprites_interface_title()) && sprites_valid_bitmap(sprites_interface_hud()), "interface art validates");
    check(sprites_select_frame(sprites_get_animation(SPRITE_ENEMY), 0, 0)->bitmap !=
          sprites_select_frame(sprites_get_animation(SPRITE_ENEMY), 8, 0)->bitmap,
          "enemy walk animation changes at tick boundary");
    check(sprites_select_frame(sprites_get_animation(SPRITE_ENEMY), 8, 1)->mirrored == 1,
          "enemy alternate direction is mirrored");
    check(sprites_valid_animation(&animation), "multi-frame directional metadata valid");
    check(sprites_select_frame(&animation, 0, 0) == &frames[0], "first frame begins at zero");
    check(sprites_select_frame(&animation, 1, 0) == &frames[0], "frame duration respected");
    check(sprites_select_frame(&animation, 2, 0) == &frames[1], "second frame begins at boundary");
    check(sprites_select_frame(&animation, 5, 0) == &frames[0], "animation loops");
    check(sprites_select_frame(&animation, 0, 1) == &frames[1], "direction selects sequence");
    check(!sprites_select_frame(&animation, 0, 2), "invalid direction rejected");
    check(!sprites_frame_pixel(&frames[0], 0, 0), "transparent pixel is skipped");
    check(sprites_frame_pixel(&frames[1], 0, 0), "mirror maps opposite pixel");
    check(!sprites_frame_pixel(&frames[1], 1, 0), "mirror preserves transparency");
    check(!sprites_frame_pixel(&frames[1], -1, 0), "mirror bounds checked");
    check(!sprites_valid_bitmap(&bad_index) && !sprites_pixel(&bad_index, 1, 0), "invalid palette index rejected");
    check(!sprites_valid_bitmap(&bad_size) && !sprites_pixel(&bad_size, 1, 1), "truncated bitmap rejected");
    check(!sprites_valid_animation(&bad_animation) && !sprites_select_frame(&bad_animation, 0, 0), "zero duration rejected");
    check(!sprites_valid_animation(0) && !sprites_pixel(0, 0, 0), "null rejected");
    if (failures) return 1;
    puts("sprite host tests passed");
    return 0;
}
