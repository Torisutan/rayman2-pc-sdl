#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/devinfo.h"

GLI_tdfn_lAddDisplayInfo GLI_g_pAddDisplayInfo;     /* 0x1000b74c */

__declspec(dllexport) long __cdecl GLI_DRV_fn_lGetAllDisplayConfig(GLI_tdfn_lAddDisplayInfo p_fn_lAddDisplayInfo)
{
    tdstGliCaps stCaps;
    long lDisplay, lDevice, lMode;
    long i;

    GLI_g_pAddDisplayInfo = p_fn_lAddDisplayInfo;
    if (!p_fn_lAddDisplayInfo(0, 0, 0, "miscvoodoodetect", 3))
        return FALSE;
    GLI_g_pAddDisplayInfo(0, 0, 0, "dll_bmp", 1);
    lDisplay = GLI_g_pAddDisplayInfo(0, 0, 0, "dispadd", 0);
    GLI_g_pAddDisplayInfo(lDisplay, 0, 0, "dispname", (long)"");
    GLI_g_pAddDisplayInfo(lDisplay, 0, 0, "dispdesc", (long)"---");
    lDevice = GLI_g_pAddDisplayInfo(lDisplay, 0, 0, "dev_add", 0);
    GLI_g_pAddDisplayInfo(lDisplay, lDevice, 0, "dev_name", (long)"");
    GLI_g_pAddDisplayInfo(lDisplay, lDevice, 0, "dev_desc", (long)"---");

    grGlideInit();
    if (grSstQueryHardware(&GLI_g_stHwConfig)) {
        grSstSelect(0);
        for (i = 0; i < GLI_C_lNbGlideResolutions; i++) {
            if (!GLI_g_a_stGlideResolution[i].bListed
             && GLI_bTestGlideResolution(GLI_g_a_stGlideResolution[i].xResolution)) {
                lMode = GLI_g_pAddDisplayInfo(lDisplay, lDevice, 0, "modeadd", 0);
                GLI_g_pAddDisplayInfo(lDisplay, lDevice, lMode, "modefs", 1);
                GLI_g_pAddDisplayInfo(lDisplay, lDevice, lMode, "modebpp", 16);
                GLI_g_pAddDisplayInfo(lDisplay, lDevice, lMode, "modew", GLI_g_a_stGlideResolution[i].lWidth);
                GLI_g_pAddDisplayInfo(lDisplay, lDevice, lMode, "modeh", GLI_g_a_stGlideResolution[i].lHeight);
            }
        }
    }
    GLI_vFillGliCaps(&stCaps, &GLI_g_stHwConfig);
    GLI_g_pAddDisplayInfo(lDisplay, lDevice, 0, "dev_caps", (long)&stCaps);
    grGlideShutdown();
    return TRUE;
}
