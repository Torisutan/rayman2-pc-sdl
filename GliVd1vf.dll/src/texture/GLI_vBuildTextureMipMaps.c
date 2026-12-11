#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/GLI_types.h"
#include <string.h>

void GLI_vBuildTextureMipMaps(GLI_tdstTexture *p_stTexture, GrTexInfo *p_stTexInfo)
{
    void *p_vColorTable;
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
        ((GLI_tdstGlideTexture *)p_stTexture->p_stSpecParam)->stTexInfo.format = GR_TEXFMT_P_8;
        p_vColorTable = p_stTexture->p_vColorTable;
        memcpy(GLI_g_a_ucTextureBuffer, GLI_g_ConvertBufferMipMapping, p_stTexture->uwHeight * p_stTexture->uwWidth);
        lOffset = p_stTexture->uwWidth * p_stTexture->uwHeight;
        while (lNbLod--) {
            GLI_g_DivideBitmapSurfaceBy2Palette(GLI_g_ConvertBufferMipMapping, p_vColorTable,
                                                p_stTexture->uwHeight, p_stTexture->uwWidth);
            p_stTexture->uwHeight >>= 1;
            p_stTexture->uwWidth >>= 1;
            memcpy(GLI_g_a_ucTextureBuffer + lOffset, GLI_g_ConvertBufferMipMapping,
                   p_stTexture->uwHeight * p_stTexture->uwWidth);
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
