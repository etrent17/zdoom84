#include "levels.h"

#define LEVEL_WALL ((uint8_t)'#')
#define LEVEL_EMPTY ((uint8_t)'.')
#define LEVEL_ROW(text) text

static const uint8_t training_tiles[] =
    LEVEL_ROW("################")
    LEVEL_ROW("#..............#")
    LEVEL_ROW("#.####.#####...#")
    LEVEL_ROW("#....#.....#...#")
    LEVEL_ROW("###..#.###.#.###")
    LEVEL_ROW("#....#.#...#...#")
    LEVEL_ROW("#.####.#.#####.#")
    LEVEL_ROW("#......#.......#")
    LEVEL_ROW("#.######.#####.#")
    LEVEL_ROW("#........#.....#")
    LEVEL_ROW("#.########.###.#")
    LEVEL_ROW("#..........#...#")
    LEVEL_ROW("#.##########.#.#")
    LEVEL_ROW("#............#.#")
    LEVEL_ROW("#.############.#")
    LEVEL_ROW("################");

static const uint8_t combat_tiles[] =
    LEVEL_ROW("################")
    LEVEL_ROW("#..............#")
    LEVEL_ROW("#.####.#######.#")
    LEVEL_ROW("#....#.......#.#")
    LEVEL_ROW("#.##.#######.#.#")
    LEVEL_ROW("#.#........#.#.#")
    LEVEL_ROW("#.#.######.#.#.#")
    LEVEL_ROW("#.#.#....#.#.#.#")
    LEVEL_ROW("#...#.##.#...#.#")
    LEVEL_ROW("###.#.##.#####.#")
    LEVEL_ROW("#...#..........#")
    LEVEL_ROW("#.############.#")
    LEVEL_ROW("#............#.#")
    LEVEL_ROW("#.##########.#.#")
    LEVEL_ROW("#..............#")
    LEVEL_ROW("################");

static const level_object_spawn_t training_objects[] = {
    {LEVEL_OBJECT_ENEMY, 4u, 3u, 100u},
    {LEVEL_OBJECT_HEALTH, 10u, 5u, 25u},
    {LEVEL_OBJECT_AMMO, 8u, 7u, 12u}
};

static const level_object_spawn_t combat_objects[] = {
    {LEVEL_OBJECT_ENEMY, 5u, 5u, 120u},
    {LEVEL_OBJECT_ENEMY, 10u, 10u, 120u},
    {LEVEL_OBJECT_HEALTH, 3u, 10u, 25u},
    {LEVEL_OBJECT_AMMO, 8u, 14u, 18u}
};

static const level_definition_t levels[LEVEL_COUNT] = {
    {0x0100u, "Training Grounds", "zdoom84 team", 1u, 1u,
     {MAP_WIDTH, MAP_HEIGHT, training_tiles}, 1u, 1u, 14u, 14u,
     training_objects, 3u},
    {0x0101u, "Crossfire Annex", "zdoom84 team", 2u, 0u,
     {MAP_WIDTH, MAP_HEIGHT, combat_tiles}, 1u, 1u, 14u, 14u,
     combat_objects, 4u}
};

static int tile_open(const world_map_t *map, int x, int y)
{
    uint8_t tile = map->tiles[y * map->width + x];
    return tile == TILE_EMPTY || tile == LEVEL_EMPTY;
}

const level_definition_t *levels_get(uint8_t level_id)
{
    return level_id < LEVEL_COUNT ? &levels[level_id] : 0;
}

int levels_exit_reachable(const level_definition_t *level)
{
    uint8_t visited[MAP_WIDTH * MAP_HEIGHT] = {0};
    uint8_t queue[MAP_WIDTH * MAP_HEIGHT];
    int head = 0;
    int tail = 0;

    if (level == 0 || !tile_open(&level->map, level->spawn_x, level->spawn_y) ||
        !tile_open(&level->map, level->exit_x, level->exit_y)) return 0;
    queue[tail++] = (uint8_t)(level->spawn_y * level->map.width + level->spawn_x);
    visited[queue[0]] = 1u;
    while (head < tail) {
        int cell = queue[head++];
        int x = cell % level->map.width;
        int y = cell / level->map.width;
        int dx[4] = {1, -1, 0, 0};
        int dy[4] = {0, 0, 1, -1};
        int i;
        if (x == level->exit_x && y == level->exit_y) return 1;
        for (i = 0; i < 4; ++i) {
            int nx = x + dx[i], ny = y + dy[i], next;
            if (nx < 0 || ny < 0 || nx >= level->map.width || ny >= level->map.height ||
                !tile_open(&level->map, nx, ny)) continue;
            next = ny * level->map.width + nx;
            if (!visited[next]) { visited[next] = 1u; queue[tail++] = (uint8_t)next; }
        }
    }
    return 0;
}

int levels_activate(uint8_t level_id)
{
    const level_definition_t *level = levels_get(level_id);
    return level != 0 && levels_validate(level) && map_load(&level->map);
}

int levels_validate(const level_definition_t *level)
{
    int index;
    if (level == 0 || level->name == 0 || level->author == 0 ||
        level->map.tiles == 0 || (level->object_count != 0 && level->objects == 0) ||\n        level->map.width != MAP_WIDTH ||
        level->map.height != MAP_HEIGHT || level->object_count > LEVEL_MAX_OBJECTS ||
        level->next_level >= LEVEL_COUNT || level->spawn_x >= MAP_WIDTH ||
        level->spawn_y >= MAP_HEIGHT || level->exit_x >= MAP_WIDTH ||
        level->exit_y >= MAP_HEIGHT) return 0;
    for (index = 0; index < MAP_WIDTH * MAP_HEIGHT; ++index)
        if (level->map.tiles[index] != LEVEL_WALL && level->map.tiles[index] != LEVEL_EMPTY) return 0;
    for (index = 0; index < level->object_count; ++index) {
        const level_object_spawn_t *object = &level->objects[index];
        if (object->type > LEVEL_OBJECT_AMMO || object->x >= MAP_WIDTH || object->y >= MAP_HEIGHT ||
            !tile_open(&level->map, object->x, object->y)) return 0;
    }
    return levels_exit_reachable(level);
}

int levels_validate_all(void)
{
    uint8_t level;
    for (level = 0; level < LEVEL_COUNT; ++level) if (!levels_validate(&levels[level])) return 0;
    return 1;
}
