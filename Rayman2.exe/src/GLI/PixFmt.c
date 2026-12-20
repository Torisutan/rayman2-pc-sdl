#include "GLI/cluster3_texture_table.h"
#include "GLI/GLI_globals.h"
#include "GLI/GLD.h"
#include "GLI/PixFmt.h"
#include <string.h>
#ifdef RAYMAN2_FIX_BUGS
#include <stdlib.h>
#endif /* RAYMAN2_FIX_BUGS */

#ifdef WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define GLI_PC_C_lMaxDefinedPixelFormat 16
static GLD_tdstPixelFormat GLD_g_aDEFstDefinedPixelFormats[GLI_PC_C_lMaxDefinedPixelFormat] = {

    { 0x0, 0, 0x00, 0x00000000, 0, 0, 0x0, 0x00, 0, 0, 0x000, 0, 0x00, 0x0000, 0, 0x0, 0x00000000 },
    { 0x1, 0, 0x10, 0x0000ffff, 2, 5, 0x0, 0x1f, 5, 5, 0x3e0, 5, 0xa, 0x7c00, 0, 0x0, 0x00000000 },
    { 0x2, 1, 0x10, 0x0000ffff, 2, 5, 0x0, 0x1f, 5, 5, 0x3e0, 5, 0xa, 0x7c00, 1, 0xf, 0x00008000 },
    { 0x3, 0, 0x10, 0x0000ffff, 2, 5, 0xa, 0x7c00, 5, 5, 0x3e0, 5, 0x0, 0x1f, 0, 0x0, 0x00000000 },
    { 0x4, 1, 0x10, 0x0000ffff, 2, 4, 0x0, 0x0f, 4, 4, 0x0f0, 4, 0x8, 0x0f00, 4, 0xc, 0x0000f000 },
    { 0x5, 0, 0x18, 0x00ffffff, 3, 8, 0x0, 0xff, 8, 8, 0xff00, 8, 0x10, 0xff00, 0, 0x0, 0x00000000 },
    { 0x6, 1, 0x20, 0xffffffff, 4, 8, 0x0, 0xff, 8, 8, 0xff00, 8, 0x10, 0xff00, 8, 0x18, 0xff000000 },
    { 0x7, 0, 0x10, 0x0000ffff, 2, 5, 0x0, 0x1f, 6, 5, 0x7e0, 5, 0xb, 0xf800, 0, 0x0, 0x00000000 },
    { 0x8, 0, 0x10, 0x0000ffff, 2, 5, 0x0, 0x1f, 5, 5, 0x3e0, 6, 0xa, 0xfc00, 0, 0x0, 0x00000000 },
    { 0x9, 0, 0x10, 0x0000ffff, 2, 6, 0x0, 0x2f, 5, 6, 0x7c0, 5, 0xb, 0xf800, 0, 0x0, 0x00000000 },
    { 0xa, 1, 0x10, 0x0000ffff, 2, 5, 0x1, 0x3e, 5, 6, 0x7c0, 5, 0xb, 0xf800, 1, 0x0, 0x00000001 },
    { 0xb, 0, 0x10, 0x0000ffff, 2, 5, 0xb, 0xf800, 6, 5, 0x7e0, 5, 0x0, 0x1f, 0, 0x0, 0x00000000 },
    { 0xc, 0, 0x10, 0x0000ffff, 2, 6, 0xa, 0xfc00, 5, 5, 0x3e0, 5, 0x0, 0x1f, 0, 0x0, 0x00000000 },
    { 0xd, 0, 0x10, 0x0000ffff, 2, 5, 0xb, 0xf800, 5, 6, 0x7c0, 6, 0x0, 0x2f, 0, 0x0, 0x00000000 },
};
static short GLD_g_xNumberOfDefinedPixelFormats = 14;

#include "GLI/GLI_types.h"

#include "GLI/devinfo.h"

void __cdecl GLD_vConvert16bColors2FloatColorMultipliedByFactorAndAddToDest(GLD_tdpstPixelFormat p_stFmt, unsigned short *p_usSrc,
                                                float *p_xDst, long lCount, float xScale)
{
    unsigned short *p_usEnd;
    unsigned long ulBitsR;
    unsigned long ulBitsG;
    unsigned long ulBitsB;

    ulBitsR = p_stFmt->lRedNbBits;
    ulBitsG = p_stFmt->lGreenNbBits;
    ulBitsB = p_stFmt->lBlueNbBits;

    p_usEnd = p_usSrc + lCount;
    ulBitsR = 8 - ulBitsR;
    ulBitsG = 8 - ulBitsG;
    ulBitsB = 8 - ulBitsB;
    for (; p_usSrc < p_usEnd; p_usSrc++) {
        p_xDst[1] = (float)((((unsigned long)*p_usSrc >> *(unsigned char *)&p_stFmt->lRedShift)
                             << ulBitsR) & 0xff) * xScale;
        p_xDst[2] = (float)((((unsigned long)*p_usSrc >> *(unsigned char *)&p_stFmt->lGreenShift)
                             << ulBitsG) & 0xff) * xScale;
        p_xDst[3] = (float)((((unsigned long)*p_usSrc >> *(unsigned char *)&p_stFmt->lBlueShift)
                             << ulBitsB) & 0xff) * xScale;
        p_xDst += 4;
    }
    *p_xDst = p_xDst[-4];
    p_xDst++;
    *p_xDst = p_xDst[-4];
    p_xDst++;
    *p_xDst = p_xDst[-4];
    p_xDst++;
    *p_xDst = p_xDst[-4];
}

void __cdecl GLD_vConvertFloatColors2ARGBColor(float *p_xSrc, unsigned char *p_ucDst, unsigned long ulCount)
{
    float *p_xEnd;

    p_xEnd = p_xSrc + ulCount * 4;
    for (; p_xSrc < p_xEnd; p_xSrc += 4) {
        /* 0x0042B430 */
        p_ucDst[0] = (unsigned char)(long)p_xSrc[3];
        p_ucDst++;
        p_ucDst[0] = (unsigned char)(long)p_xSrc[2];
        p_ucDst++;
        p_ucDst[0] = (unsigned char)(long)p_xSrc[1];
        p_ucDst++;
    }
}

static const float GLI_PC_g_xBlendZero = 0.0f;   /* 0x0049C670 */
static const float GLI_PC_g_xBlendOne  = 1.0f;   /* 0x0049C674 */

void __cdecl GLD_vCompressLineAddToDestAA(float *p_xTable, float *p_xOut,
                                         unsigned long ulCountA, unsigned long ulCountB, float xWeight)
{
    float *p_xOutCur;
    float *p_xSrc;
    float *p_xPix;
    unsigned long ulLoop;
    unsigned long ulPrevIdx;
    long lIdx;
    float xPos;
    float xPrevPos;
    float xStep;
    float xF;
    float xG;
    float xW;
    float xF1;
    float xF2;
    float xF3;
    float xC1;
    float xC2;
    float xC3;

    if (ulCountA == ulCountB) {

        if (ulCountA != 0) {
            p_xOutCur = p_xOut;
            ulLoop = ulCountA;
            do {
                p_xTable[0] = xWeight;
                p_xOutCur[1] = p_xTable[1] * xWeight + p_xOutCur[1];
                p_xOutCur[2] = p_xTable[2] * xWeight + p_xOutCur[2];
                p_xOutCur[3] = p_xTable[3] * xWeight + p_xOutCur[3];
                p_xOutCur += 4;
                p_xTable += 4;
                ulLoop--;
            } while (ulLoop != 0);
        }
    } else if (ulCountB < ulCountA) {

        xStep = (float)ulCountB / ulCountA;
        xPos = 0.0f;
        xPrevPos = 0.0f;
        ulPrevIdx = 0;
        if (ulCountA != 0) {
            p_xSrc = p_xTable + 2;
            ulLoop = ulCountA;
            do {
                lIdx = (long)xPos;
                xF1 = p_xSrc[-1];
                xF2 = p_xSrc[0];
                xF3 = p_xSrc[1];
                p_xPix = p_xOut + lIdx * 4;
                if ((unsigned long)lIdx == ulPrevIdx) {
                    xF = xStep;
                } else {
                    xW = ((float)lIdx - xPrevPos) * xWeight;
                    p_xPix[-4] = xW + p_xPix[-4];
                    p_xPix[-3] = xF1 * xW + p_xPix[-3];
                    p_xPix[-2] = xF2 * xW + p_xPix[-2];
                    p_xPix[-1] = xF3 * xW + p_xPix[-1];
                    xF = xPos - (float)lIdx;
                }
                xW = xF * xWeight;
                p_xPix[0] = xW + p_xPix[0];
                p_xPix[1] = xF1 * xW + p_xPix[1];
                p_xPix[2] = xF2 * xW + p_xPix[2];
                p_xPix[3] = xF3 * xW + p_xPix[3];
                ulPrevIdx = (unsigned long)lIdx;
                xPrevPos = xPos;
                xPos = xPos + xStep;
                p_xSrc += 4;
                ulLoop--;
            } while (ulLoop != 0);
        }
    } else {

        xStep = (float)ulCountA / ulCountB;
        xPos = 0.0f;
        if (ulCountB != 0) {
            p_xOutCur = p_xOut;
            ulLoop = ulCountB;
            do {
                lIdx = (long)xPos;
                p_xSrc = p_xTable + lIdx * 4;
                xF = xPos - (float)lIdx;
                xG = GLI_PC_g_xBlendOne - xF;
                xC1 = p_xSrc[1] * xG + p_xSrc[5] * xF;
                xC2 = p_xSrc[2] * xG + p_xSrc[6] * xF;
                xC3 = p_xSrc[3] * xG + p_xSrc[7] * xF;
                p_xOutCur[0] = xWeight + p_xOutCur[0];
                p_xOutCur[1] = xC1 * xWeight + p_xOutCur[1];
                p_xOutCur[2] = xC2 * xWeight + p_xOutCur[2];
                p_xOutCur[3] = xC3 * xWeight + p_xOutCur[3];
                p_xOutCur += 4;
                xPos = xPos + xStep;
                ulLoop--;
            } while (ulLoop != 0);
        }
    }
}

void GLD_vSetDefinedPixelFormat ( GLD_tdpstPixelFormat p_stPixelFormat, ACP_tdxIndex xPixelFormatNumber )
{
    *p_stPixelFormat = GLD_g_aDEFstDefinedPixelFormats[xPixelFormatNumber];
}

void GLD_vCopyPixelFormat ( GLD_tdpstPixelFormat p_stDstPixelFormat, GLD_tdpstPixelFormat p_stSrcPixelFormat )
{
    *p_stDstPixelFormat = *p_stSrcPixelFormat;
}

GLD_tdstPixelFormat *GLD_fn_p_stGetDefinedPixelFormat( long _lFormatIndex )
{
    if ((unsigned long)_lFormatIndex >= (unsigned long)(long)GLD_g_xNumberOfDefinedPixelFormats)
        return NULL;
    return &GLD_g_aDEFstDefinedPixelFormats[_lFormatIndex];
}

long GLD_fn_lAddDefinedPixelFormat( GLD_tdstPixelFormat *_p_stNewPF )
{
    short wCount = GLD_g_xNumberOfDefinedPixelFormats;

    if (wCount == GLI_PC_C_lMaxDefinedPixelFormat) {
        return -1;
    }
    _p_stNewPF->xFormatNumber = wCount;
    GLD_vCopyPixelFormat(&GLD_g_aDEFstDefinedPixelFormats[GLD_g_xNumberOfDefinedPixelFormats], _p_stNewPF);
    GLD_g_xNumberOfDefinedPixelFormats++;   /* 0x004A0C08 */
    return _p_stNewPF->xFormatNumber;
}

ACP_tdxBool __cdecl GLD_bGetPixelFormatOfDevice(GLD_tdpstPixelFormat p_stDstPixelFormat,
                                                short hDev, short hVP)
{
    (void)hVP;
    if (GLD_pGetDevice(hDev) == NULL) {
        return 0;
    }
    GLD_vSetDefinedPixelFormat(p_stDstPixelFormat, (ACP_tdxIndex)GLI_g_stCaps.ucPrimarySurfacePixelFormat);
    return 1;
}
void __cdecl GLD_vBitmapConvert16bPixelFormat(GLD_tdpstPixelFormat p_stDstPixelFormat,
                                              GLD_tdpstPixelFormat p_stSrcPixelFormat,
                                              unsigned short *p_usBuffer, long lBufferSize)
{
    if (p_stDstPixelFormat->xFormatNumber != p_stSrcPixelFormat->xFormatNumber) {
        long lSrcRedBits   = 8 - p_stSrcPixelFormat->lRedNbBits;
        long lSrcGreenBits = 8 - p_stSrcPixelFormat->lGreenNbBits;
        long lSrcBlueBits  = 8 - p_stSrcPixelFormat->lBlueNbBits;
        long lDstRedBits   = 8 - p_stDstPixelFormat->lRedNbBits;
        long lDstGreenBits = 8 - p_stDstPixelFormat->lGreenNbBits;
        long lDstBlueBits  = 8 - p_stDstPixelFormat->lBlueNbBits;
        unsigned short *p_usEnd = p_usBuffer + lBufferSize / 2;

        for (; p_usBuffer < p_usEnd; p_usBuffer++) {
            unsigned short usPix = *p_usBuffer;
            *p_usBuffer = (unsigned short)(
                ((unsigned short)(((usPix & (unsigned short)p_stSrcPixelFormat->ulGreenMask)
                    >> p_stSrcPixelFormat->lGreenShift) << lSrcGreenBits)
                    >> lDstGreenBits) << p_stDstPixelFormat->lGreenShift
              | ((unsigned short)(((usPix & (unsigned short)p_stSrcPixelFormat->ulBlueMask)
                    >> p_stSrcPixelFormat->lBlueShift) << lSrcBlueBits)
                    >> lDstBlueBits) << p_stDstPixelFormat->lBlueShift
              | ((unsigned short)(((usPix & (unsigned short)p_stSrcPixelFormat->ulRedMask)
                    >> p_stSrcPixelFormat->lRedShift) << lSrcRedBits)
                    >> lDstRedBits) << p_stDstPixelFormat->lRedShift);
        }
    }
}

void __cdecl GLD_vYInvertBitmap24b(unsigned char *p_ucBuffer, long lWidth, long lHeight)
{
    unsigned char aucLine[0x1800];
    long lPitch = lWidth * 3;
    unsigned char *p_ucTop = p_ucBuffer;
    unsigned char *p_ucBottom = p_ucBuffer + (lHeight - 1) * lPitch;
    long lHalf = lHeight / 2;

    for (; lHalf > 0; lHalf--) {
        memcpy(aucLine, p_ucBottom, lPitch);
        memcpy(p_ucBottom, p_ucTop, lPitch);
        memcpy(p_ucTop, aucLine, lPitch);
        p_ucTop += lPitch;
        p_ucBottom -= lPitch;
    }
}

void __cdecl GLD_vBitmapConvert24bTo16bPixelFormat(unsigned short *p_usDstBuffer,
                                                   unsigned char *p_ucSrcBuffer,
                                                   long lWidth, long lHeight)
{
    long lRowBytes = lWidth * 2;

    if (lHeight > 0) {
        do {
            unsigned short *p_usDst = p_usDstBuffer;
            long lCount = lWidth;

            if (lCount > 0) {
                do {
                    unsigned int ulB0 = (unsigned int)*p_ucSrcBuffer;
                    unsigned int ulB1 = (unsigned int)p_ucSrcBuffer[1];
                    unsigned int ulB2;
                    p_ucSrcBuffer += 2;
                    ulB2 = (unsigned int)p_ucSrcBuffer[0];
                    p_ucSrcBuffer += 1;
                    lCount--;
                    *p_usDst = (unsigned short)((((ulB1 & 0xfffc) | ((ulB0 & 0xfff8) << 5)) << 3)
                                                | (ulB2 >> 3));
                    p_usDst++;
                } while (lCount != 0);
            }
            p_usDstBuffer = (unsigned short *)((unsigned char *)p_usDstBuffer + lRowBytes);
            lHeight--;
        } while (lHeight != 0);
    }
}

void __cdecl GLD_vBitmapConvert24bTo16bPixelFormatAndFiltre(unsigned short *p_usDstBuffer,
                                                            long lWDst, long lHDst,
                                                            unsigned char *p_ucSrcBuffer,
                                                            long lWSrc, long lHSrc)
{
    float fXStep, fYStep, fYAcc, fXAcc, fFracX, fFracY;
    float fR00, fG00, fB00, fR01, fG01, fB01, fR10, fG10, fB10, fR11, fG11, fB11;
    float fTopR, fTopG, fTopB, fBotR, fBotG, fBotB;
    long lYAcc, lXAcc, lRowY, lX, lY;
    unsigned char *p;
    unsigned short usR, usG, usB;
#if defined(RAYMAN2_PERFORMANCE)
    /* The source column lXAcc / lWDst is the same for every row: it is kept as a quotient and
       a remainder that follow lXAcc, so a row needs no division per pixel. Same integers, the
       float operations are unchanged (RAYMAN2_PERFORMANCE, docs/PLAN.md Performance). */
    long lColQuot, lColRest;
#endif /* RAYMAN2_PERFORMANCE */

    lWSrc--;
    lHSrc--;
    fXStep = (float)lWSrc / (float)lWDst;
    fYStep = (float)lHSrc / (float)lHDst;
    fYAcc = 0.0f;
    lYAcc = 0;
    for (lY = lHDst; lY > 0; lY--) {
        lRowY = lYAcc / lHDst;
        fFracY = fYAcc - (float)lRowY;
        fXAcc = 0.0f;
        lXAcc = 0;
#if defined(RAYMAN2_PERFORMANCE)
        lColQuot = 0;
        lColRest = 0;
#endif /* RAYMAN2_PERFORMANCE */
        for (lX = lWDst; lX > 0; lX--) {
#if defined(RAYMAN2_PERFORMANCE)
            long lColX = lColQuot;
#else
            long lColX = lXAcc / lWDst;
#endif /* RAYMAN2_PERFORMANCE */
            fFracX = fXAcc - (float)lColX;
            /* 0x42BA52 */
            p = p_ucSrcBuffer + (lColX + (lWSrc + 1) * lRowY) * 3;
            fR00 = *p++; fG00 = *p++; fB00 = *p++;
            fR01 = *p++; fG01 = *p++; fB01 = *p++;
            p += lWSrc * 3 - 3;
            fR10 = *p++; fG10 = *p++; fB10 = *p++;
            fR11 = *p++; fG11 = *p++; fB11 = *p;
            fTopB = (fB01 - fB00) * fFracX + fB00;
            fTopG = (fG01 - fG00) * fFracX + fG00;
            fTopR = (fR01 - fR00) * fFracX + fR00;
            fBotB = (fB11 - fB10) * fFracX + fB10;
            fBotG = (fG11 - fG10) * fFracX + fG10;
            fBotR = (fR11 - fR10) * fFracX + fR10;
            usR = (unsigned short)(long)((fBotR - fTopR) * fFracY + fTopR);
            usG = (unsigned short)(long)((fBotG - fTopG) * fFracY + fTopG);
            usB = (unsigned short)(long)((fBotB - fTopB) * fFracY + fTopB);
            *p_usDstBuffer = (unsigned short)((((usR & 0xfff8) << 5 | (usG & 0xfffc)) << 3)
                                              | (usB >> 3));
            p_usDstBuffer++;
            lXAcc += lWSrc;
#if defined(RAYMAN2_PERFORMANCE)
            for (lColRest += lWSrc; lColRest >= lWDst; lColRest -= lWDst)
                lColQuot++;
#endif /* RAYMAN2_PERFORMANCE */
            fXAcc += fXStep;
        }
        lYAcc += lHSrc;
        fYAcc += fYStep;
    }
}

/* 0x0042BC20 */
void __cdecl GLD_fn_vBlitStretched16b(long lWDst, long lHDst, unsigned short *pusBufferDst, long lPitch, long lWSrc, long lHSrc, unsigned short *pusBufferSrc)
{
#ifdef RAYMAN2_FIX_BUGS
    /* FIX(BUGS.md#12) */
    long           *alYMap;
    long           *alXMap;
#else
    long            alYMap[0x800];
    long            alXMap[0x800];
#endif /* RAYMAN2_FIX_BUGS */
    long            lX;
    long            lY;

#ifdef RAYMAN2_FIX_BUGS
    /* FIX(BUGS.md#12) */
    /* One table entry per destination column and row, instead of 2048 of each on the stack. */
    if (lHDst <= 0)
        return;
    alYMap = (long *)malloc((size_t)(lHDst + (0 < lWDst ? lWDst : 0)) * sizeof(long));
    if (alYMap == NULL)
        return;
    alXMap = alYMap + lHDst;
#endif /* RAYMAN2_FIX_BUGS */
    for (lX = 0; lX < lWDst; lX++)
        alXMap[lX] = (lX * lWSrc) / lWDst;
    for (lY = 0; lY < lHDst; lY++)
        alYMap[lY] = ((lY * lHSrc) / lHDst) * lWSrc;

    for (lY = 0; lY < lHDst; lY++)
    {
        for (lX = 0; lX < lWDst; lX++)
            *pusBufferDst++ = pusBufferSrc[alYMap[lY] + alXMap[lX]];
        pusBufferDst += lPitch - lWDst;
    }
#ifdef RAYMAN2_FIX_BUGS
    /* FIX(BUGS.md#12) */
    free(alYMap);
#endif /* RAYMAN2_FIX_BUGS */
}

unsigned char GLD_PC_g_a_ucRgbScanline[0x8000] = { 0 };        /* 0x004A72B8 */
unsigned char GLD_PC_g_a_ucFloatRgbScanline[0x8000] = { 0 };   /* 0x004AF2B8 */

void __cdecl GLD_vGetFrontBufferIn24BitsAA(
    short hGLDDevice, short hGLDViewport,
    unsigned long lWidth, unsigned long lHeight,
    unsigned char *p_lBufferDst)
{
    GLD_tdstPixelFormat stFmt;
    GLD_tdstViewportAttributes stAttr;
    GLD_tdpstViewportAttributes p_stAttr;
    long lRequestOk;
    BOOL lCanWrite;
    long lPitchWords;
    unsigned long ulWidth;
    unsigned long ulRowBytes;
    unsigned long ulCount;
    unsigned long ulRows;
    unsigned long ulPrevIdx;
    unsigned long *p_ulZero;
    unsigned short *p_usSrc;
    long lIdx;
    float xPos;
    float xPrevPos;
    float xStep;
    float xW;

    p_stAttr = &stAttr;
    GLD_bGetPixelFormatOfDevice(&stFmt, hGLDDevice, hGLDViewport);
    lRequestOk = GLD_bRequestWriteToViewport2D(hGLDDevice, hGLDViewport,
                                               &stAttr, &lCanWrite);
    if (lRequestOk != 0 && lCanWrite != 0) {
        lPitchWords = p_stAttr->lPitch >> 1;
        p_usSrc = (unsigned short *)p_stAttr->p_cVirtualScreen;

        if (stFmt.lPixelNbBits == 0x20) {

            if (p_stAttr->dwHeight != lHeight) {
                return;
            }
            for (; lHeight != 0; lHeight--) {
                for (ulWidth = lWidth; ulWidth != 0; ulWidth--) {
                    p_lBufferDst[0] = (unsigned char)p_usSrc[0];
                    p_lBufferDst[1] = (unsigned char)(p_usSrc[0] >> 8);
                    p_lBufferDst[2] = (unsigned char)p_usSrc[1];
                    p_lBufferDst += 3;
                    p_usSrc += 2;
                }
            }
        } else if (stFmt.lPixelNbBits == 0x10) {

            ulWidth = lWidth;
            if (lWidth < p_stAttr->dwWidth) {
                ulWidth = p_stAttr->dwWidth;
            }
            if (lHeight == p_stAttr->dwHeight) {
                if (lHeight != 0) {
                    ulRowBytes = ulWidth << 2;
                    ulRows = lHeight;
                    do {
                        if (ulRowBytes != 0) {
                            p_ulZero = (unsigned long *)GLD_PC_g_a_ucRgbScanline;
                            for (ulCount = ulRowBytes & 0x3fffffff; ulCount != 0; ulCount--) {
                                *p_ulZero++ = 0;
                            }
                            p_ulZero = (unsigned long *)GLD_PC_g_a_ucFloatRgbScanline;
                            for (ulCount = ulRowBytes & 0x3fffffff; ulCount != 0; ulCount--) {
                                *p_ulZero++ = 0;
                            }
                        }
                        GLD_vConvert16bColors2FloatColorMultipliedByFactorAndAddToDest(&stFmt, p_usSrc,
                            (float *)GLD_PC_g_a_ucFloatRgbScanline, (long)ulWidth, 1.0f);
                        GLD_vCompressLineAddToDestAA((float *)GLD_PC_g_a_ucFloatRgbScanline,
                            (float *)GLD_PC_g_a_ucRgbScanline, p_stAttr->dwWidth, lWidth, 1.0f);
                        GLD_vConvertFloatColors2ARGBColor((float *)GLD_PC_g_a_ucRgbScanline,
                            p_lBufferDst, lWidth);
                        p_lBufferDst += lWidth * 3;
                        p_usSrc += lPitchWords;
                        ulRows--;
                    } while (ulRows != 0);
                }
            } else if (p_stAttr->dwHeight < lHeight) {

                xPos = 0.0f;
                xPrevPos = 0.0f;
                ulPrevIdx = 0;
                xStep = (float)p_stAttr->dwHeight / (float)(long)lHeight;
                if (lHeight != 0) {
                    ulRows = lHeight;
                    do {
                        lIdx = (long)xPos;
                        if ((unsigned long)lIdx != ulPrevIdx) {
                            p_usSrc += lPitchWords;
                        }
                        ulRowBytes = ulWidth * 4;
                        if (ulRowBytes != 0) {
                            p_ulZero = (unsigned long *)GLD_PC_g_a_ucRgbScanline;
                            for (ulCount = ulRowBytes; ulCount != 0; ulCount--) {
                                *p_ulZero++ = 0;
                            }
                        }
                        GLD_vConvert16bColors2FloatColorMultipliedByFactorAndAddToDest(&stFmt, p_usSrc,
                            (float *)GLD_PC_g_a_ucFloatRgbScanline, (long)ulWidth, 1.0f);
                        xW = xPos - (float)lIdx;
                        GLD_vCompressLineAddToDestAA((float *)GLD_PC_g_a_ucFloatRgbScanline,
                            (float *)GLD_PC_g_a_ucRgbScanline, p_stAttr->dwWidth, lWidth,
                            GLI_PC_g_xBlendOne - xW);
                        GLD_vConvert16bColors2FloatColorMultipliedByFactorAndAddToDest(&stFmt, p_usSrc + lPitchWords,
                            (float *)GLD_PC_g_a_ucFloatRgbScanline, (long)ulWidth, 1.0f);
                        GLD_vCompressLineAddToDestAA((float *)GLD_PC_g_a_ucFloatRgbScanline,
                            (float *)GLD_PC_g_a_ucRgbScanline, p_stAttr->dwWidth, lWidth, xW);
                        GLD_vConvertFloatColors2ARGBColor((float *)GLD_PC_g_a_ucRgbScanline,
                            p_lBufferDst, lWidth);
                        xPos = xPos + xStep;
                        p_lBufferDst += lWidth * 3;
                        ulPrevIdx = (unsigned long)lIdx;
                        ulRows--;
                    } while (ulRows != 0);
                }
            } else if (lHeight < p_stAttr->dwHeight) {

                xPos = 0.0f;
                xPrevPos = 0.0f;
                ulPrevIdx = 0;
                ulRowBytes = ulWidth * 4;
                if (ulRowBytes != 0) {
                    p_ulZero = (unsigned long *)GLD_PC_g_a_ucRgbScanline;
                    for (ulCount = (ulWidth & 0xfffffff) << 2; ulCount != 0; ulCount--) {
                        *p_ulZero++ = 0;
                    }
                    p_ulZero = (unsigned long *)GLD_PC_g_a_ucFloatRgbScanline;
                    for (ulCount = (ulWidth & 0xfffffff) << 2; ulCount != 0; ulCount--) {
                        *p_ulZero++ = 0;
                    }
                }
                if (p_stAttr->dwHeight != 0) {
                    ulRows = p_stAttr->dwHeight;
                    do {
                        lIdx = (long)xPos;
                        xStep = (float)lHeight / (float)(long)p_stAttr->dwHeight;
                        xW = xStep;
                        if ((unsigned long)lIdx != ulPrevIdx) {
                            GLD_vCompressLineAddToDestAA((float *)GLD_PC_g_a_ucFloatRgbScanline,
                                (float *)GLD_PC_g_a_ucRgbScanline, p_stAttr->dwWidth, lWidth,
                                (float)lIdx - xPrevPos);
                            GLD_vConvertFloatColors2ARGBColor((float *)GLD_PC_g_a_ucRgbScanline,
                                p_lBufferDst, lWidth);
                            if (ulRowBytes != 0) {
                                p_ulZero = (unsigned long *)GLD_PC_g_a_ucRgbScanline;
                                for (ulCount = ulRowBytes; ulCount != 0; ulCount--) {
                                    *p_ulZero++ = 0;
                                }
                            }
                            p_lBufferDst += lWidth * 3;
                            xW = xPos - (float)lIdx;
                        }
                        xPrevPos = xPos;
                        GLD_vConvert16bColors2FloatColorMultipliedByFactorAndAddToDest(&stFmt, p_usSrc,
                            (float *)GLD_PC_g_a_ucFloatRgbScanline, (long)ulWidth, 1.0f);
                        GLD_vCompressLineAddToDestAA((float *)GLD_PC_g_a_ucFloatRgbScanline,
                            (float *)GLD_PC_g_a_ucRgbScanline, p_stAttr->dwWidth, lWidth, xW);
                        xPos = xPos + xStep;
                        p_usSrc += lPitchWords;
                        ulRows--;
                        ulPrevIdx = (unsigned long)lIdx;
                    } while (ulRows != 0);
                }
            }
        }
        GLD_bWriteToViewportFinished2D(hGLDDevice, hGLDViewport);
    }
}
#define GLI_PC_M_ulPack4444Texel(x) \
    ((((x) & 0xf000ul) + ((x) & 0xf0ul) * 0x1000ul) * 0x100ul + ((x) & 0xf0000000ul) + (((x) >> 4) & 0xf0000ul))
#define GLI_PC_M_ulPack1555Texel(x) \
    ((((x) & 0xf800ul) + ((x) & 0xf8ul) * 0x2000ul) * 0x400ul + ((x) & 0x80000000ul) + (((x) >> 3) & 0x1f0000ul))
