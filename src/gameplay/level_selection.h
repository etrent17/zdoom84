#ifndef ZDOOM84_GAMEPLAY_LEVEL_SELECTION_H
#define ZDOOM84_GAMEPLAY_LEVEL_SELECTION_H

#include "gameplay.h"
#include "world/levels.h"

const level_definition_t *gameplay_current_level(const gameplay_state *state);
int gameplay_activate_current_level(const gameplay_state *state);

#endif
