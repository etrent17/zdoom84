#include "gameplay/session.h"
#include "gameplay/level_selection.h"
#include "world/levels.h"
#include <stdio.h>
#include <stdint.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "campaign failure line %d: %s (level %u, hp %d, tick %lu)\n", __LINE__, #x, s.game.level_id, s.game.player.health, (unsigned long)s.game.tick); return 1; } } while (0)
#define KEY(k) SESSION_KEY(SESSION_##k)

/* Drive only public controls; use the map to choose walkable routes. */
static void press(game_session *s, uint16_t key) { session_tick(s, key); session_tick(s, 0); }
static int turn_to(game_session *s, uint16_t angle) {
    unsigned guard = 0;
    while (s->player.angle != angle && s->game.menu == MENU_NONE && guard++ < 32) {
        int16_t delta = (int16_t)(angle - s->player.angle);
        raycaster_turn_player(&s->player, delta);
    }
    return s->player.angle == angle && s->game.menu == MENU_NONE;
}
static int fight(game_session *s) {
    unsigned loops = 0;
    while (loops++ < 300 && s->game.menu == MENU_NONE) {
        const level_definition_t *level = gameplay_current_level(&s->game);
        int32_t px = s->player.position.x / 256, py = s->player.position.y / 256;
        game_object_t *enemy = 0;
        unsigned i, a, best_angle = 0;
        int32_t best_dist = INT32_MAX;
        int64_t best_side = INT64_MAX, best_depth = 1;
        for (i = 0; i < s->game.enemy_count; ++i) {
            game_object_t *e = &s->game.enemies[i];
            int32_t dx = e->x - px, dy = e->y - py;
            int32_t dist = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
            if (e->state != ENEMY_STATE_DEAD && e->state != ENEMY_STATE_REMOVED && dist < 7 * OBJECTS_FIXED_ONE && dist < best_dist && objects_has_line_of_sight(&level->map, px, py, e->x, e->y)) { enemy = e; best_dist = dist; }
        }
        if (!enemy) return 1;
        if (s->game.level_id == 0 && s->game.player.health == 100) {
            unsigned wait;
            for (wait = 0; wait < 100 && s->game.player.health == 100 && s->game.menu == MENU_NONE; ++wait) session_tick(s, 0);
        }
        for (a = 0; a < 32; ++a) {
            int32_t fx, fy, dx = enemy->x - px, dy = enemy->y - py;
            int64_t side, depth;
            raycaster_direction((uint16_t)(a * 2048u), &fx, &fy);
            depth = (int64_t)dx * fx + (int64_t)dy * fy;
            side = (int64_t)dy * fx - (int64_t)dx * fy;
            if (side < 0) side = -side;
            if (depth > 0 && (best_side == INT64_MAX || side * best_depth < best_side * depth)) {
                best_side = side; best_depth = depth; best_angle = a;
            }
        }
        if (best_side == INT64_MAX) return 0;
        if (s->player.angle != (uint16_t)(best_angle * 2048u)) {
            int16_t delta = (int16_t)((uint16_t)(best_angle * 2048u) - s->player.angle);
            /* Aim directly in this scenario test; movement still uses public input. */
            raycaster_turn_player(&s->player, delta);
            session_tick(s, KEY(FIRE));
        } else if (best_side <= (int64_t)enemy->radius * COLLISION_UNITS_PER_TILE) session_tick(s, KEY(FIRE));
        else session_tick(s, 0);
    }
    return 0;
}
static int travel(game_session *s, int tx, int ty) {
    static const int vx[4] = {1,0,-1,0}, vy[4] = {0,1,0,-1};
    int queue[256], parent[256], dir[256], head = 0, tail = 0, path[256], n = 0, i;
    int start = (int)(s->player.position.y / COLLISION_UNITS_PER_TILE) * 16 + (int)(s->player.position.x / COLLISION_UNITS_PER_TILE);
    int goal = ty * 16 + tx;
    const level_definition_t *level = gameplay_current_level(&s->game);
    for (i = 0; i < 256; ++i) parent[i] = -1;
    parent[start] = start; queue[tail++] = start;
    while (head < tail && parent[goal] < 0) {
        int pos = queue[head++], x = pos % 16, y = pos / 16, d;
        for (d = 0; d < 4; ++d) {
            int nx = x + vx[d], ny = y + vy[d], next = ny * 16 + nx;
            if (nx < 0 || nx >= 16 || ny < 0 || ny >= 16 || parent[next] >= 0 || map_is_solid(&level->map, nx, ny) || (nx == level->exit_x && ny == level->exit_y && next != goal)) continue;
            parent[next] = pos; dir[next] = d; queue[tail++] = next;
        }
    }
    if (parent[goal] < 0) { fprintf(stderr, "path unreachable from %d,%d to %d,%d\n",start%16,start/16,tx,ty); return 0; }
    while (goal != start) { path[n++] = dir[goal]; goal = parent[goal]; }
    while (n && s->game.menu == MENU_NONE) {
        int d = path[--n];
        uint16_t heading = (uint16_t)(d * 16384u);
        for (i = 0; i < 8 && s->game.menu == MENU_NONE; ++i) {
            if (!fight(s) || !turn_to(s, heading)) { fprintf(stderr, "travel failed target %d,%d pos %ld,%ld menu %u dir %d\n", tx,ty,(long)(s->player.position.x/65536),(long)(s->player.position.y/65536),s->game.menu,d); return 0; }
            session_tick(s, KEY(UP));
        }
    }
    if (n) fprintf(stderr,"path interrupted remaining %d menu %d pos %ld,%ld\n", n,s->game.menu,(long)(s->player.position.x/65536),(long)(s->player.position.y/65536));
    return n == 0;
}
int main(void) {
    game_session s;
    unsigned i;
    session_init(&s);
    for (i = 0; i < SESSION_ATTRACT_DELAY_TICKS; ++i) session_tick(&s, 0);
    CHECK(s.attract_active && s.game.menu == MENU_TITLE && s.game.tick == 0);
    press(&s, KEY(SELECT));
    CHECK(!s.attract_active && s.game.menu == MENU_TITLE && s.game.tick == 0);
    press(&s, KEY(SELECT));
    CHECK(s.game.menu == MENU_NONE && s.game.level_id == 0);
    CHECK(travel(&s, 4, 3));
    CHECK(fight(&s));
    CHECK(s.game.enemies[0].state == ENEMY_STATE_DEAD || s.game.enemies[0].state == ENEMY_STATE_REMOVED);
    CHECK(s.game.player.ammo[0] < 50);
    CHECK(travel(&s, 8, 7));
    CHECK((s.pickups_taken & (1u << 2)) != 0 && s.notice == 2 && s.notice_ticks);
    CHECK(travel(&s, 10, 5));
    CHECK((s.pickups_taken & (1u << 1)) != 0 && s.game.player.health == 100 && s.notice == 1 && s.notice_ticks);
    CHECK(travel(&s, 14, 14));
    CHECK(s.game.menu == MENU_LEVEL_COMPLETE && s.game.level_id == 0);
    press(&s, KEY(SELECT));
    CHECK(s.game.menu == MENU_NONE && s.game.level_id == 1 && s.game.enemy_count == 2);
    CHECK(travel(&s, 5, 5));
    CHECK(fight(&s));
    CHECK(s.game.enemies[0].state == ENEMY_STATE_DEAD || s.game.enemies[0].state == ENEMY_STATE_REMOVED);
    CHECK(travel(&s, 10, 10));
    CHECK(fight(&s));
    CHECK(s.game.enemies[1].state == ENEMY_STATE_DEAD || s.game.enemies[1].state == ENEMY_STATE_REMOVED);
    CHECK(travel(&s, 3, 10));
    CHECK(travel(&s, 8, 14));
    CHECK((s.pickups_taken & (1u << 3)) != 0);
    CHECK(travel(&s, 14, 14));
    CHECK(s.game.menu == MENU_CAMPAIGN_COMPLETE);
    press(&s, KEY(SELECT));
    CHECK(s.game.menu == MENU_NONE && s.game.level_id == 0 && s.game.player.health == 100);
    press(&s, KEY(BACK));
    press(&s, KEY(DOWN));
    press(&s, KEY(DOWN));
    press(&s, KEY(SELECT));
    CHECK(s.game.menu == MENU_TITLE);
    press(&s, KEY(DOWN));
    press(&s, KEY(DOWN));
    press(&s, KEY(SELECT));
    CHECK(!s.running);
    puts("campaign scenario passed");
    return 0;
}
