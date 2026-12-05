#include "platform/settings_ce.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"storage failure line %d: %s\n",__LINE__,#x); return 1; } } while(0)
static uint8_t file[SETTINGS_BYTES];
static unsigned length, exists, fail_open, fail_read, fail_write, fail_close;
uint8_t ti_Open(const char *name,const char *mode) { if (strcmp(name,"ZD84CFG") || fail_open) return 0; if (*mode=='w') { exists=1; length=0; } return exists ? 1 : 0; }
int ti_Close(uint8_t h) { return h && !fail_close; }
uint16_t ti_GetSize(uint8_t h) { return h ? (uint16_t)length : 0; }
size_t ti_Read(void *p,size_t size,size_t count,uint8_t h) { if (!h || fail_read || size!=1 || count>length) return 0; memcpy(p,file,count); return count; }
size_t ti_Write(const void *p,size_t size,size_t count,uint8_t h) { if (!h || fail_write || size!=1 || count>sizeof(file)) return 0; memcpy(file,p,count); length=count; return count; }
int main(void) {
    game_settings a,b; settings_defaults(&a); a.difficulty=DIFFICULTY_HARD; a.controls=CONTROLS_NUMBERS; a.sound_enabled=0;
    settings_defaults(&b); CHECK(!ce_settings_load(&b) && b.difficulty==DIFFICULTY_NORMAL);
    CHECK(ce_settings_save(&a)); CHECK(ce_settings_load(&b));
    CHECK(b.difficulty==a.difficulty && b.controls==a.controls && b.sound_enabled==a.sound_enabled);
    file[4]^=1; CHECK(!ce_settings_load(&b) && b.difficulty==DIFFICULTY_HARD); file[4]^=1;
    length--; CHECK(!ce_settings_load(&b)); length++;
    fail_read=1; CHECK(!ce_settings_load(&b)); fail_read=0;
    fail_close=1; CHECK(!ce_settings_load(&b)); fail_close=0;
    fail_open=1; CHECK(!ce_settings_save(&a)); fail_open=0;
    fail_write=1; CHECK(!ce_settings_save(&a)); fail_write=0;
    puts("settings AppVar tests passed"); return 0;
}
