#ifndef ZDOOM84_ASSET_MANIFEST_H
#define ZDOOM84_ASSET_MANIFEST_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    ASSET_KIND_MAP = 0,
    ASSET_KIND_SPRITE,
    ASSET_KIND_INTERFACE,
    ASSET_KIND_SOUND
} asset_kind_t;

enum {
    ASSET_FLAG_RESERVED = 1u << 0
};

typedef enum {
    ASSET_ID_NONE = 0,
    ASSET_ID_MAP_TRAINING = 0x0100,
    ASSET_ID_SPRITE_SCOUT_IDLE = 0x0200,
    ASSET_ID_SPRITE_MEDKIT = 0x0201,
    ASSET_ID_SPRITE_PROJECTILE = 0x0202,
    ASSET_ID_SPRITE_WEAPON = 0x0203,
    ASSET_ID_SPRITE_IMPACT = 0x0204,
    ASSET_ID_SPRITE_SCOUT_WALK = 0x0205,
    ASSET_ID_INTERFACE_TITLE = 0x0300,
    ASSET_ID_INTERFACE_HUD = 0x0301,
    ASSET_ID_SOUND_MENU_MOVE = 0x0400,
    ASSET_ID_SOUND_FIRE = 0x0401,
    ASSET_ID_SOUND_PICKUP = 0x0402,
    ASSET_ID_SOUND_HURT = 0x0403,
    ASSET_ID_SOUND_COMPLETE = 0x0404
} asset_id_t;

typedef struct {
    uint16_t id;
    uint8_t kind;
    uint8_t flags;
    const char *name;
} asset_manifest_entry_t;

extern const asset_manifest_entry_t g_asset_manifest[];
extern const size_t g_asset_manifest_count;

const asset_manifest_entry_t *asset_manifest_find(uint16_t id);
int asset_manifest_is_ready(uint16_t id);

#endif
