#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) void __cdecl GLI_DRV_vGetStats(unsigned long *out0, unsigned long *out1)
{
    GrSstPerfStats_t stStats;

    if (!GLI_g_IsGliInit())
        return;
    grSstPerfStats(&stStats);
    *out0 = stStats.pixelsIn / 3072;
    *out1 = (stStats.pixelsIn - stStats.chromaFail - stStats.zFuncFail - stStats.aFuncFail) / 3072;
    grSstResetPerfStats();
}
