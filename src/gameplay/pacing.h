#ifndef ZDOOM84_PACING_H
#define ZDOOM84_PACING_H
#include <stdint.h>

typedef struct {
    uint32_t previous;
    uint32_t pending;
    uint32_t quantum;
} game_pacing;

void pacing_init(game_pacing *pacing, uint32_t now, uint32_t quantum);
void pacing_update(game_pacing *pacing, uint32_t now);
int pacing_take_tick(game_pacing *pacing);
#endif
