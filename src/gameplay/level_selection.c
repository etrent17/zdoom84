#include "level_selection.h"

const level_definition_t *gameplay_current_level(const gameplay_state *state)
{
    return state == 0 ? 0 : levels_get(state->level_id);
}

int gameplay_activate_current_level(const gameplay_state *state)
{
    const level_definition_t *level = gameplay_current_level(state);
    return level != 0 && levels_activate(state->level_id);
}
