#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) void __cdecl GLI_DRV_vClearZBufferRegion(LONG x0, LONG x1, LONG y0, LONG y1)
{
    GLI_g_GliBigGlobals->lDisplayMenuIsDetected = 1;
    GLI_SetBeginSceneOpaqueTextureState();
}
