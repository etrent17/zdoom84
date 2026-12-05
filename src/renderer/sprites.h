#ifndef ZDOOM84_SPRITES_H
#define ZDOOM84_SPRITES_H

#include <stdint.h>

typedef enum
{
    SPRITE_ENEMY = 0,
    SPRITE_PICKUP,
    SPRITE_PROJECTILE
} sprite_id;

typedef struct
{
    uint8_t width;
    uint8_t height;
    const uint8_t *rows;
} sprite_bitmap;

const sprite_bitmap *sprites_get(sprite_id id);
int sprites_pixel(const sprite_bitmap *sprite, int x, int y);

#endif
