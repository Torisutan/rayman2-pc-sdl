#include "GliVd1vf/GliVd1vf_State.h"
#include "GEO/GEO_types.h"
#include "GLI/Camera.h"

#define GLI_PIPELINE_ADVANCE_AND_CALL() \
    do { GLI_g_pPipelineCursor++; (*GLI_g_pPipelineCursor)(); } while (0)

#define M_GV(i) (GLI_g_a_stStagingVertex[i])
#define M_TMU(i) (GLI_g_a_stStagingVertex[i].tmuvtx[GLI_g_xCurrentTMU])
#define M_lBits(xFloat) (*(long *)&(xFloat))

void GLI_PL_BackfaceCullA(void)
{
    float xCross = (M_GV(0).x - M_GV(1).x) * (M_GV(2).y - M_GV(1).y) - (M_GV(0).y - M_GV(1).y) * (M_GV(2).x - M_GV(1).x);
    if (xCross < 0.0f) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
}

void GLI_PL_BackfaceCullB(void)
{
    float xCross = (M_GV(0).x - M_GV(1).x) * (M_GV(2).y - M_GV(1).y) - (M_GV(0).y - M_GV(1).y) * (M_GV(2).x - M_GV(1).x);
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
    long lGate;
    long lX0 = M_lBits(M_GV(0).x);
    long lX1 = M_lBits(M_GV(1).x);
    long lX2 = M_lBits(M_GV(2).x);

    if (lX0 & lX1 & lX2 & 0x80000000) return;
    lGate = M_lBits(GLI_g_ClipXGate);
    if (lX0 > lGate && lX1 > lGate && lX2 > lGate) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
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
    long lY0 = M_lBits(M_GV(0).y);
    long lY1 = M_lBits(M_GV(1).y);
    long lY2 = M_lBits(M_GV(2).y);
    long lGate;

    if (lY0 & lY1 & lY2 & 0x80000000) return;
    lGate = M_lBits(GLI_g_ClipYGate);
    if (lY0 > lGate && lY1 > lGate && lY2 > lGate) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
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
    long lX0 = M_lBits(M_GV(0).x);
    long lX2 = M_lBits(M_GV(2).x);
    long lX1 = M_lBits(M_GV(1).x);
    long lY0, lY1, lY2, lGate;

    if (lX0 & lX1 & lX2 & 0x80000000) return;
    lY0 = M_lBits(M_GV(0).y);
    lY1 = M_lBits(M_GV(1).y);
    lY2 = M_lBits(M_GV(2).y);
    if (lY0 & lY1 & lY2 & 0x80000000) return;
    lGate = M_lBits(GLI_g_ClipXGate);
    if (!(lX0 <= lGate || lX1 <= lGate || lX2 <= lGate)) return;
    lGate = M_lBits(GLI_g_ClipYGate);
    if (!(lY0 <= lGate || lY1 <= lGate || lY2 <= lGate)) return;
    GLI_PIPELINE_ADVANCE_AND_CALL();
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
#define M_CameraNear (GLI_g_GliBigGlobals->p_stCurrentCamera->xNear)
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

    ulFlags = (unsigned long)M_lBits(M_GV(2).oow) >> 31;
    nOut = 0;
    ulPrev = 2;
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
        pSave = ++GLI_g_pPipelineCursor;
        (*pSave)();
        M_GV(0) = a_stOut[0];
        M_GV(1) = a_stOut[1];
        M_GV(2) = a_stOut[2];
        GLI_g_pPipelineCursor = pSave;
        GLI_g_pUVSrc[0] = &a_stOut[0].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[1] = &a_stOut[1].tmuvtx[GLI_g_xCurrentTMU].sow;
        GLI_g_pUVSrc[2] = &a_stOut[2].tmuvtx[GLI_g_xCurrentTMU].sow;
        (*pSave)();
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
#undef M_CtxVertex

#define M_CoordMinusBound(v, b) ((v) - (b))
#define M_BoundMinusCoord(v, b) ((b) - (v))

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
    if ((((unsigned long)(M_Dist(M_lBits(M_GV(0).Coord), M_lBits(xBound)) | M_lBits(M_GV(0).Coord)) >> 31) \
         + ((unsigned long)(M_Dist(M_lBits(M_GV(1).Coord), M_lBits(xBound)) | M_lBits(M_GV(1).Coord)) >> 31) \
         + ((unsigned long)(M_Dist(M_lBits(M_GV(2).Coord), M_lBits(xBound)) | M_lBits(M_GV(2).Coord)) >> 31)) == 0) { \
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
                                                                  fT * M_GV(ulPrev).oow / a_stOut[nOut].oow); \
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
                                                                  fT * M_GV(ulCur).oow / a_stOut[nOut].oow); \
            a_stUV[nOut].xU = (M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT + M_UV(ulPrev)->xU; \
            a_stUV[nOut].xV = (M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT + M_UV(ulPrev)->xV; \
            nOut++; \
            break; \
        } \
        ulPrev = ulCur; \
        fPrev = fCur; \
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
        pSave = ++GLI_g_pPipelineCursor; \
        (*pSave)(); \
        M_GV(0) = a_stOut[0]; \
        M_GV(1) = a_stOut[1]; \
        M_GV(2) = a_stOut[2]; \
        GLI_g_pUVSrc[0] = &a_stUV[0].xU; \
        GLI_g_pUVSrc[1] = &a_stUV[1].xU; \
        GLI_g_pUVSrc[2] = &a_stUV[2].xU; \
        GLI_g_pPipelineCursor = pSave; \
        (*pSave)(); \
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

#define M_CtxVertex(i) (&GLI_g_GliBigGlobals->GLI_TurnedScaledDisplecedPoint[i])
#define M_CtxProjected(i) (&GLI_g_GliBigGlobals->GLI_ScreenPoint[i])
#define M_Flag(i) (GLI_g_GliBigGlobals->GLI_aDEF_xWaterPlaneDepth[i])

#define M_PlaneA (*(float *)&GLI_g_GliBigGlobals->xWaterPlaneDistance)
#define M_PlaneNX (GLI_g_GliBigGlobals->stWaterPlanNormale.xX)
#define M_PlaneNY (GLI_g_GliBigGlobals->stWaterPlanNormale.xY)
#define M_PlaneNZ (GLI_g_GliBigGlobals->stWaterPlanNormale.xZ)
#define M_TMUUV(stVertex) (*(GLI_tdst2DUVValues *)&(stVertex).tmuvtx[GLI_g_xCurrentTMU].sow)
void GLI_PL_FlagClip(void)
{
    GrVertex a_stOut[4];
    short a_sOutIndex[4];
    short a_sIndex[3];
    short *pSaveIndex;
    GLI_tdstAligned3DVector *pIn, *pOut, *pNew;
    GLI_tdstAligned2DVector *pProj;
    float fT, fCur, fPrev, fDist;
    unsigned long ulFlags, nOut, ulCur, ulPrev, nOutside;
    short sNew;
    GLI_PipelineLabel *pSave;

    nOutside = ((unsigned long)M_lBits(M_Flag(GLI_g_pIndexArray[0])) >> 31)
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
    fPrev = M_Flag(GLI_g_pIndexArray[2]);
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
            fDist = M_PlaneNX * pNew->xX + M_PlaneNY * pNew->xY + M_PlaneNZ * pNew->xZ - M_PlaneA;
            pNew->xX -= fDist * M_PlaneNX;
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
            fDist = M_PlaneNX * pNew->xX + M_PlaneNY * pNew->xY + M_PlaneNZ * pNew->xZ - M_PlaneA;
            pNew->xX -= fDist * M_PlaneNX;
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
        ulPrev = ulCur;
        fPrev = fCur;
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
    short a_sFrontIndex[4];
    short a_sBackIndex[4];
    short a_sIndex[3];
    short *pSaveIndex;
    GLI_tdstAligned3DVector *pIn, *pOut, *pNew;
    GLI_tdstAligned2DVector *pProj;
    float fT, fCur, fPrev, fDist;
    unsigned long ulFlags, nFront, nBack, ulCur, ulPrev, nOutside;
    short sNew;
    GLI_PipelineLabel *pSave;

    nOutside = ((unsigned long)M_lBits(M_Flag(GLI_g_pIndexArray[0])) >> 31)
               + ((unsigned long)M_lBits(M_Flag(GLI_g_pIndexArray[1])) >> 31)
               + ((unsigned long)M_lBits(M_Flag(GLI_g_pIndexArray[2])) >> 31);
    if (nOutside == 3 || nOutside == 0) {
        GLI_PIPELINE_ADVANCE_AND_CALL();
        return;
    }

    pSaveIndex = GLI_g_pIndexArray;
    nFront = 0;
    nBack = 0;
    sNew = ((GEO_tdstGeometricObject *)GLI_g_GliBigGlobals->p_stObj)->xNbPoints;
    pNew = M_CtxVertex(sNew);
    pProj = M_CtxProjected(sNew);
    fPrev = M_Flag(GLI_g_pIndexArray[2]);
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
            fDist = M_PlaneNX * pNew->xX + M_PlaneNY * pNew->xY + M_PlaneNZ * pNew->xZ - M_PlaneA;
            pNew->xX -= fDist * M_PlaneNX;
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
            a_stBack[nBack].tmuvtx[GLI_g_xCurrentTMU].sow = (M_UV(ulPrev)->xU - M_UV(ulCur)->xU) * fT + M_UV(ulCur)->xU;
            a_stBack[nBack].tmuvtx[GLI_g_xCurrentTMU].tow = (M_UV(ulPrev)->xV - M_UV(ulCur)->xV) * fT + M_UV(ulCur)->xV;
            a_sBackIndex[nBack] = sNew;
            a_sFrontIndex[nFront] = sNew;
            nFront++;
            nBack++;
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
            fDist = M_PlaneNX * pNew->xX + M_PlaneNY * pNew->xY + M_PlaneNZ * pNew->xZ - M_PlaneA;
            pNew->xX -= fDist * M_PlaneNX;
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
            a_stBack[nBack].tmuvtx[GLI_g_xCurrentTMU].sow = (M_UV(ulCur)->xU - M_UV(ulPrev)->xU) * fT + M_UV(ulPrev)->xU;
            a_stBack[nBack].tmuvtx[GLI_g_xCurrentTMU].tow = (M_UV(ulCur)->xV - M_UV(ulPrev)->xV) * fT + M_UV(ulPrev)->xV;
            a_sBackIndex[nBack] = sNew;
            a_sFrontIndex[nFront] = sNew;
            nFront++;
            nBack++;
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
        ulPrev = ulCur;
        fPrev = fCur;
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
#undef M_PlaneNZ
#undef M_PlaneNY
#undef M_PlaneNX
#undef M_PlaneA
#undef M_Flag
#undef M_CtxProjected
#undef M_CtxVertex
