#include <string.h>
#include "GLI/VisuSet.h"
#include "GLI/Camera.h"
#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/light.h"
#include "GLI.h"
#include "GLI/Texture.h"

DWORD GLI_g_ZWriteEnableState = 1;                          /* 0x1000b324 */
GrChipID_t GLI_g_xCombineTMU = -1;                          /* 0x1000b328 */
unsigned char GLI_g_a_ucTMUClampMode[2] = { 0xff, 0xff };   /* 0x1000b32c */
unsigned char GLI_g_TextureStageColorOp = 0xff;             /* 0x1000b330 */

WORD GLI_g_FogEnableState = 0;                              /* 0x1000b70c */
DWORD gs_ulDepthBufferTestEnabled = 0;                      /* 0x1000b710 */
long g_lNumberOfBlackTriangles = 0;                     /* 0x1000b714 */

float GLI_g_a_xFogTableW[GR_FOG_TABLE_SIZE];                          /* 0x1020b800 */
GrFog_t GLI_g_a_ucFogTable[GR_FOG_TABLE_SIZE];                        /* 0x1020b900 */
GrVertex g_stBlackTriangle[GLI_C_lMaxBlackPolygonVertices]; /* 0x1020b940 */

__declspec(dllexport) void __cdecl GLI_DRV_vNoBlackPolygon(void)
{
    g_lNumberOfBlackTriangles = 0;
}

__declspec(dllexport) void __cdecl GLI_DRV_vAddBlackPolygon(long lLeft, long lTop, long lRight, long lBottom)
{
    GrVertex *p_stVertex;

    p_stVertex = &g_stBlackTriangle[g_lNumberOfBlackTriangles];
    memset(p_stVertex, 0, 4 * sizeof(GrVertex));
    g_lNumberOfBlackTriangles += 4;

    p_stVertex->x = (float)lLeft;
    p_stVertex->y = (float)lBottom;
    p_stVertex->oow = GLI_C_xBlackPolygonOow;
    p_stVertex++;
    p_stVertex->x = (float)lLeft;
    p_stVertex->y = (float)lTop;
    p_stVertex->oow = GLI_C_xBlackPolygonOow;
    p_stVertex++;
    p_stVertex->x = (float)lRight;
    p_stVertex->y = (float)lTop;
    p_stVertex->oow = GLI_C_xBlackPolygonOow;
    p_stVertex++;
    p_stVertex->x = (float)lRight;
    p_stVertex->y = (float)lBottom;
    p_stVertex->oow = GLI_C_xBlackPolygonOow;
}

void __cdecl GLI_DrawBlackPolygons(void)
{
    GrVertex *p_stVertex, *p_stLast;

    if (g_lNumberOfBlackTriangles == 0)
        return;
    p_stLast = &g_stBlackTriangle[g_lNumberOfBlackTriangles];
    grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_ITERATED,
                   GR_COMBINE_OTHER_ITERATED, FXFALSE);
    grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
    guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
    grFogMode(GR_FOG_DISABLE);
    GLI_g_FogEnableState = GR_FOG_DISABLE;
    for (p_stVertex = g_stBlackTriangle; p_stVertex < p_stLast; p_stVertex += 4) {
        grDrawTriangle(p_stVertex, p_stVertex + 1, p_stVertex + 2);
        grDrawTriangle(p_stVertex + 2, p_stVertex + 3, p_stVertex);
    }
}

void GLI_vSetFogParams(tdstFogParams *p_stFog)
{
    float *p_xW;
    GrFog_t *p_ucFog;
    float xSlope;
    GrFog_t ucNear, ucFar;

    xSlope = p_stFog->xDepthEnd - p_stFog->xDepthStart;
    if (xSlope != 0.0f)
        xSlope = (p_stFog->xBlendEnd - p_stFog->xBlendStart) / xSlope;
    p_xW = GLI_g_a_xFogTableW;
    p_ucFog = GLI_g_a_ucFogTable;
    ucNear = (GrFog_t)p_stFog->xBlendStart;
    ucFar = (GrFog_t)p_stFog->xBlendEnd;

    while (p_xW < GLI_g_a_xFogTableW + GR_FOG_TABLE_SIZE && *p_xW < p_stFog->xDepthStart) {
        *p_ucFog++ = ucNear;
        p_xW++;
    }
    while (p_xW < GLI_g_a_xFogTableW + GR_FOG_TABLE_SIZE && *p_xW < p_stFog->xDepthEnd) {
        *p_ucFog++ = (GrFog_t)((*p_xW - p_stFog->xDepthStart) * xSlope + p_stFog->xBlendStart);
        p_xW++;
    }
    while (p_xW < GLI_g_a_xFogTableW + GR_FOG_TABLE_SIZE && *p_xW < p_stFog->xInfinite) {
        *p_ucFog++ = ucFar;
        p_xW++;
    }
    while (p_xW < GLI_g_a_xFogTableW + GR_FOG_TABLE_SIZE) {
        *p_ucFog++ = 0xff;
        p_xW++;
    }
    grFogTable(GLI_g_a_ucFogTable);

    grFogColorValue((long)(p_stFog->stColor.xR * 255.0f)
                    - ((((long)(p_stFog->stColor.xB * -255.0f) << 8) + (long)(p_stFog->stColor.xG * -255.0f)) << 8));
}

void GLI_DRV_vEnableDepthTest(void)
{
    if (gs_ulDepthBufferTestEnabled == 0) {
        grDepthBufferFunction(GR_CMP_LESS);
        gs_ulDepthBufferTestEnabled = 1;
    }
}

void GLI_DRV_vDisableDepthTest(void)
{
    if (gs_ulDepthBufferTestEnabled != 0) {
        grDepthBufferFunction(GR_CMP_ALWAYS);
        gs_ulDepthBufferTestEnabled = 0;
    }
}

void GLI_fn_vInitRenderParameters(void)
{
    GLI_g_ZWriteEnableState = 1;
    GLI_g_FogEnableState = 0;
    GLI_g_xCombineTMU = (GrChipID_t)-1;
    GLI_g_a_ucTMUClampMode[1] = 0xff;
    GLI_g_a_ucTMUClampMode[0] = 0xff;
    GLI_g_TextureStageColorOp = 0xff;
}

void GLI_fn_vSetRenderParametersBeforeOpaqueFace(void)
{
    grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
    grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_CONSTANT,
                   GR_COMBINE_OTHER_TEXTURE, FXFALSE);
    guColorCombineFunction(GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB);
    grAlphaTestFunction(GR_CMP_ALWAYS);
    grAlphaTestReferenceValue(0xc0);
    GLI_g_TextureStageColorOp = GLI_C_ucOpaque;
    GLI_EnsureZWriteEnabled();
}

void GLI_EnsureZWriteEnabled(void)
{
    if (GLI_g_ZWriteEnableState == 0) {
        grDepthMask(FXTRUE);
        GLI_g_ZWriteEnableState = 1;
    }
}

__declspec(dllexport) long __cdecl GLI_DRV_bBeginScene(void)
{
    GLI_g_GliBigGlobals->GLD_RenderingCounter = *(long *)GLI_g_RenderingCounterPointer;
    GLI_DrawBlackPolygons();
    grAlphaTestFunction(GR_CMP_LESS);
    grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
    grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_CONSTANT,
                   GR_COMBINE_OTHER_TEXTURE, FXFALSE);
    guColorCombineFunction(GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB);
    grAlphaTestFunction(GR_CMP_ALWAYS);
    grAlphaTestReferenceValue(0xc0);
    GLI_g_TextureStageColorOp = 4;
    return TRUE;
}

__declspec(dllexport) long __cdecl GLI_DRV_bEndScene(void)
{
    return TRUE;
}

__declspec(dllexport) void __cdecl GLI_DRV_vDoOpaqueTextureSelection(GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    GLI_tdstGlideTexture *p_stGlide;
    long bTexture;
    unsigned char ucCyclingMode;

    if (p_stGlobaleMT->lCurrentDrawMask & 0x08000000)
        GLI_EnsureZWriteEnabled();
    else
        GLI_DisableZWriteIfEnabled();
    if (p_stGlobaleMT->lCurrentDrawMask & 0x40000000)
        GLI_DRV_vEnableDepthTest();
    else
        GLI_DRV_vDisableDepthTest();

    bTexture = p_stGlobaleMT->p_stCurrentTexture != NULL && p_stGlobaleMT->p_stCurrentTexture->bIsAvailable;
    if (bTexture) {
        p_stGlide = (GLI_tdstGlideTexture *)p_stGlobaleMT->p_stCurrentTexture->p_stSpecParam;
        GLI_g_xCurrentTMU = p_stGlide->xTMU;
        p_stGlobaleMT->fMulU = p_stGlide->fMulU;
        p_stGlobaleMT->fMulV = p_stGlide->fMulV;
    }

    if (GLI_g_GliBigGlobals->lAMirrorIsDetected)
        GLI_g_GliBigGlobals->lAMirrorIsDetected = 3;
    if ((!GLI_g_GliBigGlobals->lAMirrorIsDetected && bTexture
         && (p_stGlobaleMT->p_stCurrentTexture->ulTextureCaps
             & (GLI_C_lAlphaTexture | GLI_C_lNZFilteredTexture | GLI_C_lAddTransparencyTexture)))
     || (!(p_stGlobaleMT->lCurrentDrawMask & 8) && p_stGlobaleMT->xGlobalAlpha < 0.98f)) {
        p_stGlobaleMT->lClippingModeMask |= 0x8000;
        return;
    }
    p_stGlobaleMT->lClippingModeMask &= ~0x8000;

    if (GLI_g_GliBigGlobals->xFogIsOn == 1) {
        if (GLI_g_GliBigGlobals->p_stLastComputedFog != GLI_g_GliBigGlobals->p_stActiveFog) {
            GLI_vSetFogParams(GLI_g_GliBigGlobals->p_stActiveFog);
            GLI_g_GliBigGlobals->p_stLastComputedFog = GLI_g_GliBigGlobals->p_stActiveFog;
        }
        if (GLI_g_FogEnableState != 1) {
            grFogMode(GR_FOG_WITH_TABLE);
            GLI_g_FogEnableState = 1;
        }
    } else if (GLI_g_GliBigGlobals->xFogIsOn == 2) {
        if (GLI_g_FogEnableState != 2) {
            grFogMode(GR_FOG_WITH_ITERATED_ALPHA);
            GLI_g_FogEnableState = 2;
        }
    } else {
        if (GLI_g_FogEnableState != 0) {
            grFogMode(GR_FOG_DISABLE);
            GLI_g_FogEnableState = 0;
        }
    }

    if (bTexture) {
        if (p_stGlobaleMT->p_stCurrentTexture->ulTextureCaps & GLI_C_lAlphaTest) {
            if (GLI_g_TextureStageColorOp != GLI_C_ucAlphaTest) {
                if (GLI_g_TextureStageColorOp == GLI_C_ucModulateAlpha)
                    GLI_fn_vSetRenderParametersBeforeOpaqueFace();
                grAlphaTestFunction(GR_CMP_GEQUAL);
                guColorCombineFunction(GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB);
                GLI_g_TextureStageColorOp = GLI_C_ucAlphaTest;
            }
        } else if (GLI_g_GliBigGlobals->lAMirrorIsDetected & 2) {
            grAlphaBlendFunction(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE, GR_BLEND_ZERO);
            guColorCombineFunction(GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB);
            grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED,
                           GR_COMBINE_OTHER_TEXTURE, FXFALSE);
            GLI_g_TextureStageColorOp = GLI_C_ucModulateAlpha;
        } else {
            if (GLI_g_TextureStageColorOp != GLI_C_ucOpaque) {
                if (GLI_g_TextureStageColorOp == GLI_C_ucModulateAlpha)
                    GLI_fn_vSetRenderParametersBeforeOpaqueFace();
                grAlphaTestFunction(GR_CMP_ALWAYS);
                guColorCombineFunction(GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB);
                GLI_g_TextureStageColorOp = GLI_C_ucOpaque;
            }
        }

        if (p_stGlobaleMT->p_stCurrentTexture->ulTextureCaps & GLI_C_lNZTexture) {
            grChromakeyMode(GR_CHROMAKEY_ENABLE);

            grChromakeyValue((p_stGlobaleMT->p_stCurrentTexture->ulChromakeyColorRGBA & 0xF8FCF8)
                             | (((p_stGlobaleMT->p_stCurrentTexture->ulChromakeyColorRGBA >> 1 & 0x6000)
                                 | (p_stGlobaleMT->p_stCurrentTexture->ulChromakeyColorRGBA & 0xE000E0)) >> 5));
        } else {
            grChromakeyMode(GR_CHROMAKEY_DISABLE);
        }

        ucCyclingMode = p_stGlobaleMT->p_stCurrentTexture->ucCyclingMode & 3;
        if (ucCyclingMode != GLI_g_a_ucTMUClampMode[GLI_g_xCurrentTMU]) {
            GLI_g_a_ucTMUClampMode[GLI_g_xCurrentTMU] = ucCyclingMode;
            switch (ucCyclingMode) {
            case 0:
                grTexClampMode(GLI_g_xCurrentTMU, GR_TEXTURECLAMP_CLAMP, GR_TEXTURECLAMP_CLAMP);
                break;
            case 3:
                grTexClampMode(GLI_g_xCurrentTMU, GR_TEXTURECLAMP_WRAP, GR_TEXTURECLAMP_WRAP);
                break;
            case 1:
                grTexClampMode(GLI_g_xCurrentTMU, GR_TEXTURECLAMP_CLAMP, GR_TEXTURECLAMP_WRAP);
                break;
            case 2:
                grTexClampMode(GLI_g_xCurrentTMU, GR_TEXTURECLAMP_WRAP, GR_TEXTURECLAMP_CLAMP);
                break;
            }
        }

        if (GLI_g_xCurrentTMU != GLI_g_xCombineTMU) {
            grTexCombineFunction((GLI_g_xCurrentTMU - 1) & 1, GR_TEXTURECOMBINE_OTHER);
            grTexCombineFunction(GLI_g_xCurrentTMU, GR_TEXTURECOMBINE_DECAL);
            GLI_g_xCombineTMU = GLI_g_xCurrentTMU;
        }
        grTexSource(GLI_g_xCurrentTMU, p_stGlide->ulStartAddress, p_stGlide->ulEvenOdd, &p_stGlide->stTexInfo);
        if (p_stGlobaleMT->p_stCurrentTexture->ulTextureCaps & GLI_C_lPaletteTexture)
            grTexDownloadTable(GLI_g_xCurrentTMU, GR_TEXTABLE_PALETTE, p_stGlobaleMT->p_stCurrentTexture->p_vColorTable);
    } else {
        if (GLI_g_TextureStageColorOp != GLI_C_ucNoTexture) {
            grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
            grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_CONSTANT,
                           GR_COMBINE_OTHER_TEXTURE, FXFALSE);
            grAlphaTestFunction(GR_CMP_ALWAYS);
            guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
            GLI_g_TextureStageColorOp = GLI_C_ucNoTexture;
        }
    }
}

void GLI_DisableZWriteIfEnabled(void)
{
    if (GLI_g_ZWriteEnableState != 0) {
        grDepthMask(FXFALSE);
        GLI_g_ZWriteEnableState = 0;
    }
}

void GLI_fn_vSetRenderParametersBeforeTransparencyFace(void)
{
    grAlphaTestFunction(GR_CMP_ALWAYS);
    GLI_DisableZWriteIfEnabled();
}

void GLI_vDoTransparentTextureSelection(GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    GLI_tdstGlideTexture *p_stGlide;
    unsigned char ucCyclingMode;

    if (p_stGlobals->lCurrentDrawMask & 0x40000000)
        GLI_DRV_vEnableDepthTest();
    else
        GLI_DRV_vDisableDepthTest();

    if (GLI_g_GliBigGlobals->xFogIsOn == 1) {
        if (GLI_g_GliBigGlobals->p_stLastComputedFog != GLI_g_GliBigGlobals->p_stActiveFog) {
            GLI_vSetFogParams(GLI_g_GliBigGlobals->p_stActiveFog);
            GLI_g_GliBigGlobals->p_stLastComputedFog = GLI_g_GliBigGlobals->p_stActiveFog;
        }
        if (GLI_g_FogEnableState != 1) {
            grFogMode(GR_FOG_WITH_TABLE);
            GLI_g_FogEnableState = 1;
        }
    } else if (GLI_g_GliBigGlobals->xFogIsOn == 2) {
        if (GLI_g_FogEnableState != 2) {
            grFogMode(GR_FOG_WITH_ITERATED_ALPHA);
            GLI_g_FogEnableState = 2;
        }
    } else {
        if (GLI_g_FogEnableState != 0) {
            grFogMode(GR_FOG_DISABLE);
            GLI_g_FogEnableState = 0;
        }
    }

    if (p_stGlobals->lAMirrorIsDetected & 2)
        return;

    if (p_stGlobals->p_stCurrentTexture == NULL || !p_stGlobals->p_stCurrentTexture->bIsAvailable) {
        if (!(p_stGlobals->lCurrentDrawMask & 8) && p_stGlobals->xGlobalAlpha < 0.98f) {

            grAlphaBlendFunction(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE, GR_BLEND_ZERO);
            grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL, GR_COMBINE_FACTOR_LOCAL_ALPHA,
                           GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
            guAlphaSource(GR_ALPHASOURCE_ITERATED_ALPHA);
            p_stGlobals->lClippingModeMask |= 0x8000;
            guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
            GLI_g_TextureStageColorOp = GLI_C_ucNoTexture;
            return;
        }
        grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_ITERATED,
                       GR_COMBINE_OTHER_ITERATED, FXFALSE);
        grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
        guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
        GLI_g_TextureStageColorOp = GLI_C_ucNoTexture;
        return;
    }

    p_stGlide = (GLI_tdstGlideTexture *)p_stGlobals->p_stCurrentTexture->p_stSpecParam;
    GLI_g_xCurrentTMU = p_stGlide->xTMU;
    if (p_stGlobals->p_stCurrentTexture->ulTextureCaps
        & (GLI_C_lAlphaTexture | GLI_C_lNZFilteredTexture | GLI_C_lAddTransparencyTexture | GLI_C_lAlphaTest)) {
        if (p_stGlobals->p_stCurrentTexture->ulTextureCaps & GLI_C_lAddTransparencyTexture) {
            if (GLI_g_TextureStageColorOp != GLI_C_ucAddTransparency) {
                grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ZERO);
                guColorCombineFunction(GR_COLORCOMBINE_TEXTURE_TIMES_ALPHA);
                grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED,
                               GR_COMBINE_OTHER_TEXTURE, FXFALSE);
                GLI_g_TextureStageColorOp = GLI_C_ucAddTransparency;
            }

            if (GLI_g_FogEnableState != 0) {
                grFogMode(GR_FOG_DISABLE);
                GLI_g_FogEnableState = 0;
            }
        } else if (GLI_g_TextureStageColorOp != GLI_C_ucModulateAlpha) {
            grAlphaBlendFunction(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE, GR_BLEND_ZERO);
            guColorCombineFunction(GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB);
            grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED,
                           GR_COMBINE_OTHER_TEXTURE, FXFALSE);
            GLI_g_TextureStageColorOp = GLI_C_ucModulateAlpha;
        }
    } else if (GLI_g_TextureStageColorOp != GLI_C_ucTransparent) {
        grAlphaBlendFunction(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE, GR_BLEND_ZERO);
        grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_ITERATED,
                       GR_COMBINE_OTHER_ITERATED, FXFALSE);
        guColorCombineFunction(GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB);
        GLI_g_TextureStageColorOp = GLI_C_ucTransparent;
    }

    if (p_stGlobals->p_stCurrentTexture->ulTextureCaps & GLI_C_lNZTexture) {
        grChromakeyMode(GR_CHROMAKEY_ENABLE);

        grChromakeyValue((p_stGlobals->p_stCurrentTexture->ulChromakeyColorRGBA & 0xF8FCF8)
                         | (((p_stGlobals->p_stCurrentTexture->ulChromakeyColorRGBA >> 1 & 0x6000)
                             | (p_stGlobals->p_stCurrentTexture->ulChromakeyColorRGBA & 0xE000E0)) >> 5));
    } else {
        grChromakeyMode(GR_CHROMAKEY_DISABLE);
    }

    ucCyclingMode = p_stGlobals->p_stCurrentTexture->ucCyclingMode & 3;
    if (ucCyclingMode != GLI_g_a_ucTMUClampMode[GLI_g_xCurrentTMU]) {
        GLI_g_a_ucTMUClampMode[GLI_g_xCurrentTMU] = ucCyclingMode;
        switch (ucCyclingMode) {
        case 0:
            grTexClampMode(GLI_g_xCurrentTMU, GR_TEXTURECLAMP_CLAMP, GR_TEXTURECLAMP_CLAMP);
            break;
        case 3:
            grTexClampMode(GLI_g_xCurrentTMU, GR_TEXTURECLAMP_WRAP, GR_TEXTURECLAMP_WRAP);
            break;
        case 1:
            grTexClampMode(GLI_g_xCurrentTMU, GR_TEXTURECLAMP_CLAMP, GR_TEXTURECLAMP_WRAP);
            break;
        case 2:
            grTexClampMode(GLI_g_xCurrentTMU, GR_TEXTURECLAMP_WRAP, GR_TEXTURECLAMP_CLAMP);
            break;
        }
    }

    if (GLI_g_xCurrentTMU != GLI_g_xCombineTMU) {
        grTexCombineFunction((GLI_g_xCurrentTMU - 1) & 1, GR_TEXTURECOMBINE_OTHER);
        grTexCombineFunction(GLI_g_xCurrentTMU, GR_TEXTURECOMBINE_DECAL);
        GLI_g_xCombineTMU = GLI_g_xCurrentTMU;
    }
    grTexSource(GLI_g_xCurrentTMU, p_stGlide->ulStartAddress, p_stGlide->ulEvenOdd, &p_stGlide->stTexInfo);
}
