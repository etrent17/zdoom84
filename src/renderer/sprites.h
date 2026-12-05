#ifndef ZDOOM84_RENDERER_SPRITES_H
#define ZDOOM84_RENDERER_SPRITES_H

#include <stdbool.h>
#include <stdint.h>

#include "../world/objects.h"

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

#endif /* ZDOOM84_RENDERER_SPRITES_H */
