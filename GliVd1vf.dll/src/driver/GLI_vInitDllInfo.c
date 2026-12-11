#include "GliDX6vf/GliDX6vf.h"

/* 0x1000b348 */
static GLI_tdstDllInfo GLI_g_stDefaultDllInfo = { "Glide2", "Voodoo Graphics Glide 2 Driver", "1.0.0", 0 };

GLI_tdstDllInfo GLI_g_stDllInfo;    /* 0x1020bd80 */

/* 0x10008540 */
void __cdecl GLI_vInitDllInfo(void)
{
    GLI_g_stDllInfo = GLI_g_stDefaultDllInfo;
}
