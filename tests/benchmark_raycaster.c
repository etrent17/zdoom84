#include "renderer/raycaster.h"
#include "world/map.h"

#include <stdint.h>
#include <stdio.h>
#include <time.h>

int main(void)
{
    enum { RENDER_COUNT = 20000 };
    raycaster_player player;
    raycaster_stats stats = {0};
    clock_t start;
    clock_t elapsed;
    unsigned i;

    map_reset();
    raycaster_init_player(&player);
    start = clock();
    for (i = 0; i < RENDER_COUNT; ++i)
        raycaster_render(&player, 0, &stats);
    elapsed = clock() - start;

    printf("columns=%u renders=%u elapsed_ms=%.3f avg_us=%.3f\n",
           (unsigned)stats.columns, RENDER_COUNT,
           (double)elapsed * 1000.0 / (double)CLOCKS_PER_SEC,
           (double)elapsed * 1000000.0 /
               ((double)CLOCKS_PER_SEC * RENDER_COUNT));
    return 0;
}
