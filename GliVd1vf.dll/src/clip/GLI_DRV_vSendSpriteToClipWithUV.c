#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/GLI_types.h"

#define M_lBits(xFloat) (*(long *)&(xFloat))

__declspec(dllexport) void __cdecl GLI_DRV_vSendSpriteToClipWithUV(float *param_1, float *param_2, float param_3, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    GLI_tdstAligned2DVector *p_stCorner = (GLI_tdstAligned2DVector *)param_1;
    GLI_tdst2DUVValues *p_stUV = (GLI_tdst2DUVValues *)param_2;
    GLI_tdstTexture *p_stTexture;

    GLI_ResetStagingCursor();
    GLI_g_a_stStagingVertex[0].x = p_stCorner[0].xX;
    GLI_g_a_stStagingVertex[0].y = p_stCorner[0].xY;
    GLI_g_a_stStagingVertex[1].x = p_stCorner[1].xX;
    GLI_g_a_stStagingVertex[1].y = p_stCorner[1].xY;
    GLI_g_a_stStagingVertex[2].x = p_stCorner[2].xX;
    GLI_g_a_stStagingVertex[2].y = p_stCorner[2].xY;
    GLI_g_a_stStagingVertex[3].x = p_stCorner[3].xX;
    GLI_g_a_stStagingVertex[3].y = p_stCorner[3].xY;
    GLI_g_a_stStagingVertex[0].oow = param_3;
    GLI_g_a_stStagingVertex[1].oow = param_3;
    GLI_g_a_stStagingVertex[2].oow = param_3;
    GLI_g_a_stStagingVertex[3].oow = param_3;

    M_lBits(GLI_g_a_stStagingVertex[0].r) = p_stGlobals->ulColorInitForSprite;
    M_lBits(GLI_g_a_stStagingVertex[1].r) = p_stGlobals->ulColorInitForSprite;
    M_lBits(GLI_g_a_stStagingVertex[2].r) = p_stGlobals->ulColorInitForSprite;
    M_lBits(GLI_g_a_stStagingVertex[3].r) = p_stGlobals->ulColorInitForSprite;

    if (p_stCorner[0].xY < 0.0f || p_stCorner[1].xY < 0.0f || p_stCorner[2].xY < 0.0f || p_stCorner[3].xY < 0.0f)
        return;
    if (p_stCorner[0].xY > GLI_g_GliBigGlobals->fYMaxClipping || p_stCorner[1].xY > GLI_g_GliBigGlobals->fYMaxClipping ||
        p_stCorner[2].xY > GLI_g_GliBigGlobals->fYMaxClipping || p_stCorner[3].xY > GLI_g_GliBigGlobals->fYMaxClipping)
        return;

    p_stTexture = p_stGlobals->p_stCurrentTexture;
    if (p_stTexture->lIncrementIsEnable) {
        float xAddU = p_stTexture->xAddU;
        float xAddV = p_stTexture->xAddV;

        GLI_g_a_stStagingVertex[2].tmuvtx[GLI_g_xCurrentTMU].sow = p_stUV[2].xU + xAddU;
        GLI_g_a_stStagingVertex[2].tmuvtx[GLI_g_xCurrentTMU].tow = p_stUV[2].xV + xAddV;
        GLI_g_a_stStagingVertex[3].tmuvtx[GLI_g_xCurrentTMU].sow = p_stUV[3].xU + xAddU;
        GLI_g_a_stStagingVertex[3].tmuvtx[GLI_g_xCurrentTMU].tow = p_stUV[3].xV + xAddV;
        GLI_g_a_stStagingVertex[0].tmuvtx[GLI_g_xCurrentTMU].sow = p_stUV[0].xU + xAddU;
        GLI_g_a_stStagingVertex[0].tmuvtx[GLI_g_xCurrentTMU].tow = p_stUV[0].xV + xAddV;
        GLI_g_a_stStagingVertex[1].tmuvtx[GLI_g_xCurrentTMU].sow = p_stUV[1].xU + xAddU;
        GLI_g_a_stStagingVertex[1].tmuvtx[GLI_g_xCurrentTMU].tow = p_stUV[1].xV + xAddV;
    } else {
        GLI_g_a_stStagingVertex[2].tmuvtx[GLI_g_xCurrentTMU].sow = p_stUV[2].xU;
        GLI_g_a_stStagingVertex[2].tmuvtx[GLI_g_xCurrentTMU].tow = p_stUV[2].xV;
        GLI_g_a_stStagingVertex[3].tmuvtx[GLI_g_xCurrentTMU].sow = p_stUV[3].xU;
        GLI_g_a_stStagingVertex[3].tmuvtx[GLI_g_xCurrentTMU].tow = p_stUV[3].xV;
        GLI_g_a_stStagingVertex[0].tmuvtx[GLI_g_xCurrentTMU].sow = p_stUV[0].xU;
        GLI_g_a_stStagingVertex[0].tmuvtx[GLI_g_xCurrentTMU].tow = p_stUV[0].xV;
        GLI_g_a_stStagingVertex[1].tmuvtx[GLI_g_xCurrentTMU].sow = p_stUV[1].xU;
        GLI_g_a_stStagingVertex[1].tmuvtx[GLI_g_xCurrentTMU].tow = p_stUV[1].xV;
    }
    GLI_FinalizeSpriteStaging();
    GLI_FlushStagedPrimitives();
}
