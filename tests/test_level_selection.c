#include "gameplay/gameplay.h"
#include "gameplay/level_selection.h"

#include <stdio.h>

int main(void)
{
    gameplay_state state;
    const level_definition_t *level;

    gameplay_init(&state);
    level = gameplay_current_level(&state);
    if (level == 0 || level->asset_id != 0x0100u || !gameplay_activate_current_level(&state)) return 1;
    if (!gameplay_reach_exit(&state)) return 1;
    level = gameplay_current_level(&state);
    if (level == 0 || level->asset_id != 0x0101u || !gameplay_activate_current_level(&state)) return 1;
    puts("level selection host tests passed");
    return 0;
}
