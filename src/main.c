#include <ti/getcsc.h>
#include <graphx.h>

int main(void)
{
    gfx_Begin();
    gfx_SetDrawBuffer();

    gfx_FillScreen(0);
    gfx_SetTextFGColor(255);
    gfx_PrintStringXY("zDoom84 CE bring-up", 88, 112);
    gfx_PrintStringXY("Press any key to exit", 88, 128);

    gfx_SwapDraw();

    while (!os_GetCSC())
    {
    }

    gfx_End();
    return 0;
}
