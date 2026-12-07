#include "GAM/GAM_globals.h"
#include "GLI/ui_reset_redraw.h"
#include "GLI/GLI_globals.h"

/* 0x005010E8 */
GLI_PC_tdstProgressUi GAM_PC_g_stUiSurface;

/* 0x00419B50 */
void fn_vAskToDisplayVignette(char *szName)
{
    if (szName)
    {
        GAM_g_ucRefreshUi = 1;
        GLI_PC_fn_vSetProgressUiNameAndFormat(&GAM_PC_g_stUiSurface, szName, 2);
    }
    else
    {
        GAM_g_ucRefreshUi = 0;
        GLI_PC_fn_vDisableProgressUiAndClearName(&GAM_PC_g_stUiSurface);
    }
}
