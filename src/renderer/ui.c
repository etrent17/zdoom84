#include "ui.h"
#include "renderer.h"
#include "palette.h"
#include "platform/ce_platform.h"
#include <stdint.h>

/* Three by five glyphs, top row in the high bits. */
static const uint16_t letters[] = {
    0x7bed,0x6bae,0x7927,0x6b6e,0x79a7,0x79a4,0x797b,0x5bed,0x7497,
    0x124e,0x5bad,0x4927,0x5fed,0x5f6d,0x7b6f,0x7be4,0x7b7b,0x7bed,
    0x79cf,0x7492,0x5b6f,0x5b6a,0x5ffd,0x5aad,0x5a92,0x72a7
};
static const uint16_t digits[] = {
    0x7b6f,0x2492,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf
};
static uint16_t glyph(unsigned char c)
{
    if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 'a' + 'A');
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= '0' && c <= '9') return digits[c - '0'];
    if (c == '-') return 0x01c0;
    if (c == ':') return 0x0410;
    if (c == '>') return 0x4440;
    if (c == '.') return 0x0002;
    return 0;
}
void ui_draw_text(int x, int y, const char *text, unsigned char color)
{
    if (!text) return;
    while (*text && x < ZDOOM84_LOGICAL_WIDTH) {
        uint16_t bits = glyph((unsigned char)*text++);
        int row, col;
        for (row = 0; row < 5; ++row)
            for (col = 0; col < 3; ++col)
                if (bits & (uint16_t)(1u << (14 - row * 3 - col)))
                    renderer_draw_pixel(x + col, y + row, color);
        x += 4;
    }
}
static void draw_number(int x, int y, unsigned value)
{
    char buffer[6];
    int n = 0, i;
    do { buffer[n++] = (char)('0' + value % 10u); value /= 10u; } while (value && n < 5);
    for (i = 0; i < n / 2; ++i) {
        char c = buffer[i]; buffer[i] = buffer[n - i - 1]; buffer[n - i - 1] = c;
    }
    buffer[n] = 0;
    ui_draw_text(x, y, buffer, COLOR_TEXT);
}
static void draw_menu(const gameplay_state *state)
{
    const char *title;
    const char *first = "RESUME";
    const char *second = "OPTIONS";
    const char *third = "QUIT";
    const char *fourth = "";
    switch (state->menu) {
    case MENU_TITLE: title = ""; first = "NEW GAME"; second = "OPTIONS"; third = "QUIT"; break;
    case MENU_PAUSE: title = "PAUSED"; second = "OPTIONS"; third = "TITLE"; fourth = "QUIT"; break;
    case MENU_DEAD: title = "GAME OVER"; first = "RETRY"; second = "TITLE"; break;
    case MENU_LEVEL_COMPLETE: title = "LEVEL COMPLETE"; first = "CONTINUE"; second = "TITLE"; break;
    case MENU_CAMPAIGN_COMPLETE: title = "CAMPAIGN COMPLETE"; first = "RESTART"; second = "TITLE"; break;
    default: return;
    }
    renderer_draw_rect(10, 4, 76, 51, COLOR_PANEL_EDGE);
    renderer_draw_rect(12, 6, 72, 47, COLOR_BLACK);
    renderer_draw_rect(12, 17, 72, 1, COLOR_ACCENT);
    ui_draw_text(18, 9, title, COLOR_TEXT);
    ui_draw_text(24, 21, first, COLOR_TEXT);
    ui_draw_text(24, 29, second, COLOR_TEXT);
    ui_draw_text(24, 37, third, COLOR_TEXT);
    ui_draw_text(24, 45, fourth, COLOR_TEXT);
    if (state->menu_cursor < 4) ui_draw_text(16, 21 + 8 * state->menu_cursor, ">", COLOR_ACCENT);
}
void ui_draw_options(const game_settings *s, uint8_t cursor)
{
    static const char *difficulty[] = {"EASY", "NORMAL", "HARD"};
    if (!s) return;
    renderer_draw_rect(4, 3, 88, 51, COLOR_PANEL_EDGE);
    renderer_draw_rect(6, 5, 84, 47, COLOR_BLACK);
    ui_draw_text(10, 7, "DIFF NEXT GAME", COLOR_TEXT);
    ui_draw_text(14, 16, "DIFFICULTY", COLOR_TEXT);
    ui_draw_text(58, 16, difficulty[s->difficulty < DIFFICULTY_COUNT ? s->difficulty : DIFFICULTY_NORMAL], COLOR_ACCENT);
    ui_draw_text(14, 24, "CONTROLS", COLOR_TEXT);
    ui_draw_text(58, 24, s->controls == CONTROLS_NUMBERS ? "8246" : "ARROWS", COLOR_ACCENT);
    ui_draw_text(14, 32, "BACK", COLOR_TEXT);
    if (cursor < 3) ui_draw_text(8, 16 + 8 * cursor, ">", COLOR_ACCENT);
}
void ui_draw_attract(void)
{
    renderer_draw_rect(8, 52, 80, 10, COLOR_BLACK);
    ui_draw_text(12, 54, "DEMO PRESS A KEY", COLOR_TEXT);
}
void ui_draw_debug_metrics(uint32_t frame_ms, unsigned ticks)
{
    renderer_draw_rect(0, 49, 42, 6, COLOR_BLACK);
    ui_draw_text(1, 50, "MS:", COLOR_ACCENT);
    draw_number(13, 50, frame_ms > 99999u ? 99999u : (unsigned)frame_ms);
    ui_draw_text(27, 50, "T:", COLOR_ACCENT);
    draw_number(35, 50, ticks);
}
void ui_draw_gameplay(const gameplay_state *state, const char *level_name,
                      const char *status)
{
    unsigned ammo_type;
    if (!state) return;
    renderer_draw_rect(0, 55, ZDOOM84_LOGICAL_WIDTH, 9, COLOR_BLACK);
    ui_draw_text(1, 57, "HP", COLOR_TEXT);
    draw_number(13, 57, state->player.health < 0 ? 0u : (unsigned)state->player.health);
    ui_draw_text(32, 57, "AM", COLOR_TEXT);
    ammo_type = state->player.current_weapon == WEAPON_MACHINEGUN ? 1u : 0u;
    draw_number(44, 57, state->player.ammo[ammo_type]);
    ui_draw_text(69, 57, ammo_type ? "MG" : "PISTOL", COLOR_TEXT);
    renderer_draw_rect(0, 0, 72, 7, COLOR_BLACK);
    ui_draw_text(1, 1, level_name, COLOR_TEXT);
    if (status) { renderer_draw_rect(0, 7, 32, 7, COLOR_BLACK); ui_draw_text(1, 8, status, COLOR_ACCENT); }
    if (state->menu != MENU_NONE) draw_menu(state);
}
void ui_draw_transition(const char *level_name)
{
    renderer_draw_rect(0, 0, ZDOOM84_LOGICAL_WIDTH, ZDOOM84_LOGICAL_HEIGHT, COLOR_BLACK);
    ui_draw_text(12, 22, "LEVEL COMPLETE", COLOR_TEXT);
    ui_draw_text(12, 33, level_name, COLOR_TEXT);
}
