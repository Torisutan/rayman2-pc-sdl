#include "GLI/Cache.h"
#include "GLI/Texture.h"
#include "GLI/GLI_globals.h"
#include "FIL/File.h"
#include "GAM/GAM_globals.h"
#include <string.h>
#include <stdio.h>

#include "ERM/CpaError.h"
#include "GLI/Init_Gli.h"
#include "GLI/misc_trivial.h"

long g_lTextureMode = 6;   /* 0x004a077c */

#include "GLI/Texture.h"
#include "GLI/Memory.h"
#include "GLI/load.h"
#include "GLI/GLI_globals.h"
#include "GLI/GLD.h"
#include "GEO/GEO_globals.h"
#include "FIL/File.h"
#include "ERM/CpaError.h"
#include "GEO/ErrGEO.h"
#include "GLI/ui_reset_redraw.h"
#include <string.h>

#include "GAM/GAM_types.h"

#define M_U64(hi, lo) (((unsigned __int64)(hi) << 32) | (unsigned __int64)(lo))

#define GLI_HALF_SUM_MASK_32 0x7f7f7f7fu

/* 0x4A7280 */
struct FIL_tdstConcatFile_ *GLI_g_hConcatTexturesFile = NULL;

void __cdecl GLI_PC_fn_vParseTexturesMemIni(char *szValue)
{
    if (!_stricmp(szValue, "Vram"))
        g_lTextureMode = 0;
    else if (!_stricmp(szValue, "Vram+"))
        g_lTextureMode = 1;
    else if (!_stricmp(szValue, "Vram4"))
        g_lTextureMode = 2;
    else if (!_stricmp(szValue, "Vram8"))
        g_lTextureMode = 3;
    else if (!_stricmp(szValue, "Agp"))
        g_lTextureMode = 6;
    else if (!_stricmp(szValue, "Agp4"))
        g_lTextureMode = 4;
    else if (!_stricmp(szValue, "Agp8"))
        g_lTextureMode = 5;
    else
        g_lTextureMode = 6;
}

long __cdecl GLI_lGetTextureMode(void)
{
    return g_lTextureMode;
}

/* 0x00424fe0 */
void __cdecl GLI_TEX_vSignalCurrentMemoryChannel(unsigned char ucChannel)
{
    GLI_gsCurrentMemoryChannel = ucChannel;
}

/* 0x00424FF0 */
void __cdecl GLI_TEX_vKillMemoryChannel(unsigned char ucChannel)
{
    GLI_vUnloadTexture();
    GLI_fn_vUnallocTextureInChannel(ucChannel);
}

long __cdecl GLI_lGetLog2n(long lSize)
{
    if (lSize > 0x2000)
        return 13;
    if (lSize > 0x1000)
        return 12;
    if (lSize > 0x800)
        return 11;
    if (lSize > 0x400)
        return 10;
    if (lSize > 0x200)
        return 9;
    if (lSize > 0x100)
        return 8;
    if (lSize > 0x80)
        return 7;
    if (lSize > 0x40)
        return 6;
    if (lSize > 0x20)
        return 5;
    if (lSize > 0x10)
        return 4;
    if (lSize > 0x8)
        return 3;
    if (lSize > 0x4)
        return 2;
    return (lSize > 2);
}

/* 0x004250c0 */
void GLI_vIniTextRead( void )
{
    GLI_fn_vUnallocAllTextures();
    GLI_gs_lNumberOfTextureToCreate = 0;
}
void __cdecl GLI_fn_vOpenBigFileTextures(char *p_szArchivePath)
{
    char szOriginalPath[256];

    GLI_g_hConcatTexturesFile = FIL_fn_vOpenConcatFile(p_szArchivePath);
    if (GLI_g_hConcatTexturesFile == NULL) {

        strcpy(szOriginalPath, p_szArchivePath);

        sprintf(p_szArchivePath, "%c\\\\%s",
                (int)g_cCDROM, szOriginalPath);

        GLI_g_hConcatTexturesFile = FIL_fn_vOpenConcatFile(p_szArchivePath);
        while (GLI_g_hConcatTexturesFile == NULL) {
            int iResult = Erm_fn_iMessageBox(
                "Please insert the CD",
                "Please insert the CD",
                MB_TOPMOST | MB_ICONEXCLAMATION | MB_RETRYCANCEL);
            if (iResult == 2) {
                GLI_FatalExitOrSleep();
            }
            GLI_g_hConcatTexturesFile = FIL_fn_vOpenConcatFile(p_szArchivePath);
        }

        strcpy(p_szArchivePath, szOriginalPath);
    }
}

/* 0x004251b0 */
void __cdecl GLI_fn_vCloseBigFileTextures(void)
{
    FIL_fn_vCloseConcatFile(&GLI_g_hConcatTexturesFile);  /* 0x00493590 */
}

static long gli_ftol_truncate(float xVal)
{
    long  lResult;
    short uwOldCW, uwTrunCW;
    uwOldCW = uwTrunCW = 0;
    lResult = (long)xVal;
    return lResult;
}

static __inline uint32_t GLI_AveragePair32(uint32_t ulA, uint32_t ulB)
{
    return ((ulB >> 1) & GLI_HALF_SUM_MASK_32) +
           ((ulA >> 1) & GLI_HALF_SUM_MASK_32);
}

#define GLI_M_vAveragePair32Chroma(Dst, ulA, ulB, ulChroma)                 \
    if ((((ulA) ^ (ulChroma)) & 0x00ffffffu) != 0) {   \
        if ((((ulB) ^ (ulChroma)) & 0x00ffffffu) != 0) {   \
            (Dst) = GLI_AveragePair32((ulA), (ulB));                        \
            if ((((ulChroma) ^ (Dst)) & 0x00ffffffu) == 0) (Dst) ^= 0x100u;   \
        }                                                                   \
        else (Dst) = (ulA);                                                 \
    }                                                                       \
    else (Dst) = (ulB);

static uint32_t GLI_AveragePair32_Chroma(uint32_t ulA,
                                         uint32_t ulB,
                                         uint32_t ulChroma)
{
    uint32_t ulAverage;

    if (((ulA ^ ulChroma) & 0x00ffffffu) == 0) {
        return ulB;
    }
    if (((ulB ^ ulChroma) & 0x00ffffffu) == 0) {
        return ulA;
    }

    ulAverage = GLI_AveragePair32(ulA, ulB);
    if (((ulAverage ^ ulChroma) & 0x00ffffffu) == 0) {
        ulAverage ^= 0x100u;
    }
    return ulAverage;
}

#define GLI_M_ColorKeySubNeighbour(ulPix)                                   \
    {                                                                       \
        ulNeigh = (ulPix);                                                  \
        if ((ulNeigh & 0xff000000u) != 0) {   \
            xR -= (float)((ulNeigh >> 16) & 0xffu) * (1.0f / -9.0f);   \
            xG -= (float)((ulNeigh >>  8) & 0xffu) * (1.0f / -9.0f);   \
            xB -= (float)( ulNeigh        & 0xffu) * (1.0f / -9.0f);   \
        }                                                                   \
    }

#include "GLI/GLI_types.h"
#include "GLI/devinfo.h"

#define GLI_PC_C_ulHalfSumMask  0x7f7f7f7fUL

#include "GLI/Cache.h"
#include "GLI/cluster3_texture_table.h"
#include "GLI/texture_lifecycle.h"
#include "GLI/Init_Gli.h"

/* 0x00503D58 */
long GLI_gs_lConvertBufferMipMappingSizeInBytes;
#include "GLI/misc_trivial.h"

#include "GLI/misc_trivial.h"
#include "GLI/mater_st.h"

void __cdecl GLI_vResetNZProperties(uint32_t *pPixels,
                              int lHeight,
                              int lWidth,
                              uint32_t ulReplacement)
{
    uint32_t *pEnd = pPixels + (lWidth * lHeight);

    while (pPixels < pEnd) {
        if ((*pPixels & 0xff000000u) < 0xc0000000u) {
            *pPixels = ulReplacement;
        }
        ++pPixels;
    }
}

void __cdecl GLI_vComputeAlphaChannelForNZ(uint32_t *pPixels,
                              int lHeight,
                              int lWidth,
                              uint32_t ulKey)
{
    uint32_t *pEnd = pPixels + (lWidth * lHeight);

    while (pPixels < pEnd) {
        uint32_t ulPixel = *pPixels;
        if ((ulPixel & 0x00ffffffu) == ulKey) {
            *pPixels = ulPixel & 0x00ffffffu;
        } else {
            *pPixels = ulPixel | 0xff000000u;
        }
        ++pPixels;
    }
}
void __cdecl GLI_vComputeNZFiltering(GLI_tdstTexture *p_stTexture, uint32_t *p_ulBuffer)
{
    uint32_t  ulWidth, ulHeight, ulKey;
    uint32_t  ulPixCount, ulRowOffset, ulCol;
    int       lYPrev, lYNext, lXPrev, lXNext;
    uint32_t *p_ulCursor;
    uint32_t *p_ulPix;

    p_ulPix  = p_ulBuffer;
    ulWidth  = (uint32_t)p_stTexture->uwWidth;
    ulHeight = (uint32_t)p_stTexture->uwHeight;
    ulKey    = p_stTexture->ulChromakeyColorRGBA;

    if ((ulWidth == 1) && (ulHeight == 1)) {
        return;
    }

    ulPixCount = ulWidth * ulHeight;

    ulRowOffset = 0;
    while (ulRowOffset < ulPixCount) {
        ulCol      = 0;
        p_ulCursor = p_ulPix + ulRowOffset;
        while (ulCol < ulWidth) {
            uint32_t ulRgb = *p_ulCursor & 0xffffffu;
            if (ulRgb == (ulKey & 0xffffffu)) {
                *p_ulCursor = ulRgb;
            } else {
                *p_ulCursor = *p_ulCursor | 0xff000000u;
            }
            ulCol++;
            p_ulCursor++;
        }
        ulRowOffset += ulWidth;
    }

    ulRowOffset = 0;
    while (ulRowOffset < ulPixCount) {
        ulCol = 0;
        while (ulCol < ulWidth) {
            int       lOff_self;
            uint32_t  ulAcc;
            uint32_t  ulNeigh;

            lXNext = 1;
            lXPrev = -1;
            lYNext = (int)ulWidth;
            lYPrev = -(int)ulWidth;
            if (ulRowOffset == 0) {
                lYPrev = (int)ulWidth;
            }
            if (ulRowOffset == (ulHeight - 1) * ulWidth) {
                lYNext = lYPrev;
            }
            if (ulCol == 0) {
                lXPrev = 1;
            }
            if (ulCol == ulWidth - 1) {
                lXNext = lXPrev;
            }
            lOff_self = (int)ulCol + (int)ulRowOffset;
            ulAcc = 0;

            if ((p_ulPix[lOff_self] & 0xff000000u) == 0) {

                int      lOff;

                lOff   = lOff_self + lXNext;
                ulNeigh = p_ulPix[lOff];
                if ((ulNeigh & 0xff000000u) != 0) {
                    ulAcc = (ulNeigh >> 1) & GLI_PC_C_ulHalfSumMask;
                }
                lOff   = lOff_self + lXPrev;
                ulNeigh = p_ulPix[lOff];
                if ((ulNeigh & 0xff000000u) != 0) {
                    ulAcc = ((ulAcc >> 1) & GLI_PC_C_ulHalfSumMask) + ((ulNeigh >> 1) & GLI_PC_C_ulHalfSumMask);
                }
                ulNeigh = p_ulPix[lYNext + lOff_self];
                if ((ulNeigh & 0xff000000u) != 0) {
                    ulAcc = ((ulAcc >> 1) & GLI_PC_C_ulHalfSumMask) + ((ulNeigh >> 1) & GLI_PC_C_ulHalfSumMask);
                }
                ulNeigh = p_ulPix[(lOff_self + lXNext) + lYNext];
                if ((ulNeigh & 0xff000000u) != 0) {
                    ulAcc = ((ulAcc >> 1) & GLI_PC_C_ulHalfSumMask) + ((ulNeigh >> 1) & GLI_PC_C_ulHalfSumMask);
                }
                ulNeigh = p_ulPix[lYNext + (lOff_self + lXPrev)];
                if ((ulNeigh & 0xff000000u) != 0) {
                    ulAcc = ((ulAcc >> 1) & GLI_PC_C_ulHalfSumMask) + ((ulNeigh >> 1) & GLI_PC_C_ulHalfSumMask);
                }
                ulNeigh = p_ulPix[lYPrev + lOff_self];
                if ((ulNeigh & 0xff000000u) != 0) {
                    ulAcc = ((ulAcc >> 1) & GLI_PC_C_ulHalfSumMask) + ((ulNeigh >> 1) & GLI_PC_C_ulHalfSumMask);
                }
                ulNeigh = p_ulPix[(lOff_self + lXNext) + lYPrev];
                if ((ulNeigh & 0xff000000u) != 0) {
                    ulAcc = ((ulAcc >> 1) & GLI_PC_C_ulHalfSumMask) + ((ulNeigh >> 1) & GLI_PC_C_ulHalfSumMask);
                }
                ulNeigh = p_ulPix[lYPrev + (lOff_self + lXPrev)];
                if ((ulNeigh & 0xff000000u) != 0) {
                    ulAcc = ((ulAcc >> 1) & GLI_PC_C_ulHalfSumMask) + ((ulNeigh >> 1) & GLI_PC_C_ulHalfSumMask);
                }
                p_ulPix[lOff_self] = ulAcc & 0xffffffu;
            }
            ulCol++;
        }
        ulRowOffset += ulWidth;
    }
}

/* 0x004254b0 */
void __cdecl GLI_fn_vFilterNZForAlphaTest(uint32_t *pPixels,
                              uint32_t  ulWidth,
                              int       lHeight,
                              uint32_t  ulKey)
{
    uint32_t *p_ulCursor;
    uint32_t  ulPixCount;
    uint32_t  ulRowOffset;
    uint32_t  ulCol;
    int       lYPrev, lYNext, lXPrev, lXNext;
    uint32_t  ulRgb;

    if ((ulWidth == 1) && (lHeight == 1)) {
        return;
    }

    ulPixCount = (uint32_t)lHeight * ulWidth;

    for (p_ulCursor = pPixels; p_ulCursor < pPixels + ulPixCount; p_ulCursor++) {
        ulRgb = *p_ulCursor & 0xffffffu;
        if (ulRgb == (ulKey & 0xffffffu)) {
            *p_ulCursor = ulRgb;
        } else {
            *p_ulCursor = *p_ulCursor | 0xff000000u;
        }
    }

    for (ulRowOffset = 0; ulRowOffset < ulPixCount; ulRowOffset += ulWidth) {

        lYPrev = ((ulRowOffset != 0) ? -1 : 1) * ulWidth;

        lYNext = ((ulRowOffset == ((uint32_t)(lHeight - 1)) * ulWidth) ? -1 : 1) * ulWidth;

        ulCol      = 0;
        p_ulCursor = pPixels + ulRowOffset;
        while (ulCol < ulWidth) {

            lXNext = (ulCol == ulWidth - 1) ? -1 : 1;

            lXPrev = (ulCol != 0) ? -1 : 1;

            if ((*p_ulCursor & 0xff000000u) == 0) {

                float    xR, xG, xB;
                uint32_t ulNeigh;

                xR = 0.0f;
                xG = 0.0f;
                xB = 0.0f;
                ulNeigh = p_ulCursor[lXNext];
                if ((ulNeigh & 0xff000000u) != 0) {
                    xR = (float)((ulNeigh >> 16) & 0xffu) * (1.0f / 9.0f);
                    xG = (float)((ulNeigh >>  8) & 0xffu) * (1.0f / 9.0f);
                    xB = (float)( ulNeigh        & 0xffu) * (1.0f / 9.0f);
                }
                GLI_M_ColorKeySubNeighbour(p_ulCursor[lXPrev]);
                GLI_M_ColorKeySubNeighbour(p_ulCursor[lYNext]);
                GLI_M_ColorKeySubNeighbour(p_ulCursor[lYNext + lXNext]);
                GLI_M_ColorKeySubNeighbour(p_ulCursor[lYNext + lXPrev]);
                GLI_M_ColorKeySubNeighbour(p_ulCursor[lYPrev]);
                GLI_M_ColorKeySubNeighbour(p_ulCursor[lYPrev + lXNext]);
                GLI_M_ColorKeySubNeighbour(p_ulCursor[lYPrev + lXPrev]);

                /* 0x00425995 */
                *p_ulCursor = (((long)xG & 0xffffu) | (((long)xR & 0xffu) << 8)) << 8
                              | ((long)xB & 0xffffffu);
            } else {

                signed char cKeyNeighborCount = 0;
                if ((p_ulCursor[lXNext]            & 0xff000000u) == 0) cKeyNeighborCount = 1;
                if ((p_ulCursor[lXPrev]            & 0xff000000u) == 0) cKeyNeighborCount++;
                if ((p_ulCursor[lYNext]            & 0xff000000u) == 0) cKeyNeighborCount++;
                if ((p_ulCursor[lYNext + lXNext]   & 0xff000000u) == 0) cKeyNeighborCount++;
                if ((p_ulCursor[lYNext + lXPrev]   & 0xff000000u) == 0) cKeyNeighborCount++;
                if ((p_ulCursor[lYPrev]            & 0xff000000u) == 0) cKeyNeighborCount++;
                if ((p_ulCursor[lYPrev + lXNext]   & 0xff000000u) == 0) cKeyNeighborCount++;
                if ((p_ulCursor[lYPrev + lXPrev]   & 0xff000000u) == 0) cKeyNeighborCount++;
                if (cKeyNeighborCount >= 7) {
                    *p_ulCursor = *p_ulCursor & 0xffffffu;
                }
            }
            ulCol++;
            p_ulCursor++;
        }
    }
}

/* 0x00425a90 */
#if defined(LINUX)
/* 4-byte pixels (long has 8 bytes on x86_64 Linux) */
void __cdecl GLI_vDivideBitmapBy2InX(unsigned int *p_ulSrc, int *p_lDst, int lStride, int lSize)
{
    int *p_lEnd;
#else /* LINUX */
void __cdecl GLI_vDivideBitmapBy2InX(unsigned long *p_ulSrc, long *p_lDst, int lStride, int lSize)
{
    long *p_lEnd;
#endif /* LINUX */
    long lHalf;

    lHalf = lSize >> 1;
    if (1 < lHalf) {
        p_lEnd = p_lDst + lHalf * lStride;
        for (; p_lDst < p_lEnd; p_lDst = p_lDst + 1) {
            *p_lDst = (long)(((p_ulSrc[1] >> 1) & GLI_PC_C_ulHalfSumMask) + ((*p_ulSrc >> 1) & GLI_PC_C_ulHalfSumMask));
            p_ulSrc = p_ulSrc + 2;
        }
    }
}

/* 0x00425ae0 */
#if defined(LINUX)
/* 4-byte pixels (long has 8 bytes on x86_64 Linux) */
void __cdecl GLI_vDivideBitmapBy2InY(unsigned int *p_ulSrc, int *p_lDst, int lSize, int lRowLen)
#else /* LINUX */
void __cdecl GLI_vDivideBitmapBy2InY(unsigned long *p_ulSrc, long *p_lDst, int lSize, int lRowLen)
#endif /* LINUX */
{
    int lRows;
    int lCol;

    lRows = lSize >> 1;
    if (1 < lRows && 0 < lRows) {
        do {
            lCol = lRowLen;
            if (0 < lRowLen) {
                do {
                    *p_lDst = (long)(((p_ulSrc[lRowLen] >> 1) & GLI_PC_C_ulHalfSumMask) + ((*p_ulSrc >> 1) & GLI_PC_C_ulHalfSumMask));
                    p_lDst = p_lDst + 1;
                    p_ulSrc = p_ulSrc + 1;
                    lCol = lCol - 1;
                } while (lCol != 0);
            }
            p_ulSrc = p_ulSrc + lRowLen;
            lRows = lRows - 1;
        } while (lRows != 0);
    }
}

void __cdecl GLI_vDivideBitmapBy2InXNonZero(uint32_t *pSrc,
                              uint32_t *pDst,
                              int lWidth,
                              int lHeight,
                              uint32_t ulChroma)
{
    int lHalfHeight = lHeight >> 1;
    uint32_t *pEnd;

    if (lHalfHeight <= 1) {
        return;
    }

    pEnd = pDst + (lHalfHeight * lWidth);
    while (pDst < pEnd) {
        uint32_t ulA = pSrc[0], ulB = pSrc[1];
        GLI_M_vAveragePair32Chroma(*pDst, ulA, ulB, ulChroma)
        pDst++;
        pSrc += 2;
    }
}

void __cdecl GLI_vDivideBitmapBy2InYNonZero(uint32_t *pSrc,
                              uint32_t *pDst,
                              int lWidth,
                              int lHeight,
                              uint32_t ulChroma)
{
    int lOuter = lWidth >> 1;

    if (lOuter <= 1) {
        return;
    }

    do {
        int lInner = lHeight;
        if (lInner > 0) {
            do {
                *pDst++ = GLI_AveragePair32_Chroma(pSrc[0], pSrc[lHeight],
                                                   ulChroma);
                ++pSrc;
                --lInner;
            } while (lInner != 0);
        }
        pSrc += lHeight;
        --lOuter;
    } while (lOuter != 0);
}

#if defined(LINUX)
/* 4-byte pixels (long has 8 bytes on x86_64 Linux) */
void __cdecl GLI_vDivideBitmapSurfaceBy2(unsigned int *p_ulSrc,
                                        int *p_lDst,
                                        int lWidth,
                                        int lHeight)
#else /* LINUX */
void __cdecl GLI_vDivideBitmapSurfaceBy2(unsigned long *p_ulSrc,
                                        long *p_lDst,
                                        int lWidth,
                                        int lHeight)
#endif /* LINUX */
{
    GLI_vDivideBitmapBy2InX(p_ulSrc, p_lDst, lWidth, lHeight);
    GLI_vDivideBitmapBy2InY(p_ulSrc, p_lDst, lWidth >> 1, lHeight);
}

void __cdecl GLI_vDivideBitmapSurfaceBy2NonZero(uint32_t *pSrc,
                                               uint32_t *pDst,
                                               int lWidth,
                                               int lHeight,
                                               uint32_t ulChroma)
{
    GLI_vDivideBitmapBy2InXNonZero(pSrc, pDst, lWidth, lHeight, ulChroma);
    GLI_vDivideBitmapBy2InYNonZero(pSrc, pDst, lWidth >> 1, lHeight, ulChroma);
}

/* 0x00425d10 */
void __cdecl GLI_vDivideBitmapSurfaceBy2Palette(unsigned char *pIndexBuffer,
                                               unsigned char *pPalette,
                                               int            lStride,
                                               int            lHeight)
{
    /* 0x0049c580 */
    static const unsigned __int64 k_dYIQ_bits[10] = {
        M_U64(0x3FE2C8B4UL, 0x39581062UL),  /* 0x0049c580 */
        M_U64(0xBFBD2F1AUL, 0x9FBE76C9UL),  /* 0x0049c588 */
        M_U64(0xBFD322D0UL, 0xE5604189UL),  /* 0x0049c590 */
        M_U64(0x3FE3126EUL, 0x978D4FDFUL),  /* 0x0049c598 */
        M_U64(0x3FD18937UL, 0x4BC6A7F0UL),  /* 0x0049c5a0 */
        M_U64(0x3FD49BA5UL, 0xE353F7CFUL),  /* 0x0049c5a8 */
        M_U64(0x3FD3E76CUL, 0x8B439581UL),  /* 0x0049c5b0 */
        M_U64(0xBFCB020CUL, 0x49BA5E35UL),  /* 0x0049c5b8 */
        M_U64(0xBFE0B439UL, 0x5810624EUL),  /* 0x0049c5c0 */
        M_U64(0x3FD00000UL, 0x00000000UL)   /* 0x0049c5c8 */
    };
#define GLI_DP_K(i) (*(const double *)&k_dYIQ_bits[(i)])

    {
        float          afTable[768];
        float         *p_xfPal;
        unsigned char *p_ucPal;
        unsigned char *p_ucEnd;
        unsigned char *p_ucNextRow;
        unsigned char *p_ucRowEnd;
        unsigned char *p_ucDst;
        unsigned int   uBestIdx;
        float          xBestDist;
        unsigned int   uIdx;

        p_ucPal = pPalette + 2;
        p_xfPal = afTable + 1;
        while (p_ucPal < pPalette + 0x400 + 2) {
            float xG = (float)p_ucPal[-1];
            float xR = (float)p_ucPal[-2];
            float xB = (float)p_ucPal[ 0];
            p_xfPal[-1] = xG * GLI_DP_K(0) - xR * GLI_DP_K(1) - xB * GLI_DP_K(2);
            p_xfPal[ 0] = xB * GLI_DP_K(3) - xG * GLI_DP_K(4) - xR * GLI_DP_K(5);
            p_xfPal[ 1] = xR * GLI_DP_K(6) - (xB * GLI_DP_K(7) - xG * GLI_DP_K(8));
            p_ucPal     += 4;
            p_xfPal     += 3;
        }

        p_ucEnd = pIndexBuffer + lHeight * lStride;
        p_ucDst = pIndexBuffer;
#ifdef RAYMAN2_FIX_BUGS
        /* FIX(BUGS.md#25) */
        /* a first pixel with no palette entry near enough keeps its own index (retail: the low
           byte of a pointer) */
        uBestIdx = (unsigned int)pIndexBuffer[0];
#else
        uBestIdx = ((unsigned int)(uintptr_t)p_ucEnd) & 0xff;
#endif /* RAYMAN2_FIX_BUGS */
        while (pIndexBuffer < p_ucEnd) {
            p_ucNextRow = pIndexBuffer + lStride;
            p_ucRowEnd  = pIndexBuffer + lStride;
            while (pIndexBuffer < p_ucRowEnd) {
                unsigned int u0 = (unsigned int)pIndexBuffer[0];
                unsigned int u1 = (unsigned int)pIndexBuffer[1];
                unsigned int u2 = (unsigned int)p_ucNextRow[0];
                unsigned int u3 = (unsigned int)p_ucNextRow[1];
                pIndexBuffer += 2;
                p_ucNextRow  += 2;
                xBestDist = 10000.0f;
                uIdx = 0;
                p_xfPal = afTable;
                while (uIdx < 256) {
                    float xAvgY = (afTable[u0 * 3]     + afTable[u1 * 3]     +
                                   afTable[u2 * 3]     + afTable[u3 * 3])     * GLI_DP_K(9) - p_xfPal[0];
                    float xAvgI = (afTable[u0 * 3 + 1] + afTable[u1 * 3 + 1] +
                                   afTable[u2 * 3 + 1] + afTable[u3 * 3 + 1]) * GLI_DP_K(9) - p_xfPal[1];
                    float xAvgQ = (afTable[u0 * 3 + 2] + afTable[u1 * 3 + 2] +
                                   afTable[u2 * 3 + 2] + afTable[u3 * 3 + 2]) * GLI_DP_K(9) - p_xfPal[2];
                    float xDist = xAvgY * xAvgY + xAvgI * xAvgI + xAvgQ * xAvgQ;
                    if (xDist < xBestDist) {
                        uBestIdx  = uIdx;
                        xBestDist = xDist;
                    }
                    uIdx    += 1;
                    p_xfPal += 3;
                }
                *p_ucDst++ = (unsigned char)uBestIdx;
            }
            pIndexBuffer += lStride;
        }
    }
}

void __cdecl TEX_vMirrorX(uint32_t *pBuffer, int lHeight, int lWidth)
{
    uint32_t *pDst;
    uint32_t *pSrc;

    pSrc = pBuffer + (lWidth * lHeight) - 1;
    pDst = (uint32_t *)((uint8_t *)pBuffer + ((lWidth * 8 - 4) * lHeight) - 4);

    while (pSrc > pBuffer) {
        uint32_t *pRowStart = pSrc - lHeight;
        uint32_t *pForwardDst = pDst + 1;

        while (pSrc > pRowStart) {
            *pForwardDst = *pSrc;
            *pDst = *pSrc;
            pSrc--;
            pForwardDst++;
            pDst--;
        }

        pDst -= lHeight;
        pSrc = pRowStart;
    }
}

void __cdecl TEX_vMirrorY_WithInversion(uint32_t *pBuffer, int lHeight, int lWidth)
{
    uint32_t *pOriginalEnd = pBuffer + (lWidth * lHeight);
    uint32_t *pCursor;
    uint32_t *pCopy;
    uint32_t *pDstEnd;
    uint32_t *pRowStart;
    uint32_t *pRowEnd;

    if (pBuffer < pOriginalEnd) {
        pCursor = pBuffer;
        pCopy = pOriginalEnd;
        do {
            *pCopy++ = *pCursor++;
        } while (pCursor < pOriginalEnd);
    }

    pDstEnd = pBuffer + (lWidth * lHeight * 2);
    pRowStart = pDstEnd - lHeight;
    pRowEnd = pDstEnd;

    while (pRowStart >= pOriginalEnd) {
        uint32_t *pSrc = pRowStart;
        while (pSrc < pRowEnd) {
            *pBuffer++ = *pSrc++;
        }
        pRowEnd = pRowStart;
        pRowStart -= lHeight;
    }
}

void __cdecl TEX_vMirrorY(uint32_t *pBuffer, int lHeight, int lWidth)
{
    uint32_t *pRowEnd = pBuffer + (lWidth * lHeight);
    uint32_t *pDst = pRowEnd;
    uint32_t *pRowStart = pRowEnd - lHeight;

    while (pRowStart >= pBuffer) {
        uint32_t *pSrc = pRowStart;
        while (pSrc < pRowEnd) {
            *pDst++ = *pSrc++;
        }
        pRowEnd = pRowStart;
        pRowStart -= lHeight;
    }
}

void __cdecl GLI_xLoadTextureBMP(void *p_stTexture, char *p_szFileName, uint32_t *pBuffer)
{
    GLI_tdstTexture *pTex = (GLI_tdstTexture *)p_stTexture;
    FIL_tdstGF     stGF;
    char           szFile[260];
    unsigned char  ucBpp_shifted;
    uint32_t       ulPixCount;
    uint32_t       ulIdx;
    unsigned char *p_ucSrc;
    uint32_t       ulFlags;

    strcpy(szFile, p_szFileName);

    /* 0x004a07b0 */
    strcpy(strrchr(szFile, '.'), ".gf");

    stGF.stFileHeader.lChromakeyIndex = 0;
    stGF.p_ucBitMap  = NULL;
    stGF.p_ucPalette = NULL;

    FIL_fn_vLoadGFFromConcatFileWithoutInvertPicture(GLI_g_hConcatTexturesFile,
                                GLI_fn_szGetPathOfTexture(),
                                szFile,
                                &stGF);

    if (stGF.stFileHeader.ucBpp == 0) {
        return;
    }

    ucBpp_shifted = (unsigned char)(stGF.stFileHeader.ucBpp * 8);
    pTex->uwWidth       = (unsigned short)stGF.stFileHeader.ulWidth;
    pTex->uwRealWidth   = (unsigned short)stGF.stFileHeader.ulWidth;
    stGF.stFileHeader.ucBpp          = ucBpp_shifted;
    pTex->uwHeight      = (unsigned short)stGF.stFileHeader.ulHeight;
    pTex->uwRealHeight  = (unsigned short)stGF.stFileHeader.ulHeight;

    if (ucBpp_shifted == 32) {

        uint32_t ulAlphaAnd = 0xffffffffu;
        pTex->ulTextureCaps |= GLI_C_lAlphaTexture;
        ulPixCount = (uint32_t)(stGF.stFileHeader.ulWidth & 0xffff)
                   * (uint32_t)(stGF.stFileHeader.ulHeight & 0xffff);
        p_ucSrc = stGF.p_ucBitMap + 1;
        for (ulIdx = 0; ulIdx < ulPixCount; ulIdx++) {
            uint32_t ulPixel =
                ((uint32_t)p_ucSrc[2] << 24) |
                ((uint32_t)p_ucSrc[-1] << 16) |
                ((uint32_t)p_ucSrc[0]  <<  8) |
                ((uint32_t)p_ucSrc[1]);
            *pBuffer++   = ulPixel;
            ulAlphaAnd  &= ulPixel;
            p_ucSrc     += 4;
        }
        if ((ulAlphaAnd & 0xf0000000u) == 0xf0000000u) {
            pTex->ulTextureCaps &= ~GLI_C_lAlphaTexture;
        }
        ulFlags = pTex->ulTextureCaps;
        if ((ulFlags & GLI_C_lAlphaTexture) != 0 && (ulFlags & GLI_C_lAddTransparencyTexture) != 0) {
            pTex->ulTextureCaps = ulFlags & ~GLI_C_lAddTransparencyTexture;
        }
    } else if (ucBpp_shifted == 24) {

        ulPixCount = (uint32_t)(stGF.stFileHeader.ulWidth & 0xffff)
                   * (uint32_t)(stGF.stFileHeader.ulHeight & 0xffff);
        if (ulPixCount > 0) {
            p_ucSrc = stGF.p_ucBitMap + 2;
            for (ulIdx = 0; ulIdx < ulPixCount; ulIdx++) {
                *pBuffer++ = ((uint32_t)p_ucSrc[-2] << 16) |
                             ((uint32_t)p_ucSrc[-1] <<  8) |
                             ((uint32_t)p_ucSrc[ 0]);
                p_ucSrc   += 3;
            }
        }
    } else if (ucBpp_shifted == 8) {

        if ((GLI_g_stCaps.ulTextureCaps & E_TEX_Support8P) == 0) {

            void          *p_vPalToFree = pTex->p_vColorTable;
            unsigned char *p_ucPal      = (unsigned char *)p_vPalToFree;
            uint32_t      *p_ulPal      = p_vPalToFree;
            uint32_t       ulOff;
            for (ulOff = 0; ulOff < 0x400u; ulOff += 4) {
                unsigned char ucTmp = p_ucPal[ulOff];
                p_ucPal[ulOff]      = p_ucPal[ulOff + 2];
                p_ucPal[ulOff + 2]  = ucTmp;
            }
            ulPixCount = (uint32_t)(pTex->uwWidth) *
                         (uint32_t)(pTex->uwHeight);
            for (ulIdx = 0; ulIdx < ulPixCount; ulIdx++) {
                unsigned char ucIndex = ((unsigned char *)stGF.p_ucBitMap)[ulIdx];
                *pBuffer++ = p_ulPal[ucIndex];
            }

            TMP_fn_vFree(&p_vPalToFree);
#ifdef RAYMAN2_FIX_BUGS
            /* FIX(BUGS.md#26) */
            /* the texture no longer points at the freed palette */
            pTex->p_vColorTable = NULL;
#endif /* RAYMAN2_FIX_BUGS */
        } else {

            unsigned char *p_ucPal = (unsigned char *)stGF.p_ucPalette;
            uint32_t       ulOff;
            uint32_t       ulBytes;
            pTex->p_vColorTable = p_ucPal;
            for (ulOff = 3; ulOff < 0x400u; ulOff += 4) {
                p_ucPal[ulOff] = 0xffu;
            }
            ulBytes = ((uint32_t)(pTex->uwWidth) * 8 *
                       (uint32_t)(pTex->uwHeight)) >> 3;

            {
                uint32_t *p_ulDst = pBuffer;
                uint32_t *p_ulSrc = (uint32_t *)stGF.p_ucBitMap;
                uint32_t  ulDw    = ulBytes >> 2;
                uint32_t  ulB     = ulBytes & 3u;
                while (ulDw--) { *p_ulDst++ = *p_ulSrc++; }
                {
                    unsigned char *p_ucDst = (unsigned char *)p_ulDst;
                    unsigned char *p_ucS   = (unsigned char *)p_ulSrc;
                    while (ulB--) { *p_ucDst++ = *p_ucS++; }
                }
            }
        }
    } else {

        Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEOCanNotloadBitmap, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, p_szFileName);
    }

    FIL_fn_vFreeBMP((void **)&stGF.p_ucBitMap);
}

void __cdecl GLI_xLoadTextureTGA(void *p_stTexture, char *p_szFileName, uint32_t *pBuffer)
{
    GLI_tdstTexture *pTex = (GLI_tdstTexture *)p_stTexture;
    FIL_tdstGF     stGF;
    void          *p_vTakeOwnership;
    char           szFile[260];
    unsigned char  ucBpp_shifted;
    uint32_t       ulPixCount;
    uint32_t       ulIdx;
    unsigned char *p_ucSrc;

    strcpy(szFile, p_szFileName);
    p_vTakeOwnership = NULL;
    strcpy(strrchr(szFile, '.'), ".gf");

    stGF.stFileHeader.lChromakeyIndex = 0;

    FIL_fn_vLoadGFFromConcatFileWithoutInvertPicture(GLI_g_hConcatTexturesFile,
                                GLI_fn_szGetPathOfTexture(),
                                szFile,
                                &stGF);

    p_vTakeOwnership = stGF.p_ucBitMap;
    /* 0x42652A */
    if (stGF.p_ucBitMap != NULL) {
        ucBpp_shifted = (unsigned char)(stGF.stFileHeader.ucBpp * 8);
        pTex->uwWidth      = (unsigned short)stGF.stFileHeader.ulWidth;
        pTex->uwRealWidth  = (unsigned short)stGF.stFileHeader.ulWidth;
        pTex->uwHeight     = (unsigned short)stGF.stFileHeader.ulHeight;
        pTex->uwRealHeight = (unsigned short)stGF.stFileHeader.ulHeight;
        stGF.stFileHeader.ucBpp = ucBpp_shifted;

        if (ucBpp_shifted == 32) {
            uint32_t ulAlphaAnd = 0xffffffffu;
            pTex->ulTextureCaps |= GLI_C_lAlphaTexture;
            ulPixCount = (uint32_t)(stGF.stFileHeader.ulHeight & 0xffff)
                       * (uint32_t)(stGF.stFileHeader.ulWidth  & 0xffff);
            p_ucSrc = stGF.p_ucBitMap + 1;
            for (ulIdx = 0; ulIdx < ulPixCount; ulIdx++) {
                uint32_t ulPixel =
                    ((uint32_t)p_ucSrc[2] << 24) |
                    ((uint32_t)p_ucSrc[-1] << 16) |
                    ((uint32_t)p_ucSrc[0]  <<  8) |
                    ((uint32_t)p_ucSrc[1]);
                *pBuffer++   = ulPixel;
                ulAlphaAnd  &= ulPixel;
                p_ucSrc     += 4;
            }
            if ((ulAlphaAnd & 0xf0000000u) == 0xf0000000u) {
                pTex->ulTextureCaps &= ~GLI_C_lAlphaTexture;
            }

        } else if (ucBpp_shifted == 24) {

            ulPixCount = (uint32_t)(stGF.stFileHeader.ulHeight & 0xffff)
                       * (uint32_t)(stGF.stFileHeader.ulWidth  & 0xffff);
            if (ulPixCount > 0) {
                p_ucSrc = stGF.p_ucBitMap + 2;
                for (ulIdx = 0; ulIdx < ulPixCount; ulIdx++) {
                    *pBuffer++ = ((uint32_t)p_ucSrc[-2] << 16) |
                                 ((uint32_t)p_ucSrc[-1] <<  8) |
                                 ((uint32_t)p_ucSrc[ 0]);
                    p_ucSrc   += 3;
                }
            }
        } else if (ucBpp_shifted == 8) {

            void *p_vPalette;

            pTex->ulTextureCaps |= GLI_C_lPaletteTexture;
            p_vPalette = TMP_fnp_vMalloc(0x400);
            pTex->p_vColorTable = p_vPalette;
            memcpy(p_vPalette, stGF.p_ucBitMap, 0x400);
#ifdef RAYMAN2_FIX_BUGS
            /* FIX(BUGS.md#27) */
            /* one byte per index (retail copied eight times as many) */
            memcpy(pBuffer, stGF.p_ucBitMap + 0x400,
                   (uint32_t)(pTex->uwWidth) *
                   (uint32_t)(pTex->uwHeight));
#else
            memcpy(pBuffer, stGF.p_ucBitMap + 0x400,
                   (uint32_t)(pTex->uwWidth) *
                   (uint32_t)(pTex->uwHeight) * 8);
#endif /* RAYMAN2_FIX_BUGS */
        } else {

            Erm_M_UpdateLastError(GEO, C_ucErmDefaultChannel, E_uwGEOCanNotloadBitmap, C_lErmNoDebugData, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, p_szFileName);
        }
    }

    FIL_fn_vFreeBMP((void **)&p_vTakeOwnership);
}

/* 0x00426550 */
void __cdecl GLI_xLoadTextureInTexelField(void *p_stTexture,
                                          uint32_t *pBuffer,
                                          int bHideProgress)
{
    GLI_tdstTexture *pTex = (GLI_tdstTexture *)p_stTexture;
    unsigned short  uwSavedHeight, uwSavedWidth;
    unsigned char   ucCyclingMode;
    uint32_t        ulCaps;
    unsigned short  uwWorkW, uwWorkH;

    if (p_stTexture == NULL) {
        return;
    }

    GLI_g_ulNumberOfLoadedTexture++;
    if (bHideProgress == 0
            && SNA_fn_ucGetLoadType() != 1
            && GLI_g_ulNumberOfLoadedTexture % 0x14u == 0) {
        VIG_fn_vAddToProgressBar(1);
    }

    uwSavedHeight = pTex->uwHeight;
    uwSavedWidth  = pTex->uwWidth;
    ulCaps        = pTex->ulTextureCaps;

#ifdef RAYMAN2_DREAMCAST_LEVELS
    if (GLI_fn_bLoadPvrTexture(pTex, pBuffer)) {
        /* a Dreamcast texture: its PowerVR texture (GLI/GLI_pvrtex.c) */
    } else
#endif /* RAYMAN2_DREAMCAST_LEVELS */
    if ((ulCaps & GLI_C_lTGATexture) != 0) {
        GLI_xLoadTextureBMP(p_stTexture, pTex->szFileName, pBuffer);
    } else if ((ulCaps & GLI_C_lBMPTexture) != 0) {
        GLI_xLoadTextureTGA(p_stTexture, pTex->szFileName, pBuffer);
    } else {
        return;
    }

    pTex->uwHeight = uwSavedHeight;
    pTex->p_vBitMap = pBuffer;
    pTex->uwWidth = uwSavedWidth;

    if ((pTex->ucCyclingMode & 0x10) != 0) {
        pTex->ucCyclingMode |= GLI_C_lMirrorUV;
    }
    ucCyclingMode = pTex->ucCyclingMode;
    if ((ucCyclingMode & GLI_C_lMirrorUV) != 0 && (GLI_g_stCaps.ulTextureCaps & E_TEX_SupportMirror) == 0) {
        if ((ucCyclingMode & GLI_C_lMirrorU) != 0) {
            if ((ucCyclingMode & 0x10) != 0) {
                pTex->ucCyclingMode = ucCyclingMode & ~GLI_C_lMirrorU;
            }
            pTex->ucCyclingMode |= GLI_C_lCylingU;
            TEX_vMirrorX(pBuffer,
                             (int)pTex->uwRealWidth,
                             (int)pTex->uwRealHeight);
            pTex->uwRealWidth = (unsigned short)(pTex->uwRealWidth << 1);
        }
        ucCyclingMode = pTex->ucCyclingMode;
        if ((ucCyclingMode & GLI_C_lMirrorV) != 0) {

            pTex->ucCyclingMode = ucCyclingMode;
            if ((ucCyclingMode & 0x10) == 0) {
                TEX_vMirrorY_WithInversion(pBuffer,
                                 (int)pTex->uwRealWidth,
                                 (int)pTex->uwRealHeight);
            } else {
                pTex->ucCyclingMode = ucCyclingMode & ~GLI_C_lMirrorV;
                TEX_vMirrorY(pBuffer,
                                 (int)pTex->uwRealWidth,
                                 (int)pTex->uwRealHeight);
            }
            pTex->uwRealHeight = (unsigned short)(pTex->uwRealHeight << 1);
        }
    }

    if ((pTex->ulTextureCaps & GLI_C_lMAATexture) != 0) {
        int lHalfPixels;
        pTex->uwRealHeight =
            (unsigned short)(pTex->uwRealHeight >> 1);
        lHalfPixels = (int)pTex->uwRealWidth *
                      (int)pTex->uwRealHeight;
        memmove(pBuffer, pBuffer + lHalfPixels, (size_t)lHalfPixels * 4);
    }

    uwWorkW = pTex->uwRealHeight;
    uwWorkH = pTex->uwRealWidth;
    ulCaps  = pTex->ulTextureCaps;
    if ((ulCaps & 2u) == 0 || (ulCaps & 8u) != 0) {

        while (pTex->uwWidth < uwWorkH) {
#if defined(LINUX)
            GLI_vDivideBitmapBy2InX(pBuffer, (int *)pBuffer, (int)uwWorkW, (int)uwWorkH);
#else /* LINUX */
            GLI_vDivideBitmapBy2InX(pBuffer, (long *)pBuffer, (int)uwWorkW, (int)uwWorkH);
#endif /* LINUX */
            uwWorkH = (unsigned short)(uwWorkH >> 1);
        }
        while (pTex->uwHeight < uwWorkW) {
#if defined(LINUX)
            GLI_vDivideBitmapBy2InY(pBuffer, (int *)pBuffer, (int)uwWorkW, (int)uwWorkH);
#else /* LINUX */
            GLI_vDivideBitmapBy2InY(pBuffer, (long *)pBuffer, (int)uwWorkW, (int)uwWorkH);
#endif /* LINUX */
            uwWorkW = (unsigned short)(uwWorkW >> 1);
        }
    } else {

        while (pTex->uwWidth < uwWorkH) {
            GLI_vDivideBitmapBy2InXNonZero(pBuffer, pBuffer, (int)uwWorkW, (int)uwWorkH, pTex->ulChromakeyColorRGBA);
            uwWorkH = (unsigned short)(uwWorkH >> 1);
        }
        while (pTex->uwHeight < uwWorkW) {
            GLI_vDivideBitmapBy2InYNonZero(pBuffer, pBuffer, (int)uwWorkW, (int)uwWorkH, pTex->ulChromakeyColorRGBA);
            uwWorkW = (unsigned short)(uwWorkW >> 1);
        }
    }

    ulCaps = pTex->ulTextureCaps;
    if ((ulCaps & (GLI_C_lNZTexture | GLI_C_lAlphaTest | GLI_C_lProceduralTexture)) != 0) {
        if ((GLI_g_stCaps.ulDriverCaps & E_DRV_SupportAlphaTest) != 0) {
            if ((ulCaps & (GLI_C_lAlphaTexture | GLI_C_lProceduralTexture)) != 0) {
                pTex->ulTextureCaps = (ulCaps & ~(GLI_C_lNZFilteredTexture | GLI_C_lAlphaTexture | GLI_C_lNZTexture))
                                    | (GLI_C_lProceduralTexture | GLI_C_lAlphaTest);
                return;
            }
            if ((ulCaps & GLI_C_lNZFilteredTexture) != 0) {
                GLI_fn_vFilterNZForAlphaTest(pBuffer,
                                 (uint32_t)pTex->uwWidth,
                                 (int)pTex->uwHeight,
                                 pTex->ulChromakeyColorRGBA);
            } else {
                GLI_vComputeAlphaChannelForNZ(pBuffer,
                                 (int)pTex->uwWidth,
                                 (int)pTex->uwHeight,
                                 pTex->ulChromakeyColorRGBA);
            }
            pTex->ulTextureCaps =
                (pTex->ulTextureCaps & ~(GLI_C_lNZFilteredTexture | GLI_C_lNZTexture)) | GLI_C_lAlphaTest;
            return;
        }
        if ((ulCaps & (GLI_C_lAlphaTexture | GLI_C_lProceduralTexture)) != 0) {
            GLI_vResetNZProperties(pBuffer,
                             (int)pTex->uwRealWidth,
                             (int)pTex->uwRealHeight,
                             pTex->ulChromakeyColorRGBA);
            pTex->ulTextureCaps =
                (pTex->ulTextureCaps & ~(GLI_C_lNZFilteredTexture | GLI_C_lAlphaTexture)) | GLI_C_lProceduralTexture;
            return;
        }
        if ((ulCaps & GLI_C_lNZFilteredTexture) != 0) {
            GLI_vComputeNZFiltering(pTex, pBuffer);
        }
    }
}

void __cdecl GLI_vRealyComputeLod(GLI_tdstTexture *p_stTexture)
{

    if (p_stTexture->uwHeight > 1 && p_stTexture->uwWidth > 1) {
        p_stTexture->lNumberOfLod =
            ((GLI_lGetLog2n(p_stTexture->uwHeight) < GLI_lGetLog2n(p_stTexture->uwWidth))
                 ? GLI_lGetLog2n(p_stTexture->uwHeight)
                 : GLI_lGetLog2n(p_stTexture->uwWidth)) + 1;
    }
}

/* 0x00426940 */
void __cdecl TEX_fn_vComputeLODForAllTextures(void)
{
    long lIdx;

    lIdx = 0;
    do {
        if (GLI_gs_aDEFTableOfTextureMemoryChannels[lIdx] != GLI_TEXIsUnallocated &&
            GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]->lNumberOfLod != 0) {
            GLI_vRealyComputeLod(GLI_gs_aDEFTableOfTextureAlreadyRead[lIdx]);
        }
        lIdx++;
    } while (lIdx < 1024);
}

void __cdecl GLI_vComputeTextures(void)
{
    GLI_vUnloadTexture();       /* 0x004269a0 */
    GLI_vUnCompressExistantTexture();
    TEX_lComputeCompression(); /* 0x0042d270 */
    TEX_fn_vComputeLODForAllTextures();        /* 0x00426940 */
    GLI_vDownLoadTexture(0);       /* 0x00426a00 */
}

/* 0x004269A0 */
void __cdecl GLI_vUnloadTexture(void)
{
    (*GLI_DRV_vUnLoadTextures)();
}

/* 0x004269B0 */
void __cdecl GLI_vAllocLoadingBloc(void)
{
    GLI_gs_lConvertBufferMipMappingSizeInBytes = GLI_lGetBigestSizeOfTexture();
    if (GLI_gs_lConvertBufferMipMappingSizeInBytes != 0) {
        GLI_gs_p_ConvertBufferMipMapping = TMP_fnp_vMalloc(GLI_gs_lConvertBufferMipMappingSizeInBytes);
        (*GLI_g_pfn_SetCommonData)("ConvertBufferMipMapping", GLI_gs_p_ConvertBufferMipMapping);
    }
}

/* 0x004269E0 */
void __cdecl GLI_vUnAllocLoadingBloc(void)
{
    if (GLI_gs_lConvertBufferMipMappingSizeInBytes != 0)
        TMP_fn_vFree(&GLI_gs_p_ConvertBufferMipMapping);
    FIL_fn_vFreeGlobalHandleToFileInConcatFile();
}

/* 0x00426A00 */
void __cdecl GLI_vDownLoadTexture(int bReload)
{
    GLI_vAllocLoadingBloc();
    FIL_fn_vInitGlobalHandleToFileInConcatFile();
    GLI_g_ulNumberOfLoadedTexture = 0;
    (*GLI_DRV_vDownLoadTextures)(0, GLI_lGetTextureMode(), bReload);
    GLI_vUnAllocLoadingBloc();
    FIL_fn_vFreeGlobalHandleToFileInConcatFile();
}

void __cdecl GLI_vReloadTextures(void)
{
    GLI_vDownLoadTexture(1);        /* 0x00426a00 */
}
