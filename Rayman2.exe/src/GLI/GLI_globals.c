#include "GLI/GLI_globals.h"
#include "GLI/watrplan.h"
#include "GLI/ErrGLI.h"

unsigned char g_ucGliModuleId = 0xFF;

/* 0x004a7280 */
void                                          *GLI_g_hConcatTexturesFile;

void                 *GLI_gs_p_ConvertBufferMipMapping;
unsigned long         GLI_g_ulNumberOfLoadedTexture;
long                  GLI_gs_lNumberOfTextureToCreate;

/* 0x00504088 */
char g_cSinusEffectFlag;

struct GLI_tdstTexture_ *GLI_gs_aDEFTableOfTextureAlreadyRead[1024];
unsigned long           GLI_gs_aDEFTableOfTextureMemoryChannels[1024];

/* 0x00506b00 */
struct POS_tdstCompletePosition_              *GLI_g_p_stCurrentMatrix;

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

/* 0x004A05C0 */
char GLI_PC_g_aszTexArchiveFileName[0x100] = "BINARY_TEX_GLOBALS.BIN";

/* 0x004A4024 */
unsigned char GLI_PC_g_aucErrorChannelId = 0xff;
unsigned char GLI_PC_g_aucRandomPickEnabled;

const float GLI_K_xOne = 1.0f;   /* 0x0049C63C */

const float GLI_K_xOneOver255 = (float)(1.0 / 255.0);   /* 0x0049C638 */
const float GLI_PRJ_K_xHalf   = 0.5f;                    /* 0x0049C64C */

unsigned long GLI_PC_g_ulRequestedWidth;
unsigned long GLI_PC_g_ulRequestedHeight;
unsigned long GLI_PC_g_ulRequestedBpp;

#include "GLI/sprite.h"
tdstLensFlareTab GLI_PC_g_stLensFlareTab;   /* 0x005036C0 */

#include "GLI/devinfo.h"
tdstGliCaps GLI_PC_g_stGliCaps;   /* 0x00503680 */

MTH_tdxReal   GLI_PC_g_a3_xWaterDepthColorCoef[3];
unsigned long GLI_PC_g_ulWaterDepthColorFlags;

MTH3D_tdstVector GLI_PC_stSinEffectAmp;
float GLI_PC_a64_x2CosTable[64];
long  GLI_PC_a3_lSinEffectFreq[3];
long  GLI_PC_a3_lSinEffectBase[3];
MTH_tdxReal a3_lSinRLIAmp[3];
MTH_tdxReal a3_lSinRLIBase[3];
MTH_tdxReal GLI_fSinEffectBase;

unsigned short GLI_PC_g_uwOverlayDevice;     /* 0x004B9AAC */
unsigned short GLI_PC_g_uwOverlayViewport;   /* 0x004B9AB0 */
void          *GLI_PC_g_hOverlaySemaphore;
GLI_PC_tdstProgressUi GLI_PC_g_stProgressUi;   /* 0x005163E0 */
unsigned char *GLI_PC_g_p_ucLoadingScreenBitmap;
void          *GLI_PC_g_hCdFallbackFile;

/* 0x0050409C */
char g_cSinusEffectState;

void (*GLI_DRV_g_vDoOpaqueTextureSelection)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);
void (*GLI_DRV_g_vSetZClip)(MTH_tdxReal, struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);
void (*GLI_DRV_g_vSetClipWindow)(MTH_tdxReal, MTH_tdxReal, MTH_tdxReal, MTH_tdxReal,
                                 struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);
void (*GLI_DRV_g_vComputeFogEffect)(struct GLI_tdstInternalGlobalValuesFor3dEngine_ *);

struct GLI_tdstMaterial_ *gs_hDefaultMaterial;

unsigned long GLI_PC_g_ulCurrentTextureMemoryChannel;   /* 0x00503D54 */

/* 0x004A7238 */
unsigned long GLI_PC_g_ulNbDisplayModes;

long GLI_PC_g_lTickBudget;   /* 0x004A7218 */
