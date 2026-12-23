#include "GLI/Cache.h"
#include "GLI/Specif/PC_Globals.h"
#include "GLI/Init_Gli.h"
#include "GLI/Specif/PC_InitGli.h"
#include "GLI/Specif/PC_DisplayMode.h"
#include "GLI/sprite.h"
#include "GLI/Material.h"
#include "GLI/matstack.h"
#include "GLI/watrplan.h"
#include "GAM.h"
#include "GLD/Specif/DevVpt.h"
#include "GAM/Specif/PC_WinMain.h"
#include "TMP/Tmp_Ext.h"

#include "GLI/Object.h"
#include "GLI/Proj.h"
#include "GLI/Texture.h"
#include "GLI/Specif/PC_Texture.h"
#include "GLI/Specif/PC_TextureFormat.h"
#include "TMR/TimerPrv.h"
#include "ERM/CpaError.h"
#include "GLI/GLD.h"
#include "GLI/Memory.h"
#include "GAM/Specif/PC_ChanList.h"
#include "GLI/Specif/PC_DevInfo.h"

#include <string.h>

#include "SND/SND.h"

#include "GLI/Specif/PC_DllInterface.h"
/* after GLI_tdhDriver: the binder's prototype takes it */
#ifdef USE_GLI_HW
#include "GLI/GLI_hwdrv.h"
#endif /* USE_GLI_HW */

GLI_tdhDriver GLI_g_hDll;

tdstGliCaps GLI_g_stCaps;   /* 0x00503680 */

char GLI_PC_g_aszConfiguredDllName[0x40];
char GLI_PC_g_aszDllInfoScratch[0x100];
char GLI_PC_g_aszDllVersion[0x10];
char GLI_PC_g_aszDllCode[0x4];
char GLI_PC_g_aszDllFileName[0x104];

void (*GLI_DRV_g_vSendSpriteToClipWithUV)(struct GLI_tdstAligned2DVector_ *, MTH_tdxReal *, MTH_tdxReal,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);           /* 0x00504524 */
void (*GLI_DRV_g_vSendSpriteToClip)(struct GLI_tdstAligned2DVector_ *, MTH_tdxReal,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);           /* 0x00504530 */
#if defined(LINUX)
/* 4-byte colours (long has 8 bytes on x86_64 Linux) */
void (*GLI_DRV_g_vSendSpriteToClipWithColors)(struct GLI_tdstAligned2DVector_ *, unsigned int *, MTH_tdxReal,
#else /* LINUX */
void (*GLI_DRV_g_vSendSpriteToClipWithColors)(struct GLI_tdstAligned2DVector_ *, unsigned long *, MTH_tdxReal,
#endif /* LINUX */
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);           /* 0x00504838 */
void (*GLI_DRV_g_vFlipDeviceWithSyncro)(void);                    /* 0x00504538 */
void (*GLI_DRV_g_vFlipDevice)(void);                              /* 0x00504818 */
void (*GLI_DRV_g_vSendSingleTrianglesToClip)(struct GLI_tdstAligned2DVector_ *, struct GLI_tdst2DUVValues_ *,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);           /* 0x00504828 */
void (*GLI_DRV_g_vSendSingleLineToClip)(struct GLD_tdstViewportAttributes_ *,
    struct GLI_tdstAligned3DVector_ *, struct GLI_tdstAligned2DVector_ *,
    struct GLI_tdstAligned3DVector_ *, struct GLI_tdstAligned2DVector_ *,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *, long, struct GEO_tdstColor *);   /* 0x00504834 */
int  (*GLI_DRV_g_bEndScene)(void);                                /* 0x00504844 */
void (*GLI_DRV_g_xSendListToViewport)(struct GLD_tdstViewportAttributes_ *);   /* 0x00504870 */
void (*GLI_DRV_g_vReadaptDisplay)(void);                          /* 0x00504878 */
void (*GLI_DRV_g_vWrite16bBitmapToBackBuffer)(void *, long, long, long, long, long, long); /* 0x00504540 */
void (*GLI_DRV_g_vAddBlackPolygon)(long, long, long, long);       /* 0x0050483C */
void (*GLI_DRV_g_vNoBlackPolygon)(void);                          /* 0x00504880 */
int  (*GLI_DRV_g_bBeginScene)(void);                              /* 0x0050486C */
void (*GLI_DRV_g_vDownLoadTextures)(long, long, int);             /* 0x0050481C */
void (*GLI_DRV_g_vUnLoadTextures)(void);                          /* 0x0050480C */
long (*GLI_DRV_g_lGetSizeOfTexture)(struct GLI_tdstTexture_ *);   /* 0x00504824 */
void (*GLI_DRV_g_vClearDevice)(int, int, unsigned long);          /* 0x00504520 */
void (*GLI_DRV_g_vCloseDriver)(void);                             /* 0x00504868 */
void (*GLI_DRV_g_vClearZBufferRegion)(long, long, long, long);    /* 0x0050485C */
long (*GLI_DRV_g_fnl_EnumModes)(char *, char *);                  /* 0x00504850 */
long (*GLI_DRV_g_hChangeMode)(int, long, long, long);             /* 0x00504820 */
int  (*GLI_DRV_g_bLockDevice)(void **, long *);                   /* 0x00504860 */
int  (*GLI_DRV_g_bUnlockDevice)(void);                            /* 0x0050453C */
int  (*GLI_DRV_g_bPrepareForGliWindowed)(void *);                 /* 0x00504874 */
void (*GLI_DRV_g_vPrepareForGliFullScreen)(void *);               /* 0x0050484C */
void (*GLI_DRV_g_vActivateGli)(void *, int);                      /* 0x00504814 */
int  (*GLI_DRV_g_bWindowedModeIsOptimized)(void);                 /* 0x00504810 */
void (*GLI_DRV_g_vOptimizedWindowedMode)(void);                   /* 0x0050487C */
void (*GLI_DRV_g_vNonOptimizedWindowedMode)(void);                /* 0x00504864 */
void (*GLI_DRV_g_xClearViewingList)(void);                        /* 0x00504848 */
void (*GLI_DRV_g_xSendElementTIToClip_TRIANGLES)(void *, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *); /* 0x00504854 */
void *GLI_DRV_g_lRequest;                                         /* 0x0050452C */
void (*GLI_DRV_g_vDoOpaqueTextureSelection)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *); /* 0x00504528 */
void (*GLI_DRV_g_vSetZClip)(MTH_tdxReal, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);    /* 0x0050482C */
void (*GLI_DRV_g_vSetClipWindow)(MTH_tdxReal, MTH_tdxReal, MTH_tdxReal, MTH_tdxReal,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);           /* 0x00504534 */
void (*GLI_DRV_g_vComputeFogEffect)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);         /* 0x00504830 */

typedef long (__cdecl *pfn_SetCommonData_t)(char const *, void *);

#include "GLI/PixFmt.h"

typedef long (__cdecl *pfn_GetDllInfo_t)(char const *, void *);
typedef long (__cdecl *pfn_SetCommonFct_t)(char const *, void *);

#define GLI_K_xRefreshRateMin  (40.0f)
#define GLI_K_xRefreshRateMax  (210.0f)

#include "GLI/GLI_BigGlobals.h"

#define GLI_K_xOneOver100  (*(const float *)&GLI_K_xOneOver100_bits)
#define GLI_K_x100         (100.0f)

void * __cdecl GLI_PC_fn_p_vTmpMallocSlot(uint32_t ulSize);

#include "GAM/Basic.h"
#include "GAM/Specif/PC_WinMain.h"
#include "GLI/GLD.h"
#include "GLD/GLD_Pub.h"
#include "GLI/Camera.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "FIL/Specif/PC_Ini.h"
#if defined(RAYMAN2_USER_FOLDER)
#include "GAM/GAM_userdir.h"
#endif

#include "GLI/sprite.h"

#include "acp_base.h"
#include "HDL/HDL.h"
#include "GLI/VisuS_st.h"

#  define GLI_PC_UBIINI_NAME  "\\Ubi.ini"

#include "ERM/CpaError.h"

#include "GLI/Init_Gli.h"
#include "TEX.H"
#include "GLD/GLD_Pub.h"
#include "MMG/Specif/PC_SNAReloc.h"
#include "GLI.h"
#include "GLI/GLI_ratio.h"

extern void GAM_fn_vWriteStringInUbiIniFile( char *_szKey, char *_szID, char *_szBuffer );

/* 0x004013e0 */
void *fn_hGetDrawSemaphore(void);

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
    GLI_g_pfn_SetCommonData("RenderingCounterPointer", (void *)&GLD_RenderingCounter);

    GLI_g_pfn_SetCommonData("DrawSem",                 (void *)fn_hGetDrawSemaphore());

    GLI_g_pfn_SetCommonData("GliCaps",                 (void *)&GLI_g_stCaps);
    /* 0x00501644 */
    GLI_g_pfn_SetCommonData("NumberOfTextureToCreate", (void *)&GLI_gs_lNumberOfTextureToCreate);

    pfn_SetCommonFct = (pfn_SetCommonFct_t)GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_lSetCommonFct");

    pfn_SetCommonFct("SetGlobalAlpha",                   (void *)&GLI_vSetGlobalAlpha);
    pfn_SetCommonFct("SerialProjection",                 (void *)&GLI_xSerialProjection);
    pfn_SetCommonFct("IsGliInit",                        (void *)&GLI_xIsGliInit);
    pfn_SetCommonFct("TmpMalloc",                        (void *)&GLI_PC_fn_p_vTmpMallocSlot);
    pfn_SetCommonFct("TmpFree",                          (void *)&GLI_fn_vTmpFree);
    pfn_SetCommonFct("ErmPrintMessage",                  (void *)&Erm_fn_v_PrintErrMsg);
    pfn_SetCommonFct("ComputeTextureSize",               (void *)&GLI_lComputeTexturesSize);
    pfn_SetCommonFct("CompressTex565",                   (void *)&GLI_vCompressTex565);
    pfn_SetCommonFct("CompressTex4444",                  (void *)&GLI_vCompressTex4444);
    pfn_SetCommonFct("CompressTex1555",                  (void *)&GLI_vCompressTex1555);
    pfn_SetCommonFct("DivideBitmapSurfaceBy2",           (void *)&GLI_vDivideBitmapSurfaceBy2);
    pfn_SetCommonFct("DivideBitmapSurfaceBy2NonZero",    (void *)&GLI_vDivideBitmapSurfaceBy2NonZero);
    pfn_SetCommonFct("DivideBitmapSurfaceBy2Palette",    (void *)&GLI_vDivideBitmapSurfaceBy2Palette);
    pfn_SetCommonFct("VerifyTextureIsReallyAlpha",       (void *)&GLI_vVerifyTextureIsRealyAlpha);
    pfn_SetCommonFct("LoadTextureInTexelField",          (void *)&GLI_xLoadTextureInTexelField);
    pfn_SetCommonFct("ReloadTextures",                   (void *)&GLI_vReloadTextures);
    pfn_SetCommonFct("AddDisplayMode",                   (void *)&GLI_fn_lAddDisplayMode);
    pfn_SetCommonFct("BlitStretched16b",                 (void *)&GLD_fn_vBlitStretched16b);
    pfn_SetCommonFct("GetDefinedPixelFormat",            (void *)&GLD_fn_p_stGetDefinedPixelFormat);
    pfn_SetCommonFct("AddDefinedPixelFormat",            (void *)&GLD_fn_lAddDefinedPixelFormat);
    pfn_SetCommonFct("ComputeWaitFrameForSmoothSynchro", (void *)&GLD_fn_lComputeWaitFrameForSmoothSynchro);
    pfn_SetCommonFct("SimulateFlipSynchroWithoutVSync",  (void *)&GLD_vSimulateFlipSynchroWithoutVSync);
#if defined(RAYMAN2_HIGH_FRAMERATE)
    pfn_SetCommonFct("GetVerticalSync",                  (void *)&GLD_PC_lGetVerticalSyncInEffect);
#endif /* RAYMAN2_HIGH_FRAMERATE */
#if defined(RAYMAN2_ADVANCED_SETTINGS)
    pfn_SetCommonFct("GetQuality",                       (void *)&GLD_PC_lGetQuality);
    pfn_SetCommonFct("SetQualityLimit",                  (void *)&GLD_PC_vSetQualityLimit);
#endif /* RAYMAN2_ADVANCED_SETTINGS */
    pfn_SetCommonFct("ReadIniString",                    (void *)&GAM_fn_vReadStringInUbiIniFile);
    pfn_SetCommonFct("WriteIniString",                   (void *)&GAM_fn_vWriteStringInUbiIniFile);
    pfn_SetCommonFct("TimerGetCounter",                  (void *)&fn_vTimerGetCounter);
    pfn_SetCommonFct("TimerTickPerSecond",               (void *)&fn_ulTimerTickPerSecond);
    pfn_SetCommonFct("AddToProgressBar",                 (void *)&VIG_fn_vAddToProgressBar);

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
    GLI_DRV_g_xInitDriver            = (void (*)(void *, unsigned long, unsigned long, unsigned long, unsigned long)) GLI_PC_M_pfnGetDriverProc(GLI_g_hDll,"GLI_DRV_xInitDriver");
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

void __cdecl GLI_fnv_SetDllFileName(const char *szBaseName)
{
    sprintf((char *)GLI_PC_g_szDllFileName,
            "dll/%s%s.dll",
            szBaseName,
            "vf");
}

/* 0x00421e80 */
void __cdecl GLI_fnv_SetDllName(const char *name)
{
    strcpy((char *)GLI_PC_g_szConfiguredDllName, name);
}

/* 0x00421eb0 */
void GLI_fnv_SetDriverName(char *name)
{
    strcpy((char *)GLI_PC_g_szEnumModesDriver, name);
}

/* 0x00421ee0 */
void GLI_fnv_SetDeviceName(char *name)
{
    strcpy((char *)GLI_PC_g_szEnumModesDevice, name);
}

unsigned long GLI_PC_g_ulModeRequestedFlag;   /* 0x00504804 */

void GLI_fnv_SetModeByString(char *szMode)
{
    char *p;

    *szMode = '1';
    GLI_PC_g_ulModeRequestedFlag = 1;
    p = strchr(szMode, '-');
    if (p != (char *)0)
    {
        GLI_PC_g_ulRequestedWidth = (unsigned long)atoi(p + 1);
        p = strchr(p + 1, 'x');
        if (p != (char *)0)
        {
            GLI_PC_g_ulRequestedHeight = (unsigned long)atoi(p + 1);
            p = strchr(p + 1, 'x');
            if (p != (char *)0)
                GLI_PC_g_ulRequestedBpp = (unsigned long)atoi(p + 1);
        }
    }
}

/* 0x00421f90 */
void __cdecl GLI_xClearViewingList(void)
{
    (*GLI_DRV_xClearViewingList)();
}

/* 0x00421fa0 */
void __cdecl GLI_xSendListToViewport(struct GLD_tdstViewportAttributes_ *p_stVpt)
{
    (*GLI_DRV_xSendListToViewport_)(p_stVpt);
}

/* 0x00421fb0 */
void __cdecl GLI_ClearZBufferRegion(long lXStart,long lXEnd,long lYStart,long lYEnd)
{
    (*GLI_DRV_vClearZBufferRegion)(lXStart, lXEnd, lYStart, lYEnd);
}

/* 0x00421fd0 */
void __cdecl GLI_vWrite16bBitmapToBackBuffer(void *p_vBuffer, long lPitch, long lHeight,
                                                   long lArg4, long lArg5, long lArg6, long lArg7)
{
#ifdef RAYMAN2_WIDESCREEN
    /* the bitmap (vignette, 4:3) is squeezed into its 4:3 band; size and rect unchanged */
    if ( GLI_g_xSafeAreaRatio < MTH_C_ONE )
        p_vBuffer = GLI_fn_p_vSqueezeBitmapToSafeArea(p_vBuffer, lPitch, lHeight);
#endif /* RAYMAN2_WIDESCREEN */
    (*GLI_DRV_vWrite16bBitmapToBackBuffer)(p_vBuffer, lPitch, lHeight, lArg4, lArg5, lArg6, lArg7);
}

/* 0x00422000 */
void __cdecl GLI_fn_vDrawMirror(int bDetected)
{
    GLI_BIG_GLOBALS->lAMirrorIsDetected = (bDetected != 0) ? 3 : 0;
}

/* 0x00422020 */
int __cdecl GLI_fn_cWindowedModeIsOptimized(void)
{

    return (*GLI_DRV_bWindowedModeIsOptimized)() != 0;
}

/* 0x00422030 */
void __cdecl GLI_fn_vOptimizedWindowedMode(void)
{
    (*GLI_DRV_vOptimizedWindowedMode)();
}

/* 0x00422040 */
void __cdecl GLI_fn_vNonOptimizedWindowedMode(void)
{
    (*GLI_DRV_vNonOptimizedWindowedMode)();
}

void * __cdecl GLI_PC_fn_p_vTmpMallocSlot(uint32_t ulSize)
{
    return TMP_fnp_vMalloc(ulSize);
}

#define GLI_PC_M_ulPack4444Texel(x) \
    ((((x) & 0xf000ul) + ((x) & 0xf0ul) * 0x1000ul) * 0x100ul + ((x) & 0xf0000000ul) + (((x) >> 4) & 0xf0000ul))

#define GLI_PC_M_ulPack1555Texel(x) \
    ((((x) & 0xf800ul) + ((x) & 0xf8ul) * 0x2000ul) * 0x400ul + ((x) & 0x80000000ul) + (((x) >> 3) & 0x1f0000ul))
