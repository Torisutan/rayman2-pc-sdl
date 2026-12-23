#ifndef GLI_SPECIF_PC_GLOBALS_H
#define GLI_SPECIF_PC_GLOBALS_H
#include "MTH/MTH3D.h"
#include "GLI/PixFmt.h"
#include "GLI/Specif/PC_BigGlobals.h"

struct GLI_tdstTexture_;
struct GLI_tdstInternalGlobalValuesFor3dEngine_;
struct GLI_tdstAligned2DVector_;
struct GLI_tdstAligned3DVector_;
struct GLI_tdst2DUVValues_;
struct GLD_tdstViewportAttributes_;
struct GEO_tdstColor;

typedef struct GLI_PC_stProgressUi
{
    char                szName[0x208];
    long                lBufferSize;     /* 0x5165E8 */
    void               *p_vBuffer;       /* 0x5165EC */
    long                lBufferDimC;     /* 0x5165F0 */
    long                lBufferDim8;     /* 0x5165F4 */
    long                lFormatKind;     /* 0x5165F8 */
    GLD_tdstPixelFormat stPixelFormat;   /* 0x5165FC */
    /* 0x45f7e0 */
    unsigned char       ucProgressBarEnabled;
    unsigned char       aucPad25D[3];
    unsigned long       ulProgressBarDivisor;
    unsigned long       ulProgressBarAccum;
    unsigned long       ulProgressBarLastPos;
    unsigned long       ulProgressBarCurPos;
    long                lBarXStart;
    long                lBarYStart;
    long                lBarXEnd;
    long                lBarYEnd;
    float               a_xBorderBlend[4];
    float               a_xBackgroundBlend[4];
    float               a_xCornerBlend[4][4];
} GLI_PC_tdstProgressUi;

/* 0x00503d50 */
extern void *GLI_gs_p_ConvertBufferMipMapping;

/* 0x00502660 */
extern unsigned long GLI_g_ulNumberOfLoadedTexture;

/* 0x00501644 */
extern long GLI_gs_lNumberOfTextureToCreate;

/* 0x00502680 */
extern struct GLI_tdstTexture_ *GLI_gs_aDEFTableOfTextureAlreadyRead[1024];

/* 0x00501660 */
extern unsigned long GLI_gs_aDEFTableOfTextureMemoryChannels[1024];

/* 0x005036ac */
extern struct GLI_tdstInternalGlobalValuesFor3dEngine_ *GLI_BIG_GLOBALS;

/* 0x00504524 */
extern void (*GLI_DRV_g_vSendSpriteToClipWithUV)(
    struct GLI_tdstAligned2DVector_ *a4_st2DVertex,
    MTH_tdxReal *a8_stUVVertex,
    MTH_tdxReal  xZ,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);

/* 0x00504530 */
extern void (*GLI_DRV_g_vSendSpriteToClip)(
    struct GLI_tdstAligned2DVector_ *a4_st2DVertex,
    MTH_tdxReal  xZ,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);

/* 0x00504838 */
extern void (*GLI_DRV_g_vSendSpriteToClipWithColors)(
    struct GLI_tdstAligned2DVector_ *a4_st2DVertex,
#if defined(LINUX)
    unsigned int                   *a4_ulColors,    /* 4-byte colours (long has 8 bytes on x86_64 Linux) */
#else /* LINUX */
    unsigned long                  *a4_ulColors,
#endif /* LINUX */
    MTH_tdxReal                     xZ,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals);

/* 0x00504538 */
extern void (*GLI_DRV_g_vFlipDeviceWithSyncro)(void);

/* 0x00504818 */
extern void (*GLI_DRV_g_vFlipDevice)(void);

/* 0x00504828 */
extern void (*GLI_DRV_g_vSendSingleTrianglesToClip)(
    struct GLI_tdstAligned2DVector_ *a3_st2DVertex,
    struct GLI_tdst2DUVValues_      *a3_stUV,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT);

/* 0x00504834 */
extern void (*GLI_DRV_g_vSendSingleLineToClip)(
    struct GLD_tdstViewportAttributes_ *p_stVpt,
    struct GLI_tdstAligned3DVector_    *p_stVertex1,
    struct GLI_tdstAligned2DVector_    *p_st2DVertex1,
    struct GLI_tdstAligned3DVector_    *p_stVertex2,
    struct GLI_tdstAligned2DVector_    *p_st2DVertex2,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobals,
    long                               lDrawModeMask,
    struct GEO_tdstColor              *p_stColor);

/* 0x00504844 */
extern int (*GLI_DRV_g_bEndScene)(void);

/* 0x00504870 */
extern void (*GLI_DRV_g_xSendListToViewport)(
    struct GLD_tdstViewportAttributes_ *p_stVpt);

/* 0x00504878 */
extern void (*GLI_DRV_g_vReadaptDisplay)(void);

extern void (*GLI_DRV_g_vWrite16bBitmapToBackBuffer)(void *p_vSourceBuffer, long lWidth, long lHeight,
    long lDestLeft, long lDestTop, long lDestRight, long lDestBottom);        /* 0x00504540 */

extern void (*GLI_DRV_g_vAddBlackPolygon)(long lLeft, long lTop, long lRight, long lBottom); /* 0x0050483C */

extern void (*GLI_DRV_g_vNoBlackPolygon)(void);                               /* 0x00504880 */

extern int  (*GLI_DRV_g_bBeginScene)(void);                                   /* 0x0050486C */

extern void (*GLI_DRV_g_vDownLoadTextures)(long bRestore, long lTextureMode, int bReloading); /* 0x0050481C */

extern void (*GLI_DRV_g_vUnLoadTextures)(void);                               /* 0x0050480C */

extern long (*GLI_DRV_g_lGetSizeOfTexture)(struct GLI_tdstTexture_ *p_stTexture); /* 0x00504824 */

extern void (*GLI_DRV_g_vClearDevice)(int bZBuffer, int bColorBuffer, unsigned long ulColor); /* 0x00504520 */

extern void (*GLI_DRV_g_vCloseDriver)(void);                                  /* 0x00504868 */

extern void (*GLI_DRV_g_vClearZBufferRegion)(long lXStart, long lXEnd, long lYStart, long lYEnd); /* 0x0050485C */

extern long (*GLI_DRV_g_fnl_EnumModes)(char *szDriverName, char *szDeviceName); /* 0x00504850 */

extern long (*GLI_DRV_g_hChangeMode)(int bFullscreen, long lWidth, long lHeight, long lBpp); /* 0x00504820 */

extern int  (*GLI_DRV_g_bLockDevice)(void **pp_vVirtualScreen, long *p_lPitch); /* 0x00504860 */

extern int  (*GLI_DRV_g_bUnlockDevice)(void);                                 /* 0x0050453C */

extern int  (*GLI_DRV_g_bPrepareForGliWindowed)(void *hWnd);                  /* 0x00504874 */

extern void (*GLI_DRV_g_vPrepareForGliFullScreen)(void *hWnd);               /* 0x0050484C */

extern void (*GLI_DRV_g_vActivateGli)(void *hWnd, int bActivate);             /* 0x00504814 */

extern int  (*GLI_DRV_g_bWindowedModeIsOptimized)(void);                      /* 0x00504810 */

extern void (*GLI_DRV_g_vOptimizedWindowedMode)(void);                        /* 0x0050487C */

extern void (*GLI_DRV_g_vNonOptimizedWindowedMode)(void);                     /* 0x00504864 */

extern void (*GLI_DRV_g_xClearViewingList)(void);                             /* 0x00504848 */

extern void (*GLI_DRV_g_xSendElementTIToClip_TRIANGLES)(void *p_stLocalElementIndexedTriangle,
    struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT);          /* 0x00504854 */

extern void *GLI_DRV_g_lRequest;                      /* 0x0050452C */

/* 0x00503d54 */
extern unsigned long GLI_gsCurrentMemoryChannel;

extern char GLI_PC_g_aszConfiguredDllName[0x40];

extern char GLI_PC_g_aszDllInfoScratch[0x100];

extern char GLI_PC_g_aszDllVersion[0x10];

extern char GLI_PC_g_aszDllCode[0x4];

extern char GLI_PC_g_aszDllFileName[0x104];

extern char GLI_PC_g_aszEnumModesDriver[0x20];

extern char GLI_PC_g_aszEnumModesDevice[0x20];

/* 0x005166C0 */
extern unsigned char VIG_g_bExtendedVignettesEnabled;

extern unsigned long GLI_PC_g_ulRequestedWidth;   /* 0x005047FC */

extern unsigned long GLI_PC_g_ulRequestedHeight;  /* 0x00504800 */

extern unsigned long GLI_PC_g_ulRequestedBpp;     /* 0x00504808 */

extern MTH_tdxReal a3_xSinEffectBase[3];   /* 0x5042F0 */

extern MTH_tdxReal GLI_fSinEffectBase;    /* 0x004A7240 */

extern GLI_PC_tdstProgressUi VIG_g_stActualVignette;   /* 0x005163E0 */

extern void (*GLI_DRV_g_vDoOpaqueTextureSelection)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT); /* 0x00504528 */

extern void (*GLI_DRV_g_vSetZClip)(MTH_tdxReal xZClip, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT); /* 0x0050482C */

extern void (*GLI_DRV_g_vSetClipWindow)(MTH_tdxReal fXMin, MTH_tdxReal fXMax, MTH_tdxReal fYMin, MTH_tdxReal fYMax,
                                        struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stGlobaleMT); /* 0x00504534 */

extern void (*GLI_DRV_g_vComputeFogEffect)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *p_stBG); /* 0x00504830 */

#define GLI_DRV_vSendSpriteToClipWithUV_ (&GLI_DRV_g_vSendSpriteToClipWithUV)

#define GLI_DRV_vSendSpriteToClip_ (&GLI_DRV_g_vSendSpriteToClip)

#define GLI_DRV_vSendSpriteToClipWithColors_ (&GLI_DRV_g_vSendSpriteToClipWithColors)

#define GLI_DRV_vFlipDeviceWithSyncro_ (&GLI_DRV_g_vFlipDeviceWithSyncro)

#define GLI_DRV_vFlipDevice (&GLI_DRV_g_vFlipDevice)

#define GLI_DRV_vSendSingleTrianglesToClip_ (&GLI_DRV_g_vSendSingleTrianglesToClip)

#define GLI_DRV_vSendSingleLineToClip_ (&GLI_DRV_g_vSendSingleLineToClip)

#define GLI_DRV_bEndScene_ (&GLI_DRV_g_bEndScene)

#define GLI_DRV_xSendListToViewport_ (&GLI_DRV_g_xSendListToViewport)

#define GLI_DRV_vReadaptDisplay_ (&GLI_DRV_g_vReadaptDisplay)

#define GLI_DRV_vWrite16bBitmapToBackBuffer      (&GLI_DRV_g_vWrite16bBitmapToBackBuffer)

#define GLI_DRV_vAddBlackPolygon                 (&GLI_DRV_g_vAddBlackPolygon)

#define GLI_DRV_vNoBlackPolygon                  (&GLI_DRV_g_vNoBlackPolygon)

#define GLI_DRV_bBeginScene                      (&GLI_DRV_g_bBeginScene)

#define GLI_DRV_vDownLoadTextures                (&GLI_DRV_g_vDownLoadTextures)

#define GLI_DRV_vUnLoadTextures                  (&GLI_DRV_g_vUnLoadTextures)

#define GLI_DRV_lGetSizeOfTexture                (&GLI_DRV_g_lGetSizeOfTexture)

#define GLI_DRV_vClearDevice                     (&GLI_DRV_g_vClearDevice)

#define GLI_DRV_vCloseDriver                     (&GLI_DRV_g_vCloseDriver)

#define GLI_DRV_vClearZBufferRegion              (&GLI_DRV_g_vClearZBufferRegion)

#define GLI_DRV_fnl_EnumModes                    (&GLI_DRV_g_fnl_EnumModes)

#define GLI_DRV_hChangeMode                      (&GLI_DRV_g_hChangeMode)

#define GLI_DRV_bLockDevice                      (&GLI_DRV_g_bLockDevice)

#define GLI_DRV_bUnlockDevice                    (&GLI_DRV_g_bUnlockDevice)

#define GLI_DRV_bPrepareForGliWindowed           (&GLI_DRV_g_bPrepareForGliWindowed)

#define GLI_DRV_vPrepareForGliFullScreen         (&GLI_DRV_g_vPrepareForGliFullScreen)

#define GLI_DRV_vActivateGli                     (&GLI_DRV_g_vActivateGli)

#define GLI_DRV_bWindowedModeIsOptimized         (&GLI_DRV_g_bWindowedModeIsOptimized)

#define GLI_DRV_vOptimizedWindowedMode           (&GLI_DRV_g_vOptimizedWindowedMode)

#define GLI_DRV_vNonOptimizedWindowedMode        (&GLI_DRV_g_vNonOptimizedWindowedMode)

#define GLI_DRV_xClearViewingList                (&GLI_DRV_g_xClearViewingList)

#define GLI_DRV_xSendElementTIToClip_TRIANGLES   (&GLI_DRV_g_xSendElementTIToClip_TRIANGLES)

#define GLI_DRV_lRequest                         (&GLI_DRV_g_lRequest)

#define GLI_PC_g_szConfiguredDllName (GLI_PC_g_aszConfiguredDllName)

#define GLI_PC_g_szDllInfoScratch    (GLI_PC_g_aszDllInfoScratch)

#define GLI_PC_g_szDllVersion        (GLI_PC_g_aszDllVersion)

#define GLI_PC_g_szDllCode           (GLI_PC_g_aszDllCode)

#define GLI_PC_g_szDllFileName       (GLI_PC_g_aszDllFileName)

#define GLI_PC_g_szEnumModesDriver (GLI_PC_g_aszEnumModesDriver)

#define GLI_PC_g_szEnumModesDevice (GLI_PC_g_aszEnumModesDevice)

#define GLI_PC_g_szTexArchiveFileName (GLI_PC_g_aszTexArchiveFileName)

#define GLI_AA_uwOverlayWidth     OFFSET VIG_g_hGLDDevice

#define GLI_AA_uwOverlayHeight    OFFSET VIG_g_hGLDViewport

#define GLI_AA_hOverlaySemaphore  OFFSET GLI_PC_g_hOverlaySemaphore

#define GLI_AA_cSinusEffectState  OFFSET g_cSinusEffectState

#define GLI_DRV_vDoOpaqueTextureSelection_PTR (&GLI_DRV_g_vDoOpaqueTextureSelection)

#define GLI_DRV_vSetZClip_PTR                 (&GLI_DRV_g_vSetZClip)

#define GLI_DRV_vSetClipWindow_PTR            (&GLI_DRV_g_vSetClipWindow)

#define GLI_DRV_vComputeFogEffect_PTR         (&GLI_DRV_g_vComputeFogEffect)

#define GLI_AA_DrvDoOpaqueTextureSelection    OFFSET GLI_DRV_g_vDoOpaqueTextureSelection

#define GLI_AA_DrvSetZClip                    OFFSET GLI_DRV_g_vSetZClip

#define GLI_AA_DrvSetClipWindow               OFFSET GLI_DRV_g_vSetClipWindow

#define GLI_AA_DrvComputeFogEffect            OFFSET GLI_DRV_g_vComputeFogEffect

#endif
