#include "GliVd1vf/GliVd1vf_State.h"
#include "GLI/light.h"

void GLI_vComputeFogTable(tdstFogParams *p_stFog)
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
