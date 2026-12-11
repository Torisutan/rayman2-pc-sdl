#include "GliVd1vf/GliVd1vf_State.h"

#define GLI_C_xLineXMax 640.0f
#define GLI_C_xLineYMax 480.0f

__declspec(dllexport) void __cdecl GLI_DRV_vSendSingleLineToClip(void *param_1, void *param_2, void *param_3, void *param_4, void *param_5, void *param_6, long param_7, void *param_8)
{
    GLI_tdstAligned3DVector *p_stVertex1 = (GLI_tdstAligned3DVector *)param_2;
    GLI_tdstAligned2DVector *p_st2DVertex1 = (GLI_tdstAligned2DVector *)param_3;
    GLI_tdstAligned3DVector *p_stVertex2 = (GLI_tdstAligned3DVector *)param_4;
    GLI_tdstAligned2DVector *p_st2DVertex2 = (GLI_tdstAligned2DVector *)param_5;

    if (p_st2DVertex1->xX < 0.0f || p_st2DVertex1->xY < 0.0f ||
        p_st2DVertex1->xX > GLI_C_xLineXMax || p_st2DVertex1->xY > GLI_C_xLineYMax)
        return;
    if (p_st2DVertex2->xX < 0.0f || p_st2DVertex2->xY < 0.0f ||
        p_st2DVertex2->xX > GLI_C_xLineXMax || p_st2DVertex2->xY > GLI_C_xLineYMax)
        return;

    GLI_g_a_stStagingVertex[0].x = p_st2DVertex1->xX;
    GLI_g_a_stStagingVertex[0].y = p_st2DVertex1->xY;
    GLI_g_a_stStagingVertex[1].x = p_st2DVertex2->xX;
    GLI_g_a_stStagingVertex[1].y = p_st2DVertex2->xY;
    GLI_g_a_stStagingVertex[0].oow = p_stVertex1->xZ;
    GLI_g_a_stStagingVertex[1].oow = p_stVertex2->xZ;
    *(unsigned long *)&GLI_g_a_stStagingVertex[0].r = p_st2DVertex1->ulPackedColor;
    *(unsigned long *)&GLI_g_a_stStagingVertex[1].r = p_st2DVertex2->ulPackedColor;

    GLI_ResetStagingCursor();
    GLI_DrawStagedLine();
    GLI_FlushStagedPrimitives();
}
