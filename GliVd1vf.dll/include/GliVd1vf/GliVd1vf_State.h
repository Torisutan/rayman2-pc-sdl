#ifndef GLIVD1VF_STATE_H
#define GLIVD1VF_STATE_H

#include <glide.h>
#include "GliDX6vf/GliDX6vf.h"
#include <ddraw.h>
#include "GliDX6vf/GliDX6vf_State.h"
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

#define GLI_TEXIsUnallocated 0xC0DE0005
#define GLI_C_lNBMaxOfTextures 1024
#define GLI_C_lPaletteTexture 0x00000080
#define GLI_C_lAlphaTexture             0x00000008
#define GLI_C_lNZFilteredTexture        0x00000010
#define GLI_C_lAddTransparencyTexture   0x00000020
#define GLI_C_lNZTexture                0x00000002
#define GLI_C_lAlphaTest                0x00000100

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
void GLI_InsertListNode(unsigned long ulKey);     /* 0x100011b0 */
void GLI_vAppendTriangleTerminals(void);          /* 0x100018e0 */
void GLI_PL_Next(void);                           /* 0x10003b50 */

void GLI_vSnapVertex(GrVertex *p_stVertex);       /* 0x10001300 */
void GLI_vDrawTriangle(GrVertex *p_stVertex);     /* 0x10001890 */
void GLI_vDrawQuad(GrVertex *p_stVertex);         /* 0x100018b0 */

typedef void (*GLI_tdfn_vStaging)(void);
#define GLI_ResetStagingCursor    ((GLI_tdfn_vStaging)GLI_DRV_vComputeFogEffect)
#define GLI_FlushStagedPrimitives ((GLI_tdfn_vStaging)GLI_DRV_vComputeFogEffect)

#define GLI_C_xBlackPolygonOow 0.8f
#define GLI_C_lMaxBlackPolygonVertices 16          /* 0x1020b940 */
extern GrVertex GLI_g_a_stBlackPolygonVertices[GLI_C_lMaxBlackPolygonVertices];  /* 0x1020b940 */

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

extern long GLI_g_ZFuncLessState;               /* 0x1000b710 */

extern GrChipID_t GLI_g_xCurrentTMU;            /* 0x1000b704 */
extern GrChipID_t GLI_g_xCombineTMU;            /* 0x1000b328 */
extern unsigned char GLI_g_a_ucTMUClampMode[2]; /* 0x1000b32c */

void GLI_vComputeWindowedSize(void);                /* 0x10008e30 */
void GLI_vReleaseWindowedObjects(void);             /* 0x10008ec0 */
void GLI_vCopyBackBufferToWindow(void);             /* 0x100091b0 */
void GLI_EnsureZFuncLess(void);                     /* 0x10007cd0 */
void GLI_EnsureZFuncAlways(void);                   /* 0x10007cf0 */
void GLI_vInitRenderStateCache(void);               /* 0x10007d10 */
void GLI_SetBeginSceneOpaqueTextureState(void);     /* 0x10007d40 */
void GLI_EnsureZWriteEnabled(void);                 /* 0x10007d80 */
void GLI_DisableZWriteIfEnabled(void);              /* 0x10008170 */
void GLI_vSetNoAlphaTestNoZWrite(void);             /* 0x10008190 */
void GLI_ApplyViewingListNodeRenderState(GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals); /* 0x100081a0 */
struct tdstFogParams_;
void GLI_vComputeFogTable(struct tdstFogParams_ *p_stFog);  /* 0x10007ba0 */
long GLI_lGetTextureMemory(void);                   /* 0x10008560 */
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
