#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) long __cdecl GLI_DRV_fnl_EnumModes(char *driverName, char *deviceName)
{
    long i;

    for (i = 0; i < GLI_C_lNbGlideResolutions; i++) {
        if (!GLI_g_a_stGlideResolution[i].bListed
         && GLI_bTestGlideResolution(GLI_g_a_stGlideResolution[i].xResolution)) {
            GLI_g_a_stGlideResolution[i].bListed = TRUE;
            GLI_g_AddDisplayMode(1, GLI_g_a_stGlideResolution[i].lWidth, GLI_g_a_stGlideResolution[i].lHeight, 16);
        }
    }
    return TRUE;
}
