#include "sprites.h"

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
