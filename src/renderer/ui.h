#ifndef ZDOOM84_UI_H
#define ZDOOM84_UI_H

#include "gameplay/gameplay.h"
#include "gameplay/settings.h"

/* Draw after the world; text is clipped to the logical framebuffer. */
void ui_draw_text(int x, int y, const char *text, unsigned char color);
void ui_draw_gameplay(const gameplay_state *state, const char *level_name,
                      const char *status);
void ui_draw_transition(const char *level_name);
void ui_draw_attract(void);
void ui_draw_options(const game_settings *settings, uint8_t cursor);
void ui_draw_debug_metrics(uint32_t frame_ms, unsigned ticks);

#endif
