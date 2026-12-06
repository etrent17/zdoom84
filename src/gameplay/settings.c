#include "settings.h"
#include "session.h"

static const difficulty_profile profiles[DIFFICULTY_COUNT] = {
    {125, 70, 75, 6, 12, 125}, {100, 50, 100, 10, 16, 100}, {80, 35, 125, 15, 20, 75}
};
void settings_defaults(game_settings *s) { if (s) { s->difficulty = DIFFICULTY_NORMAL; s->controls = CONTROLS_ARROWS; } }
int settings_encode(const game_settings *s, uint8_t out[SETTINGS_BYTES]) {
    unsigned i; uint8_t checksum = 0;
    if (!s || !out || s->difficulty >= DIFFICULTY_COUNT || s->controls >= CONTROLS_COUNT) return 0;
    /* Version 1 byte 6 was the sound preference. Ignore it when reading old
       AppVars; write zero in the reserved byte while retaining the checksum. */
    out[0]='Z'; out[1]='8'; out[2]='S'; out[3]=1; out[4]=s->difficulty; out[5]=s->controls; out[6]=0;
    for (i=0;i<7;++i) checksum ^= out[i];
    out[7]=checksum; return 1;
}
int settings_decode(game_settings *s, const uint8_t *data, unsigned size) {
    game_settings candidate; uint8_t checksum = 0; unsigned i;
    if (!s || !data || size != SETTINGS_BYTES || data[0]!='Z' || data[1]!='8' || data[2]!='S' || data[3]!=1) return 0;
    for (i=0;i<7;++i) checksum ^= data[i];
    candidate.difficulty=data[4]; candidate.controls=data[5];
    if (checksum != data[7] || candidate.difficulty>=DIFFICULTY_COUNT || candidate.controls>=CONTROLS_COUNT) return 0;
    *s=candidate; return 1;
}
const difficulty_profile *settings_profile(uint8_t difficulty) { return &profiles[difficulty < DIFFICULTY_COUNT ? difficulty : DIFFICULTY_NORMAL]; }
uint16_t settings_translate_keys(uint16_t p, uint8_t controls, int menu) {
    uint16_t k=0;
    if ((menu || controls != CONTROLS_NUMBERS) && (p & PHYS_UP)) k |= SESSION_KEY(SESSION_UP);
    if ((menu || controls != CONTROLS_NUMBERS) && (p & PHYS_DOWN)) k |= SESSION_KEY(SESSION_DOWN);
    if ((menu || controls != CONTROLS_NUMBERS) && (p & PHYS_LEFT)) k |= SESSION_KEY(SESSION_LEFT);
    if ((menu || controls != CONTROLS_NUMBERS) && (p & PHYS_RIGHT)) k |= SESSION_KEY(SESSION_RIGHT);
    if (controls == CONTROLS_NUMBERS) {
        if (p & PHYS_8) k |= SESSION_KEY(SESSION_UP);
        if (p & PHYS_2) k |= SESSION_KEY(SESSION_DOWN);
        if (p & PHYS_4) k |= SESSION_KEY(SESSION_LEFT);
        if (p & PHYS_6) k |= SESSION_KEY(SESSION_RIGHT);
        if (p & PHYS_7) k |= SESSION_KEY(SESSION_STRAFE_LEFT);
        if (p & PHYS_9) k |= SESSION_KEY(SESSION_STRAFE_RIGHT);
    } else {
        if (p & PHYS_YEQU) k |= SESSION_KEY(SESSION_STRAFE_LEFT);
        if (p & PHYS_WINDOW) k |= SESSION_KEY(SESSION_STRAFE_RIGHT);
    }
    if (p & PHYS_SELECT) k |= SESSION_KEY(SESSION_SELECT);
    if (p & PHYS_FIRE) k |= SESSION_KEY(SESSION_FIRE);
    if (p & PHYS_BACK) k |= SESSION_KEY(SESSION_BACK);
    return k;
}
