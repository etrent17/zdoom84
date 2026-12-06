#include "math/generated/math_tables.h"

#include <stdio.h>

static int failures;

static void check(int condition, const char *message)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

int main(void)
{
    unsigned i;

    check(zdoom84_sine_table[0] == 0, "sine table starts at zero");
    check(zdoom84_sine_table[64] == ZDOOM84_SINE_TABLE_AMPLITUDE,
          "sine table reaches positive peak");
    check(zdoom84_sine_table[128] == 0, "sine table crosses zero at half turn");
    check(zdoom84_sine_table[192] == -ZDOOM84_SINE_TABLE_AMPLITUDE,
          "sine table reaches negative peak");
    check(zdoom84_sine_table[256] == zdoom84_sine_table[0],
          "sine table closes its interpolation interval");

    for (i = 0; i < 128; ++i)
    {
        check(zdoom84_sine_table[i] == -zdoom84_sine_table[i + 128],
              "sine table has half-turn symmetry");
        if (failures != 0)
        {
            break;
        }
    }

    if (failures != 0)
    {
        return 1;
    }

    puts("math lookup-table tests passed");
    return 0;
}
