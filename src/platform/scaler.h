#ifndef ZDOOM84_SCALER_H
#define ZDOOM84_SCALER_H

#include <stdint.h>

/*
 * Expands the renderer's 96x64 logical image into the selected presentation
 * scale. The default is a fast 2x path; compile with
 * -DZDOOM84_LOGICAL_SCALE=3 to use the legacy 3x path.
 */
void ce_platform_scale_logical(const uint8_t *logical_buffer,
                               uint8_t *display_buffer,
                               int display_stride);

#endif
