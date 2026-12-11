#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) void __cdecl GLI_DRV_vClearDevice(int clearZBuffer, int clearColor, unsigned int color)
{
    if (!GLI_g_IsGliInit())
        return;
    if (clearColor)
        grColorMask(FXTRUE, FXFALSE);
    else
        grColorMask(FXFALSE, FXFALSE);
    if (clearZBuffer)
        grDepthMask(FXTRUE);
    else
        grDepthMask(FXFALSE);
    grBufferClear(color, 0, GR_WDEPTHVALUE_FARTHEST);
    grColorMask(FXTRUE, FXFALSE);
    grDepthMask(FXTRUE);
}
