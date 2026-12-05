#include "world/objects.h"
#include "world/map.h"

#include <stdio.h>

static int failures;

static void check(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", name);
        ++failures;
    }
}

int main(void)
{
    object_world world;
    raycaster_player player;
    int i;
    int projectiles = 0;

    map_reset();
    objects_init(&world);
    raycaster_init_player(&player);
    check(world.items[0].active && world.items[0].type == OBJECT_ENEMY,
          "world starts with an enemy");
    check(world.items[1].active && world.items[1].type == OBJECT_PICKUP,
          "world starts with a pickup");

    objects_fire(&world, &player);
    for (i = 0; i < OBJECT_MAX_COUNT; ++i)
    {
        projectiles += world.items[i].active &&
                       world.items[i].type == OBJECT_PROJECTILE;
    }
    check(projectiles == 1, "weapon fire spawns one projectile");
    objects_update(&world, &player);
    check(world.fire_cooldown != 0, "weapon has a cooldown");

    if (failures != 0)
    {
        fprintf(stderr, "%d object test(s) failed\n", failures);
        return 1;
    }
    puts("object host tests passed");
    return 0;
}
