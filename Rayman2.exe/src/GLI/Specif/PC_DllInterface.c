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
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_stdinc.h>

#include "SND/SND.h"

#include "GLI/Specif/PC_DllInterface.h"
#include "GLI/Specif/GLI_Drivers.h"
#include "GLI/GLI_hwdrv.h"

const GLI_tdstDriver *GLI_g_p_stDriver = NULL;

tdstGliCaps GLI_g_stCaps;   /* 0x00503680 */

char GLI_PC_g_aszConfiguredDllName[0x40];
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
void (*GLI_DRV_g_vDoOpaqueTextureSelection)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *); /* 0x00504528 */
void (*GLI_DRV_g_vSetZClip)(MTH_tdxReal, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);    /* 0x0050482C */
void (*GLI_DRV_g_vSetClipWindow)(MTH_tdxReal, MTH_tdxReal, MTH_tdxReal, MTH_tdxReal,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);           /* 0x00504534 */
void (*GLI_DRV_g_vComputeFogEffect)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);         /* 0x00504830 */


#include "GLI/PixFmt.h"


#define GLI_K_xRefreshRateMin  (40.0f)
#define GLI_K_xRefreshRateMax  (210.0f)

#include "GLI/GLI_BigGlobals.h"

#define GLI_K_xOneOver100  (*(const float *)&GLI_K_xOneOver100_bits)
#define GLI_K_x100         (100.0f)

void * __cdecl GLI_PC_fn_p_vTmpMallocSlot(uint32_t ulSize);

#include "GAM/Basic.h"
#include "GLD/GLD_Pub.h"
#include "GLI/Camera.h"

#include <ctype.h>
#include <stdio.h>
#include "FIL/Specif/PC_Ini.h"
#include "GAM/GAM_userdir.h"

#include "acp_base.h"
#include "HDL/HDL.h"
#include "GLI/VisuS_st.h"

#  define GLI_PC_UBIINI_NAME  "\\Ubi.ini"

#include "TEX.H"
#include "MMG/Specif/PC_SNAReloc.h"
#include "GLI.h"
#include "GLI/GLI_ratio.h"

extern void GAM_fn_vWriteStringInUbiIniFile( char *_szKey, char *_szID, char *_szBuffer );

/* 0x004013e0 */
void *fn_hGetDrawSemaphore(void);

long __cdecl GLI_fnl_InitDll(void)
{

    /* 0x005036ac */
    GLI_DRV_lSetCommonData("GliBigGlobals",           (void *)GLI_BIG_GLOBALS);
    /* 0x00501660 */
    GLI_DRV_lSetCommonData("TextureMemoryChannels",   (void *)GLI_gs_aDEFTableOfTextureMemoryChannels);
    /* 0x00502680 */
    GLI_DRV_lSetCommonData("TextureAlreadyRead",      (void *)GLI_gs_aDEFTableOfTextureAlreadyRead);
    /* 0x00503d50 */
    GLI_DRV_lSetCommonData("ConvertBufferMipMapping", GLI_gs_p_ConvertBufferMipMapping);
    /* 0x004a7208 */
    GLI_DRV_lSetCommonData("RenderingCounterPointer", (void *)&GLD_RenderingCounter);

    GLI_DRV_lSetCommonData("DrawSem",                 (void *)fn_hGetDrawSemaphore());

    GLI_DRV_lSetCommonData("GliCaps",                 (void *)&GLI_g_stCaps);
    /* 0x00501644 */
    GLI_DRV_lSetCommonData("NumberOfTextureToCreate", (void *)&GLI_gs_lNumberOfTextureToCreate);

    GLI_DRV_lSetCommonFct("SetGlobalAlpha",                   (int (__cdecl *)())&GLI_vSetGlobalAlpha);
    GLI_DRV_lSetCommonFct("SerialProjection",                 (int (__cdecl *)())&GLI_xSerialProjection);
    GLI_DRV_lSetCommonFct("IsGliInit",                        (int (__cdecl *)())&GLI_xIsGliInit);
    GLI_DRV_lSetCommonFct("TmpMalloc",                        (int (__cdecl *)())&GLI_PC_fn_p_vTmpMallocSlot);
    GLI_DRV_lSetCommonFct("TmpFree",                          (int (__cdecl *)())&GLI_fn_vTmpFree);
    GLI_DRV_lSetCommonFct("ErmPrintMessage",                  (int (__cdecl *)())&Erm_fn_v_PrintErrMsg);
    GLI_DRV_lSetCommonFct("ComputeTextureSize",               (int (__cdecl *)())&GLI_lComputeTexturesSize);
    GLI_DRV_lSetCommonFct("CompressTex565",                   (int (__cdecl *)())&GLI_vCompressTex565);
    GLI_DRV_lSetCommonFct("CompressTex4444",                  (int (__cdecl *)())&GLI_vCompressTex4444);
    GLI_DRV_lSetCommonFct("CompressTex1555",                  (int (__cdecl *)())&GLI_vCompressTex1555);
    GLI_DRV_lSetCommonFct("DivideBitmapSurfaceBy2",           (int (__cdecl *)())&GLI_vDivideBitmapSurfaceBy2);
    GLI_DRV_lSetCommonFct("DivideBitmapSurfaceBy2NonZero",    (int (__cdecl *)())&GLI_vDivideBitmapSurfaceBy2NonZero);
    GLI_DRV_lSetCommonFct("DivideBitmapSurfaceBy2Palette",    (int (__cdecl *)())&GLI_vDivideBitmapSurfaceBy2Palette);
    GLI_DRV_lSetCommonFct("VerifyTextureIsReallyAlpha",       (int (__cdecl *)())&GLI_vVerifyTextureIsRealyAlpha);
    GLI_DRV_lSetCommonFct("LoadTextureInTexelField",          (int (__cdecl *)())&GLI_xLoadTextureInTexelField);
    GLI_DRV_lSetCommonFct("ReloadTextures",                   (int (__cdecl *)())&GLI_vReloadTextures);
    GLI_DRV_lSetCommonFct("AddDisplayMode",                   (int (__cdecl *)())&GLI_fn_lAddDisplayMode);
    GLI_DRV_lSetCommonFct("BlitStretched16b",                 (int (__cdecl *)())&GLD_fn_vBlitStretched16b);
    GLI_DRV_lSetCommonFct("GetDefinedPixelFormat",            (int (__cdecl *)())&GLD_fn_p_stGetDefinedPixelFormat);
    GLI_DRV_lSetCommonFct("AddDefinedPixelFormat",            (int (__cdecl *)())&GLD_fn_lAddDefinedPixelFormat);
    GLI_DRV_lSetCommonFct("ComputeWaitFrameForSmoothSynchro", (int (__cdecl *)())&GLD_fn_lComputeWaitFrameForSmoothSynchro);
    GLI_DRV_lSetCommonFct("SimulateFlipSynchroWithoutVSync",  (int (__cdecl *)())&GLD_vSimulateFlipSynchroWithoutVSync);
    GLI_DRV_lSetCommonFct("GetVerticalSync",                  (int (__cdecl *)())&GLD_PC_lGetVerticalSyncInEffect);
    GLI_DRV_lSetCommonFct("GetQuality",                       (int (__cdecl *)())&GLD_PC_lGetQuality);
    GLI_DRV_lSetCommonFct("SetQualityLimit",                  (int (__cdecl *)())&GLD_PC_vSetQualityLimit);
    GLI_DRV_lSetCommonFct("ReadIniString",                    (int (__cdecl *)())&GAM_fn_vReadStringInUbiIniFile);
    GLI_DRV_lSetCommonFct("WriteIniString",                   (int (__cdecl *)())&GAM_fn_vWriteStringInUbiIniFile);
    GLI_DRV_lSetCommonFct("TimerGetCounter",                  (int (__cdecl *)())&fn_vTimerGetCounter);
    GLI_DRV_lSetCommonFct("TimerTickPerSecond",               (int (__cdecl *)())&fn_ulTimerTickPerSecond);
    GLI_DRV_lSetCommonFct("AddToProgressBar",                 (int (__cdecl *)())&VIG_fn_vAddToProgressBar);

    GLI_fn_vBindDriver(GLI_fn_p_stFindDriver((char *)GLI_PC_g_szDllFileName, (char *)GLI_PC_g_szConfiguredDllName));
    return 1;
}

void GLI_fn_vBindDriver(const GLI_tdstDriver *p_stDriver)
{
    GLI_g_p_stDriver = p_stDriver;
    GLI_DRV_vSetDevice(p_stDriver->p_stDevice);
    SDL_Log("GLI: renderer driver %s", p_stDriver->szName);

    GLI_DRV_g_xInitDriver = p_stDriver->xInitDriver;
    GLI_DRV_g_vCloseDriver = p_stDriver->vCloseDriver;
    GLI_DRV_g_fnl_EnumModes = p_stDriver->fnl_EnumModes;
    GLI_DRV_g_hChangeMode = p_stDriver->hChangeMode;
    GLI_DRV_g_bLockDevice = p_stDriver->bLockDevice;
    GLI_DRV_g_bUnlockDevice = p_stDriver->bUnlockDevice;
    GLI_DRV_g_bPrepareForGliWindowed = p_stDriver->bPrepareForGliWindowed;
    GLI_DRV_g_vPrepareForGliFullScreen = p_stDriver->vPrepareForGliFullScreen;
    GLI_DRV_g_vActivateGli = p_stDriver->vActivateGli;
    GLI_DRV_g_vReadaptDisplay = p_stDriver->vReadaptDisplay;
    GLI_DRV_g_bWindowedModeIsOptimized = p_stDriver->bWindowedModeIsOptimized;
    GLI_DRV_g_vOptimizedWindowedMode = p_stDriver->vOptimizedWindowedMode;
    GLI_DRV_g_vNonOptimizedWindowedMode = p_stDriver->vNonOptimizedWindowedMode;
    GLI_DRV_g_bBeginScene = p_stDriver->bBeginScene;
    GLI_DRV_g_bEndScene = p_stDriver->bEndScene;
    GLI_DRV_g_vFlipDevice = p_stDriver->vFlipDevice;
    GLI_DRV_g_vFlipDeviceWithSyncro = p_stDriver->vFlipDeviceWithSyncro;
    GLI_DRV_g_vClearDevice = p_stDriver->vClearDevice;
    GLI_DRV_g_vClearZBufferRegion = p_stDriver->vClearZBufferRegion;
    GLI_DRV_g_vWrite16bBitmapToBackBuffer = p_stDriver->vWrite16bBitmapToBackBuffer;
    GLI_DRV_g_vAddBlackPolygon = p_stDriver->vAddBlackPolygon;
    GLI_DRV_g_vNoBlackPolygon = p_stDriver->vNoBlackPolygon;
    GLI_DRV_g_vDownLoadTextures = p_stDriver->vDownLoadTextures;
    GLI_DRV_g_vUnLoadTextures = p_stDriver->vUnLoadTextures;
    GLI_DRV_g_lGetSizeOfTexture = p_stDriver->lGetSizeOfTexture;
    GLI_DRV_g_vDoOpaqueTextureSelection = p_stDriver->vDoOpaqueTextureSelection;
    GLI_DRV_g_vComputeFogEffect = p_stDriver->vComputeFogEffect;
    GLI_DRV_g_vSetZClip = p_stDriver->vSetZClip;
    GLI_DRV_g_vSetClipWindow = p_stDriver->vSetClipWindow;
    GLI_DRV_g_xClearViewingList = p_stDriver->xClearViewingList;
    GLI_DRV_g_xSendListToViewport = p_stDriver->xSendListToViewport;
    GLI_DRV_g_xSendElementTIToClip_TRIANGLES = p_stDriver->xSendElementTIToClip_TRIANGLES;
    GLI_DRV_g_vSendSpriteToClip = p_stDriver->vSendSpriteToClip;
    GLI_DRV_g_vSendSpriteToClipWithUV = p_stDriver->vSendSpriteToClipWithUV;
    GLI_DRV_g_vSendSpriteToClipWithColors = p_stDriver->vSendSpriteToClipWithColors;
    GLI_DRV_g_vSendSingleTrianglesToClip = p_stDriver->xSendSingleTriangleToClip_TRIANGLES;
    GLI_DRV_g_vSendSingleLineToClip = p_stDriver->vSendSingleLineToClip;

    /* the hardware transform-and-lighting branch, when the driver offers it (GLI/GLI_hwdrv.c) */
    GLI_fn_vBindHardwareDriver(p_stDriver);
}

void __cdecl GLI_fnv_SetDllFileName(const char *szBaseName)
{
    SDL_strlcpy((char *)GLI_PC_g_szDllFileName, szBaseName, sizeof(GLI_PC_g_aszDllFileName));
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
void __cdecl GLI_xSendListToViewport(GLD_tdstViewportAttributes *p_stVpt)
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
    /* the bitmap (vignette, 4:3) is squeezed into its 4:3 band; size and rect unchanged */
    if ( GLI_g_xSafeAreaRatio < MTH_C_ONE )
        p_vBuffer = GLI_fn_p_vSqueezeBitmapToSafeArea(p_vBuffer, lPitch, lHeight);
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
