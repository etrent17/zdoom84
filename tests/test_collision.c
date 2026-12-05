#include "world/collision.h"
#include "world/map.h"

#include <stdint.h>
#include <stdio.h>

static int failures;

#define TILE COLLISION_UNITS_PER_TILE

static void check(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", name);
        failures += 1;
    }
}

static void test_fixed_point_helpers(void)
{
    player_pos pos;

    pos.x = 3 * TILE + TILE / 2;
    pos.y = 4 * TILE;

    check(pos.x == 3 * TILE + (TILE / 2), "fixed-point x stores fraction bits");
    check(collision_position_valid(pos.x, pos.y),
          "position in an open tile is valid");
}

static void test_radius_blocks_near_walls(void)
{
    map_reset();

    /*
     * Column x = 3 in the built-in map is a wall in rows 3 and 4.
     * A player centered at x = 2.9 tiles has its radius (0.2 tiles)
     * reaching into the wall column, so it must be blocked. The y
     * coordinate keeps the player inside the wall rows.
     */
    check(!collision_position_valid(29 * TILE / 10, 4 * TILE + TILE / 2),
          "radius overlapping a wall is invalid");

    /* Centered at x = 2.3 tiles, the radius remains clear. */
    check(collision_position_valid(23 * TILE / 10, 4 * TILE + TILE / 2),
          "position clear of walls by more than the radius is valid");

    /* The same wall column is open at row 5. */
    check(collision_position_valid(29 * TILE / 10, 5 * TILE + TILE / 2),
          "radius is clear where the wall column does not reach");

    /* Direct overlap query agrees with the position check. */
    check(collision_overlaps_wall(29 * TILE / 10, 4 * TILE + TILE / 2),
          "overlaps_wall sees the wall under the radius");
    check(!collision_overlaps_wall(23 * TILE / 10, 4 * TILE + TILE / 2),
          "overlaps_wall is clear away from the wall");
}

static void test_out_of_bounds_is_solid(void)
{
    check(!collision_position_valid(-TILE, 7 * TILE),
          "position left of the map is invalid");
    check(!collision_position_valid(MAP_WIDTH * TILE, 7 * TILE),
          "position right of the map is invalid");
    check(!collision_position_valid(7 * TILE, -TILE),
          "position above the map is invalid");
    check(!collision_position_valid(7 * TILE, MAP_HEIGHT * TILE),
          "position below the map is invalid");
    check(collision_overlaps_wall(-TILE, -TILE),
          "far out-of-bounds position overlaps a wall");
}

static void test_move_blocked_by_wall(void)
{
    player_pos pos;

    map_reset();

    /* Start in the open area left of the x = 3 wall column. */
    pos.x = 1 * TILE + TILE / 2;
    pos.y = 4 * TILE + TILE / 2;

    /* Try to move far right into the wall column; must be blocked. */
    collision_move_player(&pos, 10 * TILE, 0);
    check(pos.x + COLLISION_RADIUS < 3 * TILE,
          "player cannot move into a wall on x");
    check(pos.y == 4 * TILE + TILE / 2, "blocked x move leaves y untouched");

    /* The wall at (4, 8) blocks a long move with an open endpoint. */
    pos.x = 4 * TILE + TILE / 2;
    pos.y = 6 * TILE + TILE / 2;
    collision_move_player(&pos, 0, 4 * TILE);
    check(pos.y == 6 * TILE + TILE / 2,
          "player cannot move into a wall on y");

    pos.x = 2 * TILE + TILE / 2;
    pos.y = 4 * TILE + TILE / 2;
    collision_move_player(&pos, 2 * TILE, 0);
    check(pos.x == 2 * TILE + TILE / 2, "large move cannot tunnel through wall");
}

static void test_move_slides_along_wall(void)
{
    player_pos pos;

    map_reset();

    /*
     * Row y = 7 is open across the map except the central block at
     * x = 6..8. Moving diagonally down-right from an open tile next
     * to a wall should keep the axis that is not blocked.
     */
    pos.x = 5 * TILE + TILE / 2;
    pos.y = 6 * TILE + TILE / 2;

    /*
     * Moving right by a large amount: x is blocked by the wall at
     * (6, 6), but y movement is free, so the player slides down.
     */
    collision_move_player(&pos, 5 * TILE, 4 * TILE);
    check(pos.x == 5 * TILE + TILE / 2, "blocked axis does not move");
    check(pos.y > 6 * TILE, "free axis slides along the wall");

    /* Pure diagonal into a corner: both axes blocked, no movement. */
    pos.x = 1 * TILE + TILE / 2;
    pos.y = 1 * TILE + TILE / 2;
    collision_move_player(&pos, -5 * TILE, -5 * TILE);
    check(pos.x == 1 * TILE + TILE / 2 && pos.y == 1 * TILE + TILE / 2,
          "corner blocks both axes");
}

static void test_move_stays_inside_map(void)
{
    player_pos pos;

    map_reset();

    pos.x = 1 * TILE + TILE / 2;
    pos.y = 1 * TILE + TILE / 2;

    collision_move_player(&pos, -100 * TILE, -100 * TILE);
    check(pos.x == 1 * TILE + TILE / 2 && pos.y == 1 * TILE + TILE / 2,
          "player never leaves the map");

    /* Diagonal moves that would clip the border are also blocked. */
    pos.x = 1 * TILE + TILE / 2;
    pos.y = 14 * TILE + TILE / 2;
    collision_move_player(&pos, -100 * TILE, 100 * TILE);
    check(pos.x == 1 * TILE + TILE / 2 && pos.y == 14 * TILE + TILE / 2,
          "diagonal push into the border never leaves the map");

    /* Same idea from the bottom-right open area. */
    pos.x = 14 * TILE + TILE / 2;
    pos.y = 14 * TILE + TILE / 2;
    collision_move_player(&pos, 100 * TILE, 100 * TILE);
    check(pos.x == 14 * TILE + TILE / 2 && pos.y == 14 * TILE + TILE / 2,
          "player never leaves the map on the far side");
}

static void test_zero_move_is_noop(void)
{
    player_pos pos;

    map_reset();
    pos.x = 7 * TILE;
    pos.y = 7 * TILE;

    collision_move_player(&pos, 0, 0);
    check(pos.x == 7 * TILE && pos.y == 7 * TILE,
          "zero movement leaves the player in place");

    collision_move_player(0, TILE, TILE);
    check(1, "null player pointer is ignored");
}

static void test_corridor_and_reverse_crossing(void)
{
    player_pos pos;
    map_reset();
    /* The space between columns 0 and 3 is two tiles wide; make a
       one-tile passage and verify that its center remains traversable. */
    map_set_tile(2, 3, TILE_WALL);
    map_set_tile(2, 4, TILE_WALL);
    pos.x = TILE + TILE / 2;
    pos.y = 3 * TILE + TILE / 2;
    collision_move_player(&pos, 0, TILE);
    check(pos.y == 4 * TILE + TILE / 2, "one-tile corridor remains traversable");
    map_reset();
    pos.x = 4 * TILE + TILE / 2;
    pos.y = 4 * TILE + TILE / 2;
    collision_move_player(&pos, -2 * TILE, 0);
    check(pos.x == 4 * TILE + TILE / 2, "reverse move cannot cross a wall");
    collision_move_player(&pos, INT32_MIN, INT32_MAX);
    check(pos.x == 4 * TILE + TILE / 2 && pos.y == 4 * TILE + TILE / 2,
          "extreme movement stays bounded");
}

int main(void)
{
    test_fixed_point_helpers();
    test_radius_blocks_near_walls();
    test_out_of_bounds_is_solid();
    test_move_blocked_by_wall();
    test_move_slides_along_wall();
    test_move_stays_inside_map();
    test_zero_move_is_noop();
    test_corridor_and_reverse_crossing();

    if (failures != 0)
    {
        fprintf(stderr, "%d collision test group(s) failed\n", failures);
        return 1;
    }

    puts("collision host tests passed");
    return 0;
}
