#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/GLI_types.h"
#include "GLI/light.h"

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
        GLI_EnsureZFuncLess();
    else
        GLI_EnsureZFuncAlways();

    if (p_stGlobaleMT->p_stCurrentTexture != NULL && p_stGlobaleMT->p_stCurrentTexture->bIsAvailable)
        bTexture = TRUE;
    else
        bTexture = FALSE;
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

    if (!bTexture) {
        if (GLI_g_TextureStageColorOp != GLI_C_ucNoTexture) {
            grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
            grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_CONSTANT,
                           GR_COMBINE_OTHER_TEXTURE, FXFALSE);
            grAlphaTestFunction(GR_CMP_ALWAYS);
            guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
            GLI_g_TextureStageColorOp = GLI_C_ucNoTexture;
        }
        return;
    }

    if (p_stGlobaleMT->p_stCurrentTexture->ulTextureCaps & GLI_C_lAlphaTest) {
        if (GLI_g_TextureStageColorOp != GLI_C_ucAlphaTest) {
            if (GLI_g_TextureStageColorOp == GLI_C_ucModulateAlpha)
                GLI_SetBeginSceneOpaqueTextureState();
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
                GLI_SetBeginSceneOpaqueTextureState();
            grAlphaTestFunction(GR_CMP_ALWAYS);
            guColorCombineFunction(GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB);
            GLI_g_TextureStageColorOp = GLI_C_ucOpaque;
        }
    }

    if (p_stGlobaleMT->p_stCurrentTexture->ulTextureCaps & GLI_C_lNZTexture) {
        unsigned long ulKey = p_stGlobaleMT->p_stCurrentTexture->ulChromakeyColorRGBA;

        grChromakeyMode(GR_CHROMAKEY_ENABLE);

        grChromakeyValue((ulKey & 0xF8FCF8) | (((ulKey >> 1 & 0x6000) | (ulKey & 0xE000E0)) >> 5));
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
    if (p_stGlobaleMT->p_stCurrentTexture->ulTextureCaps & GLI_C_lPaletteTexture)
        grTexDownloadTable(GLI_g_xCurrentTMU, GR_TEXTABLE_PALETTE, p_stGlobaleMT->p_stCurrentTexture->p_vColorTable);
}
