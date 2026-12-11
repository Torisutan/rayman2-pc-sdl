#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) void __cdecl GLI_DRV_vActivateGli(HWND hwnd, int active)
{
    if (active)
        grSstControl(GR_CONTROL_ACTIVATE);
    else
        grSstControl(GR_CONTROL_DEACTIVATE);
}
