#include "GLI/GLI_globals.h"
#include "GLI/watrplan.h"
#include "GLI/matstack.h"

void                 *GLI_gs_p_ConvertBufferMipMapping;
unsigned long         GLI_g_ulNumberOfLoadedTexture;
long                  GLI_gs_lNumberOfTextureToCreate;

/* 0x00504088 */
char g_cSinusEffectFlag;

struct GLI_tdstTexture_ *GLI_gs_aDEFTableOfTextureAlreadyRead[1024];
unsigned long           GLI_gs_aDEFTableOfTextureMemoryChannels[1024];

/* 0x00506b00 */
POS_tdstCompletePosition *g_p_stCurrentMatrix;

/* 0x005036ac */
struct GLI_tdstInternalGlobalValuesFor3dEngine_ *GLI_BIG_GLOBALS;

void (*GLI_DRV_g_vSendSpriteToClipWithUV)(               /* 0x00504524 */
        struct GLI_tdstAligned2DVector_ *,
        MTH_tdxReal *,
        MTH_tdxReal,
        struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);

void (*GLI_DRV_g_vSendSpriteToClip)(                     /* 0x00504530 */
        struct GLI_tdstAligned2DVector_ *,
        MTH_tdxReal,
        struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);

void (*GLI_DRV_g_vSendSpriteToClipWithColors)(           /* 0x00504838 */
        struct GLI_tdstAligned2DVector_ *,
#if defined(LINUX)
        unsigned int *,     /* 4-byte colours (long has 8 bytes on x86_64 Linux) */
#else /* LINUX */
        unsigned long *,
#endif /* LINUX */
        MTH_tdxReal,
        struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);

void (*GLI_DRV_g_vFlipDeviceWithSyncro)(void);           /* 0x00504538 */

void (*GLI_DRV_g_vFlipDevice)(void);                     /* 0x00504818 */

void (*GLI_DRV_g_vSendSingleTrianglesToClip)(            /* 0x00504828 */
        struct GLI_tdstAligned2DVector_ *,
        struct GLI_tdst2DUVValues_      *,
        struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);

void (*GLI_DRV_g_vSendSingleLineToClip)(                 /* 0x00504834 */
        struct GLD_tdstViewportAttributes_ *,
        struct GLI_tdstAligned3DVector_    *,
        struct GLI_tdstAligned2DVector_    *,
        struct GLI_tdstAligned3DVector_    *,
        struct GLI_tdstAligned2DVector_    *,
        struct GLI_tdstInternalGlobalValuesFor3dEngine_ *,
        long,
        struct GEO_tdstColor              *);

int (*GLI_DRV_g_bEndScene)(void);                        /* 0x00504844 */

void (*GLI_DRV_g_xSendListToViewport)(                   /* 0x00504870 */
        struct GLD_tdstViewportAttributes_ *);

void (*GLI_DRV_g_vReadaptDisplay)(void);                 /* 0x00504878 */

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
void *GLI_DRV_g_lRequest;                      /* 0x0050452C */

char GLI_PC_g_aszConfiguredDllName[0x40];
char GLI_PC_g_aszDllInfoScratch[0x100];
char GLI_PC_g_aszDllVersion[0x10];
char GLI_PC_g_aszDllCode[0x4];
char GLI_PC_g_aszDllFileName[0x104];

char GLI_PC_g_aszEnumModesDriver[0x20];
char GLI_PC_g_aszEnumModesDevice[0x20];

/* 0x005166C0 */
unsigned char VIG_g_bExtendedVignettesEnabled;

unsigned long GLI_PC_g_ulRequestedWidth;
unsigned long GLI_PC_g_ulRequestedHeight;
unsigned long GLI_PC_g_ulRequestedBpp;

#include "GLI/sprite.h"
tdstLensFlareTab g_stLensFlare;   /* 0x005036C0 */

#include "GLI/devinfo.h"
tdstGliCaps GLI_g_stCaps;   /* 0x00503680 */

GLI_tdstColor GLI_gsfWaterPlaneFogColor;
long          bWaterPlaneState;

MTH3D_tdstVector stSinEffectAmp;
float a64_fSinTable[64];
long  a3_lSinEffectFreq[3];
MTH_tdxReal a3_xSinEffectBase[3];
MTH_tdxReal a3_lSinRLIAmp[3];
MTH_tdxReal a3_lSinRLIBase[3];
MTH_tdxReal GLI_fSinEffectBase;

GLI_PC_tdstProgressUi VIG_g_stActualVignette;   /* 0x005163E0 */

/* 0x0050409C */
char g_cSinusEffectState;

void (*GLI_DRV_g_vDoOpaqueTextureSelection)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);
void (*GLI_DRV_g_vSetZClip)(MTH_tdxReal, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);
void (*GLI_DRV_g_vSetClipWindow)(MTH_tdxReal, MTH_tdxReal, MTH_tdxReal, MTH_tdxReal,
                                 struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);
void (*GLI_DRV_g_vComputeFogEffect)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);

struct GLI_tdstMaterial_ *gs_hDefaultMaterial;

unsigned long GLI_gsCurrentMemoryChannel;   /* 0x00503D54 */
