#include "pacing.h"

void pacing_init(game_pacing *p, uint32_t now, uint32_t quantum)
{
    p->previous = now;
    p->pending = 0;
    p->quantum = quantum ? quantum : 1;
}

void pacing_update(game_pacing *p, uint32_t now)
{
    uint32_t elapsed = now - p->previous;
    p->previous = now;
    p->pending = elapsed > UINT32_MAX - p->pending ? UINT32_MAX : p->pending + elapsed;
}

int pacing_take_tick(game_pacing *p)
{
    if (p->pending < p->quantum) return 0;
    p->pending -= p->quantum;
    return 1;
}
