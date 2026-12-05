#include "session.h"
#include "level_selection.h"
#include "renderer/ui.h"
#include "renderer/renderer.h"
#include "renderer/sprites.h"
#include "renderer/palette.h"
#include "world/levels.h"
#include <string.h>

static void start_level(game_session *s, uint8_t level_id)
{
    const level_definition_t *level;
    const difficulty_profile *profile = settings_profile(s->active_difficulty);
    unsigned i;
    gameplay_load_level(&s->game, level_id);
    level = gameplay_current_level(&s->game);
    if (!level || !gameplay_activate_current_level(&s->game)) { s->running = 0; return; }
    s->player.position.x = level->spawn_x * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    s->player.position.y = level->spawn_y * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    s->player.angle = 0;
    s->game.enemy_count = 0;
    s->pickups_taken = 0;
    s->shot_effect = s->hit_effect = s->notice = s->notice_ticks = 0;
    for (i = 0; i < level->object_count; ++i) {
        const level_object_spawn_t *o = &level->objects[i];
        if (o->type == LEVEL_OBJECT_ENEMY && s->game.enemy_count < GAMEPLAY_MAX_ENEMIES) {
            game_object_t *enemy = &s->game.enemies[s->game.enemy_count++];
            objects_spawn_enemy(enemy, o->x * OBJECTS_FIXED_ONE + OBJECTS_FIXED_ONE / 2,
                                o->y * OBJECTS_FIXED_ONE + OBJECTS_FIXED_ONE / 2,
                                ((int)o->amount * profile->enemy_health_percent + 50) / 100, 0, 0);
            enemy->move_speed = profile->enemy_speed;
        }
    }
}
static void new_game(game_session *s)
{
    s->attract_active = 0;
    s->title_idle_ticks = 0;
    gameplay_init(&s->game);
    s->active_difficulty = s->settings.difficulty;
    s->game.config.difficulty = s->active_difficulty;
    s->game.config.sound_enabled = s->settings.sound_enabled;
    s->game.player.health = s->game.player.max_health = settings_profile(s->active_difficulty)->health;
    s->game.player.ammo[0] = settings_profile(s->active_difficulty)->ammo;
    start_level(s, 0);
    gameplay_close_menu(&s->game);
}
void session_init(game_session *s)
{
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->running = 1;
    settings_defaults(&s->settings);
    s->active_difficulty = s->settings.difficulty;
    audio_init(&s->audio, 0, s->settings.sound_enabled);
    gameplay_init(&s->game);
    start_level(s, 0);
    gameplay_open_menu(&s->game, MENU_TITLE);
}
static void world_objects(game_session *s)
{
    const level_definition_t *level = gameplay_current_level(&s->game);
    unsigned i, count = 0;
    memset(&s->visible, 0, sizeof(s->visible));
    for (i = 0; i < s->game.enemy_count && count < OBJECT_MAX_COUNT; ++i) {
        const game_object_t *enemy = &s->game.enemies[i];
        if (!objects_should_render_enemy(enemy)) continue;
        s->visible.items[count] = *enemy;
        s->visible.items[count].type = OBJECT_ENEMY;
        s->visible.items[count].x = enemy->x * (COLLISION_UNITS_PER_TILE / OBJECTS_FIXED_ONE);
        s->visible.items[count].y = enemy->y * (COLLISION_UNITS_PER_TILE / OBJECTS_FIXED_ONE);
        ++count;
    }
    if (!level) return;
    for (i = 0; i < level->object_count && count < OBJECT_MAX_COUNT; ++i) {
        const level_object_spawn_t *o = &level->objects[i];
        if (o->type == LEVEL_OBJECT_ENEMY || (s->pickups_taken & (1u << i))) continue;
        s->visible.items[count].active = 1;
        s->visible.items[count].type = OBJECT_PICKUP;
        s->visible.items[count].x = o->x * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
        s->visible.items[count].y = o->y * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
        ++count;
    }
}
static void check_tile(game_session *s)
{
    const level_definition_t *level = gameplay_current_level(&s->game);
    int x = (int)(s->player.position.x / COLLISION_UNITS_PER_TILE);
    int y = (int)(s->player.position.y / COLLISION_UNITS_PER_TILE);
    unsigned i;
    if (!level) return;
    for (i = 0; i < level->object_count; ++i) {
        const level_object_spawn_t *o = &level->objects[i];
        if (o->x != x || o->y != y || (s->pickups_taken & (1u << i))) continue;
        if (o->type == LEVEL_OBJECT_HEALTH && s->game.player.health < s->game.player.max_health) {
            gameplay_heal_player(&s->game, ((int)o->amount * settings_profile(s->active_difficulty)->pickup_percent + 50) / 100); s->pickups_taken |= (uint8_t)(1u << i);
            s->notice = 1; s->notice_ticks = 90;
            audio_play(&s->audio, SOUND_PICKUP);
        } else if (o->type == LEVEL_OBJECT_AMMO && gameplay_add_ammo(&s->game, 0, (uint16_t)(((int)o->amount * settings_profile(s->active_difficulty)->pickup_percent + 50) / 100))) {
            s->pickups_taken |= (uint8_t)(1u << i);
            s->notice = 2; s->notice_ticks = 90;
            audio_play(&s->audio, SOUND_PICKUP);
        }
    }
    if (x == level->exit_x && y == level->exit_y) {
        audio_play(&s->audio, SOUND_COMPLETE);
        gameplay_open_menu(&s->game, s->game.level_id + 1u < LEVEL_COUNT ? MENU_LEVEL_COMPLETE : MENU_CAMPAIGN_COMPLETE);
    }
}
static void fire(game_session *s)
{
    const level_definition_t *level = gameplay_current_level(&s->game);
    unsigned i;
    int target = -1;
    int64_t best = INT64_MAX;
    int32_t px = s->player.position.x / (COLLISION_UNITS_PER_TILE / OBJECTS_FIXED_ONE);
    int32_t py = s->player.position.y / (COLLISION_UNITS_PER_TILE / OBJECTS_FIXED_ONE);
    int32_t fx, fy;
    raycaster_direction(s->player.angle, &fx, &fy);
    for (i = 0; level && i < s->game.enemy_count; ++i) {
        game_object_t *e = &s->game.enemies[i];
        int32_t dx = e->x - px, dy = e->y - py;
        int64_t depth = (int64_t)dx * fx + (int64_t)dy * fy;
        int64_t side = (int64_t)dy * fx - (int64_t)dx * fy;
        if (side < 0) side = -side;
        if (objects_should_render_enemy(e) && e->state != ENEMY_STATE_DEAD &&
            depth > 0 && depth <= (int64_t)8 * OBJECTS_FIXED_ONE * COLLISION_UNITS_PER_TILE &&
            depth < best && side <= (int64_t)e->radius * COLLISION_UNITS_PER_TILE &&
            objects_has_line_of_sight(&level->map, px, py, e->x, e->y)) { best = depth; target = (int)i; }
    }
    if (gameplay_fire_weapon(&s->game, target)) {
        audio_play(&s->audio, SOUND_FIRE);
        s->shot_effect = 4;
        s->hit_effect = target >= 0 ? 4 : 0;
    }
}
static void menu_input(game_session *s, session_input input)
{
    if (s->game.menu != MENU_NONE) {
        unsigned items = (s->game.menu == MENU_OPTIONS || s->game.menu == MENU_PAUSE) ? 4u : 3u;
        if (input == SESSION_UP) { gameplay_move_menu_cursor(&s->game, -1, (uint8_t)items); audio_play(&s->audio, SOUND_MENU); }
        else if (input == SESSION_DOWN) { gameplay_move_menu_cursor(&s->game, 1, (uint8_t)items); audio_play(&s->audio, SOUND_MENU); }
        else if (input == SESSION_BACK && s->game.menu == MENU_PAUSE) gameplay_close_menu(&s->game);
        else if (input == SESSION_BACK && s->game.menu == MENU_OPTIONS) gameplay_open_menu(&s->game, (menu_id)s->options_return);
        else if (s->game.menu == MENU_OPTIONS && (input == SESSION_SELECT || input == SESSION_LEFT || input == SESSION_RIGHT)) {
            if (s->game.menu_cursor == 0) s->settings.difficulty = (uint8_t)((s->settings.difficulty + (input == SESSION_LEFT ? 2 : 1)) % DIFFICULTY_COUNT);
            else if (s->game.menu_cursor == 1) s->settings.controls = (uint8_t)((s->settings.controls + 1) % CONTROLS_COUNT);
            else if (s->game.menu_cursor == 2) { s->settings.sound_enabled ^= 1u; audio_set_enabled(&s->audio, s->settings.sound_enabled); }
            else { gameplay_open_menu(&s->game, (menu_id)s->options_return); return; }
            s->settings_dirty = 1;
            audio_play(&s->audio, SOUND_MENU);
        }
        else if (input == SESSION_SELECT) {
            if (s->game.menu == MENU_TITLE) {
                if (s->game.menu_cursor == 0) new_game(s);
                else if (s->game.menu_cursor == 1) { s->options_return = MENU_TITLE; gameplay_open_menu(&s->game, MENU_OPTIONS); }
                else s->running = 0;
            } else if (s->game.menu == MENU_DEAD || s->game.menu == MENU_CAMPAIGN_COMPLETE) {
                if (s->game.menu_cursor == 0) new_game(s);
                else if (s->game.menu_cursor == 1) gameplay_open_menu(&s->game, MENU_TITLE);
                else s->running = 0;
            } else if (s->game.menu == MENU_LEVEL_COMPLETE) {
                if (s->game.menu_cursor == 0) {
                    start_level(s, (uint8_t)(s->game.level_id + 1u));
                    if (s->running) gameplay_close_menu(&s->game);
                } else if (s->game.menu_cursor == 1) gameplay_open_menu(&s->game, MENU_TITLE);
                else s->running = 0;
            } else if (s->game.menu == MENU_PAUSE) {
                if (s->game.menu_cursor == 0) gameplay_close_menu(&s->game);
                else if (s->game.menu_cursor == 1) { s->options_return = MENU_PAUSE; gameplay_open_menu(&s->game, MENU_OPTIONS); }
                else if (s->game.menu_cursor == 2) gameplay_open_menu(&s->game, MENU_TITLE);
                else s->running = 0;
            }
        }
        return;
    }
}
void session_tick(game_session *s, uint8_t keys)
{
    uint8_t pressed;
    const level_definition_t *level;
    unsigned i;
    int32_t px, py;
    if (!s || !s->running) return;
    pressed = (uint8_t)(keys & ~s->previous_keys);
    s->previous_keys = keys;
    if (s->game.menu != MENU_NONE) {
        uint8_t arrows = (uint8_t)(keys & (SESSION_KEY(SESSION_UP) | SESSION_KEY(SESSION_DOWN)));
        if (s->game.menu == MENU_TITLE) {
            if (keys) {
                s->title_idle_ticks = 0;
                if (s->attract_active) { s->attract_active = 0; return; }
            } else {
                if (s->title_idle_ticks == UINT16_MAX) s->title_idle_ticks = SESSION_ATTRACT_DELAY_TICKS;
                else ++s->title_idle_ticks;
                if (s->title_idle_ticks >= SESSION_ATTRACT_DELAY_TICKS) s->attract_active = 1;
            }
        } else { s->title_idle_ticks = 0; s->attract_active = 0; }
        if (!arrows) s->menu_repeat = 0;
        else if ((pressed & arrows) || (s->menu_repeat && --s->menu_repeat == 0)) {
            menu_input(s, (arrows & SESSION_KEY(SESSION_UP)) ? SESSION_UP : SESSION_DOWN);
            s->menu_repeat = (pressed & arrows) ? 20 : 5;
        }
        if (pressed & SESSION_KEY(SESSION_BACK)) menu_input(s, SESSION_BACK);
        else if (pressed & SESSION_KEY(SESSION_SELECT)) menu_input(s, SESSION_SELECT);
        else if (pressed & SESSION_KEY(SESSION_LEFT)) menu_input(s, SESSION_LEFT);
        else if (pressed & SESSION_KEY(SESSION_RIGHT)) menu_input(s, SESSION_RIGHT);
        return;
    }
    s->menu_repeat = 0;
    if (pressed & SESSION_KEY(SESSION_BACK)) { audio_stop(&s->audio); gameplay_open_menu(&s->game, MENU_PAUSE); return; }
    if (s->shot_effect) --s->shot_effect;
    if (s->hit_effect) --s->hit_effect;
    if (s->notice_ticks && !--s->notice_ticks) s->notice = 0;
    if (keys & SESSION_KEY(SESSION_LEFT)) raycaster_turn_player(&s->player, -2048);
    if (keys & SESSION_KEY(SESSION_RIGHT)) raycaster_turn_player(&s->player, 2048);
    if (keys & SESSION_KEY(SESSION_UP)) raycaster_move_player(&s->player, COLLISION_UNITS_PER_TILE / 8);
    if (keys & SESSION_KEY(SESSION_DOWN)) raycaster_move_player(&s->player, -COLLISION_UNITS_PER_TILE / 8);
    gameplay_tick(&s->game);
    if (keys & SESSION_KEY(SESSION_FIRE)) fire(s);
    check_tile(s);
    if (s->game.menu != MENU_NONE || !s->running) return;
    level = gameplay_current_level(&s->game);
    if (!level) return;
    px = s->player.position.x / (COLLISION_UNITS_PER_TILE / OBJECTS_FIXED_ONE);
    py = s->player.position.y / (COLLISION_UNITS_PER_TILE / OBJECTS_FIXED_ONE);
    for (i = 0; i < s->game.enemy_count && !s->game.player.dead; ++i) {
        enemy_attack_event_t attack;
        objects_update_enemy(&s->game.enemies[i], (int)i, &level->map, px, py, &attack);
        if (attack.triggered) { gameplay_damage_player(&s->game, settings_profile(s->active_difficulty)->enemy_damage); audio_play(&s->audio, SOUND_HURT); }
    }
}
static void overlay_bitmap(const sprite_bitmap *bitmap, int x, int y, int scale, int color)
{
    int bx, by, sx, sy;
    uint8_t mapped[256];
    unsigned i;
    if (!bitmap || bitmap->palette_size > 256) return;
    if (color < 0) for (i = 1; i < bitmap->palette_size; ++i)
        mapped[i] = palette_sprite_color(bitmap->palette[i], 0);
    for (by = 0; by < bitmap->height; ++by) for (bx = 0; bx < bitmap->width; ++bx)
        if (sprites_pixel(bitmap, bx, by))
            for (sy = 0; sy < scale; ++sy) for (sx = 0; sx < scale; ++sx)
                renderer_draw_pixel(x + bx * scale + sx, y + by * scale + sy,
                    color < 0 ? mapped[bitmap->pixels[by * bitmap->width + bx]] : (uint8_t)color);
}
void session_render(game_session *s)
{
    const level_definition_t *level;
    raycaster_player camera;
    if (!s) return;
    level = gameplay_current_level(&s->game);
    world_objects(s);
    camera = s->player;
    if (s->attract_active && s->game.menu == MENU_TITLE) {
        camera.angle = (uint16_t)((s->title_idle_ticks - SESSION_ATTRACT_DELAY_TICKS) * 128u);
        raycaster_render(&camera, &s->visible, &s->stats);
        ui_draw_attract();
        return;
    }
    /* World animation follows simulation time, not presentation frequency. */
    s->stats.frame = s->game.tick;
    raycaster_render(&camera, &s->visible, &s->stats);
    if (s->game.menu == MENU_NONE) {
        overlay_bitmap(sprites_get(SPRITE_WEAPON), 40, s->shot_effect ? 36 : 40, 2, -1);
        if (s->shot_effect) renderer_draw_rect(47, 37, 3, 3, COLOR_ACCENT);
        renderer_draw_rect(45, 30, 7, 3, COLOR_BLACK);
        renderer_draw_rect(47, 28, 3, 7, COLOR_BLACK);
        renderer_draw_pixel(48, 29, COLOR_CROSSHAIR); renderer_draw_pixel(48, 33, COLOR_CROSSHAIR);
        renderer_draw_pixel(46, 31, COLOR_CROSSHAIR); renderer_draw_pixel(50, 31, COLOR_CROSSHAIR);
        if (s->hit_effect) overlay_bitmap(sprites_get(SPRITE_IMPACT), 44, 27, 1, -1);
    }
    ui_draw_gameplay(&s->game, level ? level->name : 0,
                     s->settings_save_failed ? "SAVE FAIL" : s->notice == 1 ? "HEALTH" : s->notice == 2 ? "AMMO" : 0);
    if (s->game.menu == MENU_OPTIONS) ui_draw_options(&s->settings, s->game.menu_cursor, s->audio.available);
    if (s->game.menu == MENU_NONE) overlay_bitmap(sprites_interface_hud(), 89, 1, 1, COLOR_ALERT);
    if (s->game.menu == MENU_TITLE) overlay_bitmap(sprites_interface_title(), 18, 9, 1, COLOR_TEXT);
}
