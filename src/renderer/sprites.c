#include "sprites.h"
#include "assets/generated/scout_idle.h"
#include "assets/generated/medkit.h"
#include "assets/generated/projectile.h"
#include "assets/generated/weapon.h"
#include "assets/generated/impact.h"
#include "assets/generated/scout_walk.h"
#include "assets/generated/interface_title.h"
#include "assets/generated/interface_hud.h"

#define BITMAP(name) { name##_WIDTH, name##_HEIGHT, name##_PALETTE_SIZE, \
    name##_pixels, name##_palette, sizeof(name##_pixels) }
static const sprite_bitmap bitmaps[SPRITE_COUNT] = {
    BITMAP(scout_idle), BITMAP(medkit), BITMAP(projectile),
    BITMAP(weapon), BITMAP(impact)
};
static const sprite_bitmap walk = BITMAP(scout_walk);
static const sprite_bitmap interface_title_bitmap = BITMAP(interface_title);
static const sprite_bitmap interface_hud_bitmap = BITMAP(interface_hud);
const sprite_bitmap *sprites_interface_title(void) { return &interface_title_bitmap; }
const sprite_bitmap *sprites_interface_hud(void) { return &interface_hud_bitmap; }
#define FRAME(n) { &bitmaps[n], 1, 0 }
static const sprite_frame frames[SPRITE_COUNT] = {
    FRAME(SPRITE_ENEMY), FRAME(SPRITE_PICKUP), FRAME(SPRITE_PROJECTILE),
    FRAME(SPRITE_WEAPON), FRAME(SPRITE_IMPACT)
};
static const sprite_frame enemy_walk_frames[] = {
    {&bitmaps[SPRITE_ENEMY], 8, 0}, {&walk, 8, 0}
};
static const sprite_frame enemy_walk_mirrored[] = {
    {&bitmaps[SPRITE_ENEMY], 8, 1}, {&walk, 8, 1}
};
static const sprite_sequence enemy_directions[] = {
    {enemy_walk_frames, 2}, {enemy_walk_mirrored, 2}
};
#define SEQUENCE(n) { &frames[n], 1 }
static const sprite_sequence sequences[SPRITE_COUNT] = {
    SEQUENCE(SPRITE_ENEMY), SEQUENCE(SPRITE_PICKUP), SEQUENCE(SPRITE_PROJECTILE),
    SEQUENCE(SPRITE_WEAPON), SEQUENCE(SPRITE_IMPACT)
};
#define ANIMATION(n) { &sequences[n], 1 }
static const sprite_animation animations[SPRITE_COUNT] = {
    {enemy_directions, 2}, ANIMATION(SPRITE_PICKUP), ANIMATION(SPRITE_PROJECTILE),
    ANIMATION(SPRITE_WEAPON), ANIMATION(SPRITE_IMPACT)
};

bool sprites_valid_bitmap(const sprite_bitmap *sprite)
{
    uint16_t i;
    if (!sprite || !sprite->pixels || !sprite->palette || !sprite->width ||
        !sprite->height || !sprite->palette_size ||
        (uint32_t)sprite->width * sprite->height != sprite->pixel_count)
        return false;
    for (i = 0; i < sprite->pixel_count; ++i)
        if (sprite->pixels[i] >= sprite->palette_size) return false;
    return true;
}

bool sprites_valid_animation(const sprite_animation *animation)
{
    unsigned d, f;
    if (!animation || !animation->directions || !animation->direction_count)
        return false;
    for (d = 0; d < animation->direction_count; ++d) {
        const sprite_sequence *sequence = &animation->directions[d];
        if (!sequence->frames || !sequence->frame_count) return false;
        for (f = 0; f < sequence->frame_count; ++f) {
            const sprite_frame *frame = &sequence->frames[f];
            if (!frame->duration_ticks || frame->mirrored > 1 ||
                !sprites_valid_bitmap(frame->bitmap)) return false;
        }
    }
    return true;
}

const sprite_animation *sprites_get_animation(sprite_id id)
{
    return (unsigned)id < SPRITE_COUNT ? &animations[id] : 0;
}

const sprite_frame *sprites_select_frame(const sprite_animation *animation,
                                         uint32_t tick, uint8_t direction)
{
    const sprite_sequence *sequence;
    uint32_t total = 0;
    unsigned i;
    if (!animation || !animation->directions || !animation->direction_count ||
        direction >= animation->direction_count) return 0;
    sequence = &animation->directions[direction];
    if (!sequence->frames || !sequence->frame_count) return 0;
    for (i = 0; i < sequence->frame_count; ++i) {
        if (!sequence->frames[i].bitmap || !sequence->frames[i].duration_ticks ||
            sequence->frames[i].mirrored > 1) return 0;
        total += sequence->frames[i].duration_ticks;
    }
    tick %= total;
    for (i = 0; i < sequence->frame_count; ++i) {
        if (tick < sequence->frames[i].duration_ticks) return &sequence->frames[i];
        tick -= sequence->frames[i].duration_ticks;
    }
    return 0;
}

const sprite_bitmap *sprites_get(sprite_id id)
{
    return (unsigned)id < SPRITE_COUNT ? &bitmaps[id] : 0;
}

int sprites_pixel(const sprite_bitmap *sprite, int x, int y)
{
    uint16_t offset;
    if (!sprite || !sprite->pixels || !sprite->palette || !sprite->palette_size ||
        x < 0 || y < 0 || x >= sprite->width || y >= sprite->height) return 0;
    offset = (uint16_t)((uint16_t)y * sprite->width + x);
    if (offset >= sprite->pixel_count || sprite->pixels[offset] >= sprite->palette_size)
        return 0;
    return sprite->pixels[offset] != 0;
}

int sprites_frame_pixel(const sprite_frame *frame, int x, int y)
{
    return sprites_frame_index(frame, x, y) != 0;
}

uint8_t sprites_frame_index(const sprite_frame *frame, int x, int y)
{
    uint16_t offset;
    if (!frame || !frame->bitmap || frame->mirrored > 1) return 0;
    if (x < 0 || x >= frame->bitmap->width) return 0;
    if (frame->mirrored) x = frame->bitmap->width - 1 - x;
    if (!sprites_pixel(frame->bitmap, x, y)) return 0;
    offset = (uint16_t)((uint16_t)y * frame->bitmap->width + x);
    return frame->bitmap->pixels[offset];
}

int sprites_collect_visible_enemies(const game_object_t *enemies,
                                    int enemy_count,
                                    rendered_enemy_sprite_t *out_sprites,
                                    int max_sprites) {
    int count = 0;

    if (enemies == 0 || enemy_count <= 0) {
        return 0;
    }

    for (int i = 0; i < enemy_count; ++i) {
        if (!objects_should_render_enemy(&enemies[i])) {
            continue;
        }

        if (out_sprites != 0 && count < max_sprites) {
            out_sprites[count].enemy_id = i;
            out_sprites[count].x = enemies[i].x;
            out_sprites[count].y = enemies[i].y;
            out_sprites[count].state = enemies[i].state;
        }

        count += 1;
    }

    return count;
}
