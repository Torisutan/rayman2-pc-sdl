#include <string.h>
#include "POS/POS_types.h"
#include "GLI/light.h"

GEO_tdstColor GLI_stFogColor;   /* 0x00504000 */
MTH_tdxReal GLI_xFogNear;   /* 0x00503D74 */
MTH_tdxReal GLI_xFogFar;   /* 0x00503D70 */
MTH_tdxReal GLI_xFogInfinite;   /* 0x00503DA4 */
MTH_tdxReal GLI_xFogBlendNear;   /* 0x00503D6C */
MTH_tdxReal GLI_xFogBlendFar;   /* 0x00503D64 */
ACP_tdxBool	GLI_g_bSaveFog;   /* 0x00503D68 */
tdstFogParams	GLI_g_stSaveFog;   /* 0x00503D80 */

#include "GLI/light_st.h"
#if defined(RAYMAN2_ADVANCED_SETTINGS)
#include "GLI/GLD.h"
#endif /* RAYMAN2_ADVANCED_SETTINGS */

#include <math.h>
#include <string.h>
#include "POS/POS_types.h"
#include "GLI/misc_trivial.h"
#include "HIE/HIE_globals.h"
#include "SAI/SAI.h"
#include "GEO/GeoMem.h"

struct GLI_tdstLight_ *gs_aDEF_p_CurrentListOfLight[C_lMaxLightInViewport];

unsigned char g_ucTableOfActiveLightsForChar[C_lMaxLightInViewport];

#include "GLI/Object.h"
#include "GLI/GLI_globals.h"
#include "GLI/GLI_BigGlobals.h"

#include "POS/POS_types.h"
#include "GLI/light_st.h"
#include "GLI/GLI_BigGlobals.h"
#include "GLI/light.h"

void        (*GLI_PC_g_pfnBlendLightColour)(void) = NULL;    /* 0x004A7288 */
MTH3D_tdstVector GLI_PC_g_stLocalOrigin = { 0 };             /* 0x004A7290 */
float        *GLI_PC_g_pxLightColour = NULL;                 /* 0x004A729C */
float        *GLI_PC_g_pxAccumCursor = NULL;                 /* 0x004A72A0 */
float         GLI_PC_g_xLightFactor = 0.0f;                  /* 0x004A72A4 */

#include "MTH/MTH_fopt.h"

void __cdecl GLI_PC_fn_vBlendLightColorRGBA(void);

void __cdecl GLI_PC_fn_vBlendLightColorRGB(void);

void __cdecl GLI_PC_fn_vBlendLightAlpha(void);

#include "GLI/Proj.h"

#include "GLI/watrplan.h"
#include "GLI/Object.h"
#include "GLI/Texture.h"
#include "ISI/ISI_Ext.h"

/* 0x00487850 */
MTH_tdxReal	GLI_fn_xFogGetFar(struct GLI_tdstLight_ *p_stLight)
{
	return p_stLight->xFar;
}

long __cdecl GLI_lGetLightType(struct GLI_tdstLight_ *p_stLight)
{
    return p_stLight->lTypeOfLight;
}

#include "GLI/GLI_BigGlobals.h"

/* 0x0044AE80 */
void __cdecl GLI_vResetTableOfActiveLightsForChar(char _cValue)
{
    memset((void *)g_ucTableOfActiveLightsForChar, (int)_cValue, C_lMaxLightInViewport);
}

void __cdecl GLI_vSetLightActivityForChar(int iNum, unsigned char ucState)
{
    g_ucTableOfActiveLightsForChar[iNum] = ucState;
}

#include "GLI/light_st.h"

unsigned char __cdecl GLI_bDoesLightAffectBV(struct GLI_tdstLight_ *p_stLight, MTH3D_tdstVector *p_stCenter, MTH_tdxReal xRadius)
{
    MTH_tdxReal xDist;

    switch (p_stLight->lTypeOfLight)
    {
    case GLI_C_lSphericalLight:
    case GLI_C_lHotSpotLight:
        {
            MTH3D_tdstVector stDist;
            MTH_tdxReal xReach;

            xReach = MTH_M_xAdd(p_stLight->xFar, xRadius);
            MTH3D_M_vSubVector(&stDist, p_stCenter, &p_stLight->stMatrix.stTranslationVectorPriv);
            xDist = MTH3D_M_xSqrVector(&stDist);
            xRadius = MTH_M_xSqr(xReach);
        }
        break;
    case GLI_C_lParallelLight_With_Limit:
        {
            MTH3D_tdstVector stDist;
            MTH_tdxReal xReach;

            xReach = MTH_M_xAdd(p_stLight->xRadius, xRadius);
            MTH3D_M_vSubVector(&stDist, p_stCenter, &p_stLight->stMatrix.stTranslationVectorPriv);
            xDist = MTH3D_M_xSqrVector(&stDist);
            xRadius = MTH_M_xSqr(xReach);
        }
        break;
    case GLI_C_lParallelLight:
    case GLI_C_lAmbientLight:
        return 1;
    default:
        return 1;
    }

    return MTH_M_bGreater(xRadius, xDist);
}

void __cdecl GLI_vAddLightToViewport(struct GLD_tdstViewportAttributes_ *p_stVpt,
                                     struct GLI_tdstLight_ *p_stLight)
{
    long lNb = gs_CurrentNumberOfLightInViewport;
    if (lNb == C_lMaxLightInViewport)
    {
        return;
    }
    gs_aDEF_p_CurrentListOfLight[lNb] = p_stLight;
    gs_CurrentNumberOfLightInViewport = lNb + 1;
}

void GLI_vPopLightsInViewport(struct GLD_tdstViewportAttributes_ *p_stVpt , unsigned long lNbLightsToPop)
{
    gs_CurrentNumberOfLightInViewport -= lNbLightsToPop;
    if (gs_CurrentNumberOfLightInViewport < 0)
    {
        gs_CurrentNumberOfLightInViewport = 0;
    }
}

void __cdecl GLI_vClearListOfLightInViewport(struct GLD_tdstViewportAttributes_ *p_stVpt)
{
    gs_CurrentNumberOfLightInViewport = 0;
}

void __cdecl GLI_xSetViewportLightsOnOff(unsigned char bOnOff)
{
    int i;
    for (i = 0; i < gs_CurrentNumberOfLightInViewport; i++)
    {
        gs_aDEF_p_CurrentListOfLight[i]->bValid = bOnOff;
    }
}

void __cdecl GLI_xCreateLight(struct GLI_tdstLight_ **p_hLight, long lTypeOfLight)
{
	GEO_M_CPAMalloc(*p_hLight,struct GLI_tdstLight_ *,sizeof ( struct GLI_tdstLight_) ,E_uwGEONotEnoughtMemory );

    if (*p_hLight != NULL) {
        (*p_hLight)->lTypeOfLight = lTypeOfLight;
        (*p_hLight)->b_lOnOff = 1;
        (*p_hLight)->stColor.xR = MTH_M_xConstFloatToReal(0.8f);
        (*p_hLight)->stColor.xG = MTH_M_xConstFloatToReal(0.8f);
        (*p_hLight)->stColor.xB = MTH_M_xConstFloatToReal(0.8f);
        (*p_hLight)->stColor.xA = MTH_M_xConstFloatToReal(0.8f);
        (*p_hLight)->stZBuffer.p_xZBufferMap = NULL;
        (*p_hLight)->bValid = 1;
        (*p_hLight)->bIsPainting = 0;
        GLI_vSetObjectLighted(*p_hLight, 3);
        (*p_hLight)->stBackgroundColor.xR = MTH_C_ZERO;
        (*p_hLight)->stBackgroundColor.xG = MTH_C_ZERO;
        (*p_hLight)->stBackgroundColor.xB = MTH_C_ZERO;
        (*p_hLight)->stBackgroundColor.xA = MTH_C_ZERO;
    }
}

void __cdecl GLI_vCopyLight(struct GLI_tdstLight_ *p_stLightDst, struct GLI_tdstLight_ *p_stLightSrc)
{
    memcpy(p_stLightDst, p_stLightSrc, sizeof(struct GLI_tdstLight_));
}

void __cdecl GLI_vStoreLightForInit(struct GLI_tdstLight_ *p_stLight, SAI_tdeFlags eUserFlags)
{
    SAI_fn_bInsertLongInTable((char *)&p_stLight->b_lOnOff, eUserFlags);
    SAI_fn_bInsertLongInTable((char *)&p_stLight->lTypeOfLight, eUserFlags);
    SAI_fn_bInsertFloatInTable((char *)&p_stLight->xFar, eUserFlags);
    SAI_fn_bInsertFloatInTable((char *)&p_stLight->xNear, eUserFlags);
    SAI_fn_bInsertFloatInTable((char *)&p_stLight->xLittleAlpha, eUserFlags);
    SAI_fn_bInsertFloatInTable((char *)&p_stLight->xBigAlpha, eUserFlags);
    SAI_fn_bInsertFloatInTable((char *)&p_stLight->xLittleTangent, eUserFlags);
    SAI_fn_bInsertFloatInTable((char *)&p_stLight->xBigTangent, eUserFlags);
    SAI_fn_bInsertFloatInTable((char *)&p_stLight->stColor.xR, eUserFlags);
    SAI_fn_bInsertFloatInTable((char *)&p_stLight->stColor.xG, eUserFlags);
    SAI_fn_bInsertFloatInTable((char *)&p_stLight->stColor.xB, eUserFlags);
    SAI_fn_bInsertFloatInTable((char *)&p_stLight->stColor.xA, eUserFlags);
    SAI_fn_bInsertCharInTable((char *)&p_stLight->ucObjectLighted, eUserFlags);
}

void __cdecl GLI_vRemoveLightForInit(struct GLI_tdstLight_ *p_stLight, SAI_tdeFlags eUserFlags)
{
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->b_lOnOff, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->lTypeOfLight, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->xFar, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->xNear, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->xLittleAlpha, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->xBigAlpha, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->xLittleTangent, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->xBigTangent, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->stColor.xR, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->stColor.xG, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->stColor.xB, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->stColor.xA, eUserFlags);
    SAI_fn_bRemoveValueFromTable((char *)&p_stLight->ucObjectLighted, eUserFlags);
}

void GLI_vSpecularOff()
{
}

void __cdecl GLI_xSetLightState(struct GLI_tdstLight_ *p_stLight, long b_lOnOff)   /* 0x00426F40 */
{
    p_stLight->b_lOnOff = b_lOnOff;
}

void __cdecl GLI_xGetLightState(struct GLI_tdstLight_ *p_stLight, long *pb_lOnOff) /* 0x00426F50 */
{
    *pb_lOnOff = p_stLight->b_lOnOff;
}

void __cdecl GLI_xSetLightColor(struct GLI_tdstLight_ *p_stLight, struct GEO_tdstColor_ *p_stColor) /* 0x00426F60 */
{
    p_stLight->stColor = *p_stColor;
}

void __cdecl GLI_vFogGetColor(struct GLI_tdstLight_ *p_stLight, struct GEO_tdstColor_ *p_stOutColor)
{

    *p_stOutColor = p_stLight->stColor;
}

void __cdecl GLI_xSetLightMatrix(struct GLI_tdstLight_ *p_stLight, POS_tdstCompletePosition *p_stMatrix) /* 0x00426FC0 */
{

    p_stLight->stMatrix = *p_stMatrix;
}

void __cdecl GLI_vSetLightNearFar(struct GLI_tdstLight_ *p_stLight, MTH_tdxReal xNear, MTH_tdxReal xFar) /* 0x00426FE0 */
{
    p_stLight->xNear = xNear;
    p_stLight->xFar = xFar;
}

void __cdecl GLI_vGetLightNearFar(struct GLI_tdstLight_ *p_stLight, MTH_tdxReal *p_xNear, MTH_tdxReal *p_xFar) /* 0x00427000 */
{
    *p_xNear = p_stLight->xNear;
    *p_xFar  = p_stLight->xFar;
}

void __cdecl GLI_vSetLightAlphas(struct GLI_tdstLight_ *p_stLight, MTH_tdxReal xLittleAlpha, MTH_tdxReal xBigAlpha) /* 0x00427020 */
{
    p_stLight->xLittleAlpha = xLittleAlpha;
    p_stLight->xBigAlpha = xBigAlpha;
    p_stLight->xLittleTangent = (float)tan(xLittleAlpha * 0.5);
    p_stLight->xBigTangent = (float)tan(xBigAlpha    * 0.5);
}

void __cdecl GLI_vGetLightAlphas(struct GLI_tdstLight_ *p_stLight, MTH_tdxReal *p_xLittleAlpha, MTH_tdxReal *p_xBigAlpha) /* 0x00427060 */
{
    *p_xLittleAlpha = p_stLight->xLittleAlpha;
    *p_xBigAlpha    = p_stLight->xBigAlpha;
}

void __cdecl GLI_vSetLightType(struct GLI_tdstLight_ *p_stLight, long lNewType) /* 0x00427080 */
{

    p_stLight->lTypeOfLight = lNewType;
}

void __cdecl GLI_xGetLightBackgroundColor(struct GLI_tdstLight_ *p_stLight, struct GEO_tdstColor_ *p_stColor)
{
    *p_stColor = p_stLight->stBackgroundColor;
}

unsigned char __cdecl GLI_ucGetObjectLighted(struct GLI_tdstLight_ *p_stLight)
{
    return p_stLight->ucObjectLighted;
}

void __cdecl GLI_vSetObjectLighted(struct GLI_tdstLight_ *p_stLight, unsigned char ucObjectLighted)
{
    p_stLight->ucObjectLighted = ucObjectLighted;
}

float __cdecl GLI_fn_xFogGetNear(struct GLI_tdstLight_ *p_stLight)       /* 0x004270E0 */
{
    return p_stLight->xNear;
}

float __cdecl GLI_fn_xFogGetInfinite(struct GLI_tdstLight_ *p_stLight)   /* 0x004270F0 */
{
    return p_stLight->xLittleAlpha;
}

float __cdecl GLI_fn_xFogGetBlendNear(struct GLI_tdstLight_ *p_stLight)  /* 0x00427100 */
{
    return p_stLight->xBigAlpha;
}

float __cdecl GLI_fn_xFogGetBlendFar(struct GLI_tdstLight_ *p_stLight)   /* 0x00427110 */
{
    return p_stLight->xIntensity_Min;
}

unsigned long __fastcall GLI_bIsObjectIntersectWithSphericalLight(struct GLI_tdstLight_ *p_stLight,
                                                          GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    unsigned long ulResult = 0xFUL;
    MTH3D_tdstVector stDiff;
    float            xDist;

    if (p_stGlobals->stRadiusOfCurrentBoundingSphere == 0.0f) {
        return 0xFUL;
    }
    /* 0x42715B */
    MTH3D_M_vSubVector(&stDiff, &p_stLight->stMatrix.stTranslationVectorPriv,
                       &p_stGlobals->stCenterOfCurrentBoundingSphere);
    xDist = MTH_fn_fSquareRootOpt(MTH3D_M_xSqrVector(&stDiff));

    if (p_stLight->xFar < xDist - p_stGlobals->stRadiusOfCurrentBoundingSphere) {
        return 0;
    }
    if (xDist + p_stGlobals->stRadiusOfCurrentBoundingSphere < p_stLight->xNear) {
        ulResult = 3UL;
    }
    return ulResult;
}

void __cdecl GLI_vSendObjectToSphericalLightNoScale(struct GLI_tdstLight_ *p_stLight, GEO_tdstGeometricObject *p_stVtxBlk,
                                                   float *p_xUnused, GLI_tdstInternalGlobalValuesFor3dEngine *p_stEngine)
{

    float  xNear2;
    float  xFar2;
    float  xInvSpan;
    MTH3D_tdstVector stDiff;
    MTH3D_tdstVector *p_xVtx;
    MTH3D_tdstVector *p_xNrm;
    MTH3D_tdstVector *p_xVtxEnd;
    float  xRsq;
    float  xSum;
    float  xInv;

    xNear2 = p_stLight->xNear * p_stLight->xNear;
    xFar2  = p_stLight->xFar * p_stLight->xFar;
    if (xNear2 != xFar2) {
        xInvSpan = 1.0f / (xFar2 - xNear2);
    } else {
        xInvSpan = 1.0f;
    }
    p_xVtx    = p_stVtxBlk->d_stListOfPoints;
    p_xVtxEnd = p_xVtx + p_stVtxBlk->xNbPoints;
    p_xNrm    = p_stVtxBlk->d_stListOfPointsNormals;

    while (p_xVtx < p_xVtxEnd) {
        MTH3D_M_vSubVector(&stDiff, p_xVtx, &GLI_PC_g_stLocalOrigin);
        if (((xSum = stDiff.xX * stDiff.xX) < xFar2)
            && ((xSum = stDiff.xY * stDiff.xY + xSum) < xFar2)) {
            xRsq = stDiff.xZ * stDiff.xZ + xSum;
            if (xRsq < xNear2) {
                GLI_PC_g_xLightFactor = MTH3D_M_xDotProductVector(p_xNrm, &stDiff);
                if (GLI_PC_g_xLightFactor < 0.0) {
                    xInv = MTH_fn_fInvSquareRootOpt(xRsq);
                    GLI_PC_g_xLightFactor = -(xInv * GLI_PC_g_xLightFactor);
                    (*GLI_PC_g_pfnBlendLightColour)();
                }
            } else if (xRsq < xFar2) {
                GLI_PC_g_xLightFactor = MTH3D_M_xDotProductVector(p_xNrm, &stDiff);
                if (GLI_PC_g_xLightFactor < 0.0) {
                    xInv = MTH_fn_fInvSquareRootOpt(xRsq);
                    GLI_PC_g_xLightFactor = (xRsq - xFar2) * xInv * xInvSpan * GLI_PC_g_xLightFactor;
                    (*GLI_PC_g_pfnBlendLightColour)();
                }
            }
        }
        p_xVtx++;
        GLI_PC_g_pxAccumCursor += 4;
        p_xNrm++;
    }
}

void __cdecl GLI_vSendObjectToSphericalLight(struct GLI_tdstLight_ *p_stLight, GEO_tdstGeometricObject *p_stVtxBlk,
                                                         float *p_xUnused, GLI_tdstInternalGlobalValuesFor3dEngine *p_stEngine)
{
    POS_tdstCompletePosition stCombined;
    MTH3D_tdstVector         stOrigin;
    float                    xMaxScale;
    float                    xScaleDev;
    float                    xNear2;
    float                    xFar2;
    float                    xScale;
    MTH3D_tdstVector         stDiff;
    float                    xRsq;
    float                    xInv;
    MTH3D_tdstVector        *p_xNrm;
    GLI_tdstAligned3DVector *p_xEng;
    GLI_tdstAligned3DVector *p_xEngEnd;
    MTH3D_tdstVector        *p_xVtx;

    (void)p_xUnused;
    xMaxScale = POS_fn_xGetMaxScale(p_stEngine->gs_st_CurrentMatrix);
    xScaleDev = MTH_M_xAbs(xMaxScale - 1.0f);
    if (xScaleDev < 0.05) {   /* 0x49C5F8 */
        GLI_vSendObjectToSphericalLightNoScale(p_stLight, p_stVtxBlk, p_xUnused, p_stEngine);
        return;
    }
    {
        xNear2 = p_stLight->xNear * p_stLight->xNear;
        xFar2  = p_stLight->xFar * p_stLight->xFar;
        if (xNear2 != xFar2) {
            xScale = xMaxScale / (xFar2 - xNear2);
        } else {
            xScale = xMaxScale;
        }
        POS_fn_vMulMatrixMatrix(&stCombined, p_stEngine->gs_st_CameraMatrix, &p_stLight->stMatrix);
        POS_fn_vGetTranslationVector(&stCombined, &stOrigin);

        p_xNrm    = p_stVtxBlk->d_stListOfPointsNormals;
        p_xEng    = p_stEngine->GLI_TurnedScaledDisplecedPoint;
        p_xEngEnd = p_xEng + p_stVtxBlk->xNbPoints;
        p_xVtx    = p_stVtxBlk->d_stListOfPoints;

        while (p_xEng < p_xEngEnd) {

            MTH3D_M_vSubVector(&stDiff, &stOrigin, (MTH3D_tdstVector *)p_xEng);
            if (((xRsq = stDiff.xX * stDiff.xX) < xFar2)
                && ((xRsq = stDiff.xY * stDiff.xY + xRsq) < xFar2)) {
                xRsq = stDiff.xZ * stDiff.xZ + xRsq;
                if (xNear2 <= xRsq) {
                    if (xRsq < xFar2) {
                        MTH3D_M_vSubVector(&stDiff, p_xVtx, &GLI_PC_g_stLocalOrigin);
                        GLI_PC_g_xLightFactor = MTH3D_M_xDotProductVector(p_xNrm, &stDiff);
                        if (GLI_PC_g_xLightFactor < 0.0) {
                            xInv = MTH_fn_fInvSquareRootOpt(xRsq);
                            GLI_PC_g_xLightFactor = (xRsq - xFar2) * xInv * xScale * GLI_PC_g_xLightFactor;
                            (*GLI_PC_g_pfnBlendLightColour)();
                        }
                    }
                } else if (xRsq == 0.0f) {
                    GLI_PC_g_xLightFactor = 1.0f;
                    (*GLI_PC_g_pfnBlendLightColour)();
                } else {
                    MTH3D_M_vSubVector(&stDiff, p_xVtx, &GLI_PC_g_stLocalOrigin);
                    GLI_PC_g_xLightFactor = MTH3D_M_xDotProductVector(p_xNrm, &stDiff);
                    if (GLI_PC_g_xLightFactor < 0.0) {
                        xInv = MTH_fn_fInvSquareRootOpt(xRsq);
                        GLI_PC_g_xLightFactor = -(xInv * xMaxScale * GLI_PC_g_xLightFactor);
                        (*GLI_PC_g_pfnBlendLightColour)();
                    }
                }
            }
            p_xEng++;
            GLI_PC_g_pxAccumCursor += 4;
            p_xVtx++;
            p_xNrm++;
        }
    }
}

void __cdecl GLI_vSendObjectToSphericalPaintingLight(struct GLI_tdstLight_ *p_stLight, GEO_tdstGeometricObject *p_stObj,
                                                       float *p_xAccum, GLI_tdstInternalGlobalValuesFor3dEngine *p_stEngine)
{
    POS_tdstCompletePosition stCombined;
    MTH3D_tdstVector         stOrigin;
    float                    xNear2;
    float                    xFar2;
    float                    xInvSpan;
    float                    xMaxScale;
    MTH3D_tdstVector         stDiff;
    float                    xDist2;
    float                    xFactor;
    GLI_tdstAligned3DVector *p_stVtx;
    GLI_tdstAligned3DVector *p_stVtxEnd;

    /* 0x42772F */
    xNear2 = MTH_M_xSqr(p_stLight->xNear);
    xFar2  = MTH_M_xSqr(p_stLight->xFar);
    if (xNear2 != xFar2) {
        xInvSpan = 1.0f / (xFar2 - xNear2);
    } else {
        xInvSpan = 1.0f;
    }
    xMaxScale = POS_fn_xGetMaxScale(p_stEngine->gs_st_CurrentMatrix);
    POS_fn_vMulMatrixMatrix(&stCombined, p_stEngine->gs_st_CameraMatrix, &p_stLight->stMatrix);
    POS_fn_vGetTranslationVector(&stCombined, &stOrigin);

    p_stVtx    = p_stEngine->GLI_TurnedScaledDisplecedPoint;
    p_stVtxEnd = p_stVtx + p_stObj->xNbPoints;
    for (; p_stVtx < p_stVtxEnd; p_stVtx++, p_xAccum += 4) {
        /* 0x4277DA */
        MTH3D_M_vSubVector(&stDiff, &stOrigin, (MTH3D_tdstVector *)p_stVtx);
        if (((xDist2 = stDiff.xX * stDiff.xX) < xFar2)
            && ((xDist2 = stDiff.xY * stDiff.xY + xDist2) < xFar2)) {
            xDist2 = stDiff.xZ * stDiff.xZ + xDist2;
            /* 0x427833 */
            if (xDist2 < xNear2) {
                if (xDist2 != 0.0f)
                    xFactor = xMaxScale;
                else
                    xFactor = 1.0f;
            } else if (xDist2 < xFar2) {
                xFactor = (xFar2 - xDist2) * xMaxScale * xInvSpan;
            } else {
                continue;
            }
            if (p_stLight->ucIsAlpha != 1) {
                p_xAccum[0] = p_stLight->stColor.xR * xFactor + p_xAccum[0];
                p_xAccum[1] = p_stLight->stColor.xG * xFactor + p_xAccum[1];
                p_xAccum[2] = p_stLight->stColor.xB * xFactor + p_xAccum[2];
                if (p_stLight->ucIsAlpha != 0)
                    continue;
            }
            p_xAccum[3] = p_stLight->stColor.xA * xFactor + p_xAccum[3];
        }
    }
}

void __cdecl GLI_vSendObjectToSphericalLightMain(struct GLI_tdstLight_ *p_stLight, GEO_tdstGeometricObject *p_stVtxBlk,
                                                  float *p_xOut, GLI_tdstInternalGlobalValuesFor3dEngine *p_stEngine)
{
    unsigned char ucColourMode;

    if (GLI_bIsObjectIntersectWithSphericalLight(p_stLight, p_stEngine) != 0) {
        if (p_stLight->bIsPainting != 0) {
            GLI_vSendObjectToSphericalPaintingLight(p_stLight, p_stVtxBlk, p_xOut, p_stEngine);
            return;
        }
        ucColourMode = p_stLight->ucIsAlpha;
        if (ucColourMode == 1) {
            GLI_PC_g_pfnBlendLightColour = GLI_PC_fn_vBlendLightAlpha;
        } else {
            GLI_PC_g_pfnBlendLightColour = GLI_PC_fn_vBlendLightColorRGB;
            if (ucColourMode != 2) {
                GLI_PC_g_pfnBlendLightColour = GLI_PC_fn_vBlendLightColorRGBA;
            }
        }
        GLI_PC_g_pxAccumCursor = p_xOut;
        GLI_PC_g_pxLightColour = &p_stLight->stColor.xR;

        if ((p_stEngine->lClippingModeMask & 0x800L) == 0) {
            POS_fn_vInvertMatrix(&p_stEngine->gs_st_CurrentMatrixInverted, p_stEngine->gs_st_CurrentMatrix);
            p_stEngine->lClippingModeMask = p_stEngine->lClippingModeMask | 0x800L;
        }

        MTH3D_M_vMulMatrixVector(&GLI_PC_g_stLocalOrigin,
                                 &p_stEngine->gs_st_CurrentMatrixInverted.stTransformMatrixPriv,
                                 &p_stLight->stMatrix.stTranslationVectorPriv);
        MTH3D_M_vAddVector(&GLI_PC_g_stLocalOrigin,
                           &p_stEngine->gs_st_CurrentMatrixInverted.stTranslationVectorPriv,
                           &GLI_PC_g_stLocalOrigin);
        GLI_vSendObjectToSphericalLight(p_stLight, p_stVtxBlk, p_xOut, p_stEngine);
    }
}

/* 0x004A729C */
void __cdecl GLI_PC_fn_vBlendLightColorRGBA(void)
{
    GLI_PC_g_pxAccumCursor[0] = GLI_PC_g_pxLightColour[0] * GLI_PC_g_xLightFactor + GLI_PC_g_pxAccumCursor[0];
    GLI_PC_g_pxAccumCursor[1] = GLI_PC_g_pxLightColour[1] * GLI_PC_g_xLightFactor + GLI_PC_g_pxAccumCursor[1];
    GLI_PC_g_pxAccumCursor[2] = GLI_PC_g_pxLightColour[2] * GLI_PC_g_xLightFactor + GLI_PC_g_pxAccumCursor[2];
    GLI_PC_g_pxAccumCursor[3] = GLI_PC_g_pxLightColour[3] * GLI_PC_g_xLightFactor + GLI_PC_g_pxAccumCursor[3];
}

void __cdecl GLI_PC_fn_vBlendLightColorRGB(void)
{
    GLI_PC_g_pxAccumCursor[0] = GLI_PC_g_pxLightColour[0] * GLI_PC_g_xLightFactor + GLI_PC_g_pxAccumCursor[0];
    GLI_PC_g_pxAccumCursor[1] = GLI_PC_g_pxLightColour[1] * GLI_PC_g_xLightFactor + GLI_PC_g_pxAccumCursor[1];
    GLI_PC_g_pxAccumCursor[2] = GLI_PC_g_pxLightColour[2] * GLI_PC_g_xLightFactor + GLI_PC_g_pxAccumCursor[2];
}

void __cdecl GLI_PC_fn_vBlendLightAlpha(void)
{
    float *p_xColour = GLI_PC_g_pxLightColour;
    float *p_xAccum  = GLI_PC_g_pxAccumCursor;
    p_xAccum[3] = p_xColour[3] * GLI_PC_g_xLightFactor + p_xAccum[3];
}

unsigned long __fastcall GLI_bIsObjectIntersectWithHotSpotLight(struct GLI_tdstLight_ *p_stLight,
                                                           GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    MTH3D_tdstVector stTrs;

    if (p_stGlobals->stRadiusOfCurrentBoundingSphere == 0.0f) {
        return 1UL;
    }
    POS_fn_vGetTranslationVector(&p_stLight->stMatrix, &stTrs);
    /* 0x427B5B */
    MTH3D_M_vSubVector(&stTrs, &stTrs, &p_stGlobals->stCenterOfCurrentBoundingSphere);
    if (p_stLight->xFar + p_stGlobals->stRadiusOfCurrentBoundingSphere > MTH_fn_fSquareRootOpt(MTH3D_M_xSqrVector(&stTrs))) {
        return 1UL;
    }
    return 0UL;
}

void __cdecl GLI_vSendObjectToHotSpotLight(struct GLI_tdstLight_ *p_stLight, GEO_tdstGeometricObject *p_stVtxBlk,
                                                     float *p_xOut, GLI_tdstInternalGlobalValuesFor3dEngine *p_stEngine)
{
    float axDepth[2500];
    POS_tdstCompletePosition stMat;
    float axP[3];
    float axQ[3];
    float axR[3];
    float axS[3];
    float axT[3];
    GLI_tdstAligned3DVector *p_xVtx;
    MTH3D_tdstVector *p_xNrmBase;
    float *p_xV;
    float *p_xN;
    float *p_xO;
    float xFarSq;
    float xNearSq;
    float xInvFarNear;
    float xInvRange;
    float xVR;
    float xVQ;
    float xVS;
    float xDx;
    float xDy;
    float xDz;
    float xSq;
    float xSum;
    float xRatio;
    float xDist2;
    float xAtt;
    float xW;
    float xInv;
    float xAbs;
    long  lCellX;
    long  lCellY;
    long  lHalf;
    int   iVtx;

    /* 0x427C0D */
    xFarSq = p_stLight->xFar * p_stLight->xFar;
    xNearSq = p_stLight->xNear * p_stLight->xNear;
    if (p_stLight->xFar - p_stLight->xNear == 0.0f) {
        xInvFarNear = 1.0f;
    } else {
        xInvFarNear = 1.0f / (xFarSq - xNearSq);
    }
    xInvRange = p_stLight->xBigTangent - p_stLight->xLittleTangent;
    if (xInvRange == 0.0f) {
        xInvRange = 1.0f;
    } else {
        xInvRange = 1.0f / xInvRange;
    }

    POS_fn_vInvertIsoMatrix(&stMat, p_stEngine->gs_st_CurrentMatrix);
    POS_fn_vMulMatrixMatrix(&stMat, &stMat, &p_stLight->stMatrix);
    POS_fn_vGetRotationMatrix(&stMat, (MTH3D_tdstVector *)axP, (MTH3D_tdstVector *)axQ,
                              (MTH3D_tdstVector *)axR);
    POS_fn_vMulMatrixMatrix(&stMat, p_stEngine->gs_st_CameraMatrix, &p_stLight->stMatrix);
    POS_fn_vGetTranslationVector(&stMat, (MTH3D_tdstVector *)axT);
    POS_fn_vGetRotationMatrix(&stMat, (MTH3D_tdstVector *)axR, (MTH3D_tdstVector *)axQ,
                              (MTH3D_tdstVector *)axS);

    GLI_xSerialDotProductAligned((long)p_stVtxBlk->xNbPoints,
                                        p_stEngine->GLI_TurnedScaledDisplecedPoint, axDepth, axR);

    xVR = axR[0] * axT[0] + axR[1] * axT[1] + axR[2] * axT[2];
    xVQ = axQ[0] * axT[0] + axQ[1] * axT[1] + axQ[2] * axT[2];
    xVS = axS[0] * axT[0] + axS[1] * axT[1] + axS[2] * axT[2];

    p_xVtx = p_stEngine->GLI_TurnedScaledDisplecedPoint;
    p_xNrmBase = p_stVtxBlk->d_stListOfPointsNormals;

    /* 0x427D2D */
    if (p_stLight->stZBuffer.p_xZBufferMap != NULL) {
        for (iVtx = 0; iVtx < p_stVtxBlk->xNbPoints; iVtx++) {
            p_xV = &p_xVtx[iVtx].xX;
            p_xN = &p_xNrmBase[iVtx].xX;
            p_xO = p_xOut + 4 * iVtx;
            xDx = xVR - axDepth[iVtx];
            axDepth[iVtx] = 0.0f;
            if (!((xDx < p_stLight->xFar) && (0.0f < xDx))) {
                continue;
            }
            xDy = xVQ - (p_xV[0] * axQ[0] + p_xV[1] * axQ[1] + p_xV[2] * axQ[2]);
            if (!((xDy < p_stLight->xFar) && (-p_stLight->xFar < xDy))) {
                continue;
            }
            xDz = xVS - (p_xV[0] * axS[0] + p_xV[1] * axS[1] + p_xV[2] * axS[2]);
            if (!((xDz < p_stLight->xFar) && (-p_stLight->xFar < xDz))) {
                continue;
            }
            xSq = xDx * xDx;
            if (xSq == 0.0f) {
                continue;
            }
            xSum = xDz * xDz + xDy * xDy;
            xRatio = MTH_fn_fInverseOpt(xSq) * xSum;
            if (!(xRatio < p_stLight->xBigTangent)) {
                continue;
            }
            xDist2 = xSq + xSum;
            if (!(xDist2 <= xFarSq)) {
                continue;
            }
            if (xNearSq <= xDist2) {
                xAtt = -((xDist2 - xFarSq) * xInvFarNear);
            } else {
                xAtt = 1.0f;
            }
            if (p_stLight->xLittleTangent < xRatio) {
                xAtt = -((xRatio - p_stLight->xBigTangent) * xInvRange * xAtt);
            }
            if (p_stLight->bIsPainting == 0) {
                if (xDist2 == 0.0f) {
                    xW = 1.0f;
                } else {
                    xW = (p_xN[1] * axP[1] + p_xN[0] * axP[0] + p_xN[2] * axP[2] + 1.0f) * 0.5f;
                }
            } else if (xDist2 == 0.0f) {
                xW = 1.0f;
            } else {
                xAbs = (xDist2 < 0.0f) ? -xDist2 : xDist2;
                xW = MTH_fn_fSquareRootOpt(axP[0] * axP[0] + axP[1] * axP[1] + axP[2] * axP[2]) * xAbs;
            }
            if (0.0f < xW) {
                xInv = MTH_fn_fInverseOpt(xDx);
                lCellX = (long)(p_stLight->stZBuffer.xCoefX * xDy * xInv);
                lCellY = (long)(p_stLight->stZBuffer.xCoefY * xDz * xInv);
                lHalf = p_stLight->stZBuffer.lSizeX >> 1;
                if (!((-lHalf < lCellX) && (lCellX < lHalf))) {
                    continue;
                }
                lHalf = p_stLight->stZBuffer.lSizeY >> 1;
                if (!((-lHalf < lCellY) && (lCellY < lHalf))) {
                    continue;
                }
                if (!(p_stLight->stZBuffer.p_xMiddleZBufferMap[lCellY * p_stLight->stZBuffer.lSizeX + lCellX] <= xInv)) {
                    continue;
                }
                xW = xW * xW * xAtt;
                axDepth[iVtx] = xDist2;
                if (p_stLight->ucIsAlpha != 1) {
                    p_xO[0] = p_stLight->stColor.xR * xW + p_xO[0];
                    p_xO[1] = p_stLight->stColor.xG * xW + p_xO[1];
                    p_xO[2] = p_stLight->stColor.xB * xW + p_xO[2];
                    if (p_stLight->ucIsAlpha != 0) {
                        continue;
                    }
                }
                p_xO[3] = p_stLight->stColor.xA * xW + p_xO[3];
            }
        }
    } else {
        for (iVtx = 0; iVtx < p_stVtxBlk->xNbPoints; iVtx++) {
            p_xV = &p_xVtx[iVtx].xX;
            p_xN = &p_xNrmBase[iVtx].xX;
            p_xO = p_xOut + 4 * iVtx;
            xDx = xVR - axDepth[iVtx];
            axDepth[iVtx] = 0.0f;
            if (!((xDx < p_stLight->xFar) && (0.0f < xDx))) {
                continue;
            }
            xDy = xVQ - (p_xV[0] * axQ[0] + p_xV[1] * axQ[1] + p_xV[2] * axQ[2]);
            if (!((xDy < p_stLight->xFar) && (-p_stLight->xFar < xDy))) {
                continue;
            }
            xDz = xVS - (p_xV[0] * axS[0] + p_xV[1] * axS[1] + p_xV[2] * axS[2]);
            if (!((xDz < p_stLight->xFar) && (-p_stLight->xFar < xDz))) {
                continue;
            }
            xSq = xDx * xDx;
            if (xSq == 0.0f) {
                continue;
            }
            xSum = xDz * xDz + xDy * xDy;
            xRatio = MTH_fn_fInverseOpt(xSq) * xSum;
            if (!(xRatio < p_stLight->xBigTangent)) {
                continue;
            }
            xDist2 = xSq + xSum;
            if (!(xDist2 <= xFarSq)) {
                continue;
            }
            if (xNearSq <= xDist2) {
                xAtt = -((xDist2 - xFarSq) * xInvFarNear);
            } else {
                xAtt = 1.0f;
            }
            if (p_stLight->xLittleTangent < xRatio) {
                xAtt = -((xRatio - p_stLight->xBigTangent) * xInvRange * xAtt);
            }
            if (p_stLight->bIsPainting == 0) {
                if (xDist2 == 0.0f) {
                    xW = 1.0f;
                } else {
                    xW = (p_xN[1] * axP[1] + p_xN[0] * axP[0] + p_xN[2] * axP[2] + 1.0f) * 0.5f;
                }
            } else if (xDist2 == 0.0f) {
                xW = 1.0f;
            } else {
                xAbs = (xDist2 < 0.0f) ? -xDist2 : xDist2;
                xW = MTH_fn_fSquareRootOpt(axP[0] * axP[0] + axP[1] * axP[1] + axP[2] * axP[2]) * xAbs;
            }
            if (0.0f < xW) {
                xW = xW * xAtt;
                axDepth[iVtx] = xDist2;
                if (p_stLight->ucIsAlpha != 1) {
                    p_xO[0] = p_stLight->stColor.xR * xW + p_xO[0];
                    p_xO[1] = p_stLight->stColor.xG * xW + p_xO[1];
                    p_xO[2] = p_stLight->stColor.xB * xW + p_xO[2];
                    if (p_stLight->ucIsAlpha != 0) {
                        continue;
                    }
                }
                p_xO[3] = p_stLight->stColor.xA * xW + p_xO[3];
            }
        }
    }
}

void __cdecl GLI_vSendObjectToAmbientLight(struct GLI_tdstLight_ *p_stLight, GEO_tdstGeometricObject *p_stObject,
                                           float *p_xAccum, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    unsigned char ucMode = p_stLight->ucIsAlpha;

    if (ucMode == 1) {
        p_xAccum[3] = p_stLight->stColor.xA + p_xAccum[3];
        return;
    }
    p_xAccum[0] = p_stLight->stColor.xR + p_xAccum[0];
    p_xAccum[1] = p_stLight->stColor.xG + p_xAccum[1];
    p_xAccum[2] = p_stLight->stColor.xB + p_xAccum[2];
    if (p_stLight->ucIsAlpha == 0) {
        p_xAccum[3] = p_stLight->stColor.xA + p_xAccum[3];
    }
}

void __cdecl GLI_vSendObjectToParallelLight(struct GLI_tdstLight_ *p_stLight, GEO_tdstGeometricObject *p_stVtxBlock,
                                                        float *p_xOut, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals)
{
    float axProj[2500];
    MTH3D_tdstMatrix *p_stMat;
    MTH3D_tdstVector *p_stIn;
    MTH3D_tdstVector stDir;
    float *p_xMat;
    float xSum;
    float *p_xProj;
    float *p_xWrite;
    float *p_xEnd;
    MTH3D_tdstVector stLine;
    short wCount;
    int   iVtx;
    unsigned char ucMode;

    p_stMat = &p_stGlobals->gs_st_CurrentMatrix->stRotationMatrixPriv;
    MTH3D_M_vGetLineInMatrix(&stLine, &p_stLight->stMatrix.stRotationMatrixPriv, 2);

    /* 0x4284F8 */
    p_xMat = &p_stMat->stCol_0.xX;
    xSum = stLine.xX * *p_xMat++;
    xSum = stLine.xY * *p_xMat++ + xSum;
    stDir.xX = stLine.xZ * *p_xMat++ + xSum;
    xSum = stLine.xX * *p_xMat++;
    xSum = stLine.xY * *p_xMat++ + xSum;
    stDir.xY = stLine.xZ * *p_xMat++ + xSum;
    xSum = stLine.xX * *p_xMat++;
    xSum = stLine.xY * *p_xMat++ + xSum;
    stDir.xZ = stLine.xZ * *p_xMat++ + xSum;

    wCount = p_stVtxBlock->xNbPoints;
    p_stIn = p_stVtxBlock->d_stListOfPointsNormals;
    for (p_xProj = axProj; p_xProj < axProj + wCount; p_xProj++) {
        *p_xProj = stDir.xX * p_stIn->xX;
        *p_xProj = stDir.xY * p_stIn->xY + *p_xProj;
        *p_xProj = stDir.xZ * p_stIn->xZ + *p_xProj;
        p_stIn++;
    }

    ucMode = p_stLight->ucIsAlpha;
    p_xWrite = p_xOut;
    p_xEnd = p_xOut + (int)wCount * 4;
    iVtx = 0;
    if (ucMode == 0) {
        while (p_xWrite < p_xEnd) {
            if ((MTH_M_ulInterpretFloatAsLong(axProj[iVtx])) & 0x80000000UL) {
                p_xWrite[0] = p_xWrite[0] - p_stLight->stColor.xR * axProj[iVtx];
                p_xWrite[1] = p_xWrite[1] - p_stLight->stColor.xG * axProj[iVtx];
                p_xWrite[2] = p_xWrite[2] - p_stLight->stColor.xB * axProj[iVtx];
                p_xWrite[3] = p_xWrite[3] - p_stLight->stColor.xA * axProj[iVtx];
            }
            p_xWrite += 4;
            iVtx++;
        }
    } else if (ucMode == 1) {
        while (p_xWrite < p_xEnd) {
            if ((MTH_M_ulInterpretFloatAsLong(axProj[iVtx])) & 0x80000000UL) {
                p_xWrite[3] = p_xWrite[3] - p_stLight->stColor.xA * axProj[iVtx];
            }
            p_xWrite += 4;
            iVtx++;
        }
    } else {
        while (p_xWrite < p_xEnd) {
            if ((MTH_M_ulInterpretFloatAsLong(axProj[iVtx])) & 0x80000000UL) {
                p_xWrite[0] = p_xWrite[0] - p_stLight->stColor.xR * axProj[iVtx];
                p_xWrite[1] = p_xWrite[1] - p_stLight->stColor.xG * axProj[iVtx];
                p_xWrite[2] = p_xWrite[2] - p_stLight->stColor.xB * axProj[iVtx];
            }
            p_xWrite += 4;
            iVtx++;
        }
    }
}

float __cdecl GLI_xGetParallelBoxCoefficient(float xValue, float xOuterLo, float xInnerLo,
                                         float xInnerHi, float xOuterHi)
{
    float xDenom;
    float xRes;

    xRes = MTH_C_ONE;
    if ((xValue < xOuterLo) || (xValue > xOuterHi)) {
        xRes = MTH_C_ZERO;
    }
    else if (xValue < xInnerLo) {
        xDenom = xInnerLo - xOuterLo;
        if (MTH_M_bDifferentZero(xDenom)) {
            /* 0x4286B0 */
            xRes = (xValue - xOuterLo) * MTH_fn_fInverseOpt(xDenom);
        }
    }
    else if (xValue > xInnerHi) {
        xDenom = xInnerHi - xOuterHi;
        if (MTH_M_bDifferentZero(xDenom)) {
            xRes = (xValue - xOuterHi) * MTH_fn_fInverseOpt(xDenom);
        }
    }
    return xRes;
}

float __cdecl GLI_xGetParallelBoxAlpha(struct GLI_tdstLight_ *p_stLight, MTH3D_tdstVector *p_stPos,
                                             MTH3D_tdstVector *p_stRef)
{
    float xSgnA;
    float xSgnB;
    float xF1;
    float xF2;
    float xF3;
    float xRes;

    /* 0x4287C6 */
    xSgnA = p_stPos->xZ;
    xSgnB = p_stRef->xZ;
    if (p_stLight->bIsPainting == 0) {
        /* 0x4287E1 */
        xSgnA = MTH_M_xSign(xSgnA);
        xSgnB = MTH_M_xSign(xSgnB);
        if (xSgnA == xSgnB) {
            return 0.0f;
        }
    }

    /* 0x428873 */
    xF1 = GLI_xGetParallelBoxCoefficient(p_stPos->xX, p_stLight->xExter_Min_Pos.xX, p_stLight->xInter_Min_Pos.xX,
                                  p_stLight->xInter_Max_Pos.xX, p_stLight->xExter_Max_Pos.xX);
    if (MTH_M_bEqualZero(xF1)) {
        return 0.0f;
    }
    xF2 = GLI_xGetParallelBoxCoefficient(p_stPos->xY, p_stLight->xExter_Min_Pos.xY, p_stLight->xInter_Min_Pos.xY,
                                  p_stLight->xInter_Max_Pos.xY, p_stLight->xExter_Max_Pos.xY);
    if (MTH_M_bEqualZero(xF2)) {
        return 0.0f;
    }
    xF3 = GLI_xGetParallelBoxCoefficient(p_stPos->xZ, p_stLight->xExter_Min_Pos.xZ, p_stLight->xInter_Min_Pos.xZ,
                                  p_stLight->xInter_Max_Pos.xZ, p_stLight->xExter_Max_Pos.xZ);
    if (MTH_M_bEqualZero(xF3)) {
        return 0.0f;
    }
    xRes = MTH_M_xMax(xF1, xF2);
    xRes = ((1.0f - xRes) * p_stLight->xIntensity_Min + p_stLight->xIntensity_Max * xRes) * xF3
           + (1.0f - xF3) * p_stLight->xIntensity_Min;
    return xRes;
}

void __cdecl GLI_vSendObjectToParallelLightOtherType(struct GLI_tdstLight_ *p_stLight, GEO_tdstGeometricObject *p_stVtxBlk,
                                                             float *p_xOut, GLI_tdstInternalGlobalValuesFor3dEngine *p_stEngine)
{
    POS_tdstCompletePosition stLightEng;
    POS_tdstCompletePosition stLightEngInv;
    POS_tdstCompletePosition stLightInv;
    POS_tdstCompletePosition stEngLightInv;
    MTH3D_tdstVector         stLightPos;
    MTH3D_tdstVector         stCentre;
    MTH3D_tdstVector         stVtxEng;
    MTH3D_tdstVector         stVtxLocal;
    MTH3D_tdstVector         stNrmLocal;
    MTH3D_tdstVector         stDiff;
    float                    xR2;
    float                    xRsq;
    float                    xW;
    long                     lInit;
    long                     lVtx;
    GLI_tdstAligned3DVector *p_xEng;

    lInit = 0;
    POS_fn_vMulMatrixMatrix(&stLightEng, p_stEngine->gs_st_CameraMatrix, &p_stLight->stMatrix);
    POS_fn_vMulMatrixVertex(&stLightPos, &stLightEng, &p_stLight->xCenterBox);
    POS_fn_vMulMatrixVertex(&stCentre, p_stEngine->gs_st_CameraMatrix,
                            &p_stEngine->stCenterOfCurrentBoundingSphere);
    POS_fn_xGetMaxScale(p_stEngine->gs_st_CurrentMatrix);
    /* 0x4289EC */
    xR2 = MTH_M_xSqr(p_stLight->xRadius);

    /* 0x4289FE */
    if (MTH_M_bDifferentZero(p_stEngine->stRadiusOfCurrentBoundingSphere)
#if defined(RAYMAN2_ADVANCED_SETTINGS)
        /* the scenery lit by its lights (SCT/Specif/SectLgt.c, the only way a map light gets
           here): the box light as the level's RLI holds it, per point without this test (the
           test returns when the object meets the light, so it lights no point of an object) */
        && GLD_PC_lGetQuality(GLD_PC_C_lQualitySceneryLights) != 1
#endif /* RAYMAN2_ADVANCED_SETTINGS */
        ) {
        /* 0x428A25 */
        MTH3D_M_vSubVector(&stDiff, &stLightPos, &stCentre);
        xRsq = MTH3D_M_xSqrVector(&stDiff);
        if (MTH_fn_fSquareRootOpt(xRsq) < p_stEngine->stRadiusOfCurrentBoundingSphere + p_stLight->xRadius) {
            return;
        }
    }

    lVtx = 0;
    if (p_stVtxBlk->xNbPoints > 0) {
        p_xEng = p_stEngine->GLI_TurnedScaledDisplecedPoint;
        do {
            MTH3D_M_vSubVector(&stDiff, &stLightPos, (MTH3D_tdstVector *)p_xEng);
            if ((stDiff.xX * stDiff.xX < xR2)
                && ((xRsq = stDiff.xY * stDiff.xY + stDiff.xX * stDiff.xX) < xR2)
                && ((stDiff.xZ * stDiff.xZ + xRsq) < xR2)) {
                if (lInit == 0) {
                    POS_fn_vInvertMatrix(&stLightEngInv, &stLightEng);
                    POS_fn_vInvertMatrix(&stLightInv, &p_stLight->stMatrix);
                    POS_fn_vMulMatrixMatrix(&stEngLightInv, p_stEngine->gs_st_CurrentMatrix, &stLightInv);
                    lInit = 1;
                }
                stVtxEng.xX = p_xEng->xX;
                stVtxEng.xY = p_xEng->xY;
                stVtxEng.xZ = p_xEng->xZ;
                POS_fn_vMulMatrixVertex(&stVtxLocal, &stLightEngInv, &stVtxEng);
                POS_fn_vMulMatrixVector(&stNrmLocal, &stEngLightInv,
                                        &p_stVtxBlk->d_stListOfPointsNormals[lVtx]);
                xW = GLI_xGetParallelBoxAlpha(p_stLight, (MTH3D_tdstVector *)&stVtxLocal,
                                                    (MTH3D_tdstVector *)&stNrmLocal);
                /* 0x428BF3 */
                if (p_stLight->bIsPainting == 0) {
                    xW = MTH_M_xAbs(stNrmLocal.xZ) * xW;
                } else if (MTH_M_bLessZero(xW)) {
                    xW = MTH_M_xNeg(xW);
                }
                if (MTH_M_bGreaterZero(xW)) {
                    p_xOut[0] = p_stLight->stColor.xR * xW + p_xOut[0];
                    p_xOut[1] = p_stLight->stColor.xG * xW + p_xOut[1];
                    p_xOut[2] = p_stLight->stColor.xB * xW + p_xOut[2];
                    p_xOut[3] = p_stLight->stColor.xA * xW + p_xOut[3];
                }
            }
            lVtx++;
            p_xEng++;
            p_xOut += 4;
        } while (lVtx < p_stVtxBlk->xNbPoints);
    }
}

void __cdecl GLI_vSendObjectToLights(struct GLI_tdstLight_ **p_stLight, GEO_tdstGeometricObject *p_stObject,
                                     GEO_tdstColor *p_stColorRLID, GEO_tdstColor *p_stColorRLIS,
                                     GEO_tdstColor *p_stColorRLIA, long lNumberOfLights, GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    int lLight;

    p_stColorRLIA->xR = MTH_C_ZERO;
    p_stColorRLIA->xG = MTH_C_ZERO;
    p_stColorRLIA->xB = MTH_C_ZERO;
    p_stColorRLIA->xA = MTH_C_ZERO;

    /* 0x428CEC */
    for (lLight = 0; lLight < lNumberOfLights; lLight++) {
        if (p_stLight[lLight]->b_lOnOff && p_stLight[lLight]->bValid && g_ucTableOfActiveLightsForChar[lLight]) {
            if (p_stLight[lLight]->lTypeOfLight == GLI_C_lAmbientLight)
                GLI_vSendObjectToAmbientLight(p_stLight[lLight], p_stObject, &p_stColorRLIA->xR, p_stGlobaleMT);
            else if (p_stLight[lLight]->lTypeOfLight == GLI_C_lSphericalLight)
                GLI_vSendObjectToSphericalLightMain(p_stLight[lLight], p_stObject, &p_stColorRLID->xR, p_stGlobaleMT);
            else if (p_stLight[lLight]->lTypeOfLight == GLI_C_lParallelLight)
                GLI_vSendObjectToParallelLight(p_stLight[lLight], p_stObject, &p_stColorRLID->xR, p_stGlobaleMT);
            else if (p_stLight[lLight]->lTypeOfLight == GLI_C_lParallelLight_With_Limit)
                GLI_vSendObjectToParallelLightOtherType(p_stLight[lLight], p_stObject, &p_stColorRLID->xR, p_stGlobaleMT);
            else if (p_stLight[lLight]->lTypeOfLight == GLI_C_lHotSpotLight)
            {
                if (GLI_bIsObjectIntersectWithHotSpotLight(p_stLight[lLight], p_stGlobaleMT))
                    GLI_vSendObjectToHotSpotLight(p_stLight[lLight], p_stObject, &p_stColorRLID->xR, p_stGlobaleMT);
            }
        }
    }
    GLI_vFogWaterPlaneEffect(p_stGlobaleMT, 0L, (long)p_stObject->xNbPoints);
}

/* 0x00428da0 */
void __cdecl GLI_vCopyRLI2ComputeBufferISI(GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobals,
                                       ISI_tdstColor *d_stColor, long lIndex, long lCount)
{
    ISI_ColISIToGEO((float *)&p_stGlobals->GLI_aDEF_stColorsRLID[lIndex],
                                      (short *)d_stColor, lCount);
}
