#include "GliVd1vf/GliVd1vf_State.h"
#include <string.h>

__declspec(dllexport) void __cdecl GLI_DRV_vAddBlackPolygon(long lLeft, long lTop, long lRight, long lBottom)
{
    GrVertex *p_stVertex;

    p_stVertex = &GLI_g_a_stBlackPolygonVertices[GLI_g_BlackPolygonVertexCount];
    memset(p_stVertex, 0, 4 * sizeof(GrVertex));
    GLI_g_BlackPolygonVertexCount += 4;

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

    if (GLI_g_BlackPolygonVertexCount == 0)
        return;
    p_stLast = &GLI_g_a_stBlackPolygonVertices[GLI_g_BlackPolygonVertexCount];
    grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_ITERATED,
                   GR_COMBINE_OTHER_ITERATED, FXFALSE);
    grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
    guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
    grFogMode(GR_FOG_DISABLE);
    GLI_g_FogEnableState = GR_FOG_DISABLE;
    for (p_stVertex = GLI_g_a_stBlackPolygonVertices; p_stVertex < p_stLast; p_stVertex += 4) {
        grDrawTriangle(p_stVertex, p_stVertex + 1, p_stVertex + 2);
        grDrawTriangle(p_stVertex + 2, p_stVertex + 3, p_stVertex);
    }
}
