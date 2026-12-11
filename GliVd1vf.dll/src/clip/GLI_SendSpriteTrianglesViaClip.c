#include "GliVd1vf/GliVd1vf_State.h"

void __cdecl GLI_SendSpriteTrianglesViaClip(unsigned int *param_1, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    GLI_tdstAligned2DVector *p_stCorner = (GLI_tdstAligned2DVector *)param_1;
    short a_sIndex[6];
    GLI_tdst2DUVValues a_stUV[3];

    a_sIndex[0] = 0;
    a_sIndex[1] = 1;
    a_sIndex[2] = 2;
    a_sIndex[3] = 3;
    a_sIndex[4] = 2;
    a_sIndex[5] = 0;
    p_stGlobals->lCurrentDrawMask |= 2;

    GLI_ResetClipPipeline();
    if (GLI_g_GliBigGlobals->xFogIsOn != 0) {

        GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PL_Next;
        GLI_g_PipelineCount++;
    }
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_BackfaceCull;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XYGate;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_ZNearClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XMaxClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XMinClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YMinClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YMaxClip;
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_CopyUV;
    GLI_vAppendTriangleTerminals();
    GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PipelineTerminal;
    GLI_g_PipelineCount++;
    GLI_ResetStagingCursor();

    GLI_g_a_stStagingVertex[0].x = p_stCorner[0].xX;
    GLI_g_a_stStagingVertex[0].y = p_stCorner[0].xY;
    GLI_g_a_stStagingVertex[0].oow = p_stCorner[0].xOoZ;
    GLI_g_a_stStagingVertex[1].x = p_stCorner[1].xX;
    GLI_g_a_stStagingVertex[1].y = p_stCorner[1].xY;
    GLI_g_a_stStagingVertex[1].oow = p_stCorner[1].xOoZ;
    GLI_g_a_stStagingVertex[2].x = p_stCorner[2].xX;
    GLI_g_a_stStagingVertex[2].y = p_stCorner[2].xY;
    GLI_g_a_stStagingVertex[2].oow = p_stCorner[2].xOoZ;

    *(unsigned long *)&GLI_g_a_stStagingVertex[0].r = p_stGlobals->ulColorInitForSprite;
    *(unsigned long *)&GLI_g_a_stStagingVertex[1].r = p_stGlobals->ulColorInitForSprite;
    *(unsigned long *)&GLI_g_a_stStagingVertex[2].r = p_stGlobals->ulColorInitForSprite;
    GLI_g_pUVSrc[0] = &a_stUV[0].xU;
    GLI_g_pUVSrc[1] = &a_stUV[1].xU;
    GLI_g_pUVSrc[2] = &a_stUV[2].xU;
    a_stUV[0].xU = 1.0f;
    a_stUV[0].xV = 1.0f;
    a_stUV[1].xU = 0.0f;
    a_stUV[1].xV = 1.0f;
    a_stUV[2].xU = 0.0f;
    a_stUV[2].xV = 0.0f;
    GLI_g_pIndexArray = a_sIndex;
    GLI_g_pPipelineCursor = &GLI_g_PipelineLabels[0];
    (*GLI_g_PipelineLabels[0])();

    GLI_g_a_stStagingVertex[0].x = p_stCorner[3].xX;
    GLI_g_a_stStagingVertex[0].y = p_stCorner[3].xY;
    GLI_g_a_stStagingVertex[0].oow = p_stCorner[3].xOoZ;
    GLI_g_a_stStagingVertex[1].x = p_stCorner[2].xX;
    GLI_g_a_stStagingVertex[1].y = p_stCorner[2].xY;
    GLI_g_a_stStagingVertex[1].oow = p_stCorner[2].xOoZ;
    GLI_g_a_stStagingVertex[2].x = p_stCorner[0].xX;
    GLI_g_a_stStagingVertex[2].y = p_stCorner[0].xY;
    GLI_g_a_stStagingVertex[2].oow = p_stCorner[0].xOoZ;
    *(unsigned long *)&GLI_g_a_stStagingVertex[0].r = p_stGlobals->ulColorInitForSprite;
    *(unsigned long *)&GLI_g_a_stStagingVertex[1].r = p_stGlobals->ulColorInitForSprite;
    *(unsigned long *)&GLI_g_a_stStagingVertex[2].r = p_stGlobals->ulColorInitForSprite;
    GLI_g_pUVSrc[0] = &a_stUV[0].xU;
    GLI_g_pUVSrc[1] = &a_stUV[1].xU;
    GLI_g_pUVSrc[2] = &a_stUV[2].xU;
    a_stUV[0].xU = 1.0f;
    a_stUV[0].xV = 0.0f;
    a_stUV[1].xU = 0.0f;
    a_stUV[1].xV = 0.0f;
    a_stUV[2].xU = 1.0f;
    a_stUV[2].xV = 1.0f;
    GLI_g_pIndexArray += 3;
    GLI_g_pPipelineCursor = &GLI_g_PipelineLabels[0];
    (*GLI_g_PipelineLabels[0])();

    GLI_FlushStagedPrimitives();
}
