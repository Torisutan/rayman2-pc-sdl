#define INITGUID
#include "GliVd1vf/GliVd1vf_State.h"

DWORD GLI_g_ZWriteEnableState = 1;                          /* 0x1000b324 */
GrChipID_t GLI_g_xCombineTMU = -1;                          /* 0x1000b328 */
unsigned char GLI_g_a_ucTMUClampMode[2] = { 0xff, 0xff };   /* 0x1000b32c */
unsigned char GLI_g_TextureStageColorOp = 0xff;             /* 0x1000b330 */

long GLI_g_bWindowedMode = 1;                               /* 0x1000b5c0 */
long GLI_g_bWindowedObjectsFree = 1;                        /* 0x1000b5c4 */

float GLI_g_ClipXMin;                                       /* 0x1000b660 */
DWORD GLI_g_PipelineCount;                                  /* 0x1000b664 */

GLI_PipelineLabel GLI_g_PipelineLabels[GLI_PIPELINE_LABEL_MAX];  /* 0x1000b670 */
float GLI_g_VertexStride;                                   /* 0x1000b6c0 */
short *GLI_g_pAltIndexArray;                                /* 0x1000b6c4 */
float GLI_g_ClipXMax;                                       /* 0x1000b6c8 */
float *GLI_g_pUVSrc[3];                                     /* 0x1000b6d0 */
float GLI_g_UVScrollU;                                      /* 0x1000b6dc */
float GLI_g_UVScrollV;                                      /* 0x1000b6e0 */
float GLI_g_ClipYMin;                                       /* 0x1000b6e4 */
GLI_PipelineLabel *GLI_g_pPipelineCursor;                   /* 0x1000b6e8 */
float GLI_g_ClipYMax;                                       /* 0x1000b6f0 */
short *GLI_g_pIndexArray;                                   /* 0x1000b6f4 */
float GLI_g_ClipYGate;                                      /* 0x1000b6f8 */
float GLI_g_ClipXGate;                                      /* 0x1000b6fc */
void *GLI_g_pElementBlock;                                  /* 0x1000b700 */
GrChipID_t GLI_g_xCurrentTMU;                               /* 0x1000b704 */
void *GLI_g_GliCaps;                                        /* 0x1000b708 */
WORD GLI_g_FogEnableState;                                  /* 0x1000b70c */
long GLI_g_ZFuncLessState;                                  /* 0x1000b710 */
long GLI_g_BlackPolygonVertexCount;                         /* 0x1000b714 */

HWND GLI_g_WindowHandle;                                    /* 0x1000b718 */
LPDIRECTDRAW GLI_g_lpDD;                                    /* 0x1000b71c */
LPDIRECTDRAW2 GLI_g_lpDD2;                                  /* 0x1000b720 */
LPDIRECTDRAWSURFACE GLI_g_lpDDSPrimary;                     /* 0x1000b724 */
LPDIRECTDRAWSURFACE GLI_g_lpDDSCopy;                        /* 0x1000b728 */
LPDIRECTDRAWCLIPPER GLI_g_lpDDClipper;                      /* 0x1000b72c */
long GLI_g_bWindowedModeIsOptimized;                        /* 0x1000b730 */

long GLI_g_lScreenHeight;                                   /* 0x1000b73c */
long GLI_g_lNbTMU;                                          /* 0x1000b740 */
long GLI_g_lWindowedHeight;                                 /* 0x1000b744 */
long GLI_g_lScreenWidth;                                    /* 0x1000b748 */
GrHwConfiguration GLI_g_stHwConfig;                         /* 0x1000b760 */
long GLI_g_lWindowedWidth;                                  /* 0x1000b7f4 */

unsigned char GLI_g_a_ucTextureBuffer[GLI_C_lTextureBufferSize];      /* 0x1000b800 */
float GLI_g_a_xFogTableW[GR_FOG_TABLE_SIZE];                          /* 0x1020b800 */
GrFog_t GLI_g_a_ucFogTable[GR_FOG_TABLE_SIZE];                        /* 0x1020b900 */
GrVertex GLI_g_a_stBlackPolygonVertices[GLI_C_lMaxBlackPolygonVertices]; /* 0x1020b940 */

GLI_CommonFunction GLI_g_LoadTextureInTexelField;           /* 0x1020bd00 */
GLI_CommonFunction GLI_g_DivideBitmapSurfaceBy2NonZero;     /* 0x1020bd04 */
GLI_CommonFunction GLI_g_SetGlobalAlpha;                    /* 0x1020bd08 */
GLI_CommonFunction GLI_g_ComputeTextureSize;                /* 0x1020bd0c */
GLI_CommonFunction GLI_g_DivideBitmapSurfaceBy2Palette;     /* 0x1020bd10 */
GLI_CommonFunction GLI_g_SerialProjection;                  /* 0x1020bd14 */
GLI_CommonFunction GLI_g_VerifyTextureIsReallyAlpha;        /* 0x1020bd18 */
GLI_CommonFunction GLI_g_SimulateFlipSynchroWithoutVSync;   /* 0x1020bd1c */
GLI_CommonFunction GLI_g_ReadIniString;                     /* 0x1020bd20 */
void *GLI_g_ConvertBufferMipMapping;                        /* 0x1020bd24 */
GLI_CommonFunction GLI_g_TimerGetCounter;                   /* 0x1020bd28 */
GLI_CommonFunction GLI_g_AddToProgressBar;                  /* 0x1020bd2c */
GLI_CommonFunction GLI_g_TimerTickPerSecond;                /* 0x1020bd30 */
GLI_CommonFunction GLI_g_ComputeWaitFrameForSmoothSynchro;  /* 0x1020bd34 */
void *GLI_g_RenderingCounterPointer;                        /* 0x1020bd38 */
GLI_CommonFunction GLI_g_ReloadTextures;                    /* 0x1020bd3c */
GLI_CommonFunction GLI_g_AddDisplayMode;                    /* 0x1020bd40 */
void *GLI_g_NumberOfTextureToCreate;                        /* 0x1020bd44 */
GLI_CommonFunction GLI_g_AddDefinedPixelFormat;             /* 0x1020bd48 */
GLI_CommonFunction GLI_g_UseMipMaps;                        /* 0x1020bd4c */
DWORD *GLI_g_TextureMemoryChannels;                         /* 0x1020bd50 */
GLI_CommonFunction GLI_g_CompressTex4444;                   /* 0x1020bd54 */
GLI_tdstInternalGlobalValuesFor3dEngine *GLI_g_GliBigGlobals; /* 0x1020bd58 */
GLI_CommonFunction GLI_g_GetDefinedPixelFormat;             /* 0x1020bd5c */
GLI_CommonFunction GLI_g_TmpMalloc;                         /* 0x1020bd60 */
GLI_CommonFunction GLI_g_CompressTex1555;                   /* 0x1020bd64 */
GLI_CommonFunction GLI_g_DivideBitmapSurfaceBy2;            /* 0x1020bed4 */
GLI_CommonFunction GLI_g_WriteIniString;                    /* 0x1020bed8 */
GLI_CommonFunction GLI_g_IsGliInit;                         /* 0x1020bedc */
GLI_CommonFunction GLI_g_BlitStretched16b;                  /* 0x1020bee0 */
void *GLI_g_DrawSem;                                        /* 0x1020bee4 */
void **GLI_g_TextureAlreadyRead;                            /* 0x1020bee8 */
GLI_CommonFunction GLI_g_CompressTex565;                    /* 0x1020beec */
GLI_CommonFunction GLI_g_TmpFree;                           /* 0x1020bef0 */
GLI_CommonFunction GLI_g_ErmPrintMessage;                   /* 0x1020bef4 */
DWORD GLI_g_PipelineBitmask;                                /* 0x1020bef8 */
GrVertex GLI_g_a_stStagingVertex[GLI_C_lNbStagingVertices]; /* 0x1020bf00 */
