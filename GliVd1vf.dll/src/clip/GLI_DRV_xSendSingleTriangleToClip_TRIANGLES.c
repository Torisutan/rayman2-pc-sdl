#include "GliVd1vf/GliVd1vf_State.h"

__declspec(dllexport) void __cdecl GLI_DRV_xSendSingleTriangleToClip_TRIANGLES(void *pVertices, void *pUVSrc, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    GLI_tdstAligned2DVector *p_stVertex = (GLI_tdstAligned2DVector *)pVertices;
    GLI_tdst2DUVValues *p_stUV = (GLI_tdst2DUVValues *)pUVSrc;
    short a_sIndex[3];

    a_sIndex[0] = 0;
    a_sIndex[1] = 1;
    a_sIndex[2] = 2;
    p_stGlobaleMT->lCurrentDrawMask |= 2;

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

    GLI_g_a_stStagingVertex[0].x = p_stVertex[0].xX;
    GLI_g_a_stStagingVertex[0].y = p_stVertex[0].xY;
    GLI_g_a_stStagingVertex[0].oow = p_stVertex[0].xOoZ;
    GLI_g_a_stStagingVertex[1].x = p_stVertex[1].xX;
    GLI_g_a_stStagingVertex[1].y = p_stVertex[1].xY;
    GLI_g_a_stStagingVertex[1].oow = p_stVertex[1].xOoZ;
    GLI_g_a_stStagingVertex[2].x = p_stVertex[2].xX;
    GLI_g_a_stStagingVertex[2].y = p_stVertex[2].xY;
    GLI_g_a_stStagingVertex[2].oow = p_stVertex[2].xOoZ;

    *(unsigned long *)&GLI_g_a_stStagingVertex[0].r =
    *(unsigned long *)&GLI_g_a_stStagingVertex[1].r =
    *(unsigned long *)&GLI_g_a_stStagingVertex[2].r = 0xFFFFFFFF;
    GLI_g_pUVSrc[0] = &p_stUV[0].xU;
    GLI_g_pUVSrc[1] = &p_stUV[1].xU;
    GLI_g_pUVSrc[2] = &p_stUV[2].xU;
    GLI_g_pIndexArray = a_sIndex;
    GLI_g_pPipelineCursor = &GLI_g_PipelineLabels[0];
    (*GLI_g_PipelineLabels[0])();

    GLI_FlushStagedPrimitives();
}
