#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) void __cdecl GLI_DRV_vFlipDevice(long lSwapInterval)
{
    if (!GLI_g_IsGliInit())
        return;
    GLI_g_GliBigGlobals->lDisplayMenuIsDetected = 0;
    GLI_g_GliBigGlobals->lAMirrorIsDetected = 0;
    grSstIdle();
    if (GLI_g_bWindowedMode) {
        GLI_vCopyBackBufferToWindow();
        return;
    }
    grBufferSwap(lSwapInterval);
    grSstIdle();
}
