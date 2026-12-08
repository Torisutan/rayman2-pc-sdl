#include "GLI/cluster3_texture_table.h"
#include "GLI/GLI_globals.h"
#include "GLI/GLD.h"
#include "GLI/PixFmt.h"
#include <string.h>

#ifdef WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define GLI_PC_C_lMaxDefinedPixelFormat 16
static GLD_tdstPixelFormat GLI_PC_a_stDefinedPixelFormat[GLI_PC_C_lMaxDefinedPixelFormat] = {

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
static short GLI_PC_wNbDefinedPixelFormat = 14;

void GLD_vSetDefinedPixelFormat ( GLD_tdpstPixelFormat p_stPixelFormat, ACP_tdxIndex xPixelFormatNumber )
{
    *p_stPixelFormat = GLI_PC_a_stDefinedPixelFormat[xPixelFormatNumber];
}

void GLD_vCopyPixelFormat ( GLD_tdpstPixelFormat p_stDstPixelFormat, GLD_tdpstPixelFormat p_stSrcPixelFormat )
{
    *p_stDstPixelFormat = *p_stSrcPixelFormat;
}

GLD_tdstPixelFormat *GLD_fn_p_stGetDefinedPixelFormat( long _lFormatIndex )
{
    if ((unsigned long)_lFormatIndex >= (unsigned long)(long)GLI_PC_wNbDefinedPixelFormat)
        return NULL;
    return &GLI_PC_a_stDefinedPixelFormat[_lFormatIndex];
}

long GLD_fn_lAddDefinedPixelFormat( GLD_tdstPixelFormat *_p_stNewPF )
{
    short wCount = GLI_PC_wNbDefinedPixelFormat;

    if (wCount == GLI_PC_C_lMaxDefinedPixelFormat) {
        return -1;
    }
    _p_stNewPF->xFormatNumber = wCount;
    GLD_vCopyPixelFormat(&GLI_PC_a_stDefinedPixelFormat[GLI_PC_wNbDefinedPixelFormat], _p_stNewPF);
    GLI_PC_wNbDefinedPixelFormat++;   /* 0x004A0C08 */
    return _p_stNewPF->xFormatNumber;
}

#include "GLI/GLI_types.h"

typedef int cluster3_texture_table_GLI_PC_fn_vTrackMaxTextureBytes_knob0,
	cluster3_texture_table_GLI_PC_fn_vTrackMaxTextureBytes_knob1;

void __cdecl GLI_PC_fn_vResetAllTexturesToFullSize(void)
{
    int i;
    for (i = 0; i < 0x400; i++) {
        unsigned long ulKey = GLI_gs_aDEFTableOfTextureMemoryChannels[i];
        GLI_tdstTexture *p_stTex;

        if (ulKey == 0xC0DE0005ul) continue;

        p_stTex = GLI_gs_aDEFTableOfTextureAlreadyRead[i];
        if (p_stTex == NULL) continue;

        p_stTex->uwHeight = p_stTex->uwRealHeight;

        p_stTex = GLI_gs_aDEFTableOfTextureAlreadyRead[i];
        p_stTex->uwWidth = p_stTex->uwRealWidth;

        p_stTex = GLI_gs_aDEFTableOfTextureAlreadyRead[i];
        p_stTex->ulCompressionCounter = 0;
    }
}

#include "GLI/devinfo.h"

ACP_tdxBool __cdecl GLD_bGetPixelFormatOfDevice(GLD_tdpstPixelFormat p_stDstPixelFormat,
                                                short hDev, short hVP)
{
    (void)hVP;
    if (GLD_PC_pGetDevice(hDev) == NULL) {
        return 0;
    }
    GLD_vSetDefinedPixelFormat(p_stDstPixelFormat, (ACP_tdxIndex)GLI_PC_g_stGliCaps.ucPrimarySurfacePixelFormat);
    return 1;
}

typedef int cluster3_texture_table_GLD_vBitmapConvert16bPixelFormat_knob0,
	cluster3_texture_table_GLD_vBitmapConvert16bPixelFormat_knob1,
	cluster3_texture_table_GLD_vBitmapConvert16bPixelFormat_knob2,
	cluster3_texture_table_GLD_vBitmapConvert16bPixelFormat_knob3,
	cluster3_texture_table_GLD_vBitmapConvert16bPixelFormat_knob4,
	cluster3_texture_table_GLD_vBitmapConvert16bPixelFormat_knob5,
	cluster3_texture_table_GLD_vBitmapConvert16bPixelFormat_knob6,
	cluster3_texture_table_GLD_vBitmapConvert16bPixelFormat_knob7,
	cluster3_texture_table_GLD_vBitmapConvert16bPixelFormat_knob8,
	cluster3_texture_table_GLD_vBitmapConvert16bPixelFormat_knob9;
void __cdecl GLD_vBitmapConvert16bPixelFormat(GLD_tdpstPixelFormat p_stDstPixelFormat,
                                              GLD_tdpstPixelFormat p_stSrcPixelFormat,
                                              unsigned short *p_usBuffer, long lBufferSize)
{
    if (p_stDstPixelFormat->xFormatNumber != p_stSrcPixelFormat->xFormatNumber) {
        long lSrcRedBits   = 8 - p_stSrcPixelFormat->lRedNbBits;
        long lSrcBlueBits  = 8 - p_stSrcPixelFormat->lBlueNbBits;
        long lDstRedBits   = 8 - p_stDstPixelFormat->lRedNbBits;
        long lSrcGreenBits = 8 - p_stSrcPixelFormat->lGreenNbBits;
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
            long lCount = lWidth;
            unsigned short *p_usDst = p_usDstBuffer;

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
            p = p_ucSrcBuffer + (lColX + (lWSrc + 1) * lRowY) * 3;
#define PF_LERP(a, b) (((float)(b) - (float)(a)) * fFracX + (float)(a))
#define PF_CH(k) ((((PF_LERP(p[(lWSrc + 1) * 3 + (k)], p[(lWSrc + 1) * 3 + (k) + 3])) \
                    - PF_LERP(p[(k)], p[(k) + 3])) * fFracY) + PF_LERP(p[(k)], p[(k) + 3]))
            usR = (unsigned short)(long)PF_CH(0);
            usG = (unsigned short)(long)PF_CH(1);
            usB = (unsigned short)(long)PF_CH(2);
#undef PF_CH
#undef PF_LERP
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

typedef int cluster3_texture_table_GLI_PC_ulVerifyTextureIsReallyAlpha_knob0,
	cluster3_texture_table_GLI_PC_ulVerifyTextureIsReallyAlpha_knob1;
unsigned long __cdecl GLI_PC_ulVerifyTextureIsReallyAlpha(GLI_tdstTexture *p_stTexture)
{
    unsigned long  ulAlpha = 0xFF000000u;
    unsigned int   uiCount  = (unsigned int)p_stTexture->uwHeight * (unsigned int)p_stTexture->uwWidth;

    if (uiCount > 0) {
        unsigned long *pulTexel = (unsigned long *)p_stTexture->p_vBitMap;
        do {
            ulAlpha &= *pulTexel++;
        } while (--uiCount != 0);
    }
    return ulAlpha;
}

int __cdecl GLI_PC_fn_lSumSizeOfLoadedTextures(void)
{
    int   lTotal = 0;
    int   i;

    for (i = 0; i < 0x400; i++) {
        unsigned long ulKey = GLI_gs_aDEFTableOfTextureMemoryChannels[i];
        GLI_tdstTexture *p_stTex = GLI_gs_aDEFTableOfTextureAlreadyRead[i];

        if (ulKey != 0xC0DE0005ul && p_stTex != NULL) {
            /* 0x00504824 */
            lTotal += (*GLI_DRV_lGetSizeOfTexture)(p_stTex);
        }
    }
    return lTotal;
}
unsigned long __cdecl GLI_PC_fn_vTrackMaxTextureBytes(void)
{
    int i;
    int lMax = 0;

    for (i = 0; i < 0x400; i++) {
        if (GLI_gs_aDEFTableOfTextureMemoryChannels[i] != 0xC0DE0005ul) {
            GLI_tdstTexture *p_stTex = GLI_gs_aDEFTableOfTextureAlreadyRead[i];

            if (p_stTex != NULL) {
                int lPixels = (int)p_stTex->uwRealHeight * (int)p_stTex->uwRealWidth;
                int lBytes = lPixels * 6;

                if ((p_stTex->ulTextureCaps & GLI_C_Tex_lMAATexture) != 0) {
                    lBytes += lBytes;
                }
                if (lMax < lBytes) {
                    lMax = lBytes;
                }
            }
        }
    }
    return (unsigned long)lMax;
}
