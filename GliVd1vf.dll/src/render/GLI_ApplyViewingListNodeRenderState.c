#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/GLI_types.h"

void GLI_ApplyViewingListNodeRenderState(GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    GLI_tdstGlideTexture *p_stGlide;
    unsigned char ucCyclingMode;

    if (p_stGlobals->lCurrentDrawMask & 0x40000000)
        GLI_EnsureZFuncLess();
    else
        GLI_EnsureZFuncAlways();

    if (GLI_g_GliBigGlobals->xFogIsOn == 1) {
        if (GLI_g_GliBigGlobals->p_stLastComputedFog != GLI_g_GliBigGlobals->p_stActiveFog) {
            GLI_vComputeFogTable(GLI_g_GliBigGlobals->p_stActiveFog);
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
        unsigned long ulKey;

        grChromakeyMode(GR_CHROMAKEY_ENABLE);
        ulKey = p_stGlobals->p_stCurrentTexture->ulChromakeyColorRGBA;

        grChromakeyValue((ulKey & 0xF8FCF8) | (((ulKey >> 1 & 0x6000) | (ulKey & 0xE000E0)) >> 5));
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
        case 1:
            grTexClampMode(GLI_g_xCurrentTMU, GR_TEXTURECLAMP_CLAMP, GR_TEXTURECLAMP_WRAP);
            break;
        case 2:
            grTexClampMode(GLI_g_xCurrentTMU, GR_TEXTURECLAMP_WRAP, GR_TEXTURECLAMP_CLAMP);
            break;
        case 3:
            grTexClampMode(GLI_g_xCurrentTMU, GR_TEXTURECLAMP_WRAP, GR_TEXTURECLAMP_WRAP);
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
