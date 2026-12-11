#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) void __cdecl GLI_DRV_vOptimizedWindowedMode(void)
{
    GLI_g_bWindowedModeIsOptimized = TRUE;
    GLI_vComputeWindowedSize();
}
