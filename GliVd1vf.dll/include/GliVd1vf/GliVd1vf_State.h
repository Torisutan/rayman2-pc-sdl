#ifndef GLIVD1VF_STATE_H
#define GLIVD1VF_STATE_H

#include <glide.h>
#include "GliDX6vf/GliDX6vf.h"
#include <ddraw.h>
#include "GliDX6vf/GliDX6vf_Com.h"
#include "GliDX6vf/clip_staging.h"

extern GrHwConfiguration GLI_g_stHwConfig;      /* 0x1000b760 */
extern long GLI_g_lNbTMU;                       /* 0x1000b740 */

typedef struct GLI_tdstGlideResolution_
{
    GrScreenResolution_t xResolution;
    long lWidth;
    long lHeight;
    long bListed;
} GLI_tdstGlideResolution;

#define GLI_C_lNbGlideResolutions 16
extern GLI_tdstGlideResolution GLI_g_a_stGlideResolution[GLI_C_lNbGlideResolutions];  /* 0x1000b4c0 */

#define GLI_C_lGlideZListeDataSize 0x5A000

#define GLI_C_lNBMaxOfTextures 1024

#define GLI_C_ucNoTexture       0
#define GLI_C_ucAddTransparency 1
#define GLI_C_ucModulateAlpha   2
#define GLI_C_ucTransparent     3
#define GLI_C_ucOpaque          4
#define GLI_C_ucAlphaTest       5

typedef struct GLI_tdstGlideTexture_
{
    float fMulU;
    float fMulV;
    long a_lUnused[2];
    GrChipID_t xTMU;
    FxU32 ulStartAddress;
    FxU32 ulEvenOdd;
    GrTexInfo stTexInfo;
} GLI_tdstGlideTexture;

#define GLI_C_lTextureBufferSize 0x200000
extern unsigned char GLI_g_a_ucTextureBuffer[GLI_C_lTextureBufferSize];   /* 0x1000b800 */

#define GLI_C_lNbStagingVertices 4
extern GrVertex GLI_g_a_stStagingVertex[GLI_C_lNbStagingVertices];  /* 0x1020bf00 */
void GLI_vAppendTriangleTerminals(void);          /* 0x100018e0 */
void GLI_PL_Next(void);                           /* 0x10003b50 */

void GLI_vSnapVertex(GrVertex *p_stVertex);       /* 0x10001300 */
void GLI_vDrawTriangle(GrVertex *p_stVertex);     /* 0x10001890 */
void GLI_vDrawQuad(GrVertex *p_stVertex);         /* 0x100018b0 */

typedef void (*GLI_tdfn_vStaging)(void);
#define GLI_BeforeDraw    ((GLI_tdfn_vStaging)GLI_DRV_vComputeFogEffect)
#define GLI_AfterDraw ((GLI_tdfn_vStaging)GLI_DRV_vComputeFogEffect)

#define GLI_C_xBlackPolygonOow 0.8f
#define GLI_C_lMaxBlackPolygonVertices 16          /* 0x1020b940 */
extern GrVertex g_stBlackTriangle[GLI_C_lMaxBlackPolygonVertices];  /* 0x1020b940 */

extern float GLI_g_a_xFogTableW[GR_FOG_TABLE_SIZE];  /* 0x1020b800 */
extern GrFog_t GLI_g_a_ucFogTable[GR_FOG_TABLE_SIZE]; /* 0x1020b900 */

extern long GLI_g_lScreenWidth;                 /* 0x1000b748 */
extern long GLI_g_lScreenHeight;                /* 0x1000b73c */
extern long GLI_g_lWindowedWidth;               /* 0x1000b7f4 */
extern long GLI_g_lWindowedHeight;              /* 0x1000b744 */

extern HWND GLI_g_WindowHandle;                 /* 0x1000b718 */
extern LPDIRECTDRAW GLI_g_lpDD;                 /* 0x1000b71c */
extern LPDIRECTDRAW2 GLI_g_lpDD2;               /* 0x1000b720 */
extern LPDIRECTDRAWSURFACE GLI_g_lpDDSPrimary;  /* 0x1000b724 */
extern LPDIRECTDRAWSURFACE GLI_g_lpDDSCopy;     /* 0x1000b728 */
extern LPDIRECTDRAWCLIPPER GLI_g_lpDDClipper;   /* 0x1000b72c */
extern long GLI_g_bWindowedMode;                /* 0x1000b5c0 */
extern long GLI_g_bWindowedObjectsFree;         /* 0x1000b5c4 */
extern long GLI_g_bWindowedModeIsOptimized;     /* 0x1000b730 */

extern GrChipID_t GLI_g_xCurrentTMU;            /* 0x1000b704 */
extern GrChipID_t GLI_g_xCombineTMU;            /* 0x1000b328 */
extern unsigned char GLI_g_a_ucTMUClampMode[2]; /* 0x1000b32c */

void GLI_vComputeWindowedSize(void);                /* 0x10008e30 */
void GLI_vReleaseWindowedObjects(void);             /* 0x10008ec0 */
void GLI_vCopyBackBufferToWindow(void);             /* 0x100091b0 */
void GLI_fn_vInitRenderParameters(void);            /* 0x10007d10 */
long GLI_fn_lGetTotalTextureMemorySize(void);       /* 0x10008560 */
long GLI_lOpenGlideWindow(HWND hwnd, BOOL bFullScreen, long lWidth, long lHeight, long lBpp);  /* 0x100095a0 */
long GLI_bTestGlideResolution(GrScreenResolution_t xResolution);                   /* 0x10009940 */
struct tdstGliCaps;
void GLI_vFillGliCaps(struct tdstGliCaps *p_stCaps, GrHwConfiguration *p_stHwConfig); /* 0x10009410 */
struct GLI_tdstTexture_;
GrAspectRatio_t GLI_xGetAspectRatio(struct GLI_tdstTexture_ *p_stTexture);                  /* 0x10008630 */
void GLI_vBuildTextureMipMaps(struct GLI_tdstTexture_ *p_stTexture, GrTexInfo *p_stTexInfo); /* 0x100088f0 */
void GLI_vFillTexInfo(struct GLI_tdstTexture_ *p_stTexture, GrTexInfo *p_stTexInfo);        /* 0x10008cf0 */
GrLOD_t GLI_xGetLod(long lSize);                                                            /* 0x10008d70 */

#endif
