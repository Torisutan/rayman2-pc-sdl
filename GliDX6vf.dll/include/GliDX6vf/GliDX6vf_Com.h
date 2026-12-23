#pragma once

#if defined(WIN32)
#include <windows.h>
#endif

#include "GLI/GLI_BigGlobals.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GLI_TEXTURE_FORMAT_RECORD_COUNT 20
#define GLI_TEXTURE_FORMAT_SELECTED_COUNT 6
#define GLI_TEXTURE_COST_FORMAT_COUNT 6
#define GLI_TEXTURE_COST_PLANE_COUNT 2
#define GLI_TEXTURE_COST_DIMENSION_COUNT 9
#define GLI_BLACK_POLYGON_VERTEX_SIZE 0x20
#define GLI_BLACK_POLYGON_MAX_VERTICES 24

typedef struct GLI_tdstTLVertex_
{
    float sx, sy, sz, rhw;
    DWORD color, specular;
    float tu, tv;
} GLI_tdstTLVertex;

typedef int (__cdecl *GLI_CommonFunction)();
typedef void (__cdecl *GLI_TimerGetCounterFunction)(short timerType, void *counter);
typedef unsigned long (__cdecl *GLI_TimerTickPerSecondFunction)(short timerType);
typedef void *(__cdecl *GLI_GetDefinedPixelFormatFunction)(long formatIndex);
typedef long (__cdecl *GLI_AddDefinedPixelFormatFunction)(void *pixelFormat);

extern BOOL GLI_g_IsFullscreen;
extern BOOL GLI_g_ActivateGliFlag;
extern LONG GLI_g_SavedWidth;
extern LONG GLI_g_SavedHeight;
extern LONG GLI_g_SavedBpp;
extern RECT GLI_g_ClientRect;
extern RECT GLI_g_ScreenRect;
extern DWORD GLI_g_DeviceDescFlags;
extern HWND GLI_g_WindowHandle;
extern GLI_tdstInternalGlobalValuesFor3dEngine *GLI_g_GliBigGlobals;
extern DWORD *GLI_g_TextureMemoryChannels;
extern void **GLI_g_TextureAlreadyRead;
extern void *GLI_g_ConvertBufferMipMapping;
extern void *GLI_g_RenderingCounterPointer;
extern void *GLI_g_DrawSem;
extern struct tdstGliCaps *GLI_g_GliCaps;
extern void *GLI_g_NumberOfTextureToCreate;
extern DWORD GLI_g_TextureFormatCount;
extern unsigned char GLI_g_SelectedTextureFormats[GLI_TEXTURE_FORMAT_SELECTED_COUNT];
extern DWORD GLI_g_ZWriteEnableState;
extern DWORD gs_ulDepthBufferTestEnabled;
extern unsigned char GLI_g_TextureStageColorOp;
extern unsigned char GLI_g_TextureAddressMode;
extern long g_lNumberOfBlackTriangles;   /* 0x1000f1cc */
extern WORD GLI_g_FogEnableState;
extern float GLI_g_fBlackPolygonRhw;                                              /* 0x1000d568 */
extern float GLI_g_FogEnd;
extern float GLI_g_FogSlope;
extern float GLI_g_FogStart;
extern float GLI_g_FogOffset;
extern DWORD GLI_g_FogColor;
extern DWORD GLI_g_FogAlphaNear;
extern DWORD GLI_g_FogAlphaFar;
extern DWORD GLI_g_TextureMemoryCostTable[GLI_TEXTURE_COST_FORMAT_COUNT]
                                        [GLI_TEXTURE_COST_PLANE_COUNT]
                                        [GLI_TEXTURE_COST_DIMENSION_COUNT]
                                        [GLI_TEXTURE_COST_DIMENSION_COUNT];
extern GLI_CommonFunction GLI_g_SetGlobalAlpha;
extern GLI_CommonFunction GLI_g_SerialProjection;
extern GLI_CommonFunction GLI_g_IsGliInit;
extern GLI_CommonFunction GLI_g_TmpMalloc;
extern GLI_CommonFunction GLI_g_TmpFree;
extern GLI_CommonFunction GLI_g_ErmPrintMessage;
extern GLI_CommonFunction GLI_g_ComputeTextureSize;
extern GLI_CommonFunction GLI_g_CompressTex565;
extern GLI_CommonFunction GLI_g_CompressTex4444;
extern GLI_CommonFunction GLI_g_CompressTex1555;
extern GLI_CommonFunction GLI_g_DivideBitmapSurfaceBy2;
extern GLI_CommonFunction GLI_g_DivideBitmapSurfaceBy2NonZero;
extern GLI_CommonFunction GLI_g_DivideBitmapSurfaceBy2Palette;
extern GLI_CommonFunction GLI_g_VerifyTextureIsReallyAlpha;
extern GLI_CommonFunction GLI_g_LoadTextureInTexelField;
extern GLI_CommonFunction GLI_g_ReloadTextures;
extern GLI_CommonFunction GLI_g_AddDisplayMode;
extern GLI_CommonFunction GLI_g_BlitStretched16b;
extern GLI_CommonFunction GLI_g_GetDefinedPixelFormat;
extern GLI_CommonFunction GLI_g_AddDefinedPixelFormat;
extern GLI_CommonFunction GLI_g_ComputeWaitFrameForSmoothSynchro;
extern GLI_CommonFunction GLI_g_SimulateFlipSynchroWithoutVSync;
/* the engine's vertical sync setting (fixed step builds); NULL: always wait, as the original */
extern GLI_CommonFunction GLI_g_GetVerticalSync;
#define GLI_M_bVerticalSync()   ( GLI_g_GetVerticalSync == NULL || GLI_g_GetVerticalSync() != 0 )
/* 2: also wait until the frame is shown, no frames queued before the screen (GLD.h) */
#define GLI_M_bVerticalSyncLowLatency() ( GLI_g_GetVerticalSync != NULL && GLI_g_GetVerticalSync() == 2 )
/* the engine's renderer quality settings (GLD.h, GLD_PC_lGetQuality / GLD_PC_vSetQualityLimit);
   NULL: the original's picture */
extern GLI_CommonFunction GLI_g_GetQuality;
extern GLI_CommonFunction GLI_g_SetQualityLimit;
extern GLI_CommonFunction GLI_g_ReadIniString;
extern GLI_CommonFunction GLI_g_WriteIniString;
extern GLI_CommonFunction GLI_g_UseMipMaps;
extern GLI_CommonFunction GLI_g_TimerGetCounter;
extern GLI_CommonFunction GLI_g_TimerTickPerSecond;
extern GLI_CommonFunction GLI_g_AddToProgressBar;

extern long (__cdecl *GLI_g_pAddDisplayInfo)(long, long, long, const char *, long);
extern long GLI_g_DisplayConfigDisplayNode;
extern long GLI_g_DisplayConfigDeviceNode;

#define GLI_STAGING_BUFFER_SIZE  0x17710
#define GLI_PIPELINE_LABEL_MAX   20

typedef void (__cdecl *GLI_PipelineLabel)(void);

/* 0x1000fa20 */
extern unsigned char GLI_g_StagingBuffer[GLI_STAGING_BUFFER_SIZE];
/* 0x1000d020 */
extern unsigned char *GLI_g_pStagingCursor;
/* 0x1000d01c */
extern DWORD GLI_g_DrawFlags;
/* 0x1000df60 */
extern GLI_PipelineLabel GLI_g_PipelineLabels[GLI_PIPELINE_LABEL_MAX];
/* 0x1000df54 */
extern DWORD GLI_g_PipelineCount;
/* 0x1000fa18 */
extern DWORD GLI_g_PipelineBitmask;

extern float GLI_g_ClipXMin;
extern float GLI_g_ClipXMax;
extern float GLI_g_ClipYMin;
extern float GLI_g_ClipYMax;
extern float GLI_g_ClipYGate;
extern float GLI_g_ClipXGate;

extern GLI_PipelineLabel *GLI_g_pPipelineCursor;

extern float *GLI_g_pUVSrc[3];

extern short *GLI_g_pIndexArray;

extern short *GLI_g_pAltIndexArray;

extern void *GLI_g_pElementBlock;

extern float GLI_g_VertexStride; /* 0x1000dfb0 */

extern float GLI_g_UVScrollU;
extern float GLI_g_UVScrollV;

#define GLI_UV_SCALE   0.5f
#define GLI_UV_V_BIAS  (-1.0f)

typedef void (__cdecl *GLI_ProjCallback)(struct GLI_tdstCamera_ *p_stCamera, long lNbOfVertex,
                                         float *xy_in, void *xyzrhw_out);
#define GLI_ProjNearPlaneCallback ((GLI_ProjCallback)GLI_g_SerialProjection)

#if defined(USE_GLI_GL)
void __cdecl GLI_fn_vSetRenderState(DWORD ulState, DWORD ulValue);
void __cdecl GLI_fn_vSetTextureStageState(DWORD ulStage, DWORD ulType, DWORD ulValue);
void __cdecl GLI_fn_vSetTexture(DWORD ulStage, void *p_vTexture);
void __cdecl GLI_fn_vDrawPrimitive(DWORD ulType, DWORD ulVertexType, void *p_vVertices, DWORD ulCount, DWORD ulFlags);
#define GLI_DRV_M_SetRenderState(State, Value) \
    GLI_fn_vSetRenderState((DWORD)(State), (DWORD)(Value))
#define GLI_DRV_M_SetTextureStageState(Stage, Type, Value) \
    GLI_fn_vSetTextureStageState((DWORD)(Stage), (DWORD)(Type), (DWORD)(Value))
#define GLI_DRV_M_SetTexture(Stage, Texture) \
    GLI_fn_vSetTexture((DWORD)(Stage), (void *)(Texture))
#define GLI_DRV_M_DrawPrimitive(Type, VertexType, Vertices, Count, Flags) \
    GLI_fn_vDrawPrimitive((DWORD)(Type), (DWORD)(VertexType), (void *)(Vertices), (DWORD)(Count), (DWORD)(Flags))
#else
#define GLI_DRV_M_SetRenderState(State, Value) \
    GLI_g_pDirect3DDevice3->lpVtbl->SetRenderState(GLI_g_pDirect3DDevice3, State, Value)
#define GLI_DRV_M_SetTextureStageState(Stage, Type, Value) \
    GLI_g_pDirect3DDevice3->lpVtbl->SetTextureStageState(GLI_g_pDirect3DDevice3, Stage, Type, Value)
#define GLI_DRV_M_SetTexture(Stage, Texture) \
    GLI_g_pDirect3DDevice3->lpVtbl->SetTexture(GLI_g_pDirect3DDevice3, Stage, Texture)
#define GLI_DRV_M_DrawPrimitive(Type, VertexType, Vertices, Count, Flags) \
    GLI_g_pDirect3DDevice3->lpVtbl->DrawPrimitive(GLI_g_pDirect3DDevice3, Type, VertexType, Vertices, Count, Flags)
#endif

#ifdef __cplusplus
}
#endif
