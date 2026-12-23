#define INITGUID
#include "GliVd1vf/GliVd1vf_State.h"

HWND GLI_g_WindowHandle = NULL;                             /* 0x1000b718 */
LPDIRECTDRAW GLI_g_lpDD = NULL;                             /* 0x1000b71c */
LPDIRECTDRAW2 GLI_g_lpDD2 = NULL;                           /* 0x1000b720 */
LPDIRECTDRAWSURFACE GLI_g_lpDDSPrimary = NULL;              /* 0x1000b724 */
LPDIRECTDRAWSURFACE GLI_g_lpDDSCopy = NULL;                 /* 0x1000b728 */
LPDIRECTDRAWCLIPPER GLI_g_lpDDClipper = NULL;               /* 0x1000b72c */
long GLI_g_bWindowedModeIsOptimized = 0;                    /* 0x1000b730 */

void GLI_vComputeWindowedSize(void)
{
    if (GLI_g_bWindowedModeIsOptimized) {
        GLI_g_lWindowedWidth = GLI_g_bWindowedMode ? 320 : GLI_g_lScreenWidth;
        GLI_g_lWindowedHeight = GLI_g_bWindowedMode ? 200 : GLI_g_lScreenHeight;
    } else {
        GLI_g_lWindowedWidth = GLI_g_lScreenWidth;
        GLI_g_lWindowedHeight = GLI_g_lScreenHeight;
    }
}

__declspec(dllexport) long __cdecl GLI_DRV_bWindowedModeIsOptimized(void)
{
    return GLI_g_bWindowedModeIsOptimized;
}

__declspec(dllexport) void __cdecl GLI_DRV_vOptimizedWindowedMode(void)
{
    GLI_g_bWindowedModeIsOptimized = TRUE;
    GLI_vComputeWindowedSize();
}

__declspec(dllexport) void __cdecl GLI_DRV_vNonOptimizedWindowedMode(void)
{
    GLI_g_bWindowedModeIsOptimized = FALSE;
    GLI_vComputeWindowedSize();
}

void GLI_vReleaseWindowedObjects(void)
{
    while (!GLI_g_bWindowedObjectsFree)
        ;
    if (GLI_g_lpDDClipper != NULL) {
        GLI_g_lpDDClipper->lpVtbl->Release(GLI_g_lpDDClipper);
        GLI_g_lpDDClipper = NULL;
    }
    if (GLI_g_lpDDSCopy != NULL) {
        GLI_g_lpDDSCopy->lpVtbl->Release(GLI_g_lpDDSCopy);
        GLI_g_lpDDSCopy = NULL;
    }
    if (GLI_g_lpDDSPrimary != NULL) {
        GLI_g_lpDDSPrimary->lpVtbl->Release(GLI_g_lpDDSPrimary);
        GLI_g_lpDDSPrimary = NULL;
    }
    if (GLI_g_lpDD2 != NULL) {
        GLI_g_lpDD2->lpVtbl->Release(GLI_g_lpDD2);
        GLI_g_lpDD2 = NULL;
    }
    if (GLI_g_lpDD != NULL) {
        GLI_g_lpDD->lpVtbl->Release(GLI_g_lpDD);
        GLI_g_lpDD = NULL;
    }
    GLI_g_bWindowedObjectsFree = TRUE;
}

__declspec(dllexport) long __cdecl GLI_DRV_bPrepareForGliWindowed(HWND hwnd)
{
    DDSURFACEDESC ddsd;
    RECT rect;
    HRESULT hr;

    GLI_g_bWindowedMode = FALSE;
    GLI_g_WindowHandle = hwnd;
    hr = DirectDrawCreate(NULL, &GLI_g_lpDD, NULL);
    if (hr != DD_OK) {
        GLI_g_lpDD = NULL;
        return FALSE;
    }
    hr = GLI_g_lpDD->lpVtbl->QueryInterface(GLI_g_lpDD, &IID_IDirectDraw2, (LPVOID *)&GLI_g_lpDD2);
    if (hr != DD_OK) {
        GLI_g_bWindowedObjectsFree = TRUE;
        GLI_vReleaseWindowedObjects();
        return FALSE;
    }
    hr = GLI_g_lpDD2->lpVtbl->SetCooperativeLevel(GLI_g_lpDD2, hwnd, DDSCL_NORMAL);
    if (hr != DD_OK) {
        GLI_g_bWindowedObjectsFree = TRUE;
        GLI_vReleaseWindowedObjects();
        return FALSE;
    }

    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    ddsd.dwFlags = DDSD_CAPS;
    ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    GLI_g_bWindowedObjectsFree = FALSE;
    hr = GLI_g_lpDD2->lpVtbl->CreateSurface(GLI_g_lpDD2, &ddsd, &GLI_g_lpDDSPrimary, NULL);
    if (hr != DD_OK) {
        GLI_g_bWindowedObjectsFree = TRUE;
        GLI_vReleaseWindowedObjects();
        return FALSE;
    }
    hr = GLI_g_lpDD2->lpVtbl->CreateClipper(GLI_g_lpDD2, 0, &GLI_g_lpDDClipper, NULL);
    if (hr != DD_OK) {
        GLI_g_bWindowedObjectsFree = TRUE;
        GLI_vReleaseWindowedObjects();
        return FALSE;
    }
    hr = GLI_g_lpDDClipper->lpVtbl->SetHWnd(GLI_g_lpDDClipper, 0, hwnd);
    if (hr != DD_OK) {
        GLI_g_bWindowedObjectsFree = TRUE;
        GLI_vReleaseWindowedObjects();
        return FALSE;
    }
    hr = GLI_g_lpDDSPrimary->lpVtbl->SetClipper(GLI_g_lpDDSPrimary, GLI_g_lpDDClipper);
    if (hr != DD_OK) {
        GLI_g_bWindowedObjectsFree = TRUE;
        GLI_vReleaseWindowedObjects();
        return FALSE;
    }

    GetClientRect(hwnd, &rect);
    GLI_g_bWindowedMode = TRUE;
    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    ddsd.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;
    GLI_vComputeWindowedSize();
    ddsd.dwHeight = GLI_g_lWindowedHeight;
    ddsd.dwWidth = GLI_g_lWindowedWidth;
    hr = GLI_g_lpDD2->lpVtbl->CreateSurface(GLI_g_lpDD2, &ddsd, &GLI_g_lpDDSCopy, NULL);
    if (hr != DD_OK) {
        GLI_g_bWindowedObjectsFree = TRUE;
        GLI_g_bWindowedMode = FALSE;
        GLI_vReleaseWindowedObjects();
        return FALSE;
    }
    grSstControl(GR_CONTROL_DEACTIVATE);
    GLI_g_bWindowedObjectsFree = TRUE;
    return TRUE;
}

__declspec(dllexport) void __cdecl GLI_DRV_vActivateGli(HWND hwnd, int active)
{
    if (active)
        grSstControl(GR_CONTROL_ACTIVATE);
    else
        grSstControl(GR_CONTROL_DEACTIVATE);
}

__declspec(dllexport) void __cdecl GLI_DRV_vPrepareForGliFullScreen(HWND hwnd)
{
    while (!GLI_g_bWindowedObjectsFree)
        ;
    GLI_g_lWindowedWidth = GLI_g_lScreenWidth;
    GLI_g_lWindowedHeight = GLI_g_lScreenHeight;
    GLI_g_bWindowedMode = FALSE;
    GLI_vReleaseWindowedObjects();
    grSstControl(GR_CONTROL_ACTIVATE);
}

void GLI_vCopyBackBufferToWindow(void)
{
    DDSURFACEDESC ddsd;
    GrLfbInfo_t info;
    RECT rcSrc, rcDest;
    POINT pt;
    unsigned long *p_ulSrc, *p_ulSrcEnd, *p_ulDest;
    unsigned long ulLine, ulNbLines, ulWidth;
    long lPitch;
    HRESULT hr;

    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    GLI_g_bWindowedObjectsFree = FALSE;
    if (GLI_g_lpDDSCopy != NULL && GLI_g_lpDDSPrimary != NULL) {

        grLfbLock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT, FXFALSE, &info);
        hr = GLI_g_lpDDSCopy->lpVtbl->Lock(GLI_g_lpDDSCopy, NULL, &ddsd, DDLOCK_WAIT, NULL);
        if (hr == DD_OK) {
            ulNbLines = ddsd.dwHeight;
            ulWidth = ddsd.dwWidth;
            lPitch = ddsd.lPitch;
            for (ulLine = 0; ulLine < ulNbLines; ulLine++) {
                p_ulSrc = (unsigned long *)info.lfbPtr + ulLine * 512;
                p_ulDest = (unsigned long *)ddsd.lpSurface + ulLine * (lPitch >> 2);
                for (p_ulSrcEnd = p_ulSrc + (ulWidth >> 1); p_ulSrc < p_ulSrcEnd; )
                    *p_ulDest++ = *p_ulSrc++;
            }
            GLI_g_lpDDSCopy->lpVtbl->Unlock(GLI_g_lpDDSCopy, ddsd.lpSurface);
        }
        grLfbUnlock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER);

        rcSrc.left = rcSrc.top = 0;
        rcSrc.right = GLI_g_lWindowedWidth;
        rcSrc.bottom = GLI_g_lWindowedHeight;
        GetClientRect(GLI_g_WindowHandle, &rcDest);
        pt.x = pt.y = 0;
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

__declspec(dllexport) long __cdecl GLI_DRV_bLockDevice(void **screen, LONG *pitch)
{
    GrLfbInfo_t info;

    grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT, FXFALSE, &info);
    *screen = info.lfbPtr;
    *pitch = info.strideInBytes;
    return TRUE;
}

__declspec(dllexport) long __cdecl GLI_DRV_bUnlockDevice(void)
{
    grLfbUnlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER);
    return TRUE;
}
