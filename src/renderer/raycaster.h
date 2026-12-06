#ifndef ZDOOM84_RAYCASTER_H
#define ZDOOM84_RAYCASTER_H

#include <stdint.h>

#include "platform/ce_platform.h"
#include "world/collision.h"

struct object_world;

#define RAYCASTER_FULL_TURN 65536u
#define RAYCASTER_FOV (RAYCASTER_FULL_TURN / 4u)
#define RAYCASTER_FRAME_MS 16u
/* Override with -DZDOOM84_RAYCASTER_COLUMNS=96 for full-detail mode. */
#ifndef ZDOOM84_RAYCASTER_COLUMNS
#define ZDOOM84_RAYCASTER_COLUMNS 64
#endif
#if ZDOOM84_RAYCASTER_COLUMNS < 1 || ZDOOM84_RAYCASTER_COLUMNS > ZDOOM84_LOGICAL_WIDTH
#error "ZDOOM84_RAYCASTER_COLUMNS must be between 1 and logical width"
#endif

typedef struct
{
    int32_t x;
    int32_t y;
} raycaster_vector;

typedef struct
{
    player_pos position;
    uint16_t angle;
    raycaster_vector forward;
    raycaster_vector right;
    uint16_t basis_angle;
    uint8_t basis_valid;
} raycaster_player;

typedef struct
{
    uint16_t columns;
    uint16_t wall_hits;
    uint16_t dda_steps;
    uint16_t max_steps;
    uint32_t frame;
} raycaster_stats;

void raycaster_init_player(raycaster_player *player);
void raycaster_refresh_basis(raycaster_player *player);
void raycaster_move_player(raycaster_player *player, int32_t distance);
void raycaster_move_player_vector(raycaster_player *player,
                                  int32_t forward_distance,
                                  int32_t lateral_distance);
void raycaster_turn_player(raycaster_player *player, int16_t turns);
void raycaster_direction(uint16_t angle, int32_t *x, int32_t *y);
void raycaster_render(const raycaster_player *player,
                      const struct object_world *world,
                      raycaster_stats *stats);

#endif
