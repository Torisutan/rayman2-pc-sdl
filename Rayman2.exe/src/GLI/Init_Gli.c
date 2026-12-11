#include "GLI/Cache.h"
#include "GLI/GLI_globals.h"
#include "GLI/Init_Gli.h"
#include "GLI/Init_Gli_helpers.h"
#include "GLI/Material.h"
#include "GLI/MatrixStack.h"
#include "GLI/watrplan.h"
#include "GAM/GAM_types.h"
#include "GAM/GAM_pc.h"
#include "TMP/TmpMem.h"

#include "GLI/Object.h"
#include "GLI/Proj.h"
#include "GLI/Texture.h"
#include "GLI/cluster3_texture_table.h"
#include "GLI/cpu_timer.h"
#include "ERM/CpaError.h"
#include "GLI/GLD.h"
#include "GLI/Memory.h"
#include "GLI/texture_lifecycle.h"
#include "GLI/devinfo.h"

#include <string.h>
#ifdef RAYMAN2_FIX_BUGS
#include <stdlib.h>
#endif /* RAYMAN2_FIX_BUGS */
#include "GLI/GLI_pc.h"
#ifdef USE_GLI_HW
#include "GLI/GLI_hwdrv.h"
#endif /* USE_GLI_HW */

/* 0x00403290 */
extern void __cdecl SND_PrintUsedStaticMemory(void);

/* 0x504840 */
typedef void (__cdecl *pfn_GLI_DRV_xInitDriver_t)(HWND, DWORD, DWORD, DWORD, DWORD);

static pfn_GLI_DRV_xInitDriver_t GLI_DRV_g_xInitDriver;   /* 0x00504840 */

GLI_tdhDriver GLI_g_hDll;

typedef long (__cdecl *pfn_SetCommonData_t)(char const *, void *);

pfn_SetCommonData_t GLI_g_pfn_SetCommonData;

struct GLI_PC_tdstTexelPackSrc;
void __cdecl GLD_fn_vBlitStretched16b(long lWDst, long lHDst, unsigned short *pusBufferDst, long lPitch, long lWSrc, long lHSrc, unsigned short *pusBufferSrc);
void __cdecl GLI_PC_fn_vPackColourKeyTexels(struct GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut);
void __cdecl GLI_PC_fn_vCompressTex565(struct GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut);
void __cdecl GLI_PC_fn_vCompressTex4444(struct GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut);
void __cdecl GLI_PC_fn_vCompressTex1555(struct GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut);

typedef long (__cdecl *pfn_GetDllInfo_t)(char const *, void *);
typedef long (__cdecl *pfn_SetCommonFct_t)(char const *, void *);

long g_lGliInit = 0;

#include "SND/sound3D.h"

/* the x86 import slots of the C runtime (none on Windows x64) */
#if defined(WIN32) && !defined(WIN64)
extern void (__cdecl *_imp__exit)(int iStatus);
#define exit (*_imp__exit)
#endif

static long GLI_PC_s_bFirstInitPending = 1;   /* 0x0049FD0C */

#define GLI_K_xRefreshRateMin  (40.0f)
#define GLI_K_xRefreshRateMax  (210.0f)
#if defined(RAYMAN2_HIGH_FRAMERATE)
#define GLI_K_xFixedRefreshRate  (60.0f)
static long  GLI_PC_s_lHighFrameRate = 1;         /* GLI_PC_fn_vSetHighFrameRate */
static float GLI_PC_s_xDisplayRefreshRate = 60.0f; /* the display's rate, as the original takes it */
static void  GLI_PC_fn_vComputeFrameLength(void);
#endif /* RAYMAN2_HIGH_FRAMERATE */

#include "GLI/GLI_BigGlobals.h"

#define GLI_PC_M_ulPackTexel(x) \
    ((((x) & 0xfc00ul) + ((x) & 0xf8ul) * 0x2000ul) * 0x800ul + (((x) >> 3) & 0x1f0000ul))

typedef struct GLI_PC_tdstTexelPackSrc {
    unsigned char    aucPad0[8];
    unsigned long   *pulTexelPairs;
    unsigned char    aucPad1[0x14 - 0x0C];
    unsigned char    ucFlags;
    unsigned char    aucPad1b[0x18 - 0x15];
    short            sSizeA;
    unsigned short   usSizeB;
    unsigned char    aucPad2[0x2C - 0x1C];
    unsigned long    ulKeyColour;
} GLI_PC_tdstTexelPackSrc;

#include "GLI/Brightness.h"

MTH_tdxReal GLI_g_xBrightness = 0.5f;            /* 0x4A0488 */
static const unsigned long GLI_K_xOneOver100_bits = 0x3C23D70Au;
#define GLI_K_xOneOver100  (*(const float *)&GLI_K_xOneOver100_bits)
#define GLI_K_x100         (100.0f)

void * __cdecl GLI_PC_fn_p_vTmpMallocSlot(uint32_t ulSize);

void __cdecl GLI_FatalExitOrSleep(void)
{

#ifdef USE_SDL
    /* no engine thread (GAM/sdl_main.c runs the engine in the main thread, as the consoles do):
       only the exit path below */
#else
    if (GAM_PC_g_hEngineThread != INVALID_HANDLE_VALUE) {
        if (GLI_xIsGliInit() != 0) {
            GLI_vCloseGli();
        }
        SND_fn_vReleaseDriverSound();
        GAM_PC_fn_vPostWindowCmd(1);             /* 0x00401650 */
        SetEvent(GAM_PC_g_hEngineEventIsDead);
        Sleep(INFINITE);
        return;
    }
#endif /* USE_SDL */
    exit(-2);
}

void __cdecl GLI_xInitGli(void)
{

    g_lGliInit = 0;

    if (GLI_PC_s_bFirstInitPending != 0) {
        GLI_PC_s_bFirstInitPending = 0;

        GLI_BIG_GLOBALS = (struct GLI_tdstInternalGlobalValuesFor3dEngine_ *)GLI_PC_fn_p_vAlloc(sizeof(struct GLI_tdstInternalGlobalValuesFor3dEngine_));   /* 0x0045dc60 */

        GLI_BIG_GLOBALS->GLD_RenderingCounter   = -1;
        GLI_BIG_GLOBALS->p_stActiveFog          = 0;
        GLI_BIG_GLOBALS->p_stLastComputedFog    = 0;
        GLI_BIG_GLOBALS->xFogIsOn               = 0;
        GLI_BIG_GLOBALS->lAMirrorIsDetected     = 0;
        GLI_BIG_GLOBALS->bDrawMirrorSymetric    = 0;
        GLI_BIG_GLOBALS->lDisplayMenuIsDetected = 0;
        GLI_BIG_GLOBALS->xGlobalAlpha           = 0.0f;

        GLI_g_pfn_SetCommonData("GliBigGlobals", GLI_BIG_GLOBALS);

        GLI_xCreateMaterial( &gs_hDefaultMaterial );
        GLI_PC_fn_vEmptyTextureCache();
        SND_PrintUsedStaticMemory();
        GLI_vInitWaterplaneModule();
        SND_PrintUsedStaticMemory();
        GLI_vInitLensFlare();
        GLI_xInitMatrixStack();
        SND_PrintUsedStaticMemory();
    }

    GLI_BIG_GLOBALS->p_TheZListe = 0;
    GLI_PC_g_stGliCaps.xRefreshRate = 0.0f;

    GLI_DRV_g_xInitDriver((HWND)GAM_fn_hGetWindowHandle(), GLI_fn_lIsFullScreenMode(),
                          GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight(), GLI_PC_fn_ulDisplayModeBpp());

    if ((GLI_PC_g_stGliCaps.xRefreshRate < GLI_K_xRefreshRateMin) ||
        !(GLI_PC_g_stGliCaps.xRefreshRate < GLI_K_xRefreshRateMax)) {
        long lCapsFlags;
        lCapsFlags = GLI_PC_g_stGliCaps.ulDriverCaps;
        lCapsFlags |= GLI_PC_C_ulDrvCapsRefreshRateDefaulted;
        GLI_PC_g_stGliCaps.xRefreshRate = 60.0f;
        GLI_PC_g_stGliCaps.ulDriverCaps = (tdeDriverCaps)lCapsFlags;
    }

#if defined(RAYMAN2_HIGH_FRAMERATE)
    GLI_PC_s_xDisplayRefreshRate = GLI_PC_g_stGliCaps.xRefreshRate;
    GLI_PC_fn_vComputeFrameLength();
#else
    {
        __int64 i64Ticks = (__int64)(unsigned __int64)fn_ulTimerTickPerSecond(1);
        double  dBudget  = (double)i64Ticks / (double)GLI_PC_g_stGliCaps.xRefreshRate;
        GLI_PC_g_lTickBudget = (long)dBudget;   /* 0x004a7218 */
    }

    fn_vInitFrameLenght();
#endif /* RAYMAN2_HIGH_FRAMERATE */

    g_lGliInit = 1;
}

#if defined(RAYMAN2_HIGH_FRAMERATE)
/* The rate the game is timed by, the tick budget and the frame length made from it */
static void GLI_PC_fn_vComputeFrameLength(void)
{
    GLI_PC_g_stGliCaps.xRefreshRate = GLI_PC_s_xDisplayRefreshRate;
    /* The game logic steps at a fixed 60 Hz whatever the display (the console branches of
     * fn_vInitFrameLenght in the original engine structure fix the frame length too, there as the
     * float 1/60). Every reader of the rate takes the 60 Hz display's value: the tick budget below
     * and the frame length made from it (fn_vInitFrameLenght, bit for bit the retail game's on a 60 Hz
     * display), the flip pacing (DevVpt.c) and the cycling textures (Material.c, in frames). The
     * logic steps by the engine timer, not by the flip (fn_vOneTrame, GAM_fn_ulComputeStepsToDo),
     * so the flip keeps waiting for the display's own vertical blank and the game draws at the
     * display's rate. A rate out of range stays marked defaulted, as above: those frames are
     * timed in software at 60 Hz (GLD_PC_vSimulateFlipSynchroWithoutVSync). */
    if (GLI_PC_s_lHighFrameRate && GLI_PC_g_stGliCaps.xRefreshRate != GLI_K_xFixedRefreshRate) {
        GLI_PC_g_stGliCaps.xRefreshRate = GLI_K_xFixedRefreshRate;
    }

    {
        __int64 i64Ticks = (__int64)(unsigned __int64)fn_ulTimerTickPerSecond(1);
        double  dBudget  = (double)i64Ticks / (double)GLI_PC_g_stGliCaps.xRefreshRate;
        GLI_PC_g_lTickBudget = (long)dBudget;   /* 0x004a7218 */
    }

    fn_vInitFrameLenght();
}

void __cdecl GLI_PC_fn_vSetHighFrameRate(long lHighFrameRate)
{
    lHighFrameRate = lHighFrameRate ? 1 : 0;
    if (lHighFrameRate == GLI_PC_s_lHighFrameRate)
        return;
    GLI_PC_s_lHighFrameRate = lHighFrameRate;
    if (g_lGliInit)
        GLI_PC_fn_vComputeFrameLength();
}

long __cdecl GLI_PC_fn_lGetHighFrameRate(void)
{
    return GLI_PC_s_lHighFrameRate;
}
#endif /* RAYMAN2_HIGH_FRAMERATE */

void __cdecl GLI_vCloseGli(void)
{
    g_lGliInit = 0;
    (*GLI_DRV_vCloseDriver)();
}

long __cdecl GLI_xIsGliInit(void)
{
    return g_lGliInit;
}

long __cdecl GLI_fnl_InitDll(void)
{
    pfn_GetDllInfo_t  pfn_GetDllInfo;
    pfn_SetCommonFct_t pfn_SetCommonFct;

    GLI_g_hDll = GLI_PC_M_hLoadDriver((LPCSTR)GLI_PC_g_szDllFileName);
    if (GLI_g_hDll == NULL)
        return 0;

    pfn_GetDllInfo = (pfn_GetDllInfo_t)GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_lGetDllInfo");
    if (pfn_GetDllInfo == NULL)
        return 0;

    pfn_GetDllInfo("Name",        (void *)GLI_PC_g_szDllInfoScratch);
    if (strcmp((char *)GLI_PC_g_szDllInfoScratch, (char *)GLI_PC_g_szConfiguredDllName) != 0)
        return 0;

    pfn_GetDllInfo("Description", (void *)GLI_PC_g_szDllInfoScratch);
    pfn_GetDllInfo("Version",     (void *)GLI_PC_g_szDllVersion);
    pfn_GetDllInfo("Code",        (void *)GLI_PC_g_szDllCode);

    GLI_g_pfn_SetCommonData = (pfn_SetCommonData_t)GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_lSetCommonData");

    /* 0x005036ac */
    GLI_g_pfn_SetCommonData("GliBigGlobals",           (void *)GLI_BIG_GLOBALS);
    /* 0x00501660 */
    GLI_g_pfn_SetCommonData("TextureMemoryChannels",   (void *)GLI_gs_aDEFTableOfTextureMemoryChannels);
    /* 0x00502680 */
    GLI_g_pfn_SetCommonData("TextureAlreadyRead",      (void *)GLI_gs_aDEFTableOfTextureAlreadyRead);
    /* 0x00503d50 */
    GLI_g_pfn_SetCommonData("ConvertBufferMipMapping", GLI_gs_p_ConvertBufferMipMapping);
    /* 0x004a7208 */
    {
        extern unsigned long GLD_PC_g_lRenderingCounter;
        GLI_g_pfn_SetCommonData("RenderingCounterPointer", (void *)&GLD_PC_g_lRenderingCounter);
    }

    GLI_g_pfn_SetCommonData("DrawSem",                 (void *)fn_hGetDrawSemaphore());

    GLI_g_pfn_SetCommonData("GliCaps",                 (void *)&GLI_PC_g_stGliCaps);
    /* 0x00501644 */
    GLI_g_pfn_SetCommonData("NumberOfTextureToCreate", (void *)&GLI_gs_lNumberOfTextureToCreate);

    pfn_SetCommonFct = (pfn_SetCommonFct_t)GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_lSetCommonFct");

    pfn_SetCommonFct("SetGlobalAlpha",                   (void *)&GLI_vSetGlobalAlpha);
    pfn_SetCommonFct("SerialProjection",                 (void *)&GLI_xSerialProjection);
    pfn_SetCommonFct("IsGliInit",                        (void *)&GLI_xIsGliInit);
    pfn_SetCommonFct("TmpMalloc",                        (void *)&GLI_PC_fn_p_vTmpMallocSlot);
    pfn_SetCommonFct("TmpFree",                          (void *)&GLI_PC_v_vTmpFree);
    pfn_SetCommonFct("ErmPrintMessage",                  (void *)&Erm_fn_v_PrintErrMsg);
    pfn_SetCommonFct("ComputeTextureSize",               (void *)&GLI_PC_fn_lSumSizeOfLoadedTextures);
    pfn_SetCommonFct("CompressTex565",                   (void *)&GLI_PC_fn_vCompressTex565);
    pfn_SetCommonFct("CompressTex4444",                  (void *)&GLI_PC_fn_vCompressTex4444);
    pfn_SetCommonFct("CompressTex1555",                  (void *)&GLI_PC_fn_vCompressTex1555);
    pfn_SetCommonFct("DivideBitmapSurfaceBy2",           (void *)&GLI_DivideBitmapSurfaceBy2);
    pfn_SetCommonFct("DivideBitmapSurfaceBy2NonZero",    (void *)&GLI_DivideBitmapSurfaceBy2NonZero);
    pfn_SetCommonFct("DivideBitmapSurfaceBy2Palette",    (void *)&GLI_DivideBitmapSurfaceBy2Palette);
    pfn_SetCommonFct("VerifyTextureIsReallyAlpha",       (void *)&GLI_PC_ulVerifyTextureIsReallyAlpha);
    pfn_SetCommonFct("LoadTextureInTexelField",          (void *)&GLI_xLoadTextureInTexelField);
    pfn_SetCommonFct("ReloadTextures",                   (void *)&GLI_vReloadTextures);
    pfn_SetCommonFct("AddDisplayMode",                   (void *)&GLI_PC_fn_vAddDisplayMode);
    pfn_SetCommonFct("BlitStretched16b",                 (void *)&GLD_fn_vBlitStretched16b);
    pfn_SetCommonFct("GetDefinedPixelFormat",            (void *)&GLD_fn_p_stGetDefinedPixelFormat);
    pfn_SetCommonFct("AddDefinedPixelFormat",            (void *)&GLD_fn_lAddDefinedPixelFormat);
    pfn_SetCommonFct("ComputeWaitFrameForSmoothSynchro", (void *)&GLD_PC_lComputeWaitFrameForSmoothSynchro);
    pfn_SetCommonFct("SimulateFlipSynchroWithoutVSync",  (void *)&GLD_PC_vSimulateFlipSynchroWithoutVSync);
#if defined(RAYMAN2_HIGH_FRAMERATE)
    pfn_SetCommonFct("GetVerticalSync",                  (void *)&GLD_PC_lGetVerticalSyncInEffect);
#endif /* RAYMAN2_HIGH_FRAMERATE */
#if defined(RAYMAN2_ADVANCED_SETTINGS)
    pfn_SetCommonFct("GetQuality",                       (void *)&GLD_PC_lGetQuality);
    pfn_SetCommonFct("SetQualityLimit",                  (void *)&GLD_PC_vSetQualityLimit);
#endif /* RAYMAN2_ADVANCED_SETTINGS */
    pfn_SetCommonFct("ReadIniString",                    (void *)&GLI_PC_fn_vReadIniString);
    pfn_SetCommonFct("WriteIniString",                   (void *)&GLI_PC_fn_vWriteIniString);
    pfn_SetCommonFct("TimerGetCounter",                  (void *)&fn_vTimerGetCounter);
    pfn_SetCommonFct("TimerTickPerSecond",               (void *)&fn_ulTimerTickPerSecond);
    pfn_SetCommonFct("AddToProgressBar",                 (void *)&GLI_AddToProgressBar);

    *GLI_DRV_vDoOpaqueTextureSelection_PTR = (void (*)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *))
                                             GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vDoOpaqueTextureSelection");
    *GLI_DRV_vWrite16bBitmapToBackBuffer = (void (*)(void *, long, long, long, long, long, long))
                                           GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vWrite16bBitmapToBackBuffer");
    *GLI_DRV_vAddBlackPolygon        = (void (*)(long, long, long, long)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vAddBlackPolygon");
    *GLI_DRV_vNoBlackPolygon         = (void (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vNoBlackPolygon");
    *GLI_DRV_vComputeFogEffect_PTR   = (void (*)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *))
                                       GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vComputeFogEffect");
    *GLI_DRV_bBeginScene             = (int  (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_bBeginScene");
    *GLI_DRV_bEndScene_              = (int  (*)(void))                                            GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_bEndScene");
    *GLI_DRV_vSendSpriteToClip_      = (void (*)(struct GLI_tdstAligned2DVector_ *, MTH_tdxReal, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *))
                                       GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vSendSpriteToClip");
    *GLI_DRV_vSendSpriteToClipWithUV_= (void (*)(struct GLI_tdstAligned2DVector_ *, MTH_tdxReal *, MTH_tdxReal, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *))
                                       GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vSendSpriteToClipWithUV");
#if defined(LINUX)
    /* 4-byte colours (long has 8 bytes on x86_64 Linux) */
    *GLI_DRV_vSendSpriteToClipWithColors_ = (void (*)(struct GLI_tdstAligned2DVector_ *, unsigned int *, MTH_tdxReal, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *))
                                            GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vSendSpriteToClipWithColors");
#else /* LINUX */
    *GLI_DRV_vSendSpriteToClipWithColors_ = (void (*)(struct GLI_tdstAligned2DVector_ *, unsigned long *, MTH_tdxReal, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *))
                                            GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vSendSpriteToClipWithColors");
#endif /* LINUX */
    *GLI_DRV_vSendSingleLineToClip_  = (void (*)(struct GLD_tdstViewportAttributes_ *, struct GLI_tdstAligned3DVector_ *, struct GLI_tdstAligned2DVector_ *, struct GLI_tdstAligned3DVector_ *, struct GLI_tdstAligned2DVector_ *, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *, long, struct GEO_tdstColor *))
                                       GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vSendSingleLineToClip");
    *GLI_DRV_vDownLoadTextures       = (void (*)(long, long, int)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vDownLoadTextures");
    *GLI_DRV_vUnLoadTextures         = (void (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vUnLoadTextures");
    *GLI_DRV_lGetSizeOfTexture       = (long (*)(struct GLI_tdstTexture_ *)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_lGetSizeOfTexture");
    *GLI_DRV_vFlipDevice             = (void (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vFlipDevice");
    *GLI_DRV_vFlipDeviceWithSyncro_  = (void (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vFlipDeviceWithSyncro");
    *GLI_DRV_vClearDevice            = (void (*)(int, int, unsigned long)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vClearDevice");
    GLI_DRV_g_xInitDriver            = (pfn_GLI_DRV_xInitDriver_t) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_xInitDriver");
    *GLI_DRV_vCloseDriver            = (void (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vCloseDriver");
    *GLI_DRV_vClearZBufferRegion     = (void (*)(long, long, long, long)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vClearZBufferRegion");
    *GLI_DRV_fnl_EnumModes           = (long (*)(char *, char *)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_fnl_EnumModes");
    *GLI_DRV_hChangeMode             = (long (*)(int, long, long, long)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_hChangeMode");
    *GLI_DRV_bLockDevice             = (int  (*)(void **, long *)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_bLockDevice");
    *GLI_DRV_bUnlockDevice           = (int  (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_bUnlockDevice");
    *GLI_DRV_bPrepareForGliWindowed  = (int  (*)(void *)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_bPrepareForGliWindowed");
    *GLI_DRV_vPrepareForGliFullScreen = (void (*)(void *)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vPrepareForGliFullScreen");
    *GLI_DRV_vActivateGli            = (void (*)(void *, int)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vActivateGli");
    *GLI_DRV_vReadaptDisplay_        = (void (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vReadaptDisplay");
    *GLI_DRV_bWindowedModeIsOptimized = (int  (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_bWindowedModeIsOptimized");
    *GLI_DRV_vOptimizedWindowedMode  = (void (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vOptimizedWindowedMode");
    *GLI_DRV_vNonOptimizedWindowedMode = (void (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vNonOptimizedWindowedMode");
    *GLI_DRV_xClearViewingList       = (void (*)(void)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_xClearViewingList");
    *GLI_DRV_xSendListToViewport_    = (void (*)(struct GLD_tdstViewportAttributes_ *)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_xSendListToViewport");
    *GLI_DRV_vSetZClip_PTR           = (void (*)(MTH_tdxReal, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *))
                                       GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vSetZClip");
    *GLI_DRV_vSetClipWindow_PTR      = (void (*)(MTH_tdxReal, MTH_tdxReal, MTH_tdxReal, MTH_tdxReal, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *))
                                       GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_vSetClipWindow");
    *GLI_DRV_xSendElementTIToClip_TRIANGLES = (void (*)(void *, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *))
                                              GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_xSendElementTIToClip_TRIANGLES");

    *GLI_DRV_vSendSingleTrianglesToClip_ = (void (*)(struct GLI_tdstAligned2DVector_ *, struct GLI_tdst2DUVValues_ *, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *))
                                           GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_xSendSingleTriangleToClip_TRIANGLES");

    *GLI_DRV_lRequest                = (void *)GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_lRequest");

#ifdef USE_GLI_HW
    /* the hardware transform-and-lighting branch, when the driver offers it (GLI/GLI_hwdrv.c) */
    GLI_fn_vBindHardwareDriver(GLI_g_hDll);
#endif /* USE_GLI_HW */

    return 1;
}

void * __cdecl GLI_PC_fn_p_vTmpMallocSlot(uint32_t ulSize)
{
    return GLI_PC_fn_p_vAlloc(ulSize);
}

void __cdecl GLI_fn_vSetBrightness(long lValue)
{
    if (lValue < 0) {
        lValue = 0;
    } else if (lValue >= 100) {
        lValue = 100;
    }
    GLI_g_xBrightness = (float)lValue * GLI_K_xOneOver100;
}

long __cdecl GLI_fn_lGetBrightness(void)
{
    return (long)(GLI_g_xBrightness * GLI_K_x100);
}

/* 0x0042BC20 */
void __cdecl GLD_fn_vBlitStretched16b(long lWDst, long lHDst, unsigned short *pusBufferDst, long lPitch, long lWSrc, long lHSrc, unsigned short *pusBufferSrc)
{
#ifdef RAYMAN2_FIX_BUGS
    /* FIX(BUGS.md#12) */
    long           *alYMap;
    long           *alXMap;
#else
    long            alYMap[0x800];
    long            alXMap[0x800];
#endif /* RAYMAN2_FIX_BUGS */
    long            lSum;
    long            lCount;
    long            lQuot;
    long           *plMap;
    long           *plRow;
    long            lRow;
    long            lCol;
    long            lBase;

#ifdef RAYMAN2_FIX_BUGS
    /* FIX(BUGS.md#12) */
    /* One table entry per destination column and row, instead of 2048 of each on the stack. */
    if (lHDst <= 0)
        return;
    alYMap = (long *)malloc((size_t)(lHDst + (0 < lWDst ? lWDst : 0)) * sizeof(long));
    if (alYMap == NULL)
        return;
    alXMap = alYMap + lHDst;
#endif /* RAYMAN2_FIX_BUGS */
    if (0 < lWDst) {
        lSum = 0;
        plMap = alXMap;
        lCount = lWDst;
        do {
            lQuot = lSum / lWDst;
            lSum += lWSrc;
            *plMap = lQuot;
            lCount--;
            plMap++;
        } while (lCount != 0);
    }
    if (0 < lHDst) {
        lSum = 0;
        plMap = alYMap;
        lCount = lHDst;
        do {
            lQuot = lSum / lHDst;
            lSum += lHSrc;
            *plMap = lQuot * lWSrc;
            lCount--;
            plMap++;
        } while (lCount != 0);

        plRow = alYMap;
        lRow = lHDst;
        do {
            if (0 < lWDst) {
                lBase = *plRow;
                plMap = alXMap;
                lCol = lWDst;
                do {
                    *pusBufferDst = pusBufferSrc[lBase + *plMap];
                    pusBufferDst++;
                    plMap++;
                    lCol--;
                } while (lCol != 0);
            }
            pusBufferDst += lPitch - lWDst;
            plRow++;
            lRow--;
        } while (lRow != 0);
    }
#ifdef RAYMAN2_FIX_BUGS
    /* FIX(BUGS.md#12) */
    free(alYMap);
#endif /* RAYMAN2_FIX_BUGS */
}

void __cdecl GLI_PC_fn_vCompressTex565(GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut)
{
    unsigned long  ulFirst;
    unsigned long  ulSecond;
    unsigned long  ulCount;
    unsigned long  ulIdx;
    unsigned long *pulPair;

    if ((p_st->ucFlags & 0x2) != 0) {
        GLI_PC_fn_vPackColourKeyTexels(p_st, pulOut);
        return;
    }
    if (p_st->usSizeB == 1 && p_st->sSizeA == 1) {
        ulFirst = p_st->pulTexelPairs[0];
        *pulOut = GLI_PC_M_ulPackTexel(ulFirst) >> 16;
        return;
    }

    ulCount = (unsigned long)(((long)((unsigned long)p_st->usSizeB * (unsigned long)(unsigned short)p_st->sSizeA)) >> 1);
    ulIdx = 0;
    if (ulCount != 0) {
        do {
            pulPair = p_st->pulTexelPairs + ulIdx * 2;
            ulFirst = pulPair[0];
            ulSecond = pulPair[1];
            *pulOut = GLI_PC_M_ulPackTexel(ulSecond) + (GLI_PC_M_ulPackTexel(ulFirst) >> 16);
            pulOut++;
            ulIdx++;
        } while (ulIdx < ulCount);
    }
}

void __cdecl GLI_PC_fn_vPackColourKeyTexels(GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut)
{
    unsigned long  ulKey;
    unsigned long  ulKeyPacked;
    unsigned long  ulFirst;
    unsigned long  ulSecond;
    unsigned long  ulPackFirst;
    unsigned long  ulPackSecond;
    unsigned long  ulCount;
    unsigned long  ulIdx;
    unsigned long *pulPair;

    if (p_st->usSizeB == 1 && p_st->sSizeA == 1) {
        ulFirst = p_st->pulTexelPairs[0];
        *pulOut = GLI_PC_M_ulPackTexel(ulFirst) >> 16;
        return;
    }

    ulKey       = p_st->ulKeyColour;
    ulKeyPacked = GLI_PC_M_ulPackTexel(ulKey);
    ulCount     = (unsigned long)(((long)((unsigned long)p_st->usSizeB * (unsigned long)p_st->sSizeA)) >> 1);
    ulIdx       = 0;

    if (ulCount != 0) {
        do {
            pulPair = p_st->pulTexelPairs + ulIdx * 2;
            ulFirst = pulPair[0];
            ulPackFirst = GLI_PC_M_ulPackTexel(ulFirst);
            if (ulPackFirst == ulKeyPacked && ulFirst != ulKey) {
                ulPackFirst ^= 0x200000ul;
            }
            ulSecond = pulPair[1];
            ulPackSecond = GLI_PC_M_ulPackTexel(ulSecond);
            if (ulPackSecond == ulKeyPacked && ulSecond != ulKey) {
                ulPackSecond ^= 0x200000ul;
            }
            pulOut[ulIdx] = ulPackSecond + (ulPackFirst >> 16);
            ulIdx++;
        } while (ulIdx < ulCount);
    }
}

#define GLI_PC_M_ulPack4444Texel(x) \
    ((((x) & 0xf000ul) + ((x) & 0xf0ul) * 0x1000ul) * 0x100ul + ((x) & 0xf0000000ul) + (((x) >> 4) & 0xf0000ul))

void __cdecl GLI_PC_fn_vCompressTex4444(GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut)
{
    unsigned long  ulFirst;
    unsigned long  ulSecond;
    unsigned long  ulIdx;
    unsigned long *pulPair;

    ulIdx = 0;
    if ((((long)((unsigned long)(unsigned short)p_st->sSizeA * (unsigned long)p_st->usSizeB)) >> 1) != 0) {
        do {
            pulPair = p_st->pulTexelPairs + ulIdx * 2;
            ulFirst = pulPair[0];
            ulSecond = pulPair[1];
            *pulOut = GLI_PC_M_ulPack4444Texel(ulSecond) + (GLI_PC_M_ulPack4444Texel(ulFirst) >> 16);
            pulOut++;
            ulIdx++;
        } while (ulIdx < (unsigned long)(((long)((unsigned long)(unsigned short)p_st->sSizeA * (unsigned long)p_st->usSizeB)) >> 1));
    }
}

#define GLI_PC_M_ulPack1555Texel(x) \
    ((((x) & 0xf800ul) + ((x) & 0xf8ul) * 0x2000ul) * 0x400ul + ((x) & 0x80000000ul) + (((x) >> 3) & 0x1f0000ul))

void __cdecl GLI_PC_fn_vCompressTex1555(GLI_PC_tdstTexelPackSrc *p_st, unsigned long *pulOut)
{
    unsigned long  ulFirst;
    unsigned long  ulSecond;
    unsigned long  ulCount;
    unsigned long  ulIdx;
    unsigned long *pulPair;

    if (p_st->usSizeB == 1 && p_st->sSizeA == 1) {
        ulFirst = p_st->pulTexelPairs[0];
        *pulOut = GLI_PC_M_ulPack1555Texel(ulFirst) >> 16;
        return;
    }

    ulCount = (unsigned long)(((long)((unsigned long)p_st->usSizeB * (unsigned long)(unsigned short)p_st->sSizeA)) >> 1);
    ulIdx = 0;
    if (ulCount != 0) {
        do {
            pulPair = p_st->pulTexelPairs + ulIdx * 2;
            ulFirst = pulPair[0];
            ulSecond = pulPair[1];
            *pulOut = GLI_PC_M_ulPack1555Texel(ulSecond) + (GLI_PC_M_ulPack1555Texel(ulFirst) >> 16);
            pulOut++;
            ulIdx++;
        } while (ulIdx < ulCount);
    }
}
