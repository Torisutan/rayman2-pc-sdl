#include "GAM/GAM_globals.h"
#include "GLI/ui_reset_redraw.h"

/* 0x005010E8 */
extern char GAM_PC_gs_aszUiSurfaceName[0x2E0];

/* 0x00419B50 */
void fn_vAskToDisplayVignette(char *szName)
{
    if (szName)
    {
        GAM_g_ucRefreshUi = 1;
        GLI_PC_fn_vSetProgressUiNameAndFormat((struct GLI_PC_stProgressUi *)GAM_PC_gs_aszUiSurfaceName, szName, 2);
    }
    else
    {
        GAM_g_ucRefreshUi = 0;
        GLI_PC_fn_vDisableProgressUiAndClearName((struct GLI_PC_stProgressUi *)GAM_PC_gs_aszUiSurfaceName);
    }
}
