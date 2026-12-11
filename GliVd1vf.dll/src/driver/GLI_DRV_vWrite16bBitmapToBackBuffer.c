#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) void __cdecl GLI_DRV_vWrite16bBitmapToBackBuffer(void *pSrc, LONG lW, LONG lH,
                                    LONG lDestLeft, LONG lDestTop, LONG lDestRight, LONG lDestBottom)
{
    GrLfbInfo_t stInfo;

    stInfo.size = sizeof(GrLfbInfo_t);
    if (!grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT,
                   FXFALSE, &stInfo))
        return;
    GLI_g_BlitStretched16b(lDestRight - lDestLeft + 1, lDestBottom - lDestTop + 1,
                           (unsigned short *)stInfo.lfbPtr + lDestTop * (stInfo.strideInBytes >> 1) + lDestLeft,
                           stInfo.strideInBytes >> 1, lW, lH, pSrc);
    grLfbUnlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER);
}
