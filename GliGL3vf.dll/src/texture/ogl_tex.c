/*
 ----------------------------------------------------------------------------------------
  ogl_tex.c : textures of the OpenGL 3.3 driver: the engine's textures into GL objects,
  their texels packed and widened as tex_convert.c does it (format choice, colour key).
 ----------------------------------------------------------------------------------------
 */
#include "GliGL3vf/GliGL3vf.h"
#include "PRF.h"
#include "GLI.h"
#include "GliDX6vf/GLI_TexConvert.h"

#include <stdlib.h>
#include <string.h>

#if defined(PS4)
static long fn_lNextPow2(long lVal)
{
    long lPow = 1;

    while ( lPow < lVal && lPow < 2048 )
    {
        lPow <<= 1;
    }
    return lPow;
}

/* Resample an RGBA8888 texture from (lSrcW, lSrcH) to power-of-two (lDstW, lDstH)
   so OpenGL ES 2.0 supports GL_REPEAT, GL_MIRRORED_REPEAT, and full mipmap chains. */
static unsigned int *fn_p_ulResampleToPOT(const unsigned int *p_ulSrc,
                                          long lSrcW, long lSrcH,
                                          long lDstW, long lDstH,
                                          int bNearest)
{
    unsigned int *d_ulDst = (unsigned int *)malloc((size_t)lDstW * (size_t)lDstH * 4);
    long lY, lX;

    if ( d_ulDst == NULL )
    {
        return NULL;
    }

    if ( bNearest || (lSrcW <= 1 && lSrcH <= 1) )
    {
        for ( lY = 0 ; lY < lDstH ; lY++ )
        {
            long lSy = (lY * lSrcH) / lDstH;
            if ( lSy >= lSrcH ) lSy = lSrcH - 1;
            for ( lX = 0 ; lX < lDstW ; lX++ )
            {
                long lSx = (lX * lSrcW) / lDstW;
                if ( lSx >= lSrcW ) lSx = lSrcW - 1;
                d_ulDst[lY * lDstW + lX] = p_ulSrc[lSy * lSrcW + lSx];
            }
        }
        return d_ulDst;
    }

    {
        unsigned int uiStepU = (unsigned int)(((unsigned long long)lSrcW << 16) / (unsigned long long)lDstW);
        unsigned int uiStepV = (unsigned int)(((unsigned long long)lSrcH << 16) / (unsigned long long)lDstH);
        unsigned int uiV = 0;

        for ( lY = 0 ; lY < lDstH ; lY++, uiV += uiStepV )
        {
            long lSy0 = (long)(uiV >> 16);
            long lSy1;
            unsigned int uiFy = uiV & 0xFFFFu;
            unsigned int uiIy = 65536u - uiFy;
            const unsigned int *p_ulRow0;
            const unsigned int *p_ulRow1;
            unsigned int *p_ulDstRow = d_ulDst + lY * lDstW;
            unsigned int uiU = 0;

            if ( lSy0 >= lSrcH ) lSy0 -= lSrcH;
            lSy1 = (lSy0 + 1 < lSrcH) ? (lSy0 + 1) : 0;
            p_ulRow0 = p_ulSrc + lSy0 * lSrcW;
            p_ulRow1 = p_ulSrc + lSy1 * lSrcW;

            for ( lX = 0 ; lX < lDstW ; lX++, uiU += uiStepU )
            {
                long lSx0 = (long)(uiU >> 16);
                long lSx1;
                unsigned int uiFx = uiU & 0xFFFFu;
                unsigned int uiIx = 65536u - uiFx;
                unsigned int p00, p10, p01, p11;
                unsigned int w00, w10, w01, w11;
                unsigned int r, g, b, a;

                if ( lSx0 >= lSrcW ) lSx0 -= lSrcW;
                lSx1 = (lSx0 + 1 < lSrcW) ? (lSx0 + 1) : 0;

                p00 = p_ulRow0[lSx0];
                p10 = p_ulRow0[lSx1];
                p01 = p_ulRow1[lSx0];
                p11 = p_ulRow1[lSx1];

                w00 = (uiIx * uiIy) >> 16;
                w10 = (uiFx * uiIy) >> 16;
                w01 = (uiIx * uiFy) >> 16;
                w11 = 65536u - w00 - w10 - w01;

                r = (((p00 & 0xFFu) * w00 + (p10 & 0xFFu) * w10 + (p01 & 0xFFu) * w01 + (p11 & 0xFFu) * w11 + 32768u) >> 16) & 0xFFu;
                g = ((((p00 >> 8) & 0xFFu) * w00 + ((p10 >> 8) & 0xFFu) * w10 + ((p01 >> 8) & 0xFFu) * w01 + ((p11 >> 8) & 0xFFu) * w11 + 32768u) >> 16) & 0xFFu;
                b = ((((p00 >> 16) & 0xFFu) * w00 + ((p10 >> 16) & 0xFFu) * w10 + ((p01 >> 16) & 0xFFu) * w01 + ((p11 >> 16) & 0xFFu) * w11 + 32768u) >> 16) & 0xFFu;
                a = ((((p00 >> 24) & 0xFFu) * w00 + ((p10 >> 24) & 0xFFu) * w10 + ((p01 >> 24) & 0xFFu) * w01 + ((p11 >> 24) & 0xFFu) * w11 + 32768u) >> 16) & 0xFFu;

                p_ulDstRow[lX] = r | (g << 8) | (b << 16) | (a << 24);
            }
        }
    }
    return d_ulDst;
}
#endif /* PS4 */

/*
 ----------------------------------------------------------------------------------------
  Description : every texture the engine has read, into GL (Direct3D 6: a surface per
                texture in the selected format, its mip levels, then Load into the device)
 ----------------------------------------------------------------------------------------
 */
void __cdecl
GLI_GL3_DRV_vDownLoadTextures(long bRestore, long lTextureMode, int bReloading)
{
    tdstGliCaps *p_stCaps = &GLI_g_stCaps;
    unsigned long ulProgressStep = (unsigned long)GLI_gs_lNumberOfTextureToCreate / 10;
    unsigned long ulProgressNext = ulProgressStep;
    long bUseMipMap = (p_stCaps->ulTextureCaps & E_TEX_SupportMipMap) != 0;
    long lSlot;

    (void)bRestore;
    (void)lTextureMode;     /* where the Direct3D 6 driver puts its surfaces */

    GLI_fn_vFlushDraws(1);  /* the loads below bind textures */
#if defined(PS4)
    extern uint64_t PS4_fn_ullGetTicksMs(void);
    uint64_t ullTexStartMs = PS4_fn_ullGetTicksMs();
    long lTexUploaded = 0;
#endif /* PS4 */
    PRF_fn_vStartChrono(PRF_C_ulFctDrvTexture, PRF_C_pvMisc);

    for ( lSlot = 0 ; lSlot < C_lNbSlots ; lSlot++ )
    {
        unsigned char *p_ucTexture;
        GLI_tdstGLTexture *p_stGLTexture;
        tdstPixelFormat stFormat;
        unsigned int *d_ulPixels;
        long lWidth, lHeight, lLevels, lLevel;
        unsigned char *p_ucColorTable = NULL;

        if ( GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot] == C_ulSlotEmpty )
        {
            continue;
        }
        p_ucTexture = (unsigned char *)GLI_gs_aDEFTableOfTextureAlreadyRead[lSlot];
        if ( p_ucTexture == NULL )
        {
            continue;
        }

        GLI_xLoadTextureInTexelField((struct GLI_tdstTexture_ *)p_ucTexture, GLI_gs_p_ConvertBufferMipMapping, bReloading);

        GLI_vSelectPixelFormatForTexture(M_TexUL(p_ucTexture, C_lTexCaps), &stFormat);
        lWidth = M_TexUW(p_ucTexture, C_lTexWidth);
        lHeight = M_TexUW(p_ucTexture, C_lTexHeight);
        lLevels = (bUseMipMap && *(long *)(p_ucTexture + C_lTexNbLod) != 0)
                  ? *(long *)(p_ucTexture + C_lTexNbLod) : 0;
        if ( M_TexUL(p_ucTexture, C_lTexCaps) & C_ulTexPaletteTexture )
        {
            p_ucColorTable = *(unsigned char **)(p_ucTexture + C_lTexColorTable);
        }

        d_ulPixels = (unsigned int *)malloc((size_t)lWidth * (size_t)lHeight * 4);
        p_stGLTexture = (GLI_tdstGLTexture *)malloc(sizeof(GLI_tdstGLTexture));
        if ( d_ulPixels == NULL || p_stGLTexture == NULL )
        {
            free(d_ulPixels);
            free(p_stGLTexture);
            GLI_vTextureLoadError(p_ucTexture, 0, "Create surface failed");
            continue;
        }
        memset(p_stGLTexture, 0, sizeof(*p_stGLTexture));
        p_stGLTexture->bAlphaFormat = stFormat.ulAMask != 0;
        p_stGLTexture->bColorKey = (M_TexUL(p_ucTexture, C_lTexCaps) & C_ulTexNZTexture) != 0;
        p_stGLTexture->bNPOT = ((lWidth & (lWidth - 1)) != 0 || (lHeight & (lHeight - 1)) != 0) ? 1 : 0;
#if defined(PS4)
        /* On PS4 OpenGL ES 2.0, NPOT textures are resampled to power-of-two below so
           GL_REPEAT / GL_MIRRORED_REPEAT and mipmaps work properly without clamping artifacts. */
        int bResampledPOT = 0;
        if ( GLI_g_bPS4ES2Mode && p_stGLTexture->bNPOT )
        {
            bResampledPOT = 1;
        }
#endif /* PS4 */
        p_stGLTexture->bMipMaps = lLevels != 0;
        p_stGLTexture->lAddressMode = -1;

        GLI_g_stGL.p_fn_GenTextures(1, &p_stGLTexture->uiName);
        GLI_g_stGL.p_fn_BindTexture(GL_TEXTURE_2D, p_stGLTexture->uiName);
        GLI_g_stGL.p_fn_TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        GLI_g_stGL.p_fn_TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                                      lLevels != 0 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
#if defined(PS4)
        if ( !GLI_g_bPS4ES2Mode )
        {
            GLI_g_stGL.p_fn_TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, lLevels);
        }
#else
        GLI_g_stGL.p_fn_TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, lLevels);
#endif /* PS4 */

        GLI_fn_vConvertTextureLevel(*(unsigned int **)(p_ucTexture + C_lTexBitmap), d_ulPixels, lWidth,
                                    lHeight, &stFormat, p_ucTexture);
#if defined(PS4)
        if ( bResampledPOT )
        {
            long lPowW = fn_lNextPow2(lWidth);
            long lPowH = fn_lNextPow2(lHeight);
            unsigned int *d_ulPOT = fn_p_ulResampleToPOT(d_ulPixels, lWidth, lHeight,
                                                         lPowW, lPowH, p_stGLTexture->bColorKey);
            if ( d_ulPOT != NULL )
            {
                free(d_ulPixels);
                d_ulPixels = d_ulPOT;
                lWidth = lPowW;
                lHeight = lPowH;
                p_stGLTexture->bNPOT = 0;
            }
            else
            {
                /* Fallback if allocation failed: disable mipmaps for NPOT in ES 2.0 */
                lLevels = 0;
                p_stGLTexture->bMipMaps = 0;
                GLI_g_stGL.p_fn_TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                GLI_g_stGL.p_fn_TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                GLI_g_stGL.p_fn_TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                bResampledPOT = 0;
            }
        }
        GLI_g_stGL.p_fn_TexImage2D(GL_TEXTURE_2D, 0, GLI_g_bPS4ES2Mode ? GL_RGBA : GL_RGBA8,
                                   lWidth, lHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, d_ulPixels);
#else
        GLI_g_stGL.p_fn_TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, lWidth, lHeight, 0, GL_RGBA,
                                   GL_UNSIGNED_BYTE, d_ulPixels);
#endif /* PS4 */

        /* mip levels: on PS4 ES2 use GPU glGenerateMipmap instead of CPU halving + 8-10 TexImage2D calls */
#if defined(PS4)
        if ( GLI_g_bPS4ES2Mode )
        {
            if ( lLevels > 0 && GLI_g_stGL.p_fn_GenerateMipmap != NULL )
            {
                GLI_g_stGL.p_fn_GenerateMipmap(GL_TEXTURE_2D);
            }
        }
        else
        for ( lLevel = 1 ; lLevel <= lLevels ; lLevel++ )
#else
        for ( lLevel = 1 ; lLevel <= lLevels ; lLevel++ )
#endif /* PS4 */
        {
            if ( p_ucColorTable != NULL )
            {
                GLI_vDivideBitmapSurfaceBy2Palette(GLI_gs_p_ConvertBufferMipMapping, p_ucColorTable, lHeight, lWidth);
            }
            else if ( M_TexUL(p_ucTexture, C_lTexCaps) & C_ulTexNZTexture )
            {
                GLI_vDivideBitmapSurfaceBy2NonZero(GLI_gs_p_ConvertBufferMipMapping, GLI_gs_p_ConvertBufferMipMapping,
                                                    lHeight, lWidth, M_TexUL(p_ucTexture, C_lTexChromaKey));
            }
            else
            {
                GLI_vDivideBitmapSurfaceBy2(GLI_gs_p_ConvertBufferMipMapping, GLI_gs_p_ConvertBufferMipMapping,
                                             lHeight, lWidth);
            }
            lWidth = lWidth > 1 ? lWidth >> 1 : 1;
            lHeight = lHeight > 1 ? lHeight >> 1 : 1;
            GLI_fn_vConvertTextureLevel((const unsigned int *)GLI_gs_p_ConvertBufferMipMapping, d_ulPixels,
                                        lWidth, lHeight, &stFormat, p_ucTexture);
            GLI_g_stGL.p_fn_TexImage2D(GL_TEXTURE_2D, lLevel, GL_RGBA8, lWidth, lHeight, 0, GL_RGBA,
                                       GL_UNSIGNED_BYTE, d_ulPixels);
        }
        free(d_ulPixels);

        *(GLI_tdstGLTexture **)(p_ucTexture + C_lTexSpecParam) = p_stGLTexture;
        M_TexI(p_ucTexture, C_lTexAvailable) = 1;
#if defined(PS4)
        lTexUploaded++;
#endif /* PS4 */

        if ( (unsigned long)lSlot >= ulProgressNext )
        {
            VIG_fn_vAddToProgressBar(1);
            ulProgressNext += ulProgressStep;
        }
    }
    PRF_fn_vStopChrono(PRF_C_ulFctDrvTexture, PRF_C_pvMisc);
#if defined(PS4)
    {
        extern void PS4_fn_vLog(const char *szFmt, ...);
        PS4_fn_vLog("PS4 Textures: uploaded %ld textures in %llu ms",
                    lTexUploaded, (unsigned long long)(PS4_fn_ullGetTicksMs() - ullTexStartMs));
    }
#endif /* PS4 */
}

void __cdecl GLI_GL3_DRV_vUnLoadTextures(void)
{
    long lSlot;

    GLI_fn_vFlushDraws(1);
    GLI_GL3_fn_vSetTexture(0, NULL);
    for ( lSlot = 0 ; lSlot < C_lNbSlots ; lSlot++ )
    {
        unsigned char *p_ucTexture;
        GLI_tdstGLTexture *p_stGLTexture;

        if ( GLI_gs_aDEFTableOfTextureMemoryChannels[lSlot] == C_ulSlotEmpty )
        {
            continue;
        }
        p_ucTexture = (unsigned char *)GLI_gs_aDEFTableOfTextureAlreadyRead[lSlot];
        if ( p_ucTexture == NULL || M_TexI(p_ucTexture, C_lTexAvailable) == 0 )
        {
            continue;
        }
        p_stGLTexture = *(GLI_tdstGLTexture **)(p_ucTexture + C_lTexSpecParam);
        if ( p_stGLTexture != NULL )
        {
            if ( GLI_g_hGLContext != NULL )
            {
                GLI_g_stGL.p_fn_DeleteTextures(1, &p_stGLTexture->uiName);
            }
            free(p_stGLTexture);
            *(GLI_tdstGLTexture **)(p_ucTexture + C_lTexSpecParam) = NULL;
            M_TexI(p_ucTexture, C_lTexAvailable) = 0;
        }
    }
}
