#ifdef WIN32
#include <windows.h>
#endif
#include <stdlib.h>
#include <string.h>
#ifdef WIN32
#include <tlhelp32.h>
#endif

#include "acp_base.h"
#include "MMG/Specif/PC_Init.h"

#include "acp_opfi.h"
#include "app/regress.h"

#include "GLI/Init_Gli.h"
#include "GAM/Specif/PC_GameITF.h"

void __cdecl MMG_fn_vInit(int bInitMMG)
{

    /* Copy protection removed: no private import table, no CD drive search. The CD fallback
       paths ("<drive>\\<path>") resolve against the working directory. */
    if (bInitMMG) {
        g_cCDROM = '.';
    }
}

/* 0x510BF0 */
void GAM_PC_fn_vFreeMmgTableAndHelperDll(void)
{
}
