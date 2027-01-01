#pragma once

#include <stdint.h>
#include "acp_base.h"
#include "HDL/HDL.h"

typedef struct GLD_stPixelFormat
{
    ACP_tdxIndex  xFormatNumber;
    ACP_tdxBool   bAlpha;
    int32_t       lPixelNbBits;
    uint32_t      ulPixelMask;
    int32_t       lPixelNbBytes;
    int32_t       lRedNbBits;
    int32_t       lRedShift;
    uint32_t      ulRedMask;
    int32_t       lGreenNbBits;
    int32_t       lGreenShift;
    uint32_t      ulGreenMask;
    int32_t       lBlueNbBits;
    int32_t       lBlueShift;
    uint32_t      ulBlueMask;
    int32_t       lAlphaNbBits;
    int32_t       lAlphaShift;
    uint32_t      ulAlphaMask;
} GLD_tdstPixelFormat, *GLD_tdpstPixelFormat;

/* 0x0042b6b0 */
void GLD_vSetDefinedPixelFormat ( GLD_tdpstPixelFormat p_stPixelFormat, ACP_tdxIndex xPixelFormatNumber );
void GLD_vCopyPixelFormat ( GLD_tdpstPixelFormat p_stDstPixelFormat, GLD_tdpstPixelFormat p_stSrcPixelFormat );
GLD_tdstPixelFormat *GLD_fn_p_stGetDefinedPixelFormat( long _lFormatIndex );
long GLD_fn_lAddDefinedPixelFormat( GLD_tdstPixelFormat *_p_stNewPF );

ACP_tdxBool __cdecl GLD_bGetPixelFormatOfDevice(GLD_tdpstPixelFormat p_stDstPixelFormat,
                                                short hDev, short hVP);
void __cdecl GLD_vBitmapConvert16bPixelFormat(GLD_tdpstPixelFormat p_stDstPixelFormat,
                                              GLD_tdpstPixelFormat p_stSrcPixelFormat,
                                              unsigned short *p_usBuffer, long lBufferSize);
void __cdecl GLD_vYInvertBitmap24b(unsigned char *p_ucBuffer, long lWidth, long lHeight);
void __cdecl GLD_vBitmapConvert24bTo16bPixelFormat(unsigned short *p_usDstBuffer,
                                                   unsigned char *p_ucSrcBuffer,
                                                   long lWidth, long lHeight);
void __cdecl GLD_vBitmapConvert24bTo16bPixelFormatAndFiltre(unsigned short *p_usDstBuffer,
                                                            long lWDst, long lHDst,
                                                            unsigned char *p_ucSrcBuffer,
                                                            long lWSrc, long lHSrc);

void __cdecl GLD_fn_vBlitStretched16b(long _lWDst, long _lHDst, unsigned short *_p_usBufferDst, long _lPitch,
                                      long _lWSrc, long _lHSrc, unsigned short *_p_usBufferSrc);

void __cdecl GLD_vGetFrontBufferIn24BitsAA(short hGLDDevice,
                                            short hGLDViewport,
                                            unsigned long lWidth,
                                            unsigned long lHeight,
                                            unsigned char *p_lBufferDst);
