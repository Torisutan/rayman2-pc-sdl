#include "GliVd1vf/GliVd1vf_State.h"
#include <string.h>

#define GLI_C_xVertexSnap (-524288.0f)
#define GLI_C_xVertexUnSnap 524288.0f

#define GLI_PIPELINE_ADVANCE_AND_CALL() \
    do { GLI_g_pPipelineCursor++; (*GLI_g_pPipelineCursor)(); } while (0)

void GLI_PL_SnapVertices(void);
void GLI_PL_DrawWiredTriangle(void);
void GLI_PL_DrawTriangle(void);
void GLI_PL_AddTriangleToZList(void);

void GLI_vSnapVertex(GrVertex *p_stVertex)
{
    p_stVertex->x = p_stVertex->x - GLI_C_xVertexSnap;
    p_stVertex->y = p_stVertex->y - GLI_C_xVertexSnap;
}

#define GLI_M_ColorAndUVOfVertex(i) \
    p_ucColor = (unsigned char *)&GLI_g_a_stStagingVertex[i].r; \
    GLI_g_a_stStagingVertex[i].g = (float)p_ucColor[1]; \
    GLI_g_a_stStagingVertex[i].b = (float)p_ucColor[0]; \
    GLI_g_a_stStagingVertex[i].a = (float)p_ucColor[3]; \
    GLI_g_a_stStagingVertex[i].r = (float)p_ucColor[2]; \
    GLI_g_a_stStagingVertex[i].tmuvtx[GLI_g_xCurrentTMU].sow = \
        GLI_g_a_stStagingVertex[i].oow * GLI_g_GliBigGlobals->fMulV * GLI_g_a_stStagingVertex[i].tmuvtx[GLI_g_xCurrentTMU].sow; \
    GLI_g_a_stStagingVertex[i].tmuvtx[GLI_g_xCurrentTMU].tow = \
        GLI_g_a_stStagingVertex[i].oow * GLI_g_GliBigGlobals->fMulU * GLI_g_a_stStagingVertex[i].tmuvtx[GLI_g_xCurrentTMU].tow

#define GLI_M_UnSnapVertices() \
    GLI_g_a_stStagingVertex[0].x -= GLI_C_xVertexUnSnap; \
    GLI_g_a_stStagingVertex[0].y -= GLI_C_xVertexUnSnap; \
    GLI_g_a_stStagingVertex[1].x -= GLI_C_xVertexUnSnap; \
    GLI_g_a_stStagingVertex[1].y -= GLI_C_xVertexUnSnap; \
    GLI_g_a_stStagingVertex[2].x -= GLI_C_xVertexUnSnap; \
    GLI_g_a_stStagingVertex[2].y -= GLI_C_xVertexUnSnap

void GLI_FinalizeSpriteStaging(void)
{
    unsigned char *p_ucColor;

    GLI_vSnapVertex(&GLI_g_a_stStagingVertex[0]);
    GLI_vSnapVertex(&GLI_g_a_stStagingVertex[1]);
    GLI_vSnapVertex(&GLI_g_a_stStagingVertex[2]);
    GLI_vSnapVertex(&GLI_g_a_stStagingVertex[3]);
    GLI_M_UnSnapVertices();
    GLI_g_a_stStagingVertex[3].x -= GLI_C_xVertexUnSnap;
    GLI_g_a_stStagingVertex[3].y -= GLI_C_xVertexUnSnap;
    GLI_M_ColorAndUVOfVertex(0);
    GLI_M_ColorAndUVOfVertex(1);
    GLI_M_ColorAndUVOfVertex(2);
    GLI_M_ColorAndUVOfVertex(3);

    if (GLI_g_GliBigGlobals->lClippingModeMask & 0x8000) {
        GLI_g_GliBigGlobals->lCurrentDrawMask &= ~2;
        if (((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocCursor >
            ((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocBase + GLI_C_lGlideZListeDataSize - 4 * sizeof(GrVertex))
            return;
        memcpy(((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocCursor, GLI_g_a_stStagingVertex, 4 * sizeof(GrVertex));
        GLI_InsertListNode(*(unsigned long *)&GLI_g_a_stStagingVertex[0].oow);
        ((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocCursor += 4 * sizeof(GrVertex);
    } else {
        grDrawTriangle(&GLI_g_a_stStagingVertex[0], &GLI_g_a_stStagingVertex[1], &GLI_g_a_stStagingVertex[2]);
        grDrawTriangle(&GLI_g_a_stStagingVertex[3], &GLI_g_a_stStagingVertex[2], &GLI_g_a_stStagingVertex[0]);
    }
}

void GLI_DrawStagedLine(void)
{
    unsigned char *p_ucColor;

    GLI_vSnapVertex(&GLI_g_a_stStagingVertex[0]);
    GLI_vSnapVertex(&GLI_g_a_stStagingVertex[1]);
    GLI_g_a_stStagingVertex[0].x -= GLI_C_xVertexUnSnap;
    GLI_g_a_stStagingVertex[0].y -= GLI_C_xVertexUnSnap;
    GLI_g_a_stStagingVertex[1].x -= GLI_C_xVertexUnSnap;
    GLI_g_a_stStagingVertex[1].y -= GLI_C_xVertexUnSnap;
    GLI_M_ColorAndUVOfVertex(0);
    GLI_M_ColorAndUVOfVertex(1);
    grDrawLine(&GLI_g_a_stStagingVertex[0], &GLI_g_a_stStagingVertex[1]);
}

void GLI_vDrawTriangle(GrVertex *p_stVertex)
{
    grDrawTriangle(p_stVertex, p_stVertex + 1, p_stVertex + 2);
}

void GLI_vDrawQuad(GrVertex *p_stVertex)
{
    grDrawTriangle(p_stVertex, p_stVertex + 1, p_stVertex + 2);
    grDrawTriangle(p_stVertex + 3, p_stVertex + 2, p_stVertex);
}

void GLI_vAppendTriangleTerminals(void)
{
    GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_SnapVertices;
    GLI_g_PipelineBitmask |= 0x20000000;
    if (GLI_g_GliBigGlobals->lClippingModeMask & 0x8000) {
        GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PL_AddTriangleToZList;
        GLI_g_PipelineCount++;
        GLI_g_PipelineBitmask |= 0x4000000;
    } else if (!(GLI_g_GliBigGlobals->lCurrentDrawMask & 4)) {
        GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PL_DrawWiredTriangle;
        GLI_g_PipelineCount++;
        GLI_g_PipelineBitmask |= 0x8000000;
    } else {
        GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PL_DrawTriangle;
        GLI_g_PipelineCount++;
        GLI_g_PipelineBitmask |= 0x10000000;
    }
}

void GLI_PL_DrawTriangle(void)
{
    unsigned char *p_ucColor;

    GLI_M_UnSnapVertices();
    GLI_M_ColorAndUVOfVertex(0);
    GLI_M_ColorAndUVOfVertex(1);
    GLI_M_ColorAndUVOfVertex(2);
    grDrawTriangle(&GLI_g_a_stStagingVertex[0], &GLI_g_a_stStagingVertex[1], &GLI_g_a_stStagingVertex[2]);
}

void GLI_PL_DrawWiredTriangle(void)
{
    unsigned char *p_ucColor;

    GLI_M_UnSnapVertices();
    GLI_M_ColorAndUVOfVertex(0);
    GLI_M_ColorAndUVOfVertex(1);
    GLI_M_ColorAndUVOfVertex(2);
    grDrawLine(&GLI_g_a_stStagingVertex[0], &GLI_g_a_stStagingVertex[1]);
    grDrawLine(&GLI_g_a_stStagingVertex[1], &GLI_g_a_stStagingVertex[2]);
    grDrawLine(&GLI_g_a_stStagingVertex[0], &GLI_g_a_stStagingVertex[2]);
}

void GLI_PL_SnapVertices(void)
{
    GLI_g_a_stStagingVertex[0].x -= GLI_C_xVertexSnap;
    GLI_g_a_stStagingVertex[0].y -= GLI_C_xVertexSnap;
    GLI_g_a_stStagingVertex[1].x -= GLI_C_xVertexSnap;
    GLI_g_a_stStagingVertex[1].y -= GLI_C_xVertexSnap;
    GLI_g_a_stStagingVertex[2].x -= GLI_C_xVertexSnap;
    GLI_g_a_stStagingVertex[2].y -= GLI_C_xVertexSnap;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_AddTriangleToZList(void)
{
    unsigned char *p_ucColor;
    unsigned long ulKey;

    if (((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocCursor >
        ((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocBase + GLI_C_lGlideZListeDataSize - 3 * sizeof(GrVertex))
        return;
    GLI_M_UnSnapVertices();
    GLI_M_ColorAndUVOfVertex(0);
    GLI_M_ColorAndUVOfVertex(1);
    GLI_M_ColorAndUVOfVertex(2);
    memcpy(((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocCursor, GLI_g_a_stStagingVertex, 3 * sizeof(GrVertex));

    ulKey = *(unsigned long *)&GLI_g_a_stStagingVertex[0].oow;
    if (ulKey >= *(unsigned long *)&GLI_g_a_stStagingVertex[1].oow)
        ulKey = *(unsigned long *)&GLI_g_a_stStagingVertex[1].oow;
    if (ulKey > *(unsigned long *)&GLI_g_a_stStagingVertex[2].oow)
        ulKey = *(unsigned long *)&GLI_g_a_stStagingVertex[2].oow;
    GLI_InsertListNode(ulKey);

    ((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)->p_ucAllocCursor += 3 * sizeof(GrVertex);
}
