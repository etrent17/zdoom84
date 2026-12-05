#include "scaler.h"

#include "ce_platform.h"

void ce_platform_scale_logical(const uint8_t *logical_buffer,
                               uint8_t *display_buffer,
                               int display_stride)
{
    int logical_y;
    int logical_x;
    int scale_y;

    for (logical_y = 0; logical_y < ZDOOM84_LOGICAL_HEIGHT; ++logical_y)
    {
        const uint8_t *logical_row =
            &logical_buffer[logical_y * ZDOOM84_LOGICAL_WIDTH];

        for (scale_y = 0; scale_y < ZDOOM84_LOGICAL_SCALE; ++scale_y)
        {
            uint8_t *display_row =
                &display_buffer[(logical_y * ZDOOM84_LOGICAL_SCALE + scale_y) *
                                display_stride];

            for (logical_x = 0; logical_x < ZDOOM84_LOGICAL_WIDTH; ++logical_x)
            {
                uint8_t color = logical_row[logical_x];
                int display_x = logical_x * ZDOOM84_LOGICAL_SCALE;

                display_row[display_x] = color;
                display_row[display_x + 1] = color;
                display_row[display_x + 2] = color;
            }
        }
    }
}
