#ifdef WIN32
#include <windows.h>
#endif

#include "ERM/CpaError.h"

HWND g_hWndHdl4Request = C_hNoWindowTreatment;

/* Erm_fn_iMessageBox: ERM/sdl_erm.c */

void Erm_fn_vSetWndHdl4Request(HWND hWin)
{
    g_hWndHdl4Request = hWin;
}
