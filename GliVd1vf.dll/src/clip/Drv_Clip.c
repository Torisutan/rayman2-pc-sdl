#include <string.h>
#include "GLI/send.h"
#include "GLI/VisuSet.h"
#include "GLI/light.h"
#include "GLI/Material.h"
#include "GEO.h"
#include "GLI.h"
#include "GLI/Camera.h"
#include "GliVd1vf/GliVd1vf_State.h"

float GLI_g_ClipXMin = 0.0f;                                /* 0x1000b660 */
DWORD GLI_g_PipelineCount = 0;                              /* 0x1000b664 */
GLI_PipelineLabel GLI_g_PipelineLabels[GLI_PIPELINE_LABEL_MAX] = { NULL };  /* 0x1000b670 */
float GLI_g_VertexStride = 0.0f;                            /* 0x1000b6c0 */
short *GLI_g_pAltIndexArray = NULL;                         /* 0x1000b6c4 */
float GLI_g_ClipXMax = 0.0f;                                /* 0x1000b6c8 */
float *GLI_g_pUVSrc[3] = { NULL, NULL, NULL };              /* 0x1000b6d0 */
float GLI_g_UVScrollU = 0.0f;                               /* 0x1000b6dc */
float GLI_g_UVScrollV = 0.0f;                               /* 0x1000b6e0 */
float GLI_g_ClipYMin = 0.0f;                                /* 0x1000b6e4 */
GLI_PipelineLabel *GLI_g_pPipelineCursor = NULL;            /* 0x1000b6e8 */
float GLI_g_ClipYMax = 0.0f;                                /* 0x1000b6f0 */
short *GLI_g_pIndexArray = NULL;                            /* 0x1000b6f4 */
float GLI_g_ClipYGate = 0.0f;                               /* 0x1000b6f8 */
float GLI_g_ClipXGate = 0.0f;                               /* 0x1000b6fc */
void *GLI_g_pElementBlock = NULL;                           /* 0x1000b700 */
GrChipID_t GLI_g_xCurrentTMU = 0;                           /* 0x1000b704 */

DWORD GLI_g_PipelineBitmask;                                /* 0x1020bef8 */
GrVertex GLI_g_a_stStagingVertex[GLI_C_lNbStagingVertices]; /* 0x1020bf00 */

#define M_lBits(xFloat) (*(long *)&(xFloat))

#define GLI_PIPELINE_ADVANCE_AND_CALL() \
    do { GLI_g_pPipelineCursor++; (*GLI_g_pPipelineCursor)(); } while (0)

__declspec(dllexport) void __cdecl GLI_DRV_vSetZClip(float zClip, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    p_stGlobaleMT->fZClipping = zClip;
    p_stGlobaleMT->fWClipping = 1.0f / zClip;
}

__declspec(dllexport) void __cdecl GLI_DRV_vSetClipWindow(float x0, float x1, float y0, float y1, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    p_stGlobaleMT->fXMinClipping = x0;
    p_stGlobaleMT->fXMaxClipping = x1;
    p_stGlobaleMT->fYMinClipping = y0;
    p_stGlobaleMT->fYMaxClipping = y1;
}

#define GLI_C_xInterpolationHigh 0.98f
#define GLI_C_xInterpolationLow  0.02f
#define GLI_C_xInterpolationBias (-49152.0f)

#define M_ColorPart(ulBit, lShift, ulMask) \
    ((ulBits & (ulBit)) ? ((ulColor2 >> (lShift)) & (ulMask)) : ((ulColor1 >> (lShift)) & (ulMask)))

unsigned long GLI_InterpolatePackedColor(unsigned long ulColor1, unsigned long ulColor2, float xT)
{
    unsigned long ulBits;
    unsigned long ulColor;

    if (xT >= GLI_C_xInterpolationHigh) return ulColor2;
    if (xT <= GLI_C_xInterpolationLow) return ulColor1;

    xT = xT - GLI_C_xInterpolationBias;
    ulBits = *(unsigned long *)&xT;

    ulColor  = M_ColorPart(0x80, 1, 0x7f7f7f7f);
    ulColor += M_ColorPart(0x40, 2, 0x3f3f3f3f);
    ulColor += M_ColorPart(0x20, 3, 0x1f1f1f1f);
    ulColor += M_ColorPart(0x10, 4, 0x0f0f0f0f);
    ulColor += M_ColorPart(0x08, 5, 0x07070707);
    ulColor += M_ColorPart(0x04, 6, 0x03030303);
    ulColor += M_ColorPart(0x02, 7, 0x01010101);
    return ulColor;
}

void __cdecl GLI_DRV_xClearViewingList(void)
{
    unsigned long i;

    if (M_ZList != NULL) {
        M_ZList->p_ucAllocCursor = M_ZList->p_ucAllocBase;
        M_ZList->p_stNodeCursor = M_ZList->a_stNode;
        for (i = 0; i < GLI_C_lZListeNbSelectors; i++) {
            M_ZList->a_lMinBucket[i] = GLI_C_lZListeNbBuckets;
            M_ZList->a_lMaxBucket[i] = 0;
        }
    }
}

#define GLI_C_ulZListeKeySubtract 0x2c8
#define GLI_C_ulZListeKeyMask     0x0fff

#define M_ZSel  (GLI_g_GliBigGlobals->ulCurrentZTable)

void GLI_InsertListNode(unsigned long ulKey)
{
    unsigned short uwBucket;

    uwBucket = (unsigned short)(((ulKey >> 16) - GLI_C_ulZListeKeySubtract) & GLI_C_ulZListeKeyMask);

    if (M_ZList->a_lMinBucket[M_ZSel] > uwBucket)
        M_ZList->a_lMinBucket[M_ZSel] = uwBucket;
    if (M_ZList->a_lMaxBucket[M_ZSel] < uwBucket)
        M_ZList->a_lMaxBucket[M_ZSel] = uwBucket;

    M_ZList->p_stNodeCursor->p_ucData    = M_ZList->p_ucAllocCursor;
    M_ZList->p_stNodeCursor->p_stTexture = GLI_g_GliBigGlobals->p_stCurrentTexture;
    M_ZList->p_stNodeCursor->hMaterial   = GLI_g_GliBigGlobals->hCurrentMaterial;
    M_ZList->p_stNodeCursor->ulDrawMask  = GLI_g_GliBigGlobals->lCurrentDrawMask & 0xf7ffffff;
    M_ZList->p_stNodeCursor->p_stFog     = GLI_g_GliBigGlobals->p_stActiveFog;

    M_ZList->p_stNodeCursor->p_stNext = M_ZList->a_a_pBucket[M_ZSel][uwBucket];
    M_ZList->a_a_pBucket[M_ZSel][uwBucket] = M_ZList->p_stNodeCursor;

    M_ZList->p_stNodeCursor++;
}

__declspec(dllexport) void __cdecl GLI_DRV_vComputeFogEffect(GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
}

#define GLI_C_xVertexSnap (-524288.0f)
#define GLI_C_xVertexUnSnap 524288.0f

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
    GLI_g_a_stStagingVertex[i].g = (float)((unsigned char *)&GLI_g_a_stStagingVertex[i].r)[1]; \
    GLI_g_a_stStagingVertex[i].b = (float)((unsigned char *)&GLI_g_a_stStagingVertex[i].r)[0]; \
    GLI_g_a_stStagingVertex[i].a = (float)((unsigned char *)&GLI_g_a_stStagingVertex[i].r)[3]; \
    GLI_g_a_stStagingVertex[i].r = (float)((unsigned char *)&GLI_g_a_stStagingVertex[i].r)[2]; \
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

void GLI_DrawQuad(void)
{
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
    GLI_M_UnSnapVertices();
    GLI_M_ColorAndUVOfVertex(0);
    GLI_M_ColorAndUVOfVertex(1);
    GLI_M_ColorAndUVOfVertex(2);
    grDrawTriangle(&GLI_g_a_stStagingVertex[0], &GLI_g_a_stStagingVertex[1], &GLI_g_a_stStagingVertex[2]);
}

void GLI_PL_DrawWiredTriangle(void)
{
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

void GLI_ReComputeClippingMask(void)
{
    GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals = GLI_g_GliBigGlobals;
    unsigned long ulMask;

    GLI_g_ClipXGate = p_stGlobals->fXMaxClipping;
    GLI_g_ClipYGate = p_stGlobals->fYMaxClipping;
    GLI_g_ClipXMin = p_stGlobals->fXMinClipping;
    GLI_g_ClipYMax = p_stGlobals->fYMinClipping;
    GLI_g_ClipXMax = p_stGlobals->fXMaxClipping;
    GLI_g_ClipYMin = p_stGlobals->fYMaxClipping;

    ulMask = p_stGlobals->lClippingModeMask;
    p_stGlobals->lClippingModeMask = ulMask | ((ulMask & 0x0f) << 4);
}

#define GLI_C_xSpriteXMax 640.0f
#define GLI_C_xSpriteYMax 480.0f

__declspec(dllexport) void __cdecl GLI_DRV_vSendSpriteToClip(float *param_1, float param_2, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    GLI_tdstAligned2DVector *p_stCorner = (GLI_tdstAligned2DVector *)param_1;
    float xURight, xULeft, xVTop, xVBottom;

    if (GLI_g_GliBigGlobals->xWaterPlaneDistance) {
        GLI_DRV_xSendSpriteToClip_TRIANGLES((unsigned int *)param_1, p_stGlobals);
        return;
    }

    GLI_BeforeDraw();
    if (p_stCorner[0].xY == p_stCorner[1].xY) {

        GLI_ReComputeClippingMask();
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
    GLI_g_a_stStagingVertex[1].x = p_stCorner[1].xX;
    GLI_g_a_stStagingVertex[1].y = p_stCorner[1].xY;
    GLI_g_a_stStagingVertex[2].x = p_stCorner[2].xX;
    GLI_g_a_stStagingVertex[2].y = p_stCorner[2].xY;
    GLI_g_a_stStagingVertex[3].x = p_stCorner[3].xX;
    GLI_g_a_stStagingVertex[3].y = p_stCorner[3].xY;
    GLI_g_a_stStagingVertex[3].oow = GLI_g_a_stStagingVertex[2].oow =
        GLI_g_a_stStagingVertex[1].oow = GLI_g_a_stStagingVertex[0].oow = param_2;

    M_lBits(GLI_g_a_stStagingVertex[0].r) = p_stGlobals->ulColorInitForSprite;
    M_lBits(GLI_g_a_stStagingVertex[1].r) = p_stGlobals->ulColorInitForSprite;
    M_lBits(GLI_g_a_stStagingVertex[2].r) = p_stGlobals->ulColorInitForSprite;
    M_lBits(GLI_g_a_stStagingVertex[3].r) = p_stGlobals->ulColorInitForSprite;
    GLI_g_a_stStagingVertex[0].tmuvtx[GLI_g_xCurrentTMU].sow = xURight;
    GLI_g_a_stStagingVertex[0].tmuvtx[GLI_g_xCurrentTMU].tow = xVTop;
    GLI_g_a_stStagingVertex[1].tmuvtx[GLI_g_xCurrentTMU].sow = xULeft;
    GLI_g_a_stStagingVertex[1].tmuvtx[GLI_g_xCurrentTMU].tow = xVTop;
    GLI_g_a_stStagingVertex[2].tmuvtx[GLI_g_xCurrentTMU].sow = xULeft;
    GLI_g_a_stStagingVertex[2].tmuvtx[GLI_g_xCurrentTMU].tow = xVBottom;
    GLI_g_a_stStagingVertex[3].tmuvtx[GLI_g_xCurrentTMU].sow = xURight;
    GLI_g_a_stStagingVertex[3].tmuvtx[GLI_g_xCurrentTMU].tow = xVBottom;
    GLI_DrawQuad();
    GLI_AfterDraw();
}

__declspec(dllexport) void __cdecl GLI_DRV_vSendSpriteToClipWithColors(float *param_1, unsigned int *param_2, float param_3, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    GLI_tdstAligned2DVector *p_stCorner = (GLI_tdstAligned2DVector *)param_1;
    unsigned long *p_ulColor = (unsigned long *)param_2;
    float xURight, xULeft, xVTop, xVBottom;

    if (GLI_g_GliBigGlobals->xWaterPlaneDistance) {
        GLI_DRV_xSendSpriteToClip_TRIANGLES((unsigned int *)param_1, p_stGlobals);
        return;
    }

    GLI_BeforeDraw();
    if (p_stCorner[0].xY == p_stCorner[1].xY) {

        GLI_ReComputeClippingMask();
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
    GLI_DrawQuad();
    GLI_AfterDraw();
}

__declspec(dllexport) void __cdecl GLI_DRV_vSendSpriteToClipWithUV(float *param_1, float *param_2, float param_3, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    GLI_tdstAligned2DVector *p_stCorner = (GLI_tdstAligned2DVector *)param_1;
    GLI_tdst2DUVValues *p_stUV = (GLI_tdst2DUVValues *)param_2;
    GLI_tdstTexture *p_stTexture;

    GLI_BeforeDraw();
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
    GLI_DrawQuad();
    GLI_AfterDraw();
}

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

    GLI_BeforeDraw();
    GLI_DrawStagedLine();
    GLI_AfterDraw();
}

#define GLI_C_lViewingListGlobalAlpha 0x43000000

#define M_ZListe ((GLI_tdstZListe *)GLI_g_GliBigGlobals->p_TheZListe)

__declspec(dllexport) void __cdecl GLI_DRV_xSendListToViewport(void *pVpt)
{
    unsigned long ulSelector;
    GLI_tdstZListeNode **p_pBucket, **p_pLastBucket;
    GLI_tdstZListeNode *p_stNode;

    if (GLI_g_GliBigGlobals->p_TheZListe == NULL)
        return;

    GLI_g_GliBigGlobals->lCurrentDrawMask = -1;
    GLI_g_GliBigGlobals->p_stCurrentTexture = NULL;
    GLI_g_SetGlobalAlpha(GLI_C_lViewingListGlobalAlpha);
    GLI_BeforeDraw();
    GLI_fn_vSetRenderParametersBeforeTransparencyFace();

    for (ulSelector = 0; ulSelector < GLI_C_lZListeNbSelectors; ulSelector++) {
        if (M_ZListe->a_lMaxBucket[ulSelector] < M_ZListe->a_lMinBucket[ulSelector])
            continue;
        p_pBucket = M_ZListe->a_a_pBucket[ulSelector];
        p_pLastBucket = p_pBucket + M_ZListe->a_lMaxBucket[ulSelector];
        for (p_pBucket += M_ZListe->a_lMinBucket[ulSelector]; p_pBucket <= p_pLastBucket; p_pBucket++) {
            for (p_stNode = *p_pBucket; p_stNode != NULL; p_stNode = p_stNode->p_stNext) {
                if (GLI_g_GliBigGlobals->p_stCurrentTexture != p_stNode->p_stTexture ||
                    (unsigned int)GLI_g_GliBigGlobals->lCurrentDrawMask != p_stNode->ulDrawMask ||
                    GLI_g_GliBigGlobals->p_stLastComputedFog != p_stNode->p_stFog) {
                    GLI_AfterDraw();
                    GLI_g_GliBigGlobals->lCurrentDrawMask = (long)p_stNode->ulDrawMask;
                    GLI_g_GliBigGlobals->p_stCurrentTexture = p_stNode->p_stTexture;
                    GLI_g_GliBigGlobals->hCurrentMaterial = p_stNode->hMaterial;
                    if (p_stNode->p_stFog != NULL) {
                        GLI_g_GliBigGlobals->xFogIsOn = 1;
                        GLI_g_GliBigGlobals->p_stActiveFog = p_stNode->p_stFog;
                    } else {
                        GLI_g_GliBigGlobals->p_stLastComputedFog = NULL;
                        GLI_g_GliBigGlobals->p_stActiveFog = NULL;
                        GLI_g_GliBigGlobals->xFogIsOn = 0;
                    }
                    GLI_BeforeDraw();
                    GLI_vDoTransparentTextureSelection(GLI_g_GliBigGlobals);
                }

                if (p_stNode->ulDrawMask & 2)
                    GLI_vDrawTriangle((GrVertex *)p_stNode->p_ucData);
                else
                    GLI_vDrawQuad((GrVertex *)p_stNode->p_ucData);
            }
            *p_pBucket = NULL;
        }
    }

    GLI_AfterDraw();
    GLI_DRV_xClearViewingList();
}

#define M_AddLabel(pfnLabel, ulBit) \
    do { \
        GLI_g_PipelineLabels[GLI_g_PipelineCount++] = pfnLabel; \
        ulBitmask |= (ulBit); \
        GLI_g_PipelineBitmask = ulBitmask; \
    } while (0)

__declspec(dllexport) void __cdecl
GLI_DRV_xSendElementTIToClip_TRIANGLES(void *element, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    GEO_tdstElementIndexedTriangles *p_stElement = (GEO_tdstElementIndexedTriangles *)element;
    GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals;
    unsigned long ulBitmask;
    unsigned long ulSelect;
    short xNbFaces;

    GLI_g_pElementBlock = element;
    GLI_ReComputeClippingMask();
    p_stGlobaleMT->lCurrentDrawMask |= 2;
    GLI_g_VertexStride = 10.0f;
    GLI_ResetClipPipeline();

    ulBitmask = GLI_g_PipelineBitmask;
    M_AddLabel(GLI_PL_LoadVertex, 0x2);
    if (!(p_stGlobaleMT->lCurrentDrawMask & 0x400000))
        GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PL_LoadColorsFromCtx;
    else
        GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PL_LoadColorsFromElement;
    GLI_g_PipelineCount++;

    p_stGlobals = GLI_g_GliBigGlobals;

    if (p_stGlobals->xFogIsOn != 0)
        M_AddLabel(GLI_PL_Next, 0x1);
    if (p_stGlobals->lClippingModeMask & 0x100)
        M_AddLabel(GLI_PL_BackfaceCull, 0x8);
    if (!(p_stGlobals->lCurrentDrawMask & 0x100000))
        M_AddLabel(GLI_PL_CulledVertexCheck, 0x10);

    ulSelect = p_stGlobals->lClippingModeMask;
    if (ulSelect & 0xf) {
        if ((ulSelect & 0xf) == 0xf) {
            M_AddLabel(GLI_PL_XYGate, 0x20);
        } else {
            switch (ulSelect & 3) {
            case 0:
                break;
            case 1:
                M_AddLabel(GLI_PL_XSignCheck, 0x40);
                break;
            case 2:
                M_AddLabel(GLI_PL_XGateReject, 0x80);
                break;
            case 3:
                M_AddLabel(GLI_PL_XSignAndGate, 0x100);
                break;
            }
            switch (p_stGlobals->lClippingModeMask & 0xc) {
            case 0:
                break;
            case 4:
                M_AddLabel(GLI_PL_YGateReject2, 0x200);
                break;
            case 8:
                M_AddLabel(GLI_PL_YGateReject, 0x400);
                break;
            case 0xc:
                M_AddLabel(GLI_PL_YSignAndGate, 0x800);
                break;
            }
        }
    }

    if (p_stGlobals->lClippingModeMask & 0x200) {
        if (p_stGlobals->lCurrentDrawMask & 0x100000)
            M_AddLabel(GLI_PL_FlagClipComposite, 0x1000);
        else
            M_AddLabel(GLI_PL_FlagClip, 0x2000);
    }
    if (p_stGlobals->lClippingModeMask & 0x100)
        M_AddLabel(GLI_PL_ZNearClip, 0x4000);

    if (p_stGlobaleMT->lCurrentDrawMask & 0x400) {
        if (p_stGlobaleMT->lHierachDrawMask & 0x2000000)
            ulSelect = p_stGlobaleMT->lCurrentDrawMask & 0x80000;
        else
            ulSelect = (~(unsigned long)p_stGlobaleMT->lCurrentDrawMask >> 19) & 1;
        if (ulSelect)
            M_AddLabel(GLI_PL_BackfaceCullA, 0x8000);
        else
            M_AddLabel(GLI_PL_BackfaceCullB, 0x10000);
    }

    if (p_stGlobals->lClippingModeMask & 0xf0) {
        switch (p_stGlobals->lClippingModeMask & 0x30) {
        case 0x30:
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_XMaxClip;
            ulBitmask |= 0x20000;

        case 0x10:
            M_AddLabel(GLI_PL_XMinClip, 0x40000);
            break;
        case 0x20:
            M_AddLabel(GLI_PL_XMaxClip, 0x20000);
            break;
        case 0:
            break;
        }
        switch (p_stGlobals->lClippingModeMask & 0xc0) {
        case 0xc0:
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_YMaxClip;
            ulBitmask |= 0x100000;

        case 0x80:
            M_AddLabel(GLI_PL_YMinClip, 0x200000);
            break;
        case 0x40:
            M_AddLabel(GLI_PL_YMaxClip, 0x100000);
            break;
        case 0:
            break;
        }
    }

    if (p_stGlobaleMT->p_stCurrentTexture != NULL) {
        if (p_stGlobaleMT->p_stCurrentTexture->lIncrementIsEnable) {
            GLI_g_UVScrollU = p_stGlobaleMT->p_stCurrentTexture->xAddU;
            GLI_g_UVScrollV = p_stGlobaleMT->p_stCurrentTexture->xAddV;
            if (GLI_g_UVScrollU == 0.0f && GLI_g_UVScrollV == 0.0f)
                M_AddLabel(GLI_PL_CopyUV, 0x2000000);
            else
                M_AddLabel(GLI_PL_CopyUVOffset, 0x1000000);
        } else {
            M_AddLabel(GLI_PL_CopyUV, 0x2000000);
        }
        if (p_stGlobaleMT->p_stCurrentTexture->ucCyclingMode & 4)
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_ScaleU;
        if (p_stGlobaleMT->p_stCurrentTexture->ucCyclingMode & 8)
            GLI_g_PipelineLabels[GLI_g_PipelineCount++] = GLI_PL_ScaleV;
    }

    GLI_vAppendTriangleTerminals();
    GLI_g_PipelineLabels[GLI_g_PipelineCount] = GLI_PipelineTerminal;
    GLI_g_PipelineCount++;
    GLI_BeforeDraw();

    GLI_g_pIndexArray = (short *)p_stElement->d_stListOfFacesTripled;
    GLI_g_pAltIndexArray = (short *)p_stElement->d_stListOfFacesTripledIndexUV;
    for (xNbFaces = p_stElement->xNbFaces; xNbFaces--; ) {
        GLI_g_pPipelineCursor = &GLI_g_PipelineLabels[0];
        (*GLI_g_PipelineLabels[0])();
        GLI_g_pIndexArray += 3;
        GLI_g_pAltIndexArray += 3;
    }

    GLI_AfterDraw();
}

void GLI_PipelineTerminal(void)
{
}

void GLI_ResetClipPipeline(void)
{
    GLI_g_PipelineLabels[0] = GLI_PipelineTerminal;
    GLI_g_PipelineBitmask = 0;
    GLI_g_PipelineCount = 0;
}

#define M_GV(i) (GLI_g_a_stStagingVertex[i])
#define M_TMU(i) (GLI_g_a_stStagingVertex[i].tmuvtx[GLI_g_xCurrentTMU])

#define M_NotAllNegative(Coord) \
    ((M_lBits(M_GV(0).Coord) & M_lBits(M_GV(1).Coord) & M_lBits(M_GV(2).Coord) & 0x80000000) == 0)
#define M_NotAllBeyond(Coord, xGate) \
    (M_lBits(M_GV(0).Coord) <= M_lBits(xGate) || M_lBits(M_GV(1).Coord) <= M_lBits(xGate) || \
     M_lBits(M_GV(2).Coord) <= M_lBits(xGate))

void GLI_PL_BackfaceCullA(void)
{
    float xCross = (M_GV(2).y - M_GV(1).y) * (M_GV(0).x - M_GV(1).x) - (M_GV(2).x - M_GV(1).x) * (M_GV(0).y - M_GV(1).y);
    if (xCross < 0.0f) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_BackfaceCullB(void)
{
    float xCross = (M_GV(2).y - M_GV(1).y) * (M_GV(0).x - M_GV(1).x) - (M_GV(2).x - M_GV(1).x) * (M_GV(0).y - M_GV(1).y);
    if (xCross > 0.0f) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_CopyUVOffset(void)
{
    M_TMU(0).sow = GLI_g_UVScrollU + *GLI_g_pUVSrc[0];
    M_TMU(0).tow = GLI_g_pUVSrc[0][1] + GLI_g_UVScrollV;
    M_TMU(1).sow = GLI_g_UVScrollU + *GLI_g_pUVSrc[1];
    M_TMU(1).tow = GLI_g_pUVSrc[1][1] + GLI_g_UVScrollV;
    M_TMU(2).sow = GLI_g_UVScrollU + *GLI_g_pUVSrc[2];
    M_TMU(2).tow = GLI_g_pUVSrc[2][1] + GLI_g_UVScrollV;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_CopyUV(void)
{
    M_TMU(0).sow = *GLI_g_pUVSrc[0];
    M_TMU(0).tow = GLI_g_pUVSrc[0][1];
    M_TMU(1).sow = *GLI_g_pUVSrc[1];
    M_TMU(1).tow = GLI_g_pUVSrc[1][1];
    M_TMU(2).sow = *GLI_g_pUVSrc[2];
    M_TMU(2).tow = GLI_g_pUVSrc[2][1];
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_ScaleU(void)
{
    M_TMU(0).sow *= GLI_UV_SCALE;
    M_TMU(1).sow *= GLI_UV_SCALE;
    M_TMU(2).sow *= GLI_UV_SCALE;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_ScaleV(void)
{
    M_TMU(0).tow = (M_TMU(0).tow - GLI_UV_V_BIAS) * GLI_UV_SCALE;
    M_TMU(1).tow = (M_TMU(1).tow - GLI_UV_V_BIAS) * GLI_UV_SCALE;
    M_TMU(2).tow = (M_TMU(2).tow - GLI_UV_V_BIAS) * GLI_UV_SCALE;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_LoadColorsFromCtx(void)
{
    short *p_sIndex = GLI_g_pIndexArray;
    GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals = GLI_g_GliBigGlobals;

    GLI_g_pUVSrc[0] = &p_stGlobals->GLI_aDEF_stEnvUV[p_sIndex[0]].xU;
    GLI_g_pUVSrc[1] = &p_stGlobals->GLI_aDEF_stEnvUV[p_sIndex[1]].xU;
    GLI_g_pUVSrc[2] = &p_stGlobals->GLI_aDEF_stEnvUV[p_sIndex[2]].xU;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_LoadColorsFromElement(void)
{
    GEO_tdstElementIndexedTriangles *p_stElement = (GEO_tdstElementIndexedTriangles *)GLI_g_pElementBlock;
    short *p_sIndex = GLI_g_pAltIndexArray;

    GLI_g_pUVSrc[0] = &p_stElement->d_stListOfElementUV[p_sIndex[0]].xU;
    GLI_g_pUVSrc[1] = &p_stElement->d_stListOfElementUV[p_sIndex[1]].xU;
    GLI_g_pUVSrc[2] = &p_stElement->d_stListOfElementUV[p_sIndex[2]].xU;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_BackfaceCull(void)
{
    if ((M_lBits(M_GV(0).oow) & M_lBits(M_GV(1).oow) & M_lBits(M_GV(2).oow) & 0x80000000) == 0) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
    }
}

void GLI_PL_CulledVertexCheck(void)
{
    short *p_sIndex = GLI_g_pIndexArray;
    GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals = GLI_g_GliBigGlobals;
    long lDepth0 = M_lBits(p_stGlobals->GLI_aDEF_xWaterPlaneDepth[p_sIndex[0]]);
    long lDepth1 = M_lBits(p_stGlobals->GLI_aDEF_xWaterPlaneDepth[p_sIndex[1]]);
    long lDepth2 = M_lBits(p_stGlobals->GLI_aDEF_xWaterPlaneDepth[p_sIndex[2]]);

    if (lDepth0 & lDepth1 & lDepth2 & 0x80000000) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_XSignAndGate(void)
{
    if (M_NotAllNegative(x) && M_NotAllBeyond(x, GLI_g_ClipXGate)) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
    }
}

void GLI_PL_XGateReject(void)
{
    long lGate = M_lBits(GLI_g_ClipXGate);

    if (M_lBits(M_GV(0).x) > lGate && M_lBits(M_GV(1).x) > lGate && M_lBits(M_GV(2).x) > lGate) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_XSignCheck(void)
{
    if ((M_lBits(M_GV(0).x) & M_lBits(M_GV(1).x) & M_lBits(M_GV(2).x) & 0x80000000) == 0) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
    }
}

void GLI_PL_YSignAndGate(void)
{
    if (M_NotAllNegative(y) && M_NotAllBeyond(y, GLI_g_ClipYGate)) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
    }
}

void GLI_PL_YGateReject(void)
{
    long lGate = M_lBits(GLI_g_ClipYGate);

    if (M_lBits(M_GV(0).y) > lGate && M_lBits(M_GV(1).y) > lGate && M_lBits(M_GV(2).y) > lGate) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_YGateReject2(void)
{
    long lGate = M_lBits(GLI_g_ClipYGate);

    if (M_lBits(M_GV(0).y) > lGate && M_lBits(M_GV(1).y) > lGate && M_lBits(M_GV(2).y) > lGate) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_XYGate(void)
{
    if (M_NotAllNegative(x) && M_NotAllNegative(y) &&
        M_NotAllBeyond(x, GLI_g_ClipXGate) && M_NotAllBeyond(y, GLI_g_ClipYGate)) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
    }
}

void GLI_PL_LoadVertex(void)
{
    GLI_tdstAligned2DVector *p_stPoint;

    p_stPoint = &GLI_g_GliBigGlobals->GLI_ScreenPoint[GLI_g_pIndexArray[0]];
    M_lBits(M_GV(0).x) = M_lBits(p_stPoint->xX);
    M_lBits(M_GV(0).y) = M_lBits(p_stPoint->xY);
    M_lBits(M_GV(0).oow) = M_lBits(p_stPoint->xOoZ);
    M_lBits(M_GV(0).r) = p_stPoint->ulPackedColor;
    p_stPoint = &GLI_g_GliBigGlobals->GLI_ScreenPoint[GLI_g_pIndexArray[1]];
    M_lBits(M_GV(1).x) = M_lBits(p_stPoint->xX);
    M_lBits(M_GV(1).y) = M_lBits(p_stPoint->xY);
    M_lBits(M_GV(1).oow) = M_lBits(p_stPoint->xOoZ);
    M_lBits(M_GV(1).r) = p_stPoint->ulPackedColor;
    p_stPoint = &GLI_g_GliBigGlobals->GLI_ScreenPoint[GLI_g_pIndexArray[2]];
    M_lBits(M_GV(2).x) = M_lBits(p_stPoint->xX);
    M_lBits(M_GV(2).y) = M_lBits(p_stPoint->xY);
    M_lBits(M_GV(2).oow) = M_lBits(p_stPoint->xOoZ);
    M_lBits(M_GV(2).r) = p_stPoint->ulPackedColor;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_Next(void)
{
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

#define M_UV(i) ((GLI_tdst2DUVValues *)GLI_g_pUVSrc[i])
#define M_CtxVertex(i) (&GLI_g_GliBigGlobals->GLI_TurnedScaledDisplecedPoint[i])
#define M_CameraNear GLI_g_GliBigGlobals->p_stCurrentCamera->xNear
void GLI_PL_ZNearClip(void)
{
    GrVertex a_stOut[4];
    GLI_tdstAligned3DVector stIn;
    GLI_tdstAligned2DVector stProj;
    GLI_tdstAligned3DVector *pIn, *pOut;
    float fT;
    unsigned long ulFlags, nOut, ulCur, ulPrev;
    GLI_PipelineLabel *pSave;

    if (((M_lBits(M_GV(0).oow) | M_lBits(M_GV(1).oow) | M_lBits(M_GV(2).oow)) & 0x80000000) == 0) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
        return;
    }

    ulPrev = 2;
    ulFlags = (unsigned long)M_lBits(M_GV(ulPrev).oow) >> 31;
    nOut = 0;
    for (ulCur = 0; ulCur < 3; ulCur++) {
        ulFlags = (ulFlags << 1) | ((unsigned long)M_lBits(M_GV(ulCur).oow) >> 31);
        switch (ulFlags & 3) {
        case 2:
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            fT = (M_CameraNear - pIn->xZ) / (pOut->xZ - pIn->xZ);
            stIn.xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            stIn.xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            stIn.xZ = GLI_g_GliBigGlobals->fZClipping;
            GLI_ProjNearPlaneCallback(GLI_g_GliBigGlobals->p_stCurrentCamera, 1, &stIn.xX, &stProj);
            a_stOut[nOut].x = stProj.xX;
            a_stOut[nOut].y = stProj.xY;
            a_stOut[nOut].oow = stProj.xOoZ;
            M_lBits(a_stOut[nOut].r) = GLI_InterpolatePackedColor(M_lBits(M_GV(ulCur).r), M_lBits(M_GV(ulPrev).r), fT);
            a_stOut[nOut].tmuvtx[GLI_g_xCurrentTMU].sow = (M_UV(ulPrev)->xU - M_UV(ulCur)->xU) * fT + M_UV(ulCur)->xU;
            a_stOut[nOut].tmuvtx[GLI_g_xCurrentTMU].tow = (M_UV(ulPrev)->xV - M_UV(ulCur)->xV) * fT + M_UV(ulCur)->xV;
            nOut++;

        case 0:
            a_stOut[nOut] = M_GV(ulCur);
            *(GLI_tdst2DUVValues *)&a_stOut[nOut].tmuvtx[GLI_g_xCurrentTMU].sow = *M_UV(ulCur);
            nOut++;
            break;
        case 1:
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            fT = (M_CameraNear - pIn->xZ) / (pOut->xZ - pIn->xZ);
            stIn.xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            stIn.xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            stIn.xZ = GLI_g_GliBigGlobals->fZClipping;
            GLI_ProjNearPlaneCallback(GLI_g_GliBigGlobals->p_stCurrentCamera, 1, &stIn.xX, &stProj);
            a_stOut[nOut].x = stProj.xX;
            a_stOut[nOut].y = stProj.xY;
            a_stOut[nOut].oow = stProj.xOoZ;
            M_lBits(a_stOut[nOut].r) = GLI_InterpolatePackedColor(M_lBits(M_GV(ulPrev).r), M_lBits(M_GV(ulCur).r), fT);
            a_stOut[nOut].tmuvtx[GLI_g_xCurrentTMU].sow = (M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT + M_UV(ulPrev)->xU;
            a_stOut[nOut].tmuvtx[GLI_g_xCurrentTMU].tow = (M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT + M_UV(ulPrev)->xV;
            nOut++;
            break;
        }
        ulPrev = ulCur;
    }

    if (nOut == 4) {
        M_GV(0) = a_stOut[0];
        M_GV(1) = a_stOut[2];
        M_GV(2) = a_stOut[3];
        GLI_g_pUVSrc[0] = &a_stOut[0].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[1] = &a_stOut[2].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[2] = &a_stOut[3].tmuvtx[GLI_g_xCurrentTMU].sow;
        pSave = GLI_g_pPipelineCursor;
        GLI_PIPELINE_ADVANCE_AND_CALL();
        M_GV(0) = a_stOut[0];
        M_GV(1) = a_stOut[1];
        M_GV(2) = a_stOut[2];
        GLI_g_pPipelineCursor = pSave;
        GLI_g_pUVSrc[0] = &a_stOut[0].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[1] = &a_stOut[1].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[2] = &a_stOut[2].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_PIPELINE_ADVANCE_AND_CALL();
    } else if (nOut == 3) {
        M_GV(0) = a_stOut[0];
        M_GV(1) = a_stOut[1];
        M_GV(2) = a_stOut[2];
        GLI_g_pUVSrc[0] = &a_stOut[0].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[1] = &a_stOut[1].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[2] = &a_stOut[2].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_PIPELINE_ADVANCE_AND_CALL();
    }
}
#undef M_CameraNear

#define M_CoordMinusBound(v, b) v - b
#define M_BoundMinusCoord(v, b) b - v

#define GLI_M_DefinePlaneClip(Name, Coord, M_Dist, xBound) \
void Name(void) \
{ \
    GrVertex a_stOut[4]; \
    float a_fRecip[4]; \
    GLI_tdst2DUVValues a_stUV[4]; \
    unsigned long ulFlags; \
    float fT, fCur, fPrev; \
    unsigned long nOut, i; \
    unsigned long ulCur, ulPrev; \
    GLI_tdst2DUVValues *pSrc; \
    GLI_PipelineLabel *pSave; \
 \
    nOut = 0; \
    nOut += (unsigned long)(M_Dist(M_lBits(M_GV(0).Coord), M_lBits(xBound)) | M_lBits(M_GV(0).Coord)) >> 31; \
    nOut += (unsigned long)(M_Dist(M_lBits(M_GV(1).Coord), M_lBits(xBound)) | M_lBits(M_GV(1).Coord)) >> 31; \
    nOut += (unsigned long)(M_Dist(M_lBits(M_GV(2).Coord), M_lBits(xBound)) | M_lBits(M_GV(2).Coord)) >> 31; \
    if (nOut == 0) { \
        GLI_PIPELINE_ADVANCE_AND_CALL(); \
        return; \
    } \
 \
    for (i = 0; i < 3; i++) { \
        pSrc = M_UV(i); \
        a_stUV[i + 1].xU = pSrc->xU * M_GV(i).oow; \
        a_stUV[i + 1].xV = pSrc->xV * M_GV(i).oow; \
        GLI_g_pUVSrc[i] = &a_stUV[i + 1].xU; \
    } \
 \
    fPrev = M_Dist(M_GV(2).Coord, xBound); \
    ulFlags = (unsigned long)M_lBits(fPrev) >> 31; \
    nOut = 0; \
    ulPrev = 2; \
    for (ulCur = 0; ulCur < 3; ulCur++) { \
        fCur = M_Dist(M_GV(ulCur).Coord, xBound); \
        ulFlags = (ulFlags << 1) | ((unsigned long)M_lBits(fCur) >> 31); \
        switch (ulFlags & 3) { \
        case 2:   \
            fT = fCur / (fCur - fPrev); \
            a_stOut[nOut].x = (M_GV(ulPrev).x - M_GV(ulCur).x) * fT + M_GV(ulCur).x; \
            a_stOut[nOut].y = (M_GV(ulPrev).y - M_GV(ulCur).y) * fT + M_GV(ulCur).y; \
            a_stOut[nOut].oow = (M_GV(ulPrev).oow - M_GV(ulCur).oow) * fT + M_GV(ulCur).oow; \
            a_fRecip[nOut] = 1.0f / a_stOut[nOut].oow; \
            a_stOut[nOut].Coord = xBound; \
            M_lBits(a_stOut[nOut].r) = GLI_InterpolatePackedColor(M_lBits(M_GV(ulCur).r), M_lBits(M_GV(ulPrev).r), \
                                                                  fT * a_fRecip[nOut] * M_GV(ulPrev).oow); \
            a_stUV[nOut].xU = (M_UV(ulPrev)->xU - M_UV(ulCur)->xU) * fT + M_UV(ulCur)->xU; \
            a_stUV[nOut].xV = (M_UV(ulPrev)->xV - M_UV(ulCur)->xV) * fT + M_UV(ulCur)->xV; \
            nOut++; \
              \
        case 0:   \
            a_stOut[nOut] = M_GV(ulCur); \
            a_stUV[nOut] = *M_UV(ulCur); \
            a_fRecip[nOut] = 1.0f / a_stOut[nOut].oow; \
            nOut++; \
            break; \
        case 1:   \
            fT = fPrev / (fPrev - fCur); \
            a_stOut[nOut].x = (M_GV(ulCur).x - M_GV(ulPrev).x) * fT + M_GV(ulPrev).x; \
            a_stOut[nOut].y = (M_GV(ulCur).y - M_GV(ulPrev).y) * fT + M_GV(ulPrev).y; \
            a_stOut[nOut].oow = (M_GV(ulCur).oow - M_GV(ulPrev).oow) * fT + M_GV(ulPrev).oow; \
            a_fRecip[nOut] = 1.0f / a_stOut[nOut].oow; \
            a_stOut[nOut].Coord = xBound; \
            M_lBits(a_stOut[nOut].r) = GLI_InterpolatePackedColor(M_lBits(M_GV(ulPrev).r), M_lBits(M_GV(ulCur).r), \
                                                                  fT * a_fRecip[nOut] * M_GV(ulCur).oow); \
            a_stUV[nOut].xU = (M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT + M_UV(ulPrev)->xU; \
            a_stUV[nOut].xV = (M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT + M_UV(ulPrev)->xV; \
            nOut++; \
            break; \
        } \
        fPrev = fCur; \
        ulPrev = ulCur; \
    } \
 \
    for (i = 0; i < nOut; i++) { \
        a_stUV[i].xU = a_stUV[i].xU * a_fRecip[i]; \
        a_stUV[i].xV = a_stUV[i].xV * a_fRecip[i]; \
    } \
 \
    if (nOut == 4) { \
        M_GV(0) = a_stOut[0]; \
        M_GV(1) = a_stOut[2]; \
        M_GV(2) = a_stOut[3]; \
        GLI_g_pUVSrc[0] = &a_stUV[0].xU; \
        GLI_g_pUVSrc[1] = &a_stUV[2].xU; \
        GLI_g_pUVSrc[2] = &a_stUV[3].xU; \
        pSave = GLI_g_pPipelineCursor; \
        GLI_PIPELINE_ADVANCE_AND_CALL(); \
        M_GV(0) = a_stOut[0]; \
        M_GV(1) = a_stOut[1]; \
        M_GV(2) = a_stOut[2]; \
        GLI_g_pUVSrc[0] = &a_stUV[0].xU; \
        GLI_g_pUVSrc[1] = &a_stUV[1].xU; \
        GLI_g_pUVSrc[2] = &a_stUV[2].xU; \
        GLI_g_pPipelineCursor = pSave; \
        GLI_PIPELINE_ADVANCE_AND_CALL(); \
    } else if (nOut == 3) { \
        M_GV(0) = a_stOut[0]; \
        M_GV(1) = a_stOut[1]; \
        M_GV(2) = a_stOut[2]; \
        GLI_g_pUVSrc[0] = &a_stUV[0].xU; \
        GLI_g_pUVSrc[1] = &a_stUV[1].xU; \
        GLI_g_pUVSrc[2] = &a_stUV[2].xU; \
        GLI_PIPELINE_ADVANCE_AND_CALL(); \
    } \
}

#define M_CtxProjected(i) (&GLI_g_GliBigGlobals->GLI_ScreenPoint[i])
#define M_Flag(i) (GLI_g_GliBigGlobals->GLI_aDEF_xWaterPlaneDepth[i])

#define M_PlaneA (*(float *)&GLI_g_GliBigGlobals->xWaterPlaneDistance)
#define M_PlaneNX (GLI_g_GliBigGlobals->stWaterPlanNormale.xX)
#define M_PlaneNY (GLI_g_GliBigGlobals->stWaterPlanNormale.xY)
#define M_PlaneNZ (GLI_g_GliBigGlobals->stWaterPlanNormale.xZ)

#define M_PlaneDistance(p) \
    ((p)->xZ * M_PlaneNZ + ((((p)->xY) * M_PlaneNY) + ((p)->xX * M_PlaneNX)) - M_PlaneA)
#define M_TMUUV(stVertex) (*(GLI_tdst2DUVValues *)&(stVertex).tmuvtx[GLI_g_xCurrentTMU].sow)
void GLI_PL_FlagClip(void)
{
    GrVertex a_stOut[4];
    short a_sOutIndex[4];
    short a_sIndex[3];
    GLI_tdstAligned2DVector *pProj;
    GLI_PipelineLabel *pSave;
    GLI_tdstAligned3DVector *pIn, *pOut, *pNew;
    short *pIndex, *pSaveIndex;
    short sNew;
    float fDist, fT, fCur, fPrev;
    unsigned long ulFlags, nOut, nOutside, ulCur, ulPrev;

    pIndex = GLI_g_pIndexArray;
    nOutside = ((unsigned long)M_lBits(M_Flag(pIndex[0])) >> 31)
               + ((unsigned long)M_lBits(M_Flag(GLI_g_pIndexArray[1])) >> 31)
               + ((unsigned long)M_lBits(M_Flag(GLI_g_pIndexArray[2])) >> 31);
    if (nOutside == 3 || nOutside == 0) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
        return;
    }

    pSaveIndex = GLI_g_pIndexArray;
    nOut = 0;
    sNew = ((GEO_tdstGeometricObject *)GLI_g_GliBigGlobals->p_stObj)->xNbPoints;
    pNew = M_CtxVertex(sNew);
    pProj = M_CtxProjected(sNew);
    fPrev = *(GLI_g_GliBigGlobals->GLI_aDEF_xWaterPlaneDepth + pIndex[2]);
    ulFlags = (unsigned long)M_lBits(fPrev) >> 31;
    ulPrev = 2;
    for (ulCur = 0; ulCur < 3; ulCur++) {
        fCur = M_Flag(GLI_g_pIndexArray[ulCur]);
        ulFlags = (ulFlags << 1) | ((unsigned long)M_lBits(fCur) >> 31);
        switch (ulFlags & 3) {
        case 2:
            fT = fCur / (fCur - fPrev);
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            pNew->xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            pNew->xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            pNew->xZ = (pOut->xZ - pIn->xZ) * fT + pIn->xZ;
            pNew->xX -= (fDist = M_PlaneDistance(pNew)) * M_PlaneNX;
            pNew->xY -= M_PlaneNY * fDist;
            pNew->xZ -= M_PlaneNZ * fDist;
            a_stOut[nOut].x = pProj->xX;
            a_stOut[nOut].y = pProj->xY;
            a_stOut[nOut].oow = pProj->xOoZ;
            M_lBits(a_stOut[nOut].r) = GLI_InterpolatePackedColor(M_lBits(M_GV(ulCur).r), M_lBits(M_GV(ulPrev).r),
                                                                  M_GV(ulPrev).oow * fT / a_stOut[nOut].oow);
            a_stOut[nOut].tmuvtx[GLI_g_xCurrentTMU].sow = (M_UV(ulPrev)->xU - M_UV(ulCur)->xU) * fT + M_UV(ulCur)->xU;
            a_stOut[nOut].tmuvtx[GLI_g_xCurrentTMU].tow = (M_UV(ulPrev)->xV - M_UV(ulCur)->xV) * fT + M_UV(ulCur)->xV;
            a_sOutIndex[nOut] = sNew;
            nOut++;
            sNew++;
            pNew++;
            pProj++;

        case 0:
            a_stOut[nOut] = M_GV(ulCur);
            a_sOutIndex[nOut] = GLI_g_pIndexArray[ulCur];
            M_TMUUV(a_stOut[nOut]) = *M_UV(ulCur);
            nOut++;
            break;
        case 1:
            fT = fPrev / (fPrev - fCur);
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            pNew->xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            pNew->xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            pNew->xZ = (pOut->xZ - pIn->xZ) * fT + pIn->xZ;
            pNew->xX -= (fDist = M_PlaneDistance(pNew)) * M_PlaneNX;
            pNew->xY -= M_PlaneNY * fDist;
            pNew->xZ -= M_PlaneNZ * fDist;
            a_stOut[nOut].x = pProj->xX;
            a_stOut[nOut].y = pProj->xY;
            a_stOut[nOut].oow = pProj->xOoZ;
            M_lBits(a_stOut[nOut].r) = GLI_InterpolatePackedColor(M_lBits(M_GV(ulPrev).r), M_lBits(M_GV(ulCur).r),
                                                                  M_GV(ulCur).oow * fT / a_stOut[nOut].oow);
            a_stOut[nOut].tmuvtx[GLI_g_xCurrentTMU].sow = (M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT + M_UV(ulPrev)->xU;
            a_stOut[nOut].tmuvtx[GLI_g_xCurrentTMU].tow = (M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT + M_UV(ulPrev)->xV;
            a_sOutIndex[nOut] = sNew;
            nOut++;
            sNew++;
            pNew++;
            pProj++;
            break;
        }
        fPrev = fCur;
        ulPrev = ulCur;
    }

    GLI_g_pIndexArray = a_sIndex;
    if (nOut == 4) {
        GLI_g_pIndexArray[0] = a_sOutIndex[0];
        GLI_g_pIndexArray[1] = a_sOutIndex[2];
        GLI_g_pIndexArray[2] = a_sOutIndex[3];
        M_GV(0) = a_stOut[0];
        M_GV(1) = a_stOut[2];
        M_GV(2) = a_stOut[3];
        GLI_g_pUVSrc[0] = &a_stOut[0].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[1] = &a_stOut[2].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[2] = &a_stOut[3].tmuvtx[GLI_g_xCurrentTMU].sow;
        pSave = GLI_g_pPipelineCursor;
        GLI_PIPELINE_ADVANCE_AND_CALL();
        GLI_g_pPipelineCursor = pSave;
        GLI_g_pIndexArray[0] = a_sOutIndex[0];
        GLI_g_pIndexArray[1] = a_sOutIndex[1];
        GLI_g_pIndexArray[2] = a_sOutIndex[2];
        M_GV(0) = a_stOut[0];
        M_GV(1) = a_stOut[1];
        M_GV(2) = a_stOut[2];
        GLI_g_pUVSrc[0] = &a_stOut[0].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[1] = &a_stOut[1].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[2] = &a_stOut[2].tmuvtx[GLI_g_xCurrentTMU].sow;
    } else {
        GLI_g_pIndexArray[0] = a_sOutIndex[0];
        GLI_g_pIndexArray[1] = a_sOutIndex[1];
        GLI_g_pIndexArray[2] = a_sOutIndex[2];
        M_GV(0) = a_stOut[0];
        M_GV(1) = a_stOut[1];
        M_GV(2) = a_stOut[2];
        GLI_g_pUVSrc[0] = &a_stOut[0].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[1] = &a_stOut[1].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[2] = &a_stOut[2].tmuvtx[GLI_g_xCurrentTMU].sow;
    }
    GLI_PIPELINE_ADVANCE_AND_CALL();
    GLI_g_pIndexArray = pSaveIndex;
}

GLI_M_DefinePlaneClip(GLI_PL_XMinClip, x, M_CoordMinusBound, GLI_g_ClipXMin)
GLI_M_DefinePlaneClip(GLI_PL_YMaxClip, y, M_CoordMinusBound, GLI_g_ClipYMax)
GLI_M_DefinePlaneClip(GLI_PL_XMaxClip, x, M_BoundMinusCoord, GLI_g_ClipXMax)
GLI_M_DefinePlaneClip(GLI_PL_YMinClip, y, M_BoundMinusCoord, GLI_g_ClipYMin)

#undef GLI_M_DefinePlaneClip
#undef M_BoundMinusCoord
#undef M_CoordMinusBound

#define M_SetTriangle(a_stV, a_sIdx, i0, i1, i2) \
    do { \
        GLI_g_pIndexArray[0] = a_sIdx[i0]; \
        GLI_g_pIndexArray[1] = a_sIdx[i1]; \
        GLI_g_pIndexArray[2] = a_sIdx[i2]; \
        M_GV(0) = a_stV[i0]; \
        M_GV(1) = a_stV[i1]; \
        M_GV(2) = a_stV[i2]; \
        GLI_g_pUVSrc[0] = &a_stV[i0].tmuvtx[GLI_g_xCurrentTMU].sow; \
        GLI_g_pUVSrc[1] = &a_stV[i1].tmuvtx[GLI_g_xCurrentTMU].sow; \
        GLI_g_pUVSrc[2] = &a_stV[i2].tmuvtx[GLI_g_xCurrentTMU].sow; \
    } while (0)
#define M_SendTriangleAndRestore() \
    do { \
        pSave = GLI_g_pPipelineCursor; \
        GLI_PIPELINE_ADVANCE_AND_CALL(); \
        GLI_g_pPipelineCursor = pSave; \
    } while (0)
void GLI_PL_FlagClipComposite(void)
{
    GrVertex a_stFront[4];
    GrVertex a_stBack[4];
    unsigned long ulFlags, nFront, nBack, nOutside, ulCur, ulPrev;
    short *pIndex, *pSaveIndex;
    GLI_tdstAligned3DVector *pIn, *pOut, *pNew;
    float fDist, fT, fCur, fPrev;
    short a_sFrontIndex[4];
    short a_sBackIndex[4];
    short a_sIndex[3];
    GLI_PipelineLabel *pSave;
    GLI_tdstAligned2DVector *pProj;
    short sNew;

    pIndex = GLI_g_pIndexArray;
    nOutside = ((unsigned long)M_lBits(M_Flag(pIndex[0])) >> 31)
               + ((unsigned long)M_lBits(M_Flag(GLI_g_pIndexArray[1])) >> 31)
               + ((unsigned long)M_lBits(M_Flag(GLI_g_pIndexArray[2])) >> 31);
    if (nOutside == 3 || nOutside == 0) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
        return;
    }

    nFront = 0;
    nBack = 0;
    sNew = ((GEO_tdstGeometricObject *)GLI_g_GliBigGlobals->p_stObj)->xNbPoints;
    pSaveIndex = GLI_g_pIndexArray;
    pNew = M_CtxVertex(sNew);
    pProj = M_CtxProjected(sNew);
    fPrev = *(GLI_g_GliBigGlobals->GLI_aDEF_xWaterPlaneDepth + pIndex[2]);
    ulFlags = (unsigned long)M_lBits(fPrev) >> 31;
    ulPrev = 2;
    for (ulCur = 0; ulCur < 3; ulCur++) {
        fCur = M_Flag(GLI_g_pIndexArray[ulCur]);
        ulFlags = (ulFlags << 1) | ((unsigned long)M_lBits(fCur) >> 31);
        switch (ulFlags & 3) {
        case 2:
            fT = fCur / (fCur - fPrev);
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            pNew->xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            pNew->xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            pNew->xZ = (pOut->xZ - pIn->xZ) * fT + pIn->xZ;
            pNew->xX -= (fDist = pNew->xZ * M_PlaneNZ + ((pNew->xY) * M_PlaneNY + (pNew->xX * M_PlaneNX))
                                 - M_PlaneA) * M_PlaneNX;
            pNew->xY -= M_PlaneNY * fDist;
            pNew->xZ -= M_PlaneNZ * fDist;
            GLI_ProjNearPlaneCallback(GLI_g_GliBigGlobals->p_stCurrentCamera, 1, &pNew->xX, pProj);
            a_stFront[nFront].x = pProj->xX;
            a_stFront[nFront].y = pProj->xY;
            a_stFront[nFront].oow = pProj->xOoZ;
            a_stBack[nBack].x = pProj->xX;
            a_stBack[nBack].y = pProj->xY;
            a_stBack[nBack].oow = pProj->xOoZ;
            M_lBits(a_stBack[nBack].r) = M_lBits(a_stFront[nFront].r) =
                GLI_InterpolatePackedColor(M_lBits(M_GV(ulCur).r), M_lBits(M_GV(ulPrev).r),
                                           M_GV(ulPrev).oow * fT / a_stFront[nFront].oow);
            a_stFront[nFront].tmuvtx[GLI_g_xCurrentTMU].sow = (M_UV(ulPrev)->xU - M_UV(ulCur)->xU) * fT + M_UV(ulCur)->xU;
            a_stFront[nFront].tmuvtx[GLI_g_xCurrentTMU].tow = (M_UV(ulPrev)->xV - M_UV(ulCur)->xV) * fT + M_UV(ulCur)->xV;
            a_stBack[nBack].tmuvtx[GLI_g_xCurrentTMU].sow = ((M_UV(ulPrev)->xU - M_UV(ulCur)->xU) * fT) + M_UV(ulCur)->xU;
            a_stBack[nBack].tmuvtx[GLI_g_xCurrentTMU].tow = ((M_UV(ulPrev)->xV - M_UV(ulCur)->xV) * fT) + M_UV(ulCur)->xV;
            a_sBackIndex[nBack] = sNew;
            nBack++;
            a_sFrontIndex[nFront] = sNew;
            nFront++;
            sNew++;
            pNew++;
            pProj++;

        case 0:
            a_stFront[nFront] = M_GV(ulCur);
            a_sFrontIndex[nFront] = GLI_g_pIndexArray[ulCur];
            M_TMUUV(a_stFront[nFront]) = *M_UV(ulCur);
            nFront++;
            break;
        case 1:
            fT = fPrev / (fPrev - fCur);
            pIn = M_CtxVertex(GLI_g_pIndexArray[ulPrev]);
            pOut = M_CtxVertex(GLI_g_pIndexArray[ulCur]);
            pNew->xX = (pOut->xX - pIn->xX) * fT + pIn->xX;
            pNew->xY = (pOut->xY - pIn->xY) * fT + pIn->xY;
            pNew->xZ = (pOut->xZ - pIn->xZ) * fT + pIn->xZ;
            pNew->xX -= (fDist = pNew->xZ * M_PlaneNZ + ((pNew->xY) * M_PlaneNY + (pNew->xX * M_PlaneNX))
                                 - M_PlaneA) * M_PlaneNX;
            pNew->xY -= M_PlaneNY * fDist;
            pNew->xZ -= M_PlaneNZ * fDist;
            GLI_ProjNearPlaneCallback(GLI_g_GliBigGlobals->p_stCurrentCamera, 1, &pNew->xX, pProj);
            a_stFront[nFront].x = pProj->xX;
            a_stFront[nFront].y = pProj->xY;
            a_stFront[nFront].oow = pProj->xOoZ;
            a_stBack[nBack].x = pProj->xX;
            a_stBack[nBack].y = pProj->xY;
            a_stBack[nBack].oow = pProj->xOoZ;
            M_lBits(a_stBack[nBack].r) = M_lBits(a_stFront[nFront].r) =
                GLI_InterpolatePackedColor(M_lBits(M_GV(ulPrev).r), M_lBits(M_GV(ulCur).r),
                                           M_GV(ulCur).oow * fT / a_stFront[nFront].oow);
            a_stFront[nFront].tmuvtx[GLI_g_xCurrentTMU].sow = (M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT + M_UV(ulPrev)->xU;
            a_stFront[nFront].tmuvtx[GLI_g_xCurrentTMU].tow = (M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT + M_UV(ulPrev)->xV;
            a_stBack[nBack].tmuvtx[GLI_g_xCurrentTMU].sow = ((M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT) + M_UV(ulPrev)->xU;
            a_stBack[nBack].tmuvtx[GLI_g_xCurrentTMU].tow = ((M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT) + M_UV(ulPrev)->xV;
            a_sBackIndex[nBack] = sNew;
            nBack++;
            a_sFrontIndex[nFront] = sNew;
            nFront++;
            sNew++;
            pNew++;
            pProj++;

        case 3:
            a_stBack[nBack] = M_GV(ulCur);
            a_sBackIndex[nBack] = GLI_g_pIndexArray[ulCur];
            M_TMUUV(a_stBack[nBack]) = *M_UV(ulCur);
            nBack++;
            break;
        }
        fPrev = fCur;
        ulPrev = ulCur;
    }

    GLI_g_pIndexArray = a_sIndex;
    if (nFront == 4) {
        M_SetTriangle(a_stFront, a_sFrontIndex, 0, 2, 3);
        M_SendTriangleAndRestore();
        M_SetTriangle(a_stFront, a_sFrontIndex, 0, 1, 2);
        M_SendTriangleAndRestore();
        M_SetTriangle(a_stBack, a_sBackIndex, 0, 1, 2);
    } else {
        M_SetTriangle(a_stBack, a_sBackIndex, 0, 2, 3);
        M_SendTriangleAndRestore();
        M_SetTriangle(a_stBack, a_sBackIndex, 0, 1, 2);
        M_SendTriangleAndRestore();
        M_SetTriangle(a_stFront, a_sFrontIndex, 0, 1, 2);
    }
    GLI_PIPELINE_ADVANCE_AND_CALL();
    GLI_g_pIndexArray = pSaveIndex;
}
#undef M_SendTriangleAndRestore
#undef M_SetTriangle
#undef M_TMUUV
#undef M_PlaneDistance
#undef M_PlaneNZ
#undef M_PlaneNY
#undef M_PlaneNX
#undef M_PlaneA
#undef M_Flag
#undef M_CtxProjected
#undef M_CtxVertex

void __cdecl GLI_DRV_xSendSpriteToClip_TRIANGLES(unsigned int *param_1, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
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
    GLI_BeforeDraw();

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

    GLI_AfterDraw();
}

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
    GLI_BeforeDraw();

    GLI_g_a_stStagingVertex[0].x = p_stVertex[0].xX;
    GLI_g_a_stStagingVertex[0].y = p_stVertex[0].xY;
    GLI_g_a_stStagingVertex[0].oow = p_stVertex[0].xOoZ;
    GLI_g_a_stStagingVertex[1].x = p_stVertex[1].xX;
    GLI_g_a_stStagingVertex[1].y = p_stVertex[1].xY;
    GLI_g_a_stStagingVertex[1].oow = p_stVertex[1].xOoZ;
    GLI_g_a_stStagingVertex[2].x = p_stVertex[2].xX;
    GLI_g_a_stStagingVertex[2].y = p_stVertex[2].xY;
    GLI_g_a_stStagingVertex[2].oow = p_stVertex[2].xOoZ;

    *(unsigned long *)&GLI_g_a_stStagingVertex[2].r =
    *(unsigned long *)&GLI_g_a_stStagingVertex[1].r =
    *(unsigned long *)&GLI_g_a_stStagingVertex[0].r = 0xFFFFFFFF;
    GLI_g_pUVSrc[0] = &p_stUV[0].xU;
    GLI_g_pUVSrc[1] = &p_stUV[1].xU;
    GLI_g_pUVSrc[2] = &p_stUV[2].xU;
    GLI_g_pIndexArray = a_sIndex;
    GLI_g_pPipelineCursor = &GLI_g_PipelineLabels[0];
    (*GLI_g_PipelineLabels[0])();

    GLI_AfterDraw();
}
