#ifndef ZDOOM84_AUDIO_H
#define ZDOOM84_AUDIO_H
#include <stdint.h>
typedef enum { SOUND_MENU, SOUND_FIRE, SOUND_PICKUP, SOUND_HURT, SOUND_COMPLETE, SOUND_COUNT } sound_id;
typedef struct {
    int (*init)(void *context);
    /* Must enqueue without blocking; the sample memory remains valid. */
    int (*play)(void *context, const uint8_t *samples, uint16_t count, uint16_t rate);
    void (*stop)(void *context);
    void (*shutdown)(void *context);
    void *context;
} audio_backend;
typedef struct { const audio_backend *backend; uint8_t available, enabled; } audio_state;
void audio_init(audio_state *audio, const audio_backend *backend, int enabled);
void audio_set_enabled(audio_state *audio, int enabled);
int audio_play(audio_state *audio, sound_id id);
void audio_stop(audio_state *audio);
void audio_shutdown(audio_state *audio);
#endif
