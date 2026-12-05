#ifndef ZDOOM84_RENDERER_SPRITES_H
#define ZDOOM84_RENDERER_SPRITES_H

#include <stdbool.h>
#include <stdint.h>
#include "../world/objects.h"

typedef enum {
    SPRITE_ENEMY = 0, SPRITE_PICKUP, SPRITE_PROJECTILE,
    SPRITE_WEAPON, SPRITE_IMPACT, SPRITE_COUNT
} sprite_id;

/* Pixel index 0 is transparent. The palette is RGB565; the world renderer
 * currently uses an object color for all nontransparent pixels. */
typedef struct {
    uint8_t width, height;
    uint16_t palette_size;
    const uint8_t *pixels;
    const uint16_t *palette;
    uint16_t pixel_count;
} sprite_bitmap;

typedef struct {
    const sprite_bitmap *bitmap;
    uint16_t duration_ticks;
    uint8_t mirrored;
} sprite_frame;

typedef struct {
    const sprite_frame *frames;
    uint8_t frame_count;
} sprite_sequence;

typedef struct {
    const sprite_sequence *directions;
    uint8_t direction_count;
} sprite_animation;

bool sprites_valid_bitmap(const sprite_bitmap *sprite);
bool sprites_valid_animation(const sprite_animation *animation);
const sprite_animation *sprites_get_animation(sprite_id id);
const sprite_frame *sprites_select_frame(const sprite_animation *animation,
                                         uint32_t tick, uint8_t direction);
const sprite_bitmap *sprites_get(sprite_id id);
const sprite_bitmap *sprites_interface_title(void);
const sprite_bitmap *sprites_interface_hud(void);
int sprites_pixel(const sprite_bitmap *sprite, int x, int y);
int sprites_frame_pixel(const sprite_frame *frame, int x, int y);

typedef struct {
    int enemy_id;
    int32_t x;
    int32_t y;
    enemy_state_t state;
} rendered_enemy_sprite_t;

int sprites_collect_visible_enemies(const game_object_t *enemies,
                                    int enemy_count,
                                    rendered_enemy_sprite_t *out_sprites,
                                    int max_sprites);
#endif
