#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"

void __cdecl GLI_DRV_vCloseDriver(void)
{
    GLI_g_p_stDevice->ReleaseDeviceObjects(1);
}
