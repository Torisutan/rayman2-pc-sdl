#include "GliVd1vf/GliVd1vf_State.h"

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
