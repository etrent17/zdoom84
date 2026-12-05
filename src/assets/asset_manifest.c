#include "assets/asset_manifest.h"

const asset_manifest_entry_t g_asset_manifest[] = {
    {ASSET_ID_MAP_TRAINING, ASSET_KIND_MAP, ASSET_FLAG_RESERVED, "training"},
    {ASSET_ID_SPRITE_SCOUT_IDLE, ASSET_KIND_SPRITE, 0, "scout_idle"},
    {ASSET_ID_SPRITE_MEDKIT, ASSET_KIND_SPRITE, 0, "medkit"},
    {ASSET_ID_SPRITE_PROJECTILE, ASSET_KIND_SPRITE, 0, "projectile"},
    {ASSET_ID_SPRITE_WEAPON, ASSET_KIND_SPRITE, 0, "weapon"},
    {ASSET_ID_SPRITE_IMPACT, ASSET_KIND_SPRITE, 0, "impact"},
    {ASSET_ID_SPRITE_SCOUT_WALK, ASSET_KIND_SPRITE, 0, "scout_walk"},
    {ASSET_ID_INTERFACE_TITLE, ASSET_KIND_INTERFACE, 0, "title"},
    {ASSET_ID_INTERFACE_HUD, ASSET_KIND_INTERFACE, 0, "hud"},
    {ASSET_ID_SOUND_MENU_MOVE, ASSET_KIND_SOUND, 0, "menu_move"},
    {ASSET_ID_SOUND_FIRE, ASSET_KIND_SOUND, 0, "fire"},
    {ASSET_ID_SOUND_PICKUP, ASSET_KIND_SOUND, 0, "pickup"},
    {ASSET_ID_SOUND_HURT, ASSET_KIND_SOUND, 0, "hurt"},
    {ASSET_ID_SOUND_COMPLETE, ASSET_KIND_SOUND, 0, "complete"}
};

const size_t g_asset_manifest_count =
    sizeof(g_asset_manifest) / sizeof(g_asset_manifest[0]);

const asset_manifest_entry_t *asset_manifest_find(uint16_t id) {
    size_t index;

    for (index = 0; index < g_asset_manifest_count; ++index) {
        if (g_asset_manifest[index].id == id) {
            return &g_asset_manifest[index];
        }
    }

    return 0;
}

int asset_manifest_is_ready(uint16_t id) {
    const asset_manifest_entry_t *entry = asset_manifest_find(id);

    return entry != 0 && (entry->flags & ASSET_FLAG_RESERVED) == 0;
}
