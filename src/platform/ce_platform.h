#ifndef ZDOOM84_CE_PLATFORM_H
#define ZDOOM84_CE_PLATFORM_H

#include <stdint.h>

#define ZDOOM84_LOGICAL_WIDTH 96
#define ZDOOM84_LOGICAL_HEIGHT 64
/* Override with -DZDOOM84_LOGICAL_SCALE=2 for the smaller 2x mode. */
#ifndef ZDOOM84_LOGICAL_SCALE
#define ZDOOM84_LOGICAL_SCALE 3
#endif
#define ZDOOM84_DISPLAY_WIDTH 320
#define ZDOOM84_DISPLAY_HEIGHT 240
#define ZDOOM84_LOGICAL_OFFSET_X ((ZDOOM84_DISPLAY_WIDTH - (ZDOOM84_LOGICAL_WIDTH * ZDOOM84_LOGICAL_SCALE)) / 2)
#define ZDOOM84_LOGICAL_OFFSET_Y ((ZDOOM84_DISPLAY_HEIGHT - (ZDOOM84_LOGICAL_HEIGHT * ZDOOM84_LOGICAL_SCALE)) / 2)

void ce_platform_begin(void);
void ce_platform_end(void);
void ce_platform_clear(uint8_t color);
uint8_t ce_platform_poll_key(void);
uint8_t ce_platform_wait_key(void);

/*
 * The platform does not own or modify the logical framebuffer.
 * It only scales the supplied 96x64 buffer to the CE display.
 */
void ce_platform_present_logical(const uint8_t *logical_buffer);

#endif
