#include "session.h"
#include "level_selection.h"
#include "renderer/ui.h"
#include "world/levels.h"
#include <string.h>

static void start_level(game_session *s, uint8_t level_id)
{
    const level_definition_t *level;
    unsigned i;
    gameplay_load_level(&s->game, level_id);
    level = gameplay_current_level(&s->game);
    if (!level || !gameplay_activate_current_level(&s->game)) { s->running = 0; return; }
    s->player.position.x = level->spawn_x * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    s->player.position.y = level->spawn_y * COLLISION_UNITS_PER_TILE + COLLISION_UNITS_PER_TILE / 2;
    s->player.angle = 0;
    s->game.enemy_count = 0;
    s->pickups_taken = 0;
    for (i = 0; i < level->object_count; ++i) {
        const level_object_spawn_t *o = &level->objects[i];
        if (o->type == LEVEL_OBJECT_ENEMY && s->game.enemy_count < GAMEPLAY_MAX_ENEMIES) {
            game_object_t *enemy = &s->game.enemies[s->game.enemy_count++];
            objects_spawn_enemy(enemy, o->x * OBJECTS_FIXED_ONE + OBJECTS_FIXED_ONE / 2,
                                o->y * OBJECTS_FIXED_ONE + OBJECTS_FIXED_ONE / 2,
                                o->amount, 0, 0);
        }
    }
}
static void new_game(game_session *s)
{
    s->attract_active = 0;
    s->title_idle_ticks = 0;
    gameplay_init(&s->game);
    start_level(s, 0);
    gameplay_close_menu(&s->game);
}
void session_init(game_session *s)
{
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->running = 1;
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
            gameplay_heal_player(&s->game, o->amount); s->pickups_taken |= (uint8_t)(1u << i);
        } else if (o->type == LEVEL_OBJECT_AMMO && gameplay_add_ammo(&s->game, 0, o->amount)) {
            s->pickups_taken |= (uint8_t)(1u << i);
        }
    }
    if (x == level->exit_x && y == level->exit_y) {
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
    gameplay_fire_weapon(&s->game, target);
}
static void menu_input(game_session *s, session_input input)
{
    if (s->game.menu != MENU_NONE) {
        unsigned items = (s->game.menu == MENU_PAUSE || s->game.menu == MENU_DEAD ||
                          s->game.menu == MENU_LEVEL_COMPLETE || s->game.menu == MENU_CAMPAIGN_COMPLETE) ? 3u : 2u;
        if (input == SESSION_UP) gameplay_move_menu_cursor(&s->game, -1, (uint8_t)items);
        else if (input == SESSION_DOWN) gameplay_move_menu_cursor(&s->game, 1, (uint8_t)items);
        else if (input == SESSION_BACK && s->game.menu == MENU_PAUSE) gameplay_close_menu(&s->game);
        else if (input == SESSION_SELECT) {
            if (s->game.menu == MENU_TITLE) {
                if (s->game.menu_cursor == 0) new_game(s); else s->running = 0;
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
                else if (s->game.menu_cursor == 1) gameplay_open_menu(&s->game, MENU_TITLE);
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
        return;
    }
    s->menu_repeat = 0;
    if (pressed & SESSION_KEY(SESSION_BACK)) { gameplay_open_menu(&s->game, MENU_PAUSE); return; }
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
        if (attack.triggered) gameplay_damage_player(&s->game, 10);
    }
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
    raycaster_render(&camera, &s->visible, &s->stats);
    ui_draw_gameplay(&s->game, level ? level->name : 0, 0);
}
