#ifndef ZDOOM84_SCALER_H
#define ZDOOM84_SCALER_H

#include <stdint.h>

/*
 * Expands the renderer's 96x64 logical image into a 3x scaled region.
 * The destination points to the region's top-left pixel and must provide
 * at least 288 pixels per row.
 */
void ce_platform_scale_logical(const uint8_t *logical_buffer,
                               uint8_t *display_buffer,
                               int display_stride);

#endif
