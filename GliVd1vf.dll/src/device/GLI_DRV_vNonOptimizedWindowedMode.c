#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) void __cdecl GLI_DRV_vNonOptimizedWindowedMode(void)
{
    GLI_g_bWindowedModeIsOptimized = FALSE;
    GLI_vComputeWindowedSize();
}
