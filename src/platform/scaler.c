#include "scaler.h"

#include "ce_platform.h"
#include <string.h>

void ce_platform_scale_logical(const uint8_t *logical_buffer,
                               uint8_t *display_buffer,
                               int display_stride)
{
    int logical_y;
    int logical_x;

    for (logical_y = 0; logical_y < ZDOOM84_LOGICAL_HEIGHT; ++logical_y)
    {
        const uint8_t *logical_row =
            &logical_buffer[logical_y * ZDOOM84_LOGICAL_WIDTH];

        uint8_t *display_row =
            &display_buffer[logical_y * ZDOOM84_LOGICAL_SCALE * display_stride];

#if ZDOOM84_LOGICAL_SCALE == 2
        /* Write both horizontal pixels together, then duplicate the row. */
        for (logical_x = 0; logical_x < ZDOOM84_LOGICAL_WIDTH; ++logical_x)
        {
            uint8_t color = logical_row[logical_x];
            display_row[logical_x * 2] = color;
            display_row[logical_x * 2 + 1] = color;
        }
        memcpy(display_row + display_stride,
               display_row,
               ZDOOM84_LOGICAL_WIDTH * 2);
#else
        int scale_y;
        for (logical_x = 0; logical_x < ZDOOM84_LOGICAL_WIDTH; ++logical_x)
        {
            uint8_t color = logical_row[logical_x];
            int display_x = logical_x * ZDOOM84_LOGICAL_SCALE;

            for (int scale_x = 0; scale_x < ZDOOM84_LOGICAL_SCALE; ++scale_x)
                display_row[display_x + scale_x] = color;
        }
        for (scale_y = 1; scale_y < ZDOOM84_LOGICAL_SCALE; ++scale_y)
            memcpy(display_row + scale_y * display_stride,
                   display_row,
                   ZDOOM84_LOGICAL_WIDTH * ZDOOM84_LOGICAL_SCALE);
#endif
    }
}
