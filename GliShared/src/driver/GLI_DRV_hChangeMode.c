#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"

long __cdecl GLI_DRV_hChangeMode(int fullscreen, long width, long height, long bpp)
{
    int result;

    result = GLI_g_IsGliInit();
    if (result == 0) {
        return 0;
    }

    GLI_g_p_stDevice->ReleaseDeviceObjects(0);
    result = GLI_g_p_stDevice->CreateOrResetDevice(GLI_g_WindowHandle, fullscreen, width, height, bpp);
    if (result == 0) {
        GLI_g_p_stDevice->DestroyOrCleanupDevice();
    }
    return result;
}
