#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) void __cdecl GLI_DRV_vPrepareForGliFullScreen(HWND hwnd)
{
    while (!GLI_g_bWindowedObjectsFree)
        ;
    GLI_g_lWindowedWidth = GLI_g_lScreenWidth;
    GLI_g_lWindowedHeight = GLI_g_lScreenHeight;
    GLI_g_bWindowedMode = FALSE;
    GLI_vReleaseWindowedObjects();
    grSstControl(GR_CONTROL_ACTIVATE);
}
