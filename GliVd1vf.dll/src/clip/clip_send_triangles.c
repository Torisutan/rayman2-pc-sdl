#include "GliVd1vf/GliVd1vf_State.h"
#include "GEO/GEO_types.h"
#include "GLI/GLI_types.h"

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
    GLI_SnapshotClipWindow();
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
    GLI_ResetStagingCursor();

    GLI_g_pIndexArray = (short *)p_stElement->d_stListOfFacesTripled;
    GLI_g_pAltIndexArray = (short *)p_stElement->d_stListOfFacesTripledIndexUV;
    for (xNbFaces = p_stElement->xNbFaces; xNbFaces--; ) {
        GLI_g_pPipelineCursor = &GLI_g_PipelineLabels[0];
        (*GLI_g_PipelineLabels[0])();
        GLI_g_pIndexArray += 3;
        GLI_g_pAltIndexArray += 3;
    }

    GLI_FlushStagedPrimitives();
}
