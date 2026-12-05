#include "world/levels.h"

#include <stdio.h>
#include <string.h>

static int failures;

static void check(int value, const char *label)
{
    if (!value) { fprintf(stderr, "FAIL: %s\n", label); ++failures; }
}

int main(void)
{
    level_definition_t copy;
    uint8_t tiles[MAP_WIDTH * MAP_HEIGHT];
    level_object_spawn_t objects[LEVEL_MAX_OBJECTS];
    const level_definition_t *training = levels_get(0);
    const level_definition_t *combat = levels_get(1);

    check(training != 0 && combat != 0, "two original maps are available");
    check(levels_validate_all(), "built-in maps validate");
    check(training->object_count == 3 && combat->object_count == 4, "maps include content placements");
    check(levels_exit_reachable(training) && levels_exit_reachable(combat), "exits are reachable");

    copy = *training;
    copy.map.width = MAP_WIDTH - 1;
    check(!levels_validate(&copy), "invalid dimensions are rejected");

    memcpy(tiles, training->map.tiles, sizeof(tiles));
    tiles[1] = (uint8_t)'?';
    copy = *training; copy.map.tiles = tiles;
    check(!levels_validate(&copy), "invalid tile code is rejected");

    copy = *training; copy.spawn_x = 0;
    check(!levels_validate(&copy), "wall spawn is rejected");

    memcpy(tiles, training->map.tiles, sizeof(tiles));
    tiles[14 * MAP_WIDTH + 14] = (uint8_t)'.';
    tiles[13 * MAP_WIDTH + 14] = (uint8_t)'#';
    tiles[14 * MAP_WIDTH + 13] = (uint8_t)'#';
    copy = *training; copy.map.tiles = tiles;
    check(!levels_validate(&copy), "unreachable exit is rejected");

    memcpy(objects, training->objects, sizeof(training->objects));
    objects[0].type = 99u;
    copy = *training; copy.objects = objects;
    check(!levels_validate(&copy), "malformed object is rejected");

    return failures == 0 ? 0 : 1;
}
