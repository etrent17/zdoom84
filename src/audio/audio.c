#include "audio.h"
#include "assets/generated/sound_menu_move.h"
#include "assets/generated/sound_fire.h"
#include "assets/generated/sound_pickup.h"
#include "assets/generated/sound_hurt.h"
#include "assets/generated/sound_complete.h"
typedef struct { const uint8_t *samples; uint16_t count, rate; } effect;
#define EFFECT(n) {n##_samples, n##_SAMPLE_COUNT, n##_RATE}
static const effect effects[SOUND_COUNT] = { EFFECT(sound_menu_move), EFFECT(sound_fire), EFFECT(sound_pickup), EFFECT(sound_hurt), EFFECT(sound_complete) };
void audio_init(audio_state *a, const audio_backend *backend, int enabled) {
    if (!a) return;
    a->backend=0; a->enabled=enabled != 0; a->available=0;
    if (backend && backend->init && backend->play && backend->init(backend->context)) { a->backend=backend; a->available=1; }
}
void audio_set_enabled(audio_state *a, int enabled) { if (a) { if (!enabled) audio_stop(a); a->enabled=enabled != 0; } }
int audio_play(audio_state *a, sound_id id) {
    const effect *e;
    if (!a || !a->enabled || !a->available || (unsigned)id >= SOUND_COUNT) return 0;
    e=&effects[id];
    if (!a->backend->play(a->backend->context,e->samples,e->count,e->rate)) { audio_stop(a); a->available=0; return 0; }
    return 1;
}
void audio_stop(audio_state *a) { if (a && a->available && a->backend->stop) a->backend->stop(a->backend->context); }
void audio_shutdown(audio_state *a) {
    if (!a) return;
    if (a->backend && a->backend->shutdown) a->backend->shutdown(a->backend->context);
    a->backend=0; a->available=0;
}
