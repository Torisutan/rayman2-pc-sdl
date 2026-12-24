#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"

int __cdecl GLI_DRV_bPrepareForGliWindowed(void *hwnd)
{
    int result;

    if (GLI_g_IsGliInit() == 0) {
        return 0;
    }

    GLI_g_p_stDevice->ReleaseDeviceObjects(0);
    GLI_g_WindowHandle = hwnd;
    result = GLI_g_p_stDevice->CreateOrResetDevice(hwnd, FALSE, 0, 0, 0);
    return result == 0;
}
