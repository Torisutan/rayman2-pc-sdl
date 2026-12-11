/*
 ----------------------------------------------------------------------------------------
  vk_drv.c : driver entry points of the Vulkan driver that the Direct3D 6 driver implements
  with DirectDraw: driver information, initialisation, capabilities, devices, display modes
  and the 16-bit bitmap blit, as the OpenGL driver's (ogl_drv.c). The rest of the driver
  interface comes from the Direct3D 6 driver's device-independent files (GliVKvf.h).
 ----------------------------------------------------------------------------------------
 */
#include "GliVKvf/GliVKvf.h"
#include "GliGL3vf/GLI_TexConvert.h"
#include "GliDX6vf/clip_staging.h"
#include "GLI/hwdrv_st.h"

#include "GAM/GAM_errlog.h"

#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

/* Driver capabilities (tdstGliCaps, GLI/devinfo.h) */
#define C_ulDriverCaps      (E_DRV_IsHardware | E_DRV_CanBeWindowed | E_DRV_SupportAlphaTest | E_DRV_ReadjustViewport)
#define C_ulTextureCaps     (E_TEX_SupportNonSquare | E_TEX_SupportMipMap)
/* The texture memory the engine may plan with: the driver manages its textures itself, as
   the OpenGL driver (docs/PLAN.md "OpenGL driver", open questions) */
#define C_ulTextureMemory   0x40000000u

/* DDPIXELFORMAT records of the screen formats (the engine's defined pixel formats) */
#define C_ulDDPF_RGB        0x00000040u

static GLI_tdstDllInfo GLI_g_stDefaultDllInfo = { "Vulkan", "Vulkan 1.3 Driver", "1.0.0", 4 };

GLI_tdstDllInfo GLI_g_stDllInfo;    /* answered by GLI_DRV_lGetDllInfo */

void __cdecl GLI_vInitDllInfo(void)
{
    GLI_g_stDllInfo = GLI_g_stDefaultDllInfo;
}

#ifdef WIN32
BOOL WINAPI DllMain(HINSTANCE hInstance, DWORD dwReason, LPVOID pReserved)
{
    (void)hInstance;
    (void)dwReason;
    (void)pReserved;
    GLI_vInitDllInfo();
    return TRUE;
}
#elif defined(LINUX)
/* DllMain's work when the loader maps the module */
__attribute__((constructor)) static void GLI_vAttachModule(void)
{
    GLI_vInitDllInfo();
}
#endif /* WIN32 */

/*
 ----------------------------------------------------------------------------------------
  Description : driver information, as the Direct3D 6 driver's (Name, Description,
                Version, Code), "Window": the window the driver renders to must be made
                for Vulkan (GAM/sdl_main.c asks before it creates the window), and
                "Hardware": the driver offers the hardware branch (GLI/hwdrv_st.h)
 ----------------------------------------------------------------------------------------
 */
__declspec(dllexport) long __cdecl GLI_DRV_lGetDllInfo(char const *szName, void *pData)
{
    char const *szSource;

    if ( strcmp(szName, "Name") == 0 )
        szSource = GLI_g_stDllInfo.szName;
    else if ( strcmp(szName, "Description") == 0 )
        szSource = GLI_g_stDllInfo.szDescription;
    else if ( strcmp(szName, "Version") == 0 )
        szSource = GLI_g_stDllInfo.szVersion;
    else if ( strcmp(szName, "Code") == 0 )
    {
        /* the engine's slot is 4 bytes (GLI_PC_g_aszDllCode), the size of a long on Win32 */
        *(int *)pData = (int)GLI_g_stDllInfo.lCode;
        return 1;
    }
    else if ( strcmp(szName, "Window") == 0 )
        szSource = "Vulkan";
    else if ( strcmp(szName, "Hardware") == 0 )
    {
        /* the hardware transform-and-lighting entry points (render/vk_hw.c): their version */
        *(long *)pData = GLI_C_lHardwareVersion;
        return 1;
    }
    else
        return 0;
    strcpy((char *)pData, szSource);
    return 1;
}

/*
 ----------------------------------------------------------------------------------------
  Description : the capabilities the engine reads (GLI_PC_g_stGliCaps), as the Direct3D 6
                driver reports them for a hardware device that renders windowed
 ----------------------------------------------------------------------------------------
 */
static void fn_vReadCaps(tdstGliCaps *p_stCaps, long lBpp, const VkPhysicalDeviceProperties *p_stDevice)
{
    unsigned long a_ulPixelFormat[8];
    const SDL_DisplayMode *p_stMode;

    p_stCaps->ulDriverCaps = (tdeDriverCaps)(p_stCaps->ulDriverCaps | C_ulDriverCaps);
    p_stCaps->ulTextureCaps = (tdeTextureCaps)(p_stCaps->ulTextureCaps | C_ulTextureCaps);
    p_stCaps->ulTextureMaxSize = (p_stDevice != NULL && p_stDevice->limits.maxImageDimension2D > 0)
                                 ? p_stDevice->limits.maxImageDimension2D : 0x100;
    p_stCaps->ulTotalTextureMemory = C_ulTextureMemory;
    p_stCaps->ulTotalVideoMemory = C_ulTextureMemory;

    /* primary surface format: 565 in a 16-bit mode, X8R8G8B8 otherwise */
    memset(a_ulPixelFormat, 0, sizeof(a_ulPixelFormat));
    a_ulPixelFormat[0] = sizeof(a_ulPixelFormat);
    a_ulPixelFormat[1] = C_ulDDPF_RGB;
    if ( lBpp == 16 )
    {
        a_ulPixelFormat[3] = 16;
        a_ulPixelFormat[4] = 0xf800;
        a_ulPixelFormat[5] = 0x07e0;
        a_ulPixelFormat[6] = 0x001f;
    }
    else
    {
        a_ulPixelFormat[3] = 32;
        a_ulPixelFormat[4] = 0x00ff0000;
        a_ulPixelFormat[5] = 0x0000ff00;
        a_ulPixelFormat[6] = 0x000000ff;
    }
    p_stCaps->ucPrimarySurfacePixelFormat = GLI_lGetOrAddDefinedPixelFormat(a_ulPixelFormat);

    /* refresh rate of the display (Direct3D 6: measured over 70 vertical blanks); 0 when
       unknown, which the engine replaces by 60 Hz and its own frame timing */
    p_stMode = SDL_GetCurrentDisplayMode(GLI_g_p_stSDLWindow != NULL
                                         ? SDL_GetDisplayForWindow((SDL_Window *)GLI_g_p_stSDLWindow)
                                         : SDL_GetPrimaryDisplay());
    p_stCaps->xRefreshRate = (p_stMode != NULL) ? (float)SDL_floor(p_stMode->refresh_rate + 0.5f) : 0.0f;
}

/*
 ----------------------------------------------------------------------------------------
  Description : No Vulkan device: the engine has no way back from GLI_DRV_xInitDriver (it returns
                nothing, as the Direct3D 6 driver's), so the game ends here with the reason
                (SDL's error) in the log and in a message box
 ----------------------------------------------------------------------------------------
 */
static void fn_vEndOnInitError(void)
{
    char szMessage[1024];

    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "startup: Cannot start the renderer: %s", SDL_GetError());
    SDL_snprintf(szMessage, sizeof(szMessage), "Cannot start the renderer (Vulkan 1.3).\n\n%s", SDL_GetError());
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Rayman 2", szMessage, NULL);
    exit(GAM_C_lExitRenderer);
}

__declspec(dllexport) void __cdecl
GLI_DRV_xInitDriver(HWND hwnd, BOOL fullscreen, LONG width, LONG height, int bpp)
{
    /* the engine's viewing list, allocated by the driver as the Direct3D 6 driver does */
    GLI_g_GliBigGlobals->p_TheZListe = malloc(sizeof(GLI_tdstZListe));
    memset(GLI_g_GliBigGlobals->p_TheZListe, 0, sizeof(GLI_tdstZListe));
    ((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocBase =
        malloc(GLI_C_lZListeDataSize);
    GLI_g_GliBigGlobals->ulCurrentZTable = 0;
    GLI_DRV_xClearViewingList();

    GLI_g_WindowHandle = hwnd;
    if ( !GLI_fn_bCreateVKDevice(hwnd) )
    {
        fn_vEndOnInitError();
    }
    /* a fullscreen start shows the window in its mode at once: the startup window is never
       on screen at its 320x200, and the device reads the final size (a failure is reported
       by the device's own switch below) */
    if ( fullscreen )
    {
        GLI_fn_bSetFullscreenMode(width, height);
    }
    SDL_ShowWindow((SDL_Window *)GLI_g_p_stSDLWindow);
    SDL_SyncWindow((SDL_Window *)GLI_g_p_stSDLWindow);
    SDL_RaiseWindow((SDL_Window *)GLI_g_p_stSDLWindow);

    if ( GLI_CreateOrResetDevice(hwnd, fullscreen, width, height, bpp) == 0 )
    {
        GLI_g_ActivateGliFlag = 1;
    }
    memset(GLI_g_GliCaps, 0, sizeof(tdstGliCaps));
    fn_vReadCaps((tdstGliCaps *)GLI_g_GliCaps, fullscreen ? bpp : 32, &GLI_g_stVKDeviceProperties);
    GLI_fn_vInitTextureFormats();
}

/*
 ----------------------------------------------------------------------------------------
  Description : display modes of the primary display, each size once, at 16 bits per
                pixel: the Direct3D 6 driver lists only its 16-bit modes, and the engine's
                mode choice (ubi.ini GLI_Mode) names one of them. The device name (ubi.ini
                GLI_Device) is kept: it chooses the Vulkan device (vk_dev.c).
 ----------------------------------------------------------------------------------------
 */
static long fn_lForEachDisplayMode(void (*p_fn_vAddMode)(long lWidth, long lHeight))
{
    SDL_DisplayMode **d_p_stModes;
    int iNbModes = 0;
    int i, j;

    d_p_stModes = SDL_GetFullscreenDisplayModes(SDL_GetPrimaryDisplay(), &iNbModes);
    if ( d_p_stModes == NULL )
    {
        return 0;
    }
    for ( i = iNbModes - 1 ; i >= 0 ; i-- )     /* SDL lists the largest first */
    {
        for ( j = iNbModes - 1 ; j > i ; j-- )
        {
            if ( d_p_stModes[j]->w == d_p_stModes[i]->w && d_p_stModes[j]->h == d_p_stModes[i]->h )
            {
                break;
            }
        }
        if ( j == i )
        {
            p_fn_vAddMode(d_p_stModes[i]->w, d_p_stModes[i]->h);
        }
    }
    SDL_free(d_p_stModes);
    return iNbModes > 0;
}

static void fn_vAddEngineMode(long lWidth, long lHeight)
{
    GLI_g_AddDisplayMode(1, lWidth, lHeight, 16);
}

__declspec(dllexport) long __cdecl GLI_DRV_fnl_EnumModes(char *driverName, char *deviceName)
{
    (void)driverName;
    GLI_g_szVKDeviceName[0] = 0;
    if ( deviceName != NULL )
    {
        SDL_strlcpy(GLI_g_szVKDeviceName, deviceName, sizeof(GLI_g_szVKDeviceName));
    }
    return fn_lForEachDisplayMode(fn_vAddEngineMode);
}

static void fn_vAddConfigMode(long lWidth, long lHeight)
{
    long lMode;

    lMode = GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, 0, "modeadd", 0);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, lMode, "modefs", 1);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, lMode, "modebpp", 16);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, lMode, "modew", lWidth);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, lMode, "modeh", lHeight);
}

/* The display configuration tree, shaped as the Direct3D 6 driver's: one display ("display",
   the primary), a device per Vulkan device that can run the driver (named as the device
   calls itself: ubi.ini GLI_Device takes that name), its capabilities, and the modes */
__declspec(dllexport) long __cdecl
GLI_DRV_fn_lGetAllDisplayConfig(GLI_tdfn_lAddDisplayInfo p_fn_lAddDisplayInfo)
{
    static VkPhysicalDeviceProperties s_a_stDevice[8];  /* the names stay the tree's */
    tdstGliCaps stCaps;
    long lNbDevices, i;

    GLI_g_pAddDisplayInfo = p_fn_lAddDisplayInfo;
    p_fn_lAddDisplayInfo(0, 0, 0, "dll_bmp", 2);

    GLI_g_DisplayConfigDisplayNode = GLI_g_pAddDisplayInfo(0, 0, 0, "dispadd", 0);
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, 0, "dispname", (long)"display");
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, 0, "dispdesc", (long)"Primary display");
    GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, 0, "dispparam", 0);

    lNbDevices = GLI_fn_lGetVKDeviceCount();
    if ( lNbDevices > (long)(sizeof(s_a_stDevice) / sizeof(s_a_stDevice[0])) )
    {
        lNbDevices = (long)(sizeof(s_a_stDevice) / sizeof(s_a_stDevice[0]));
    }
    for ( i = 0 ; i < lNbDevices ; i++ )
    {
        if ( !GLI_fn_bGetVKDevice(i, &s_a_stDevice[i]) )
        {
            continue;
        }
        GLI_g_DisplayConfigDeviceNode = GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, 0, 0, "dev_add", 0);
        GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, GLI_g_DisplayConfigDeviceNode, 0,
                              "dev_name", (long)s_a_stDevice[i].deviceName);
        GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, GLI_g_DisplayConfigDeviceNode, 0,
                              "dev_desc", (long)"Vulkan 1.3");
        GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, GLI_g_DisplayConfigDeviceNode, 0, "dev_param", 0);
        memset(&stCaps, 0, sizeof(stCaps));
        fn_vReadCaps(&stCaps, 16, &s_a_stDevice[i]);
        GLI_g_pAddDisplayInfo(GLI_g_DisplayConfigDisplayNode, GLI_g_DisplayConfigDeviceNode, 0,
                              "dev_caps", (long)&stCaps);
    }
    if ( lNbDevices == 0 )
    {
        return 0;
    }
    return fn_lForEachDisplayMode(fn_vAddConfigMode);
}

/* 565 pixels widened to 8 bits per channel, as the OpenGL driver widens them */
static void fn_vWiden565(const unsigned short *p_usSrc, unsigned int *p_ulDst, long lNbPixels)
{
    long i;

    for ( i = 0 ; i < lNbPixels ; i++ )
    {
        unsigned long ulP = p_usSrc[i];
        unsigned long ulR = (ulP >> 11) & 0x1f, ulG = (ulP >> 5) & 0x3f, ulB = ulP & 0x1f;

        ulR = (ulR << 3) | (ulR >> 2);
        ulG = (ulG << 2) | (ulG >> 4);
        ulB = (ulB << 3) | (ulB >> 2);
        p_ulDst[i] = 0xff000000u | (ulB << 16) | (ulG << 8) | ulR;
    }
}

#if defined(RAYMAN2_PERFORMANCE)
/* The 16-bit bitmap blit redraws a whole loading screen for every progress bar refresh, where
   only the bar's rows change: as the OpenGL driver, the last two stretched bitmaps are kept and
   only the rows that differ are sent to the bitmap texture (same texels as a whole upload). */
static unsigned short *gs_a_d_usStretch[2] = { NULL, NULL };
static long gs_lStretchSize = 0;        /* pixels each buffer holds */
static long gs_lStretchLast = 0;        /* the buffer of the last bitmap drawn */
static long gs_lStretchWidth = 0;       /* its size (0: the texture does not hold it) */
static long gs_lStretchHeight = 0;

/* the 16-bit blit through the kept stretches; 0 when the buffers cannot be had (the caller
   then takes the blit's own path) */
static long fn_bWrite16bChangedRows(void *pSrc, long lW, long lH, long lDW, long lDH,
                                    long lDestLeft, long lDestTop, long lDestRight, long lDestBottom)
{
    unsigned short *p_usNew, *p_usOld;
    unsigned int *d_ulRGBA;
    long lNew, lFirst, lLast;

    if ( gs_lStretchSize < lDW * lDH )
    {
        free(gs_a_d_usStretch[0]);
        free(gs_a_d_usStretch[1]);
        gs_a_d_usStretch[0] = (unsigned short *)malloc((size_t)lDW * (size_t)lDH * 2);
        gs_a_d_usStretch[1] = (unsigned short *)malloc((size_t)lDW * (size_t)lDH * 2);
        gs_lStretchSize = lDW * lDH;
        gs_lStretchWidth = 0;
        if ( gs_a_d_usStretch[0] == NULL || gs_a_d_usStretch[1] == NULL )
        {
            free(gs_a_d_usStretch[0]);
            free(gs_a_d_usStretch[1]);
            gs_a_d_usStretch[0] = gs_a_d_usStretch[1] = NULL;
            gs_lStretchSize = 0;
            return 0;
        }
    }
    lNew = 1 - gs_lStretchLast;
    p_usNew = gs_a_d_usStretch[lNew];
    p_usOld = gs_a_d_usStretch[gs_lStretchLast];
    GLI_g_BlitStretched16b(lDW, lDH, p_usNew, lDW, lW, lH, pSrc);

    if ( gs_lStretchWidth == lDW && gs_lStretchHeight == lDH )
    {
        for ( lFirst = 0 ; lFirst < lDH ; lFirst++ )
        {
            if ( memcmp(p_usNew + lFirst * lDW, p_usOld + lFirst * lDW, (size_t)lDW * 2) != 0 )
            {
                break;
            }
        }
        for ( lLast = lDH - 1 ; lLast > lFirst ; lLast-- )
        {
            if ( memcmp(p_usNew + lLast * lDW, p_usOld + lLast * lDW, (size_t)lDW * 2) != 0 )
            {
                break;
            }
        }
        d_ulRGBA = NULL;
        if ( lFirst < lDH )
        {
            d_ulRGBA = (unsigned int *)malloc((size_t)lDW * (size_t)(lLast - lFirst + 1) * 4);
        }
        if ( lFirst == lDH || d_ulRGBA != NULL )
        {
            long lNbRows = (lFirst < lDH) ? lLast - lFirst + 1 : 0;
            long bDrawn;

            if ( lNbRows > 0 )
            {
                fn_vWiden565(p_usNew + lFirst * lDW, d_ulRGBA, lDW * lNbRows);
            }
            bDrawn = GLI_fn_bDrawBitmapRows(d_ulRGBA, lDW, lDH, lFirst, lNbRows,
                                            lDestLeft, lDestTop, lDestRight, lDestBottom);
            free(d_ulRGBA);
            if ( bDrawn )
            {
                gs_lStretchLast = lNew;
                return 1;
            }
        }
    }

    /* the whole bitmap */
    gs_lStretchWidth = 0;
    d_ulRGBA = (unsigned int *)malloc((size_t)lDW * (size_t)lDH * 4);
    if ( d_ulRGBA == NULL )
    {
        return 1;
    }
    fn_vWiden565(p_usNew, d_ulRGBA, lDW * lDH);
    GLI_fn_vDrawBitmap(d_ulRGBA, lDW, lDH, lDestLeft, lDestTop, lDestRight, lDestBottom);
    free(d_ulRGBA);
    gs_lStretchLast = lNew;
    gs_lStretchWidth = lDW;
    gs_lStretchHeight = lDH;
    return 1;
}
#endif /* RAYMAN2_PERFORMANCE */

/*
 ----------------------------------------------------------------------------------------
  Description : a bitmap into the back buffer (loading screens, videos). Direct3D 6: in a
                32-bit mode the source is 24-bit (B, G, R) copied to the top left corner;
                in a 16-bit mode a 565 source stretched over the destination rectangle by
                the engine's BlitStretched16b. Here the same pixels, drawn as a quad.
 ----------------------------------------------------------------------------------------
 */
__declspec(dllexport) void __cdecl
GLI_DRV_vWrite16bBitmapToBackBuffer(void *pSrc, LONG lW, LONG lH,
                                    LONG lDestLeft, LONG lDestTop,
                                    LONG lDestRight, LONG lDestBottom)
{
    unsigned int *d_ulRGBA;
    long lDW, lDH, i;

    if ( GLI_g_SavedBpp == 0x20 )
    {
        const unsigned char *p_ucSrc = (const unsigned char *)pSrc;

        d_ulRGBA = (unsigned int *)malloc((size_t)lW * (size_t)lH * 4);
        if ( d_ulRGBA == NULL )
        {
            return;
        }
        for ( i = 0 ; i < lW * lH ; i++ )
        {
            d_ulRGBA[i] = 0xff000000u | ((unsigned long)p_ucSrc[0] << 16) |
                          ((unsigned long)p_ucSrc[1] << 8) | (unsigned long)p_ucSrc[2];
            p_ucSrc += 3;
        }
        GLI_fn_vDrawBitmap(d_ulRGBA, lW, lH, 0, 0, lW - 1, lH - 1);
        free(d_ulRGBA);
#if defined(RAYMAN2_PERFORMANCE)
        gs_lStretchWidth = 0;   /* the bitmap texture holds this bitmap now */
#endif /* RAYMAN2_PERFORMANCE */
        return;
    }

    lDW = (lDestRight - lDestLeft) + 1;
    lDH = (lDestBottom - lDestTop) + 1;
    if ( lDW <= 0 || lDH <= 0 )
    {
        return;
    }
#if defined(RAYMAN2_PERFORMANCE)
    if ( fn_bWrite16bChangedRows(pSrc, lW, lH, lDW, lDH, lDestLeft, lDestTop, lDestRight, lDestBottom) )
    {
        return;
    }
#endif /* RAYMAN2_PERFORMANCE */
    d_ulRGBA = (unsigned int *)malloc((size_t)lDW * (size_t)lDH * 4);
    if ( d_ulRGBA == NULL )
    {
        return;
    }
    /* the engine stretches the 565 source into the 16-bit buffer (first half of the
       32-bit one, as wide as the destination), then each pixel is widened to 8 bits (from the
       last, so that no 16-bit pixel is overwritten before it is read) */
    GLI_g_BlitStretched16b(lDW, lDH, (unsigned short *)d_ulRGBA, lDW, lW, lH, pSrc);
    for ( i = lDW * lDH - 1 ; i >= 0 ; i-- )
    {
        fn_vWiden565((unsigned short *)d_ulRGBA + i, d_ulRGBA + i, 1);
    }
    GLI_fn_vDrawBitmap(d_ulRGBA, lDW, lDH, lDestLeft, lDestTop, lDestRight, lDestBottom);
    free(d_ulRGBA);
}
