#include <stdlib.h>
#include <string.h>
#include <float.h>
#include "GLI/Specif/PC_DevInfo.h"
#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"
#include "GliDX6vf/GLI_DiagLog.h"
#include "GliDX6vf/clip_staging.h"

BOOL GLI_g_IsFullscreen = TRUE;                             /* 0x1000df44 */
BOOL GLI_g_ActivateGliFlag = TRUE;                          /* 0x1000df48 */

GLI_IDirect3DViewport3 *GLI_g_pDirect3DViewport3 = NULL;    /* 0x1000f1ec */
GLI_IDirect3DDevice3 *GLI_g_pDirect3DDevice3 = NULL;        /* 0x1000f1f0 */
GLI_IDirect3D3 *GLI_g_pDirect3D3 = NULL;                    /* 0x1000f1f4 */
GLI_IDirectDrawSurface4 *GLI_g_pZBufferSurface = NULL;      /* 0x1000f1f8 */
GLI_IDirectDrawSurface4 *GLI_g_pBackBufferSurface = NULL;   /* 0x1000f1fc */
GLI_IDirectDrawSurface4 *GLI_g_pPrimarySurface = NULL;      /* 0x1000f200 */
GLI_IDirectDraw4 *GLI_g_pDirectDraw4 = NULL;                /* 0x1000f204 */
GLI_IDirectDraw *GLI_g_pDirectDraw = NULL;                  /* 0x1000f208 */
HWND GLI_g_WindowHandle = NULL;                             /* 0x1000f20c */
LONG GLI_g_SavedWidth = 0;                                  /* 0x1000f210 */
LONG GLI_g_SavedHeight = 0;                                 /* 0x1000f214 */
LONG GLI_g_SavedBpp = 0;                                    /* 0x1000f218 */

RECT GLI_g_ClientRect;                                      /* 0x1000f220 */
GUID GLI_g_DirectDrawGuid;                                  /* 0x1000f230 */
RECT GLI_g_ScreenRect;                                      /* 0x1000f240 */
GLI_DDCAPS_DX6 GLI_g_HalCaps;                               /* 0x1000f260 */
GUID GLI_g_DeviceGuid;                                      /* 0x1000f3e0 */

__declspec(dllexport) long __cdecl GLI_DRV_bWindowedModeIsOptimized(void)
{
    return 0;
}

__declspec(dllexport) void __cdecl GLI_DRV_vNonOptimizedWindowedMode(void)
{
}

__declspec(dllexport) void __cdecl GLI_DRV_vOptimizedWindowedMode(void)
{
}

__declspec(dllexport) long __cdecl GLI_DRV_bLockDevice(void **screen, LONG *pitch)
{
    DDSURFACEDESC2 desc;
    HRESULT hr;

    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);

    hr = GLI_g_pBackBufferSurface->lpVtbl->Lock(GLI_g_pBackBufferSurface,
                                                NULL,
                                                &desc,
                                                DDLOCK_WAIT | DDLOCK_NOSYSLOCK,
                                                NULL);
    if (hr != 0) {
        return 0;
    }

    *screen = desc.lpSurface;
    *pitch = desc.lPitch;
    return 1;
}

__declspec(dllexport) void __cdecl GLI_DRV_vPrepareForGliFullScreen(HWND hwnd)
{
    if (GLI_g_IsGliInit() == 0) {
        return;
    }

    GLI_ReleaseDeviceObjects(0);
    GLI_g_WindowHandle = hwnd;
    GLI_CreateOrResetDevice(hwnd, TRUE, GLI_g_SavedWidth, GLI_g_SavedHeight, GLI_g_SavedBpp);
    GLI_DRV_vClearDevice(0, 1, 0);
    GLI_g_pPrimarySurface->lpVtbl->Flip(GLI_g_pPrimarySurface, NULL, DDFLIP_WAIT);
    GLI_g_ReloadTextures();
}

__declspec(dllexport) long __cdecl GLI_DRV_bUnlockDevice(void)
{
    return GLI_g_pBackBufferSurface->lpVtbl->Unlock(GLI_g_pBackBufferSurface, NULL) == 0;
}

__declspec(dllexport) void __cdecl GLI_DRV_vActivateGli(HWND hwnd, int active)
{
    GLI_DiagLog("vActivateGli hwnd=%p active=%d (flag was %ld)",
                (void *)hwnd, active, (long)GLI_g_ActivateGliFlag);
    GLI_g_ActivateGliFlag = active;

    if (active != 0) {
        GLI_DRV_vPrepareForGliFullScreen(hwnd);
        GLI_DiagLog("vActivateGli vPrepareForGliFullScreen done");
    }
}

__declspec(dllexport) long __cdecl GLI_DRV_bPrepareForGliWindowed(HWND hwnd)
{
    int result;

    if (GLI_g_IsGliInit() == 0) {
        return 0;
    }

    GLI_ReleaseDeviceObjects(0);
    GLI_g_WindowHandle = hwnd;
    result = GLI_CreateOrResetDevice(hwnd, FALSE, 0, 0, 0);
    return result == 0;
}

__declspec(dllexport) void __cdecl GLI_DRV_vReadaptDisplay(void)
{
    RECT rect;
    LONG screenHeight;
    LONG screenWidth;
    LONG clientHeight;
    LONG clientWidth;

    GetClientRect(GLI_g_WindowHandle, &rect);

    screenHeight = GLI_g_ScreenRect.bottom - GLI_g_ScreenRect.top;
    screenWidth = GLI_g_ScreenRect.right - GLI_g_ScreenRect.left;
    clientHeight = rect.bottom - rect.top;
    clientWidth = rect.right - rect.left;
    if (screenWidth == clientWidth && screenHeight == clientHeight) {
        ClientToScreen(GLI_g_WindowHandle, (POINT *)&rect.left);
        ClientToScreen(GLI_g_WindowHandle, (POINT *)&rect.right);
        GLI_g_ScreenRect = rect;
        return;
    }

    GLI_ReleaseDeviceObjects(0);
    if (GLI_CreateOrResetDevice(GLI_g_WindowHandle, FALSE, 0, 0, 0) == 0) {
        GLI_DestroyOrCleanupDevice();
    }
}

__declspec(dllexport) void __cdecl
GLI_DRV_xInitDriver(HWND hwnd, BOOL fullscreen, LONG width, LONG height, int bpp)
{
    unsigned char *globals;
    int initHr;
    int devHr;

    GLI_DiagLog("xInitDriver ENTER hwnd=%p fullscreen=%d w=%ld h=%ld bpp=%d",
                (void *)hwnd, fullscreen, width, height, bpp);
    GLI_DiagLog("xInitDriver fpu_control=0x%04x ddGuid={%08lx} devGuid={%08lx} devDescFlags=%lu",
                (unsigned int)(_controlfp(0, 0) & 0xffff),
                (unsigned long)GLI_g_DirectDrawGuid.Data1,
                (unsigned long)GLI_g_DeviceGuid.Data1,
                (unsigned long)GLI_g_DeviceDescFlags);

    globals = (unsigned char *)GLI_g_GliBigGlobals;
    GLI_DiagLog("xInitDriver gliBigGlobals=%p", (void *)globals);

    GLI_g_GliBigGlobals->p_TheZListe = malloc(sizeof(GLI_tdstZListe));
    memset(GLI_g_GliBigGlobals->p_TheZListe, 0, sizeof(GLI_tdstZListe));

    ((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocBase =
        malloc(GLI_C_lZListeDataSize);
    GLI_g_GliBigGlobals->ulCurrentZTable = 0;

    GLI_DRV_xClearViewingList();

    GLI_g_WindowHandle = hwnd;
    ShowWindow(hwnd, 1);
    UpdateWindow(GLI_g_WindowHandle);
    SetFocus(GLI_g_WindowHandle);

#ifdef GLI_DX6_FIXES
    SetForegroundWindow(GLI_g_WindowHandle);
#endif
    GLI_DiagLog("xInitDriver SetForegroundWindow done (fg=%p)", (void *)GetForegroundWindow());

    initHr = GLI_InitDirectDraw();
    GLI_DiagLog("xInitDriver GLI_InitDirectDraw hr=0x%08x pDD4=%p halCaps.dwSize=0x%lx",
                (unsigned int)initHr, (void *)GLI_g_pDirectDraw4,
                (unsigned long)GLI_g_HalCaps.dwSize);
    if (initHr == 0) {
        devHr = GLI_CreateOrResetDevice(GLI_g_WindowHandle, fullscreen, width, height, bpp);
        GLI_DiagLog("xInitDriver GLI_CreateOrResetDevice hr=0x%08x", (unsigned int)devHr);
        memset(GLI_g_GliCaps, 0, sizeof(tdstGliCaps));
        GLI_ReadDirectDrawCaps(GLI_g_GliCaps, GLI_ulGetDeviceDescFlags(), GLI_g_pDirectDraw4);
        GLI_ReadDeviceCaps(GLI_g_GliCaps, GLI_g_pDirectDraw4, GLI_pGetDeviceDesc());
        GLI_EnumTextureFormats();
        GLI_vSelectTextureFormats();

#ifdef GLI_DX6_FIXES
        if (devHr == 0) {
            GLI_g_ActivateGliFlag = 1;
        }
#endif
        GLI_DiagLog("xInitDriver caps/format/cost tables built; texFormatCount=%lu ulDriverCaps=0x%02x activate=%ld EXIT",
                    (unsigned long)GLI_g_TextureFormatCount,
                    GLI_g_GliCaps ? (unsigned int)GLI_g_GliCaps->ulDriverCaps : 0,
                    (long)GLI_g_ActivateGliFlag);
    } else {
        GLI_DiagLog("xInitDriver ABORT — InitDirectDraw failed, device not created");
    }
}

__declspec(dllexport) void __cdecl GLI_DRV_vCloseDriver(void)
{
    GLI_ReleaseDeviceObjects(1);
}

__declspec(dllexport) void __cdecl GLI_DRV_vFlipDevice(void)
{
    HRESULT hr;
    int bltIter;

    if (GLI_g_IsGliInit() == 0 || GLI_g_ActivateGliFlag == 0) {
        GLI_DiagLog("vFlipDevice SKIP — init=%d activate=%ld",
                    GLI_g_IsGliInit(), (long)GLI_g_ActivateGliFlag);
        return;
    }

    GLI_DiagLog("vFlipDevice ENTER fs=%d primary=%p back=%p",
                GLI_g_IsFullscreen, (void *)GLI_g_pPrimarySurface,
                (void *)GLI_g_pBackBufferSurface);

    GLI_g_GliBigGlobals->lAMirrorIsDetected = 0;
    GLI_g_GliBigGlobals->lDisplayMenuIsDetected = 0;

    hr = GLI_g_pBackBufferSurface->lpVtbl->GetFlipStatus(GLI_g_pBackBufferSurface, DDGFS_CANFLIP);
    while (hr == DDERR_WASSTILLDRAWING) {
        hr = GLI_g_pBackBufferSurface->lpVtbl->GetFlipStatus(GLI_g_pBackBufferSurface, DDGFS_CANFLIP);
    }
    GLI_DiagLog("vFlipDevice GetFlipStatus done hr=0x%08x", (unsigned int)hr);

    bltIter = 0;
    if (GLI_g_pPrimarySurface == NULL) {
        GLI_DiagLog("vFlipDevice EXIT — primary NULL");
        return;
    }
    do {
#ifdef GLI_DX6_FIXES
        if (GLI_g_pPrimarySurface == NULL) {
            GLI_DiagLog("vFlipDevice EXIT — primary NULL");
            return;
        }
#endif
        if (GLI_g_IsFullscreen) {
            hr = GLI_g_pPrimarySurface->lpVtbl->Flip(GLI_g_pPrimarySurface, NULL, DDFLIP_WAIT);
        } else {
            hr = GLI_g_pPrimarySurface->lpVtbl->Blt(GLI_g_pPrimarySurface,
                                                   &GLI_g_ScreenRect,
                                                   GLI_g_pBackBufferSurface,
                                                   &GLI_g_ClientRect,
                                                   DDBLT_WAIT,
                                                   NULL);
        }

        if (bltIter < 4) {
            GLI_DiagLog("vFlipDevice %s iter=%d hr=0x%08x",
                        GLI_g_IsFullscreen ? "Flip" : "Blt", bltIter, (unsigned int)hr);
        } else if (bltIter == 4) {
            GLI_DiagLog("vFlipDevice present loop still spinning (hr=0x%08x) — further iters muted",
                        (unsigned int)hr);
        }
        ++bltIter;

        if (hr == DDERR_SURFACELOST) {
            GLI_DiagLog("vFlipDevice SURFACELOST -> DestroyOrCleanupDevice");
            GLI_DestroyOrCleanupDevice();
        }

    } while (hr != DD_OK);
    GLI_DiagLog("vFlipDevice EXIT ok");
}

__declspec(dllexport) void __cdecl GLI_DRV_vFlipDeviceWithSyncro(void)
{
    HRESULT hr;
    int waitFrames;
    int i;
    int bltIter;

    if (GLI_g_IsGliInit() == 0 || GLI_g_ActivateGliFlag == 0) {
        GLI_DiagLog("vFlipDeviceWithSyncro SKIP — init=%d activate=%ld",
                    GLI_g_IsGliInit(), (long)GLI_g_ActivateGliFlag);
        return;
    }

    GLI_DiagLog("vFlipDeviceWithSyncro ENTER fs=%d primary=%p back=%p ulDriverCaps=0x%02x",
                GLI_g_IsFullscreen, (void *)GLI_g_pPrimarySurface,
                (void *)GLI_g_pBackBufferSurface,
                GLI_g_GliCaps ? (unsigned int)GLI_g_GliCaps->ulDriverCaps : 0);

    GLI_g_GliBigGlobals->lAMirrorIsDetected = 0;
    GLI_g_GliBigGlobals->lDisplayMenuIsDetected = 0;

    hr = GLI_g_pBackBufferSurface->lpVtbl->GetFlipStatus(GLI_g_pBackBufferSurface, DDGFS_CANFLIP);
    while (hr == DDERR_WASSTILLDRAWING) {
        hr = GLI_g_pBackBufferSurface->lpVtbl->GetFlipStatus(GLI_g_pBackBufferSurface, DDGFS_CANFLIP);
    }
    GLI_DiagLog("vFlipDeviceWithSyncro GetFlipStatus done hr=0x%08x", (unsigned int)hr);

    if (GLI_g_pPrimarySurface == NULL) {
        GLI_DiagLog("vFlipDeviceWithSyncro EXIT — primary NULL");
        return;
    }

    bltIter = 0;
    do {
        if (GLI_g_IsFullscreen != 0) {
            hr = GLI_g_pPrimarySurface->lpVtbl->Flip(GLI_g_pPrimarySurface, NULL, DDFLIP_WAIT);
        } else {
            hr = GLI_g_pPrimarySurface->lpVtbl->Blt(GLI_g_pPrimarySurface,
                                                   &GLI_g_ScreenRect,
                                                   GLI_g_pBackBufferSurface,
                                                   &GLI_g_ClientRect,
                                                   DDBLT_WAIT,
                                                   NULL);
        }

        if (bltIter < 4) {
            GLI_DiagLog("vFlipDeviceWithSyncro %s iter=%d hr=0x%08x",
                        GLI_g_IsFullscreen ? "Flip" : "Blt", bltIter, (unsigned int)hr);
        } else if (bltIter == 4) {
            GLI_DiagLog("vFlipDeviceWithSyncro present loop still spinning (hr=0x%08x) — further iters muted",
                        (unsigned int)hr);
        }
        ++bltIter;

        if (hr == DDERR_SURFACELOST) {
            GLI_DiagLog("vFlipDeviceWithSyncro SURFACELOST -> DestroyOrCleanupDevice");
            GLI_DestroyOrCleanupDevice();
        }
    } while (hr != DD_OK);

    if (!GLI_M_bVerticalSync()) {
        /* the engine's setting: no further wait (a fullscreen Flip still waits for the blank) */
        GLI_DiagLog("vFlipDeviceWithSyncro EXIT (no vertical sync)");
        return;
    }

    if (GLI_g_GliCaps->ulDriverCaps & GLI_PC_C_ulDrvCapsRefreshRateDefaulted) {
        GLI_DiagLog("vFlipDeviceWithSyncro SimulateFlipSynchroWithoutVSync(1)");
        GLI_g_SimulateFlipSynchroWithoutVSync(1);
    } else {
        GLI_DiagLog("vFlipDeviceWithSyncro WaitForVerticalBlank");
        GLI_g_pDirectDraw4->lpVtbl->WaitForVerticalBlank(GLI_g_pDirectDraw4, 1, NULL);
    }

    waitFrames = GLI_g_ComputeWaitFrameForSmoothSynchro(0) - 1;
    GLI_DiagLog("vFlipDeviceWithSyncro waitFrames=%d", waitFrames);
    if (waitFrames != 0) {
        if (GLI_g_GliCaps->ulDriverCaps & GLI_PC_C_ulDrvCapsRefreshRateDefaulted) {
            GLI_g_SimulateFlipSynchroWithoutVSync(waitFrames);
            GLI_DiagLog("vFlipDeviceWithSyncro EXIT (sim wait)");
            return;
        }

        i = waitFrames;
        while (i--)
            GLI_g_pDirectDraw4->lpVtbl->WaitForVerticalBlank(GLI_g_pDirectDraw4, 1, NULL);
    }
    GLI_DiagLog("vFlipDeviceWithSyncro EXIT");
}

__declspec(dllexport) void __cdecl
GLI_DRV_vClearDevice(int clearZBuffer, int clearColor, unsigned int color)
{
    DWORD flags;
    DWORD clearColorValue;

    if (GLI_g_IsGliInit() == 0) {
        GLI_DiagLog("vClearDevice SKIP — !IsGliInit");
        return;
    }
    GLI_DiagLog("vClearDevice z=%d c=%d color=0x%08x viewport=%p",
                clearZBuffer, clearColor, color, (void *)GLI_g_pDirect3DViewport3);

    clearColorValue = (unsigned char)(color >> 16) |
                      (color & 0x0000ff00u) |
                      ((color & 0x000000ffu) << 16);

    flags = ((clearZBuffer != 0) ? D3DCLEAR_ZBUFFER : 0u) |
            ((clearColor != 0) ? D3DCLEAR_TARGET : 0u);

    GLI_g_pDirect3DViewport3->lpVtbl->Clear2(GLI_g_pDirect3DViewport3,
                                             1,
                                             (LPD3DRECT)&GLI_g_ClientRect,
                                             flags,
                                             clearColorValue,
                                             0.0f,
                                             0);
}

__declspec(dllexport) void __cdecl
GLI_DRV_vClearZBufferRegion(LONG x0, LONG x1, LONG y0, LONG y1)
{
    GLI_tdstInternalGlobalValuesFor3dEngine *globals = GLI_g_GliBigGlobals;

    (void)x0;
    (void)x1;
    (void)y0;
    (void)y1;

    if (globals->bDrawMirrorSymetric == 0) {
        GLI_DRV_vClearDevice(1, 0, 0);
        GLI_fn_vSetRenderParametersBeforeOpaqueFace();
    }
}

__declspec(dllexport) void __cdecl GLI_DRV_vGetStats(unsigned long *out0, unsigned long *out1)
{
    *out0 = 0;
    *out1 = 0;
}

int __cdecl GLI_DestroyOrCleanupDevice(void)
{
    HRESULT hr;

    GLI_DiagLog("DestroyOrCleanupDevice ENTER primary=%p back=%p z=%p",
                (void *)GLI_g_pPrimarySurface, (void *)GLI_g_pBackBufferSurface,
                (void *)GLI_g_pZBufferSurface);

    if (GLI_g_pPrimarySurface != NULL) {
        hr = GLI_g_pPrimarySurface->lpVtbl->IsLost(GLI_g_pPrimarySurface);
        if (hr != 0) {
            GLI_DiagLog("DestroyOrCleanupDevice Restore surf=%p (IsLost hr=0x%08x)",
                        (void *)GLI_g_pPrimarySurface, (unsigned int)hr);
            GLI_g_pPrimarySurface->lpVtbl->Restore(GLI_g_pPrimarySurface);
        }
    }
    if (GLI_g_pBackBufferSurface != NULL) {
        hr = GLI_g_pBackBufferSurface->lpVtbl->IsLost(GLI_g_pBackBufferSurface);
        if (hr != 0) {
            GLI_DiagLog("DestroyOrCleanupDevice Restore surf=%p (IsLost hr=0x%08x)",
                        (void *)GLI_g_pBackBufferSurface, (unsigned int)hr);
            GLI_g_pBackBufferSurface->lpVtbl->Restore(GLI_g_pBackBufferSurface);
        }
    }
    if (GLI_g_pZBufferSurface != NULL) {
        hr = GLI_g_pZBufferSurface->lpVtbl->IsLost(GLI_g_pZBufferSurface);
        if (hr != 0) {
            GLI_DiagLog("DestroyOrCleanupDevice Restore surf=%p (IsLost hr=0x%08x)",
                        (void *)GLI_g_pZBufferSurface, (unsigned int)hr);
            GLI_g_pZBufferSurface->lpVtbl->Restore(GLI_g_pZBufferSurface);
        }
    }
    GLI_g_ReloadTextures();
    GLI_DiagLog("DestroyOrCleanupDevice EXIT (textures reloaded)");
    return 0;
}

int __cdecl GLI_ReleaseDeviceObjects(int releaseDirectDraw)
{
    int result;

    GLI_DRV_vUnLoadTextures();
    if (GLI_g_pDirect3DViewport3 != NULL) {
        result = (int)GLI_g_pDirect3DViewport3->lpVtbl->Release(GLI_g_pDirect3DViewport3);
        GLI_g_pDirect3DViewport3 = NULL;
    } else {
        result = releaseDirectDraw;
    }
    if (GLI_g_pDirect3DDevice3 != NULL) {
        result = (int)GLI_g_pDirect3DDevice3->lpVtbl->Release(GLI_g_pDirect3DDevice3);
        GLI_g_pDirect3DDevice3 = NULL;
    }
    if (GLI_g_pZBufferSurface != NULL) {
        result = (int)GLI_g_pZBufferSurface->lpVtbl->Release(GLI_g_pZBufferSurface);
        GLI_g_pZBufferSurface = NULL;
    }
    if (GLI_g_pBackBufferSurface != NULL) {
        result = (int)GLI_g_pBackBufferSurface->lpVtbl->Release(GLI_g_pBackBufferSurface);
        GLI_g_pBackBufferSurface = NULL;
    }
    if (GLI_g_pPrimarySurface != NULL) {
        result = (int)GLI_g_pPrimarySurface->lpVtbl->Release(GLI_g_pPrimarySurface);
        GLI_g_pPrimarySurface = NULL;
    }
    if (GLI_g_pDirect3D3 != NULL) {
        result = (int)GLI_g_pDirect3D3->lpVtbl->Release(GLI_g_pDirect3D3);
        GLI_g_pDirect3D3 = NULL;
    }
    if ((releaseDirectDraw & 0xff) != 0) {
        GLI_g_pDirectDraw4->lpVtbl->SetCooperativeLevel(GLI_g_pDirectDraw4, GLI_g_WindowHandle, DDSCL_NORMAL);
        if (GLI_g_pDirectDraw4 != NULL) {
#ifdef GLI_DX6_FIXES
            result = (int)GLI_g_pDirectDraw4->lpVtbl->Release(GLI_g_pDirectDraw4);
#else

            do
                result = (int)GLI_g_pDirectDraw4->lpVtbl->Release(GLI_g_pDirectDraw4);
            while (result > 0);
#endif
            GLI_g_pDirectDraw4 = NULL;
        }
    }
    return result;
}

#define M_SurfaceMemoryCaps() \
    ((unsigned char)GLI_lDeviceUsesVideoMemory() ? (DDSCAPS_LOCALVIDMEM | DDSCAPS_VIDEOMEMORY) \
                                                 : DDSCAPS_SYSTEMMEMORY)

int __cdecl GLI_CreateOrResetDevice(HWND hwnd, BOOL fullscreen, LONG width, LONG height, LONG bpp)
{
    HRESULT hr;
    GLI_IDirectDrawClipper *clipper;
    DWORD totalVidMem;
    DWORD freeVidMem;
    D3DVIEWPORT2 viewport;
    DDSURFACEDESC2 desc;
    DDSCAPS2 ddsCaps;
    DDPIXELFORMAT zPixelFormat;

    GLI_DiagLog("CreateOrResetDevice ENTER hwnd=%p fullscreen=%d w=%ld h=%ld bpp=%ld",
                (void *)hwnd, fullscreen, width, height, bpp);

    GLI_g_IsFullscreen = fullscreen;
    if (fullscreen) {
        GLI_g_SavedWidth = width;
        GLI_g_SavedHeight = height;
        GLI_g_SavedBpp = bpp;
    }

    hr = GLI_g_pDirectDraw4->lpVtbl->QueryInterface(
        GLI_g_pDirectDraw4,
        &IID_IDirect3D3,
        (void **)&GLI_g_pDirect3D3);
    GLI_DiagLog("CreateOrResetDevice QueryInterface(IDirect3D3) hr=0x%08x pD3D3=%p",
                (unsigned int)hr, (void *)GLI_g_pDirect3D3);
    if (hr < 0) {
        return hr;
    }

    memset(&zPixelFormat, 0, sizeof(zPixelFormat));
    GLI_g_pDirect3D3->lpVtbl->EnumZBufferFormats(
        GLI_g_pDirect3D3,
        &GLI_g_DeviceGuid,
        GLI_EnumZBufferFormatsCallback,
        &zPixelFormat);
    GLI_DiagLog("CreateOrResetDevice EnumZBufferFormats picked dwSize=0x%lx (need 0x20)",
                (unsigned long)zPixelFormat.dwSize);
    if (zPixelFormat.dwSize != sizeof(zPixelFormat)) {
        return E_FAIL;
    }

    hr = GLI_g_pDirectDraw4->lpVtbl->SetCooperativeLevel(
        GLI_g_pDirectDraw4,
        fullscreen ? hwnd : NULL,
        DDSCL_FPUSETUP | DDSCL_ALLOWREBOOT |
            (fullscreen ? (DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE) : DDSCL_NORMAL));
    GLI_DiagLog("CreateOrResetDevice SetCooperativeLevel hr=0x%08x", (unsigned int)hr);
    if (hr < 0) {
        return hr;
    }

    if (fullscreen) {
        hr = GLI_g_pDirectDraw4->lpVtbl->SetDisplayMode(
            GLI_g_pDirectDraw4,
            (DWORD)width,
            (DWORD)height,
            (DWORD)bpp,
            0,
            0);
        GLI_DiagLog("CreateOrResetDevice SetDisplayMode hr=0x%08x", (unsigned int)hr);
        if (hr < 0) {
            return hr;
        }
    }

    if (fullscreen) {
        SetRect(&GLI_g_ClientRect, 0, 0, width, height);
        GLI_g_ScreenRect = GLI_g_ClientRect;
    } else {
        GetClientRect(hwnd, &GLI_g_ScreenRect);
        GetClientRect(hwnd, &GLI_g_ClientRect);
        ClientToScreen(hwnd, (POINT *)&GLI_g_ScreenRect.left);
        ClientToScreen(hwnd, (POINT *)&GLI_g_ScreenRect.right);
    }
    GLI_DiagLog("CreateOrResetDevice rects: client=(%ld,%ld,%ld,%ld) screen=(%ld,%ld,%ld,%ld)",
                GLI_g_ClientRect.left, GLI_g_ClientRect.top,
                GLI_g_ClientRect.right, GLI_g_ClientRect.bottom,
                GLI_g_ScreenRect.left, GLI_g_ScreenRect.top,
                GLI_g_ScreenRect.right, GLI_g_ScreenRect.bottom);

    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_CAPS;
    desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    if (fullscreen) {
        desc.dwFlags |= DDSD_BACKBUFFERCOUNT;
        desc.ddsCaps.dwCaps |= DDSCAPS_FLIP | DDSCAPS_COMPLEX | DDSCAPS_3DDEVICE;
        desc.dwBackBufferCount = 1;
    }
    desc.ddsCaps.dwCaps |= M_SurfaceMemoryCaps();

    GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, DDSCAPS_VIDEOMEMORY, &totalVidMem, &freeVidMem);
    hr = GLI_g_pDirectDraw4->lpVtbl->CreateSurface(
        GLI_g_pDirectDraw4,
        &desc,
        &GLI_g_pPrimarySurface,
        NULL);
    GLI_DiagLog("CreateOrResetDevice CreateSurface(primary) hr=0x%08x surf=%p (vidmem free=%lu)",
                (unsigned int)hr, (void *)GLI_g_pPrimarySurface, (unsigned long)freeVidMem);
    if (hr != 0) {
        return hr;
    }

    GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, DDSCAPS_VIDEOMEMORY, &totalVidMem, &freeVidMem);
    if (fullscreen) {

#ifdef GLI_DX6_FIXES
        memset(&ddsCaps, 0, sizeof(ddsCaps));
#endif
        ddsCaps.dwCaps = DDSCAPS_BACKBUFFER;
        hr = GLI_g_pPrimarySurface->lpVtbl->GetAttachedSurface(
            GLI_g_pPrimarySurface,
            &ddsCaps,
            &GLI_g_pBackBufferSurface);
        GLI_DiagLog("CreateOrResetDevice GetAttachedSurface(back) hr=0x%08x surf=%p",
                    (unsigned int)hr, (void *)GLI_g_pBackBufferSurface);
        if (hr != 0) {
            return hr;
        }
    } else {
        hr =GLI_g_pDirectDraw4->lpVtbl->CreateClipper(GLI_g_pDirectDraw4, 0, &clipper, NULL);
        GLI_DiagLog("CreateOrResetDevice CreateClipper hr=0x%08x clipper=%p",
                    (unsigned int)hr, (void *)clipper);
        if (hr != 0) {
            return hr;
        }
        clipper->lpVtbl->SetHWnd(clipper, 0, hwnd);
        GLI_g_pPrimarySurface->lpVtbl->SetClipper(GLI_g_pPrimarySurface, clipper);
        if (clipper != NULL) {
            clipper->lpVtbl->Release(clipper);
            clipper = NULL;
        }

        desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
        desc.dwWidth = GLI_g_ClientRect.right;
        desc.dwHeight = GLI_g_ClientRect.bottom;
        desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE;
        desc.ddsCaps.dwCaps |= M_SurfaceMemoryCaps();
        hr = GLI_g_pDirectDraw4->lpVtbl->CreateSurface(
            GLI_g_pDirectDraw4,
            &desc,
            &GLI_g_pBackBufferSurface,
            NULL);
        GLI_DiagLog("CreateOrResetDevice CreateSurface(back, windowed) hr=0x%08x surf=%p",
                    (unsigned int)hr, (void *)GLI_g_pBackBufferSurface);
        if (hr != 0) {
            return hr;
        }
    }

    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    desc.ddsCaps.dwCaps = DDSCAPS_ZBUFFER;
    desc.ddsCaps.dwCaps |= M_SurfaceMemoryCaps();
    desc.dwWidth = GLI_g_ScreenRect.right - GLI_g_ScreenRect.left;
    desc.dwHeight = GLI_g_ScreenRect.bottom - GLI_g_ScreenRect.top;
    desc.ddpfPixelFormat = zPixelFormat;
    hr = GLI_g_pDirectDraw4->lpVtbl->CreateSurface(
        GLI_g_pDirectDraw4,
        &desc,
        &GLI_g_pZBufferSurface,
        NULL);
    GLI_DiagLog("CreateOrResetDevice CreateSurface(zbuffer) hr=0x%08x surf=%p",
                (unsigned int)hr, (void *)GLI_g_pZBufferSurface);
    if (hr != 0) {
        return hr;
    }

    GLI_QueryAvailableVidMem(GLI_g_pDirectDraw4, DDSCAPS_VIDEOMEMORY, &totalVidMem, &freeVidMem);
    hr = GLI_g_pBackBufferSurface->lpVtbl->AddAttachedSurface(GLI_g_pBackBufferSurface, GLI_g_pZBufferSurface);
    GLI_DiagLog("CreateOrResetDevice AddAttachedSurface(z->back) hr=0x%08x", (unsigned int)hr);
    if (hr != 0) {
        return hr;
    }

    hr = GLI_g_pDirect3D3->lpVtbl->CreateDevice(
        GLI_g_pDirect3D3,
        &GLI_g_DeviceGuid,
        GLI_g_pBackBufferSurface,
        &GLI_g_pDirect3DDevice3,
        NULL);
    GLI_DiagLog("CreateOrResetDevice CreateDevice hr=0x%08x device=%p",
                (unsigned int)hr, (void *)GLI_g_pDirect3DDevice3);
    if (hr < 0) {
        return hr;
    }

    memset(&viewport, 0, sizeof(viewport));
    viewport.dwSize = sizeof(viewport);
    viewport.dwWidth = GLI_g_ScreenRect.right - GLI_g_ScreenRect.left;
    viewport.dwHeight = GLI_g_ScreenRect.bottom - GLI_g_ScreenRect.top;
    viewport.dvClipX = -1.0f;
    viewport.dvClipWidth = 2.0f;
    viewport.dvClipY = 1.0f;
    viewport.dvClipHeight = 2.0f;
    viewport.dvMaxZ = 1.0f;

    hr = GLI_g_pDirect3D3->lpVtbl->CreateViewport(
        GLI_g_pDirect3D3,
        &GLI_g_pDirect3DViewport3,
        NULL);
    GLI_DiagLog("CreateOrResetDevice CreateViewport hr=0x%08x viewport=%p",
                (unsigned int)hr, (void *)GLI_g_pDirect3DViewport3);
    if (hr < 0) {
        return hr;
    }

    GLI_g_pDirect3DDevice3->lpVtbl->AddViewport(GLI_g_pDirect3DDevice3, GLI_g_pDirect3DViewport3);

    GLI_g_pDirect3DViewport3->lpVtbl->SetViewport2(GLI_g_pDirect3DViewport3, &viewport);
    GLI_g_pDirect3DDevice3->lpVtbl->SetCurrentViewport(GLI_g_pDirect3DDevice3, GLI_g_pDirect3DViewport3);

    GLI_g_pDirect3DDevice3->lpVtbl->SetRenderState(GLI_g_pDirect3DDevice3, D3DRENDERSTATE_ZENABLE, 1);
    GLI_g_pDirect3DDevice3->lpVtbl->SetRenderState(GLI_g_pDirect3DDevice3, D3DRENDERSTATE_ZFUNC, D3DCMP_GREATEREQUAL);
    GLI_g_pDirect3DDevice3->lpVtbl->SetRenderState(GLI_g_pDirect3DDevice3, D3DRENDERSTATE_DITHERENABLE, 1);
    GLI_g_pDirect3DDevice3->lpVtbl->SetRenderState(GLI_g_pDirect3DDevice3, D3DRENDERSTATE_SPECULARENABLE, 0);
    GLI_g_pDirect3DDevice3->lpVtbl->SetRenderState(GLI_g_pDirect3DDevice3, D3DRENDERSTATE_TEXTUREPERSPECTIVE, 1);
    GLI_g_pDirect3DDevice3->lpVtbl->SetRenderState(GLI_g_pDirect3DDevice3, D3DRENDERSTATE_ANTIALIAS, 0);
    GLI_g_pDirect3DDevice3->lpVtbl->SetRenderState(GLI_g_pDirect3DDevice3, D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
    GLI_g_pDirect3DDevice3->lpVtbl->SetTextureStageState(GLI_g_pDirect3DDevice3, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    GLI_g_pDirect3DDevice3->lpVtbl->SetTextureStageState(GLI_g_pDirect3DDevice3, 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    GLI_g_pDirect3DDevice3->lpVtbl->SetTextureStageState(GLI_g_pDirect3DDevice3, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    GLI_g_pDirect3DDevice3->lpVtbl->SetTextureStageState(GLI_g_pDirect3DDevice3, 0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
    GLI_g_pDirect3DDevice3->lpVtbl->SetTextureStageState(GLI_g_pDirect3DDevice3, 0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    GLI_g_pDirect3DDevice3->lpVtbl->SetTextureStageState(GLI_g_pDirect3DDevice3, 0, D3DTSS_MIPFILTER, D3DTFP_POINT);
    GLI_g_pDirect3DDevice3->lpVtbl->SetRenderState(GLI_g_pDirect3DDevice3, D3DRENDERSTATE_ALPHATESTENABLE, 0);
    GLI_g_pDirect3DDevice3->lpVtbl->SetRenderState(GLI_g_pDirect3DDevice3, D3DRENDERSTATE_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    GLI_g_pDirect3DDevice3->lpVtbl->SetRenderState(GLI_g_pDirect3DDevice3, D3DRENDERSTATE_ALPHAREF, 0xc0);

    GLI_DiagLog("CreateOrResetDevice SUCCESS — viewport/device/render-states set");
    return 0;
}

HRESULT CALLBACK GLI_EnumZBufferFormatsCallback(LPDDPIXELFORMAT lpddpf, LPVOID lpContext)
{
    if (lpddpf->dwFlags == DDPF_ZBUFFER) {
        *(LPDDPIXELFORMAT)lpContext = *lpddpf;
        return D3DENUMRET_CANCEL;
    }
    return D3DENUMRET_OK;
}

int __cdecl GLI_InitDirectDraw(void)
{
    HRESULT hr;

    hr = DirectDrawCreate(&GLI_g_DirectDrawGuid, &GLI_g_pDirectDraw, NULL);
    GLI_DiagLog("InitDirectDraw DirectDrawCreate hr=0x%08x pDD=%p",
                (unsigned int)hr, (void *)GLI_g_pDirectDraw);
    if (hr == 0) {
        hr = GLI_g_pDirectDraw->lpVtbl->QueryInterface(
            GLI_g_pDirectDraw,
            &IID_IDirectDraw4,
            (void **)&GLI_g_pDirectDraw4);
        GLI_DiagLog("InitDirectDraw QueryInterface(IDirectDraw4) hr=0x%08x pDD4=%p",
                    (unsigned int)hr, (void *)GLI_g_pDirectDraw4);
        if (hr >= 0) {
            if (GLI_g_pDirectDraw != NULL) {
                GLI_g_pDirectDraw->lpVtbl->Release(GLI_g_pDirectDraw);
                GLI_g_pDirectDraw = NULL;
            }
            GLI_g_HalCaps.dwSize = sizeof(GLI_g_HalCaps);
            GLI_g_pDirectDraw4->lpVtbl->GetCaps(GLI_g_pDirectDraw4, &GLI_g_HalCaps, NULL);
            hr = 0;
        }
    }
    return hr;
}

long __cdecl GLI_DRV_hChangeMode(BOOL fullscreen, LONG width, LONG height, LONG bpp)
{
    int result;

    result = GLI_g_IsGliInit();
    if (result == 0) {
        return 0;
    }

    GLI_ReleaseDeviceObjects(0);
    result = GLI_CreateOrResetDevice(GLI_g_WindowHandle, fullscreen, width, height, bpp);
    if (result == 0) {
        GLI_DestroyOrCleanupDevice();
    }
    return result;
}
