#ifdef WIN32
#include <windows.h>
#endif

#include "ERM/CpaError.h"

HWND g_hWndHdl4Request = C_hNoWindowTreatment;

#ifdef USE_SDL
/* Erm_fn_iMessageBox: ERM/sdl_erm.c */
#else
int Erm_fn_iMessageBox(char *_szText, char *_szTitle, unsigned int _uiStyle)
{
    HWND hWnd = g_hWndHdl4Request;

    if (hWnd != C_hNoWindowTreatment)
    {
        tdstMsgBox stMsgBox;

        stMsgBox.szText  = _szText;
        stMsgBox.szTitle = _szTitle;
        stMsgBox.uiStyle = _uiStyle;

        SendMessage(hWnd, WM_MESSAGEBOX, C_uiWinCm_RequestMessageBox, (LPARAM)&stMsgBox);

        return stMsgBox.iResult;
    }

    else
        return MessageBox(NULL, _szText, _szTitle, _uiStyle);
}
#endif /* USE_SDL */

void Erm_fn_vSetWndHdl4Request(HWND hWin)
{
    g_hWndHdl4Request = hWin;
}
