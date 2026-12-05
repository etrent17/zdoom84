#include "renderer/ui.h"
#include "renderer/renderer.h"
#include "platform/ce_platform.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    gameplay_state state;
    uint8_t baseline[ZDOOM84_LOGICAL_WIDTH * ZDOOM84_LOGICAL_HEIGHT];
    const uint8_t *frame;
    memset(&state, 0, sizeof(state));
    state.player.health = 100;
    state.player.ammo[0] = 50;
    renderer_clear(17);
    ui_draw_gameplay(&state, "TRAINING", "PICKUP");
    frame = renderer_framebuffer();
    if (frame[50 * ZDOOM84_LOGICAL_WIDTH + 50] != 17) {
        fputs("UI overwrote world outside overlays\n", stderr); return 1;
    }
    memcpy(baseline, frame, sizeof(baseline));
    renderer_clear(17);
    state.player.health = 20;
    ui_draw_gameplay(&state, "TRAINING", "PICKUP");
    if (!memcmp(baseline, renderer_framebuffer(), sizeof(baseline))) {
        fputs("health change not displayed\n", stderr); return 1;
    }
    state.player.health = 100;
    state.player.ammo[0] = 9;
    renderer_clear(17);
    ui_draw_gameplay(&state, "TRAINING", "PICKUP");
    if (!memcmp(baseline, renderer_framebuffer(), sizeof(baseline))) {
        fputs("ammo change not displayed\n", stderr); return 1;
    }
    state.menu = MENU_PAUSE;
    state.menu_cursor = 0;
    renderer_clear(17);
    ui_draw_gameplay(&state, "TRAINING", 0);
    memcpy(baseline, renderer_framebuffer(), sizeof(baseline));
    state.menu_cursor = 1;
    renderer_clear(17);
    ui_draw_gameplay(&state, "TRAINING", 0);
    if (!memcmp(baseline, renderer_framebuffer(), sizeof(baseline))) {
        fputs("menu cursor change not displayed\n", stderr); return 1;
    }
    renderer_clear(17);
    ui_draw_gameplay(0, 0, 0);
    if (renderer_framebuffer()[0] != 17) return 1;
    ui_draw_text(-100, -100, "OFFSCREEN", 255);
    ui_draw_transition("CROSSFIRE");
    if (renderer_framebuffer()[0] != 0) return 1;
    puts("UI host tests passed");
    return 0;
}
