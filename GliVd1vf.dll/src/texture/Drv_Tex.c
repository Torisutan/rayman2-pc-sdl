#include <string.h>
#include "GLI/Material.h"
#include "GLI/Camera.h"
#include <windows.h>
#include "GliVd1vf/GliVd1vf_State.h"
#include "acp_base.h"
#include "cpa_std.h"
#include "GLI.h"
#include "GLI/Texture.h"

unsigned char GLI_g_a_ucTextureBuffer[GLI_C_lTextureBufferSize];      /* 0x1000b800 */

__declspec(dllexport) void __cdecl GLI_DRV_vWrite16bBitmapToBackBuffer(void *pSrc, LONG lW, LONG lH,
                                    LONG lDestLeft, LONG lDestTop, LONG lDestRight, LONG lDestBottom)
{
    GrLfbInfo_t stInfo;

    stInfo.size = sizeof(GrLfbInfo_t);
    if (!grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT,
                   FXFALSE, &stInfo))
        return;
    GLI_g_BlitStretched16b(lDestRight - lDestLeft + 1, lDestBottom - lDestTop + 1,
                           (unsigned short *)stInfo.lfbPtr + lDestTop * (stInfo.strideInBytes >> 1) + lDestLeft,
                           stInfo.strideInBytes >> 1, lW, lH, pSrc);
    grLfbUnlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER);
}

/* 0x1000b348 */
static GLI_tdstDllInfo GLI_g_stDefaultDllInfo = { "Glide2", "Voodoo Graphics Glide 2 Driver", "1.0.0", 0 };

/* 0x10008540 */
void __cdecl GLI_vInitDllInfo(void)
{
    GLI_g_stDllInfo = GLI_g_stDefaultDllInfo;
}

long GLI_fn_lGetTotalTextureMemorySize(void)
{
    long lMemory = 0;
    long lTmu;

    for (lTmu = 0; lTmu < GLI_g_lNbTMU; lTmu++)
        lMemory += grTexMaxAddress(lTmu) - grTexMinAddress(lTmu);
    return lMemory;
}

__declspec(dllexport) long __cdecl GLI_DRV_lGetSizeOfTexture(GLI_tdstTexture *p_stTexture)
{
    long lSize, lLodSize;
    unsigned short uwWidth, uwHeight;
    long lMin;
    unsigned long ulRatio;

    uwHeight = p_stTexture->uwHeight;
    uwWidth = p_stTexture->uwWidth;
    lSize = uwWidth * uwHeight;
    if (uwHeight > uwWidth)
        ulRatio = uwHeight / uwWidth;
    else
        ulRatio = uwWidth / uwHeight;
    if (ulRatio > 8)
        lSize <<= ulRatio >> 4;
    if (!(p_stTexture->ulTextureCaps & GLI_C_lPaletteTexture))
        lSize <<= 1;
    if (p_stTexture->lNumberOfLod) {
        lMin = (uwWidth > uwHeight) ? uwHeight : uwWidth;
        lLodSize = lSize;
        while (lMin) {
            lLodSize >>= 2;
            lMin >>= 1;
            lSize += lLodSize;
        }
    }
    if (lSize & 7)
        lSize += 8 - (lSize & 7);
    return lSize;
}

GrAspectRatio_t GLI_xGetAspectRatio(GLI_tdstTexture *p_stTexture)
{
    GLI_tdstGlideTexture *p_stGlide = (GLI_tdstGlideTexture *)p_stTexture->p_stSpecParam;
    long lWidth = p_stTexture->uwWidth;
    long lHeight = p_stTexture->uwHeight;

    if (lWidth >> 3 == lHeight) {
        p_stGlide->fMulV = 255.0f;
        p_stGlide->fMulU = 31.0f;
        return GR_ASPECT_8x1;
    }
    if (lWidth >> 2 == lHeight) {
        p_stGlide->fMulV = 255.0f;
        p_stGlide->fMulU = 63.0f;
        return GR_ASPECT_4x1;
    }
    if (lWidth >> 1 == lHeight) {
        p_stGlide->fMulV = 255.0f;
        p_stGlide->fMulU = 127.0f;
        return GR_ASPECT_2x1;
    }
    if (lWidth == lHeight) {
        p_stGlide->fMulV = 255.0f;
        p_stGlide->fMulU = 255.0f;
        return GR_ASPECT_1x1;
    }
    if (lWidth == lHeight >> 1) {
        p_stGlide->fMulV = 127.0f;
        p_stGlide->fMulU = 255.0f;
        return GR_ASPECT_1x2;
    }
    if (lWidth == lHeight >> 2) {
        p_stGlide->fMulV = 63.0f;
        p_stGlide->fMulU = 255.0f;
        return GR_ASPECT_1x4;
    }
    if (lWidth == lHeight >> 3) {
        p_stGlide->fMulV = 31.0f;
        p_stGlide->fMulU = 255.0f;
        return GR_ASPECT_1x8;
    }
    return GR_ASPECT_8x1;
}

#define GLI_C_ulTMUBank 0x200000

typedef struct GLI_tdstTMUMemory_
{
    GrChipID_t xTMU;
    FxU32 ulMinAddress;
    FxU32 ulNextAddress;
    FxU32 ulMaxAddress;
} GLI_tdstTMUMemory;

__declspec(dllexport) void __cdecl GLI_DRV_vDownLoadTextures(LONG bRestore, LONG lTextureMode, LONG bReloading)
{
    GLI_tdstTMUMemory a_stMemory[2 * (GR_TMU2 + 1)];
    GLI_tdstTMUMemory *p_stMemory;
    GLI_tdstTexture *p_stTexture;
    GLI_tdstGlideTexture *p_stGlide;
    long lNbMemory, lMemory, lStep, i;
    long lTMU, lMax;
    FxU32 ulSize;

    lStep = *(unsigned long *)GLI_g_NumberOfTextureToCreate / 10;
    lNbMemory = 0;
    for (lTMU = 0; lTMU < GLI_g_lNbTMU; lTMU++) {
        a_stMemory[lNbMemory].xTMU = lTMU;
        a_stMemory[lNbMemory].ulNextAddress = a_stMemory[lNbMemory].ulMinAddress = grTexMinAddress(lTMU);
        lMax = grTexMaxAddress(lTMU);
        if (lMax > GLI_C_ulTMUBank) {
            a_stMemory[lNbMemory].ulMaxAddress = GLI_C_ulTMUBank;
            lNbMemory++;
            a_stMemory[lNbMemory].xTMU = lTMU;
            a_stMemory[lNbMemory].ulNextAddress = a_stMemory[lNbMemory].ulMinAddress = GLI_C_ulTMUBank;
        }
        a_stMemory[lNbMemory].ulMaxAddress = lMax;
        lNbMemory++;
    }
    grTexMipMapMode(GR_TMU0, GR_MIPMAP_NEAREST_DITHER, FXFALSE);
    grTexMipMapMode(GR_TMU1, GR_MIPMAP_NEAREST_DITHER, FXFALSE);

    for (i = 0; i < GLI_C_lNBMaxOfTextures; i++) {
        if (GLI_g_TextureMemoryChannels[i] == GLI_TEXIsUnallocated)
            continue;
        p_stTexture = (GLI_tdstTexture *)GLI_g_TextureAlreadyRead[i];
        if (p_stTexture == NULL)
            continue;
        p_stGlide = (GLI_tdstGlideTexture *)GLI_g_TmpMalloc(sizeof(GLI_tdstGlideTexture));
        p_stTexture->p_stSpecParam = p_stGlide;
        p_stTexture->bIsAvailable = FALSE;
        p_stGlide->fMulV = 0.0f;
        p_stGlide->fMulU = 0.0f;
        p_stGlide->ulEvenOdd = GR_MIPMAPLEVELMASK_BOTH;
        GLI_vFillTexInfo(p_stTexture, &p_stGlide->stTexInfo);
        GLI_vBuildTextureMipMaps(p_stTexture, &p_stGlide->stTexInfo);
        ulSize = grTexTextureMemRequired(p_stGlide->ulEvenOdd, &p_stGlide->stTexInfo);
        for (lMemory = 0, p_stMemory = a_stMemory; lMemory < lNbMemory; lMemory++, p_stMemory++)
            if ((long)ulSize < (long)(p_stMemory->ulMaxAddress - p_stMemory->ulNextAddress))
                break;
        if (lMemory == lNbMemory)
            continue;
        p_stTexture->bIsAvailable = TRUE;
        p_stGlide->xTMU = p_stMemory->xTMU;
        p_stGlide->ulStartAddress = p_stMemory->ulNextAddress;
        p_stMemory->ulNextAddress += ulSize;
        grTexDownloadMipMap(p_stGlide->xTMU, p_stGlide->ulStartAddress, p_stGlide->ulEvenOdd, &p_stGlide->stTexInfo);
        if (i >= lStep) {
            GLI_g_AddToProgressBar(1);
            lStep += *(unsigned long *)GLI_g_NumberOfTextureToCreate / 10;
        }
    }
}

void GLI_vBuildTextureMipMaps(GLI_tdstTexture *p_stTexture, GrTexInfo *p_stTexInfo)
{
    void *p_vColorTable;
    unsigned char *p_ucDest;
    unsigned short uwWidth, uwHeight;
    long lNbLod, lOffset;

    if (p_stTexture == NULL)
        return;
    p_stTexture->p_vBitMap = GLI_g_ConvertBufferMipMapping;
    GLI_g_LoadTextureInTexelField(p_stTexture, GLI_g_ConvertBufferMipMapping, 1);
    if (p_stTexture->ulTextureCaps & (GLI_C_lAlphaTexture | GLI_C_lNZFilteredTexture)) {
        unsigned long ulAlpha = GLI_g_VerifyTextureIsReallyAlpha(p_stTexture);

        if ((ulAlpha & 0xE0000000) == 0xE0000000)
            p_stTexture->ulTextureCaps &= ~GLI_C_lAlphaTexture;
        if ((ulAlpha & 0x80000000) == 0x80000000)
            p_stTexture->ulTextureCaps &= ~GLI_C_lNZFilteredTexture;
    }
    p_stTexture->p_vBitMap = GLI_g_ConvertBufferMipMapping;
    lNbLod = p_stTexture->lNumberOfLod;
    uwWidth = p_stTexture->uwWidth;
    uwHeight = p_stTexture->uwHeight;

    if (p_stTexture->ulTextureCaps & GLI_C_lPaletteTexture) {
        p_vColorTable = p_stTexture->p_vColorTable;
        ((GLI_tdstGlideTexture *)p_stTexture->p_stSpecParam)->stTexInfo.format = GR_TEXFMT_P_8;
        memcpy(GLI_g_a_ucTextureBuffer, GLI_g_ConvertBufferMipMapping, p_stTexture->uwHeight * p_stTexture->uwWidth);
        lOffset = p_stTexture->uwWidth * p_stTexture->uwHeight;
        while (lNbLod--) {
            GLI_g_DivideBitmapSurfaceBy2Palette(GLI_g_ConvertBufferMipMapping, p_vColorTable,
                                                p_stTexture->uwHeight, p_stTexture->uwWidth);
            p_stTexture->uwHeight >>= 1;
            p_stTexture->uwWidth >>= 1;
            p_ucDest = GLI_g_a_ucTextureBuffer + lOffset;
            memcpy(p_ucDest, GLI_g_ConvertBufferMipMapping, p_stTexture->uwHeight * p_stTexture->uwWidth);
            lOffset += p_stTexture->uwWidth * p_stTexture->uwHeight;
        }
    } else if (p_stTexture->ulTextureCaps & GLI_C_lAlphaTest) {
        ((GLI_tdstGlideTexture *)p_stTexture->p_stSpecParam)->stTexInfo.format = GR_TEXFMT_ARGB_1555;
        GLI_g_CompressTex1555(p_stTexture, GLI_g_a_ucTextureBuffer);
        lOffset = p_stTexture->uwWidth * p_stTexture->uwHeight;
        while (lNbLod--) {
            GLI_g_DivideBitmapSurfaceBy2(GLI_g_ConvertBufferMipMapping, GLI_g_ConvertBufferMipMapping,
                                         p_stTexture->uwHeight, p_stTexture->uwWidth);
            p_stTexture->uwHeight >>= 1;
            p_stTexture->uwWidth >>= 1;
            GLI_g_CompressTex1555(p_stTexture, (unsigned short *)GLI_g_a_ucTextureBuffer + lOffset);
            lOffset += p_stTexture->uwWidth * p_stTexture->uwHeight;
        }
    } else if (!(p_stTexture->ulTextureCaps & GLI_C_lAlphaTexture)
            && (p_stTexture->ulTextureCaps & GLI_C_lNZFilteredTexture)) {
        ((GLI_tdstGlideTexture *)p_stTexture->p_stSpecParam)->stTexInfo.format = GR_TEXFMT_ARGB_1555;
        GLI_g_CompressTex1555(p_stTexture, GLI_g_a_ucTextureBuffer);
        lOffset = p_stTexture->uwWidth * p_stTexture->uwHeight;
        while (lNbLod--) {
            if (p_stTexture->ulTextureCaps & GLI_C_lNZTexture)
                GLI_g_DivideBitmapSurfaceBy2NonZero(GLI_g_ConvertBufferMipMapping, GLI_g_ConvertBufferMipMapping,
                                                    p_stTexture->uwHeight, p_stTexture->uwWidth,
                                                    p_stTexture->ulChromakeyColorRGBA);
            else
                GLI_g_DivideBitmapSurfaceBy2(GLI_g_ConvertBufferMipMapping, GLI_g_ConvertBufferMipMapping,
                                             p_stTexture->uwHeight, p_stTexture->uwWidth);
            p_stTexture->uwHeight >>= 1;
            p_stTexture->uwWidth >>= 1;
            GLI_g_CompressTex1555(p_stTexture, (unsigned short *)GLI_g_a_ucTextureBuffer + lOffset);
            lOffset += p_stTexture->uwWidth * p_stTexture->uwHeight;
        }
    } else if (p_stTexture->ulTextureCaps & GLI_C_lAlphaTexture) {
        ((GLI_tdstGlideTexture *)p_stTexture->p_stSpecParam)->stTexInfo.format = GR_TEXFMT_ARGB_4444;
        GLI_g_CompressTex4444(p_stTexture, GLI_g_a_ucTextureBuffer);
        lOffset = p_stTexture->uwWidth * p_stTexture->uwHeight;
        while (lNbLod--) {
            if (p_stTexture->ulTextureCaps & GLI_C_lNZTexture)
                GLI_g_DivideBitmapSurfaceBy2NonZero(GLI_g_ConvertBufferMipMapping, GLI_g_ConvertBufferMipMapping,
                                                    p_stTexture->uwHeight, p_stTexture->uwWidth,
                                                    p_stTexture->ulChromakeyColorRGBA);
            else
                GLI_g_DivideBitmapSurfaceBy2(GLI_g_ConvertBufferMipMapping, GLI_g_ConvertBufferMipMapping,
                                             p_stTexture->uwHeight, p_stTexture->uwWidth);
            p_stTexture->uwHeight >>= 1;
            p_stTexture->uwWidth >>= 1;
            GLI_g_CompressTex4444(p_stTexture, (unsigned short *)GLI_g_a_ucTextureBuffer + lOffset);
            lOffset += p_stTexture->uwWidth * p_stTexture->uwHeight;
        }
    } else {
        ((GLI_tdstGlideTexture *)p_stTexture->p_stSpecParam)->stTexInfo.format = GR_TEXFMT_RGB_565;
        GLI_g_CompressTex565(p_stTexture, GLI_g_a_ucTextureBuffer);
        lOffset = p_stTexture->uwWidth * p_stTexture->uwHeight;
        while (lNbLod--) {
            if (p_stTexture->ulTextureCaps & GLI_C_lNZTexture)
                GLI_g_DivideBitmapSurfaceBy2NonZero(GLI_g_ConvertBufferMipMapping, GLI_g_ConvertBufferMipMapping,
                                                    p_stTexture->uwHeight, p_stTexture->uwWidth,
                                                    p_stTexture->ulChromakeyColorRGBA);
            else
                GLI_g_DivideBitmapSurfaceBy2(GLI_g_ConvertBufferMipMapping, GLI_g_ConvertBufferMipMapping,
                                             p_stTexture->uwHeight, p_stTexture->uwWidth);
            p_stTexture->uwHeight >>= 1;
            p_stTexture->uwWidth >>= 1;
            GLI_g_CompressTex565(p_stTexture, (unsigned short *)GLI_g_a_ucTextureBuffer + lOffset);
            lOffset += p_stTexture->uwWidth * p_stTexture->uwHeight;
        }
    }
    p_stTexture->uwWidth = uwWidth;
    p_stTexture->uwHeight = uwHeight;
}

void GLI_vFillTexInfo(GLI_tdstTexture *p_stTexture, GrTexInfo *p_stTexInfo)
{
    if (p_stTexture->uwHeight >= p_stTexture->uwWidth) {
        p_stTexInfo->smallLod = GLI_xGetLod(p_stTexture->uwHeight >> p_stTexture->lNumberOfLod);
        p_stTexInfo->largeLod = GLI_xGetLod(p_stTexture->uwHeight);
    } else {
        p_stTexInfo->smallLod = GLI_xGetLod(p_stTexture->uwWidth >> p_stTexture->lNumberOfLod);
        p_stTexInfo->largeLod = GLI_xGetLod(p_stTexture->uwWidth);
    }
    p_stTexInfo->aspectRatio = GLI_xGetAspectRatio(p_stTexture);
    p_stTexInfo->data = GLI_g_a_ucTextureBuffer;
}

GrLOD_t GLI_xGetLod(long lSize)
{
    if (lSize == 256) return GR_LOD_256;
    if (lSize == 128) return GR_LOD_128;
    if (lSize == 64)  return GR_LOD_64;
    if (lSize == 32)  return GR_LOD_32;
    if (lSize == 16)  return GR_LOD_16;
    if (lSize == 8)   return GR_LOD_8;
    if (lSize == 4)   return GR_LOD_4;
    if (lSize == 2)   return GR_LOD_2;
    if (lSize == 1)   return GR_LOD_1;
    return GR_LOD_256;
}

__declspec(dllexport) void __cdecl GLI_DRV_vUnLoadTextures(void)
{
    GLI_tdstTexture *p_stTexture;
    long i;

    for (i = 0; i < GLI_C_lNBMaxOfTextures; i++) {
        if (GLI_g_TextureMemoryChannels[i] == GLI_TEXIsUnallocated)
            continue;
        p_stTexture = (GLI_tdstTexture *)GLI_g_TextureAlreadyRead[i];
        if (p_stTexture == NULL || !p_stTexture->bIsAvailable)
            continue;
        if (p_stTexture->p_stSpecParam != NULL)
            GLI_g_TmpFree(p_stTexture->p_stSpecParam);
        p_stTexture->bIsAvailable = FALSE;
    }
}
