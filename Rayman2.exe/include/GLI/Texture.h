#pragma once

#include <stdint.h>
#include "FIL/File.h"

#define GLI_C_lTiledTexture             0x00000001
#define GLI_C_lNZTexture                0x00000002
#define GLI_C_lMipMapTexture            0x00000004
#define GLI_C_lAlphaTexture             0x00000008
#define GLI_C_lNZFilteredTexture        0x00000010
#define GLI_C_lAddTransparencyTexture   0x00000020
#define GLI_C_lNoZBufferWriteTexture    0x00000040
#define GLI_C_lPaletteTexture           0x00000080
#define GLI_C_lAlphaTest                0x00000100
#define GLI_C_lAAATexture				0x00000200
#define GLI_C_lMAATexture               0x00000400

#define GLI_C_lProceduralTexture        0x00000800

#define GLI_C_lTGATexture               0x80000000
#define GLI_C_lBMPTexture               0x40000000

#include "cpa_expt.h"
/* 0x004250D0 */
extern CPA_EXPORT void GLI_fn_vOpenBigFileTextures(char *p_szFileName);
extern CPA_EXPORT void GLI_fn_vCloseBigFileTextures(void);

#include "TEX.H"
/* 0x00426A00 */
void __cdecl GLI_vDownLoadTexture(int bReload);

/* 0x00425C90 */
#if defined(LINUX)
/* 4-byte pixels (long has 8 bytes on x86_64 Linux) */
void __cdecl GLI_vDivideBitmapSurfaceBy2(unsigned int *p_ulSrc,
                                        int *p_lDst,
                                        int lWidth,
                                        int lHeight);
#else /* LINUX */
void __cdecl GLI_vDivideBitmapSurfaceBy2(unsigned long *p_ulSrc,
                                        long *p_lDst,
                                        int lWidth,
                                        int lHeight);
#endif /* LINUX */

void __cdecl GLI_vDivideBitmapSurfaceBy2NonZero(uint32_t *pSrc,
                                               uint32_t *pDst,
                                               int lWidth,
                                               int lHeight,
                                               uint32_t ulChroma);

/* 0x00425b50 */
void __cdecl GLI_vDivideBitmapBy2InXNonZero(uint32_t *pSrc,
                              uint32_t *pDst,
                              int lWidth,
                              int lHeight,
                              uint32_t ulChroma);

/* 0x00425be0 */
void __cdecl GLI_vDivideBitmapBy2InYNonZero(uint32_t *pSrc,
                              uint32_t *pDst,
                              int lWidth,
                              int lHeight,
                              uint32_t ulChroma);

/* 0x00425f40 */
void __cdecl TEX_vMirrorX(uint32_t *pBuffer, int lHeight, int lWidth);

/* 0x00425fa0 */
void __cdecl TEX_vMirrorY_WithInversion(uint32_t *pBuffer, int lHeight, int lWidth);

/* 0x00426000 */
void __cdecl TEX_vMirrorY(uint32_t *pBuffer, int lHeight, int lWidth);

/* 0x004251c0 */
void __cdecl GLI_vResetNZProperties(uint32_t *pPixels,
                              int lHeight,
                              int lWidth,
                              uint32_t ulReplacement);

/* 0x00425200 */
void __cdecl GLI_vComputeAlphaChannelForNZ(uint32_t *pPixels,
                              int lHeight,
                              int lWidth,
                              uint32_t ulKey);

/* 0x004254b0 */
void __cdecl GLI_fn_vFilterNZForAlphaTest(uint32_t *pPixels,
                              uint32_t  ulWidth,
                              int       lHeight,
                              uint32_t  ulKey);

/* 0x00425240 */
void __cdecl GLI_vComputeNZFiltering(struct GLI_tdstTexture_ *p_stTexture, uint32_t *p_ulBuffer);

/* 0x00426050 */
void __cdecl GLI_xLoadTextureBMP(void *p_stTexture, char *p_szFileName, uint32_t *pBuffer);

/* 0x00426320 */
void __cdecl GLI_xLoadTextureTGA(void *p_stTexture, char *p_szFileName, uint32_t *pBuffer);

/* 0x00425d10 */
void __cdecl GLI_vDivideBitmapSurfaceBy2Palette(unsigned char *pIndexBuffer,
                                               unsigned char *pPalette,
                                               int            lStride,
                                               int            lHeight);

/* 0x00493a40 */
void __cdecl FIL_fn_vLoadGFFromConcatFileWithoutInvertPicture(void     *hConcatFile,
                                         char     *p_szPath,
                                         char     *p_szFilename,
                                         FIL_tdstGF *pGF);

/* 0x0045f030 */
struct GLI_PC_stProgressUi;
void __cdecl VIG_fn_vSetPointToMemoryBuffer(struct GLI_PC_stProgressUi *p_stUi,
                                         int x,
                                         int y,
                                         float *p_xBlendDesc);

/* 0x0045f530 */
void __cdecl VIG_fn_vRefreshBarToVignette(struct GLI_PC_stProgressUi *p_stUi,
                                     unsigned int old_progress,
                                     unsigned int new_progress);

/* 0x0045f420 */
void __cdecl VIG_fn_vAddBarToVignette(struct GLI_PC_stProgressUi *p_stUi);

/* 0x0045f7e0 */
void __cdecl VIG_fn_vAddToProgressBar(long lIncrement);

/* 0x0045eed0 */
void __cdecl VIG_fn_vDisplayBarToVignette(struct GLI_PC_stProgressUi *p_stUi);

/* 0x0045efb0 */
void __cdecl GLI_RefreshUiSurfaceUnsynchronized(struct GLI_PC_stProgressUi *p_stUi);

/* 0x00426550 */
void __cdecl GLI_xLoadTextureInTexelField(void *p_stTexture,
                                          uint32_t *pBuffer,
                                          int bHideProgress);
