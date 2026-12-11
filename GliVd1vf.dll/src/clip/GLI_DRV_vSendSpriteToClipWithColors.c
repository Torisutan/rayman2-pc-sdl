#include "GliVd1vf/GliVd1vf_State.h"

#define GLI_C_xSpriteXMax 640.0f
#define GLI_C_xSpriteYMax 480.0f

#define M_lBits(xFloat) (*(long *)&(xFloat))

__declspec(dllexport) void __cdecl GLI_DRV_vSendSpriteToClipWithColors(float *param_1, unsigned int *param_2, float param_3, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    GLI_tdstAligned2DVector *p_stCorner = (GLI_tdstAligned2DVector *)param_1;
    unsigned long *p_ulColor = (unsigned long *)param_2;
    float xURight, xULeft, xVTop, xVBottom;

    if (GLI_g_GliBigGlobals->xWaterPlaneDistance) {
        GLI_SendSpriteTrianglesViaClip((unsigned int *)param_1, p_stGlobals);
        return;
    }

    GLI_ResetStagingCursor();
    if (p_stCorner[0].xY == p_stCorner[1].xY) {

        GLI_SnapshotClipWindow();
        if (M_lBits(p_stCorner[0].xY) > M_lBits(GLI_g_ClipYMin)) return;
        if (M_lBits(p_stCorner[2].xY) < M_lBits(GLI_g_ClipYMax)) return;
        if (M_lBits(p_stCorner[0].xX) < M_lBits(GLI_g_ClipXMin)) return;
        if (M_lBits(p_stCorner[1].xX) > M_lBits(GLI_g_ClipXMax)) return;

        if (M_lBits(p_stCorner[0].xX) > M_lBits(GLI_g_ClipXMax)) {
            xURight = (GLI_g_GliBigGlobals->fXMaxClipping - p_stCorner[1].xX) / (p_stCorner[0].xX - p_stCorner[1].xX);
            p_stCorner[0].xX = p_stCorner[3].xX = GLI_g_GliBigGlobals->fXMaxClipping;
        } else
            xURight = 1.0f;
        if (M_lBits(p_stCorner[1].xX) < M_lBits(GLI_g_ClipXMin)) {
            xULeft = ((GLI_g_GliBigGlobals->fXMinClipping - p_stCorner[1].xX) * xURight) / (p_stCorner[0].xX - p_stCorner[1].xX);
            p_stCorner[1].xX = p_stCorner[2].xX = GLI_g_GliBigGlobals->fXMinClipping;
        } else
            xULeft = 0.0f;
        if (M_lBits(p_stCorner[0].xY) < M_lBits(GLI_g_ClipYMax)) {
            xVTop = (GLI_g_GliBigGlobals->fYMinClipping - p_stCorner[2].xY) / (p_stCorner[0].xY - p_stCorner[2].xY);
            p_stCorner[0].xY = p_stCorner[1].xY = GLI_g_GliBigGlobals->fYMinClipping;
        } else
            xVTop = 1.0f;
        if (M_lBits(p_stCorner[2].xY) > M_lBits(GLI_g_ClipYMin)) {
            xVBottom = ((GLI_g_GliBigGlobals->fYMaxClipping - p_stCorner[2].xY) * xVTop) / (p_stCorner[0].xY - p_stCorner[2].xY);
            p_stCorner[2].xY = p_stCorner[3].xY = GLI_g_GliBigGlobals->fYMaxClipping;
        } else
            xVBottom = 0.0f;
    } else {

        if (p_stCorner[0].xY < 0.0f || p_stCorner[1].xY < 0.0f || p_stCorner[2].xY < 0.0f || p_stCorner[3].xY < 0.0f)
            return;
        if (p_stCorner[0].xX < 0.0f || p_stCorner[1].xX < 0.0f || p_stCorner[2].xX < 0.0f || p_stCorner[3].xX < 0.0f)
            return;
        if (p_stCorner[0].xY > GLI_C_xSpriteYMax || p_stCorner[1].xY > GLI_C_xSpriteYMax ||
            p_stCorner[2].xY > GLI_C_xSpriteYMax || p_stCorner[3].xY > GLI_C_xSpriteYMax)
            return;
        if (p_stCorner[0].xX > GLI_C_xSpriteXMax || p_stCorner[1].xX > GLI_C_xSpriteXMax ||
            p_stCorner[2].xX > GLI_C_xSpriteXMax || p_stCorner[3].xX > GLI_C_xSpriteXMax)
            return;
        xVBottom = 0.0f;
        xULeft = 0.0f;
        xURight = 1.0f;
        xVTop = 1.0f;
    }

    GLI_g_a_stStagingVertex[0].x = p_stCorner[0].xX;
    GLI_g_a_stStagingVertex[0].y = p_stCorner[0].xY;
    GLI_g_a_stStagingVertex[0].oow = param_3;
    M_lBits(GLI_g_a_stStagingVertex[0].r) = *p_ulColor++;
    GLI_g_a_stStagingVertex[1].x = p_stCorner[1].xX;
    GLI_g_a_stStagingVertex[1].y = p_stCorner[1].xY;
    GLI_g_a_stStagingVertex[1].oow = param_3;
    M_lBits(GLI_g_a_stStagingVertex[1].r) = *p_ulColor++;
    GLI_g_a_stStagingVertex[2].x = p_stCorner[2].xX;
    GLI_g_a_stStagingVertex[2].y = p_stCorner[2].xY;
    GLI_g_a_stStagingVertex[2].oow = param_3;
    M_lBits(GLI_g_a_stStagingVertex[2].r) = *p_ulColor;
    GLI_g_a_stStagingVertex[3].x = p_stCorner[3].xX;
    GLI_g_a_stStagingVertex[3].y = p_stCorner[3].xY;
    GLI_g_a_stStagingVertex[3].oow = param_3;
    M_lBits(GLI_g_a_stStagingVertex[3].r) = p_ulColor[1];
    GLI_g_a_stStagingVertex[0].tmuvtx[GLI_g_xCurrentTMU].sow = xURight;
    GLI_g_a_stStagingVertex[0].tmuvtx[GLI_g_xCurrentTMU].tow = xVTop;
    GLI_g_a_stStagingVertex[1].tmuvtx[GLI_g_xCurrentTMU].sow = xULeft;
    GLI_g_a_stStagingVertex[1].tmuvtx[GLI_g_xCurrentTMU].tow = xVTop;
    GLI_g_a_stStagingVertex[2].tmuvtx[GLI_g_xCurrentTMU].sow = xULeft;
    GLI_g_a_stStagingVertex[2].tmuvtx[GLI_g_xCurrentTMU].tow = xVBottom;
    GLI_g_a_stStagingVertex[3].tmuvtx[GLI_g_xCurrentTMU].sow = xURight;
    GLI_g_a_stStagingVertex[3].tmuvtx[GLI_g_xCurrentTMU].tow = xVBottom;
    GLI_FinalizeSpriteStaging();
    GLI_FlushStagedPrimitives();
}
