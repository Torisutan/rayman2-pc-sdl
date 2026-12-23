#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/Specif/PC_DevInfo.h"
#include <math.h>
#include <string.h>

long GLI_g_lScreenHeight;                                   /* 0x1000b73c */
long GLI_g_lNbTMU;                                          /* 0x1000b740 */
long GLI_g_lWindowedHeight;                                 /* 0x1000b744 */
long GLI_g_lScreenWidth;                                    /* 0x1000b748 */
GLI_tdfn_lAddDisplayInfo GLI_g_pAddDisplayInfo;             /* 0x1000b74c */
GrHwConfiguration GLI_g_stHwConfig;                         /* 0x1000b760 */
long GLI_g_lWindowedWidth;                                  /* 0x1000b7f4 */

void __cdecl GLI_vSortValuesAscending(unsigned int *values, int count)
{
    unsigned int *end = values + count;
    unsigned int *outer;

    for (outer = values; outer < end - 1; ++outer) {
        unsigned int *inner;

        for (inner = outer; inner < end; ++inner) {
            unsigned int current = *outer;

            if (current > *inner) {
                *outer = *inner;
                *inner = current;
            }
        }
    }
}

#define GLI_TIMER_HIGH_FREQUENCY 1
#define GLI_REFRESH_SAMPLE_COUNT 0x46
#define GLI_REFRESH_SUM_START_INDEX 5
#define GLI_REFRESH_SUM_COUNT 0x3c

void GLI_vFillGliCaps(tdstGliCaps *p_stCaps, GrHwConfiguration *p_stHwConfig)
{
    unsigned long a_ulDelta[GLI_REFRESH_SAMPLE_COUNT];
    LARGE_INTEGER stPrevious, stCurrent;
    double dSum;
    unsigned long ulSum;
    long i;

    memset(p_stCaps, 0, sizeof(tdstGliCaps));
    switch (p_stHwConfig->SSTs[0].type) {
    case GR_SSTTYPE_VOODOO:
        GLI_g_lNbTMU = GLI_g_stHwConfig.SSTs[0].sstBoard.VoodooConfig.nTexelfx;
        p_stCaps->ulTotalVideoMemory = GLI_g_stHwConfig.SSTs[0].sstBoard.VoodooConfig.fbRam << 20;
        break;
    case GR_SSTTYPE_SST96:
        GLI_g_lNbTMU = GLI_g_stHwConfig.SSTs[0].sstBoard.SST96Config.nTexelfx;
        p_stCaps->ulTotalVideoMemory = GLI_g_stHwConfig.SSTs[0].sstBoard.SST96Config.fbRam << 20;
        break;
    case GR_SSTTYPE_AT3D:
        GLI_g_lNbTMU = 1;
        break;
    }
    p_stCaps->ulDriverCaps = E_DRV_IsHardware | E_DRV_CanBeWindowed | E_DRV_SupportAlphaTest
                           | GLI_PC_C_ulDrvCapsReserveTextureMemory;
    p_stCaps->ulTextureCaps = E_TEX_Support8P | E_TEX_SupportNonSquare | E_TEX_SupportMipMap;
    p_stCaps->ulTextureMaxSize = 256;
    p_stCaps->ulTotalTextureMemory = GLI_fn_lGetTotalTextureMemorySize();
    p_stCaps->ulTotalAGPMemory = 0;
    p_stCaps->ucPrimarySurfacePixelFormat = 0xb;

    if (GLI_g_TimerGetCounter != NULL && GLI_g_TimerTickPerSecond != NULL) {
        grBufferSwap(1);
        ((GLI_TimerGetCounterFunction)GLI_g_TimerGetCounter)(GLI_TIMER_HIGH_FREQUENCY, &stPrevious);
        for (i = 0; i < GLI_REFRESH_SAMPLE_COUNT; i++) {
            grBufferSwap(1);
            ((GLI_TimerGetCounterFunction)GLI_g_TimerGetCounter)(GLI_TIMER_HIGH_FREQUENCY, &stCurrent);
            a_ulDelta[i] = stCurrent.LowPart - stPrevious.LowPart;
            stPrevious = stCurrent;
        }
        GLI_vSortValuesAscending((unsigned int *)a_ulDelta, GLI_REFRESH_SAMPLE_COUNT);
        ulSum = 0;
        for (i = 0; i < GLI_REFRESH_SUM_COUNT; i++)
            ulSum += a_ulDelta[GLI_REFRESH_SUM_START_INDEX + i];
        dSum = (double)ulSum;
        p_stCaps->xRefreshRate = (float)floor(0.5 - (-60.0 / (dSum / (double)
                                 ((GLI_TimerTickPerSecondFunction)GLI_g_TimerTickPerSecond)(GLI_TIMER_HIGH_FREQUENCY))));
    }
}

long GLI_lOpenGlideWindow(HWND hwnd, BOOL bFullScreen, long lWidth, long lHeight, long lBpp)
{
    GrScreenResolution_t xResolution = 0xff;
    long lResult;
    long i;

    for (i = 0; i < GLI_C_lNbGlideResolutions; i++) {
        if (GLI_g_a_stGlideResolution[i].lWidth == lWidth && GLI_g_a_stGlideResolution[i].lHeight == lHeight) {
            xResolution = GLI_g_a_stGlideResolution[i].xResolution;
            break;
        }
    }
    if (xResolution != 0xff)
        lResult = grSstWinOpen((FxU32)hwnd, xResolution, GR_REFRESH_60Hz, GR_COLORFORMAT_ABGR,
                               GR_ORIGIN_UPPER_LEFT, 2, 1);
    if (lResult) {
        GLI_g_bWindowedMode = !bFullScreen;
        GLI_g_lScreenWidth = lWidth;
        GLI_g_lScreenHeight = lHeight;
        GLI_vComputeWindowedSize();
    }
    return lResult;
}

GLI_tdstGlideResolution GLI_g_a_stGlideResolution[GLI_C_lNbGlideResolutions] =
{
    { GR_RESOLUTION_320x200,   320,  200, 0 },
    { GR_RESOLUTION_320x240,   320,  240, 1 },
    { GR_RESOLUTION_400x256,   400,  256, 1 },
    { GR_RESOLUTION_400x300,   400,  300, 0 },
    { GR_RESOLUTION_512x256,   512,  256, 1 },
    { GR_RESOLUTION_512x384,   512,  384, 0 },
    { GR_RESOLUTION_640x200,   640,  200, 1 },
    { GR_RESOLUTION_640x350,   640,  350, 1 },
    { GR_RESOLUTION_640x400,   640,  400, 1 },
    { GR_RESOLUTION_640x480,   640,  480, 0 },
    { GR_RESOLUTION_800x600,   800,  600, 0 },
    { GR_RESOLUTION_856x480,   856,  480, 1 },
    { GR_RESOLUTION_960x720,   960,  720, 1 },
    { GR_RESOLUTION_1024x768, 1024,  768, 0 },
    { GR_RESOLUTION_1280x1024, 1280, 1024, 0 },
    { GR_RESOLUTION_1600x1200, 1600, 1200, 0 },
};

long GLI_g_bWindowedMode = 1;                               /* 0x1000b5c0 */
long GLI_g_bWindowedObjectsFree = 1;                        /* 0x1000b5c4 */

__declspec(dllexport) void __cdecl GLI_DRV_xInitDriver(HWND hwnd, BOOL fullscreen, LONG width, LONG height, int bpp)
{
    long i;

    grGlideInit();
    grSstQueryHardware(&GLI_g_stHwConfig);
    grSstSelect(0);
    GLI_lOpenGlideWindow(hwnd, fullscreen, width, height, bpp);
    grDepthBufferMode(GR_DEPTHBUFFER_WBUFFER);
    grDepthBufferFunction(GR_CMP_LESS);
    grDepthMask(FXTRUE);

    GLI_g_GliBigGlobals->p_TheZListe = (void *)GLI_g_TmpMalloc(sizeof(GLI_tdstZListe));
    memset(GLI_g_GliBigGlobals->p_TheZListe, 0, sizeof(GLI_tdstZListe));
    ((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocBase =
        (unsigned char *)GLI_g_TmpMalloc(GLI_C_lGlideZListeDataSize);
    GLI_g_GliBigGlobals->ulCurrentZTable = 0;
    GLI_DRV_xClearViewingList();

    grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR);
    grTexFilterMode(GR_TMU1, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR);
    grTexLodBiasValue(GR_TMU0, -1.0f);
    grTexLodBiasValue(GR_TMU1, -1.0f);
    GLI_g_GliBigGlobals->ulCurrentZTable = 0;

    for (i = 0; i < GR_FOG_TABLE_SIZE; i++)
        GLI_g_a_xFogTableW[i] = guFogTableIndexToW(i) * 0.25f;

    GLI_fn_vInitRenderParameters();
    GLI_vFillGliCaps(GLI_g_GliCaps, &GLI_g_stHwConfig);
}

__declspec(dllexport) void __cdecl GLI_DRV_vCloseDriver(void)
{
    grGlideShutdown();
    GLI_g_TmpFree(((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocBase);
    GLI_g_TmpFree(GLI_g_GliBigGlobals->p_TheZListe);
}

__declspec(dllexport) void __cdecl GLI_DRV_vClearZBufferRegion(LONG x0, LONG x1, LONG y0, LONG y1)
{
    GLI_g_GliBigGlobals->lDisplayMenuIsDetected = 1;
    GLI_fn_vSetRenderParametersBeforeOpaqueFace();
}

__declspec(dllexport) void __cdecl GLI_DRV_vClearDevice(int clearZBuffer, int clearColor, unsigned int color)
{
    if (!GLI_g_IsGliInit())
        return;
    if (clearColor)
        grColorMask(FXTRUE, FXFALSE);
    else
        grColorMask(FXFALSE, FXFALSE);
    if (clearZBuffer)
        grDepthMask(FXTRUE);
    else
        grDepthMask(FXFALSE);
    grBufferClear(color, 0, GR_WDEPTHVALUE_FARTHEST);
    grColorMask(FXTRUE, FXFALSE);
    grDepthMask(FXTRUE);
}

__declspec(dllexport) void __cdecl GLI_DRV_vFlipDevice(long lSwapInterval)
{
    if (!GLI_g_IsGliInit())
        return;
    GLI_g_GliBigGlobals->lDisplayMenuIsDetected = 0;
    GLI_g_GliBigGlobals->lAMirrorIsDetected = 0;
    grSstIdle();
    if (GLI_g_bWindowedMode) {
        GLI_vCopyBackBufferToWindow();
        return;
    }
    grBufferSwap(lSwapInterval);
    grSstIdle();
}

__declspec(dllexport) void __cdecl GLI_DRV_vFlipDeviceWithSyncro(void)
{
    if (!GLI_g_IsGliInit())
        return;
    GLI_g_GliBigGlobals->lDisplayMenuIsDetected = 0;
    GLI_g_GliBigGlobals->lAMirrorIsDetected = 0;
    grSstIdle();
    while (grSstVRetraceOn() != FXTRUE)
        ;
    {
        long lSwapInterval = GLI_g_ComputeWaitFrameForSmoothSynchro(0);
        if (GLI_g_bWindowedMode) {
            GLI_vCopyBackBufferToWindow();
            return;
        }
        grBufferSwap(lSwapInterval);
        grSstIdle();
    }
}

__declspec(dllexport) void __cdecl GLI_DRV_vGetStats(unsigned long *out0, unsigned long *out1)
{
    GrSstPerfStats_t stStats;

    if (!GLI_g_IsGliInit())
        return;
    grSstPerfStats(&stStats);
    *out0 = stStats.pixelsIn / 3072;
    *out1 = (stStats.pixelsIn - stStats.chromaFail - stStats.zFuncFail - stStats.aFuncFail) / 3072;
    grSstResetPerfStats();
}

long GLI_bTestGlideResolution(GrScreenResolution_t xResolution)
{
    GrHwConfiguration stHwConfig;
    long bOk = FALSE;

    grGlideInit();
    if (grSstQueryHardware(&stHwConfig)) {
        grSstSelect(0);
        bOk = grSstWinOpen(0, xResolution, GR_REFRESH_60Hz, GR_COLORFORMAT_ABGR, GR_ORIGIN_UPPER_LEFT, 2, 1);
        if (bOk)
            grSstWinClose();
    }
    return bOk;
}

__declspec(dllexport) long __cdecl GLI_DRV_fnl_EnumModes(char *driverName, char *deviceName)
{
    long i;

    for (i = 0; i < GLI_C_lNbGlideResolutions; i++) {
        if (!GLI_g_a_stGlideResolution[i].bListed
         && GLI_bTestGlideResolution(GLI_g_a_stGlideResolution[i].xResolution)) {
            GLI_g_a_stGlideResolution[i].bListed = TRUE;
            GLI_g_AddDisplayMode(1, GLI_g_a_stGlideResolution[i].lWidth, GLI_g_a_stGlideResolution[i].lHeight, 16);
        }
    }
    return TRUE;
}

__declspec(dllexport) long __cdecl GLI_DRV_hChangeMode(BOOL fullscreen, LONG width, LONG height, LONG bpp)
{
    return 0;
}

__declspec(dllexport) long __cdecl GLI_DRV_fn_lGetAllDisplayConfig(GLI_tdfn_lAddDisplayInfo p_fn_lAddDisplayInfo)
{
    tdstGliCaps stCaps;
    long lDisplay, lDevice, lMode;
    long i;

    GLI_g_pAddDisplayInfo = p_fn_lAddDisplayInfo;
    if (!p_fn_lAddDisplayInfo(0, 0, 0, "miscvoodoodetect", 3))
        return FALSE;
    GLI_g_pAddDisplayInfo(0, 0, 0, "dll_bmp", 1);
    lDisplay = GLI_g_pAddDisplayInfo(0, 0, 0, "dispadd", 0);
    GLI_g_pAddDisplayInfo(lDisplay, 0, 0, "dispname", (long)"");
    GLI_g_pAddDisplayInfo(lDisplay, 0, 0, "dispdesc", (long)"---");
    lDevice = GLI_g_pAddDisplayInfo(lDisplay, 0, 0, "dev_add", 0);
    GLI_g_pAddDisplayInfo(lDisplay, lDevice, 0, "dev_name", (long)"");
    GLI_g_pAddDisplayInfo(lDisplay, lDevice, 0, "dev_desc", (long)"---");

    grGlideInit();
    if (grSstQueryHardware(&GLI_g_stHwConfig)) {
        grSstSelect(0);
        for (i = 0; i < GLI_C_lNbGlideResolutions; i++) {
            if (!GLI_g_a_stGlideResolution[i].bListed
             && GLI_bTestGlideResolution(GLI_g_a_stGlideResolution[i].xResolution)) {
                lMode = GLI_g_pAddDisplayInfo(lDisplay, lDevice, 0, "modeadd", 0);
                GLI_g_pAddDisplayInfo(lDisplay, lDevice, lMode, "modefs", 1);
                GLI_g_pAddDisplayInfo(lDisplay, lDevice, lMode, "modebpp", 16);
                GLI_g_pAddDisplayInfo(lDisplay, lDevice, lMode, "modew", GLI_g_a_stGlideResolution[i].lWidth);
                GLI_g_pAddDisplayInfo(lDisplay, lDevice, lMode, "modeh", GLI_g_a_stGlideResolution[i].lHeight);
            }
        }
    }
    GLI_vFillGliCaps(&stCaps, &GLI_g_stHwConfig);
    GLI_g_pAddDisplayInfo(lDisplay, lDevice, 0, "dev_caps", (long)&stCaps);
    grGlideShutdown();
    return TRUE;
}
