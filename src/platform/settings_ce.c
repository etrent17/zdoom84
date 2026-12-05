#include "settings_ce.h"
#include <fileioc.h>

/* A dedicated versioned AppVar leaves the existing gameplay save untouched. */
#define SETTINGS_APPVAR "ZD84CFG"
int ce_settings_load(game_settings *settings) {
    uint8_t bytes[SETTINGS_BYTES];
    uint8_t handle=ti_Open(SETTINGS_APPVAR, "r");
    int ok;
    if (!handle) return 0;
    ok=ti_GetSize(handle)==SETTINGS_BYTES && ti_Read(bytes,1,SETTINGS_BYTES,handle)==SETTINGS_BYTES;
    if (!ti_Close(handle)) ok=0;
    return ok && settings_decode(settings,bytes,SETTINGS_BYTES);
}
int ce_settings_save(const game_settings *settings) {
    uint8_t bytes[SETTINGS_BYTES]; uint8_t handle; int ok;
    if (!settings_encode(settings,bytes)) return 0;
    handle=ti_Open(SETTINGS_APPVAR,"w");
    if (!handle) return 0;
    ok=ti_Write(bytes,1,SETTINGS_BYTES,handle)==SETTINGS_BYTES;
    if (!ti_Close(handle)) ok=0;
    return ok;
}
