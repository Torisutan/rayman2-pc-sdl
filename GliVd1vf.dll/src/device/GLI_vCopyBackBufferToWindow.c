#include "GliVd1vf/GliVd1vf_State.h"

void GLI_vCopyBackBufferToWindow(void)
{
    DDSURFACEDESC ddsd;
    GrLfbInfo_t info;
    RECT rcSrc, rcDest;
    POINT pt;
    unsigned long *p_ulSrc, *p_ulSrcEnd, *p_ulDest;
    unsigned long ulLine, ulNbLines, ulNbLongs;
    long lDestPitch;
    HRESULT hr;

    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    GLI_g_bWindowedObjectsFree = FALSE;
    if (GLI_g_lpDDSCopy != NULL && GLI_g_lpDDSPrimary != NULL) {

        grLfbLock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT, FXFALSE, &info);
        if (GLI_g_lpDDSCopy->lpVtbl->Lock(GLI_g_lpDDSCopy, NULL, &ddsd, DDLOCK_WAIT, NULL) == DD_OK) {
            ulNbLines = ddsd.dwHeight;
            ulNbLongs = ddsd.dwWidth >> 1;
            lDestPitch = ddsd.lPitch >> 2;
            for (ulLine = 0; ulLine < ulNbLines; ulLine++) {
                p_ulSrc = (unsigned long *)info.lfbPtr + ulLine * 512;
                p_ulDest = (unsigned long *)ddsd.lpSurface + ulLine * lDestPitch;
                for (p_ulSrcEnd = p_ulSrc + ulNbLongs; p_ulSrc < p_ulSrcEnd; )
                    *p_ulDest++ = *p_ulSrc++;
            }
            GLI_g_lpDDSCopy->lpVtbl->Unlock(GLI_g_lpDDSCopy, ddsd.lpSurface);
        }
        grLfbUnlock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER);

        rcSrc.left = 0;
        rcSrc.top = 0;
        rcSrc.right = GLI_g_lWindowedWidth;
        rcSrc.bottom = GLI_g_lWindowedHeight;
        GetClientRect(GLI_g_WindowHandle, &rcDest);
        pt.x = 0;
        pt.y = 0;
        ClientToScreen(GLI_g_WindowHandle, &pt);
        OffsetRect(&rcDest, pt.x, pt.y);
        do {
            hr = GLI_g_lpDDSPrimary->lpVtbl->Blt(GLI_g_lpDDSPrimary, &rcDest, GLI_g_lpDDSCopy, &rcSrc, 0, NULL);
            if (hr == DDERR_SURFACELOST) {
                if (GLI_g_lpDDSPrimary != NULL && GLI_g_lpDDSPrimary->lpVtbl->IsLost(GLI_g_lpDDSPrimary) != DD_OK)
                    GLI_g_lpDDSPrimary->lpVtbl->Restore(GLI_g_lpDDSPrimary);
                if (GLI_g_lpDDSCopy != NULL && GLI_g_lpDDSCopy->lpVtbl->IsLost(GLI_g_lpDDSCopy) != DD_OK)
                    GLI_g_lpDDSCopy->lpVtbl->Restore(GLI_g_lpDDSCopy);
            }
        } while (hr == DDERR_SURFACELOST);
    }
    GLI_g_bWindowedObjectsFree = TRUE;
}
