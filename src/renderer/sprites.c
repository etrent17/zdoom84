#include "sprites.h"

static const uint8_t enemy_rows[8] = { 0x18, 0x3c, 0x7e, 0xdb, 0xff, 0x7e, 0x24, 0x24 };
static const uint8_t pickup_rows[8] = { 0x18, 0x7e, 0xff, 0xff, 0xff, 0x7e, 0x18, 0x00 };
static const uint8_t projectile_rows[8] = { 0x00, 0x18, 0x3c, 0x7e, 0x3c, 0x18, 0x00, 0x00 };
static const sprite_bitmap bitmaps[] = {
    { 8, 8, enemy_rows }, { 8, 8, pickup_rows }, { 8, 8, projectile_rows }
};

const sprite_bitmap *sprites_get(sprite_id id)
{
    if ((unsigned)id >= sizeof(bitmaps) / sizeof(bitmaps[0])) return 0;
    return &bitmaps[id];
}

int sprites_pixel(const sprite_bitmap *sprite, int x, int y)
{
    if (sprite == 0 || x < 0 || y < 0 || x >= sprite->width || y >= sprite->height) return 0;
    return (sprite->rows[y] & (uint8_t)(0x80u >> x)) != 0;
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
