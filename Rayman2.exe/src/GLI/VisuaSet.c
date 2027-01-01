#include <stddef.h>
#include "GLI/VisuSet.h"
#include "ISI/Specif/PC_Func.h"
#include "SPO/HieDraw.h"
#include "TMP/Tmp_Ext.h"

#include "acp_base.h"
#include "GLI/VisuS_st.h"
#include "GLI/GLI_skins.h"

/* 0x0042AE70 */
GEO_tdxHandleToVisualSet GLI_p_stCreateTMPVisualSet(long lNbLOD)
{
    GEO_tdstVisualSet *p_stLocalVS;
    ACP_tdxIndex xLodCounter;

    p_stLocalVS = (GEO_tdstVisualSet *)TMP_M_p_Malloc(sizeof(GEO_tdstVisualSet));
    if (p_stLocalVS == NULL) return(NULL);

    p_stLocalVS->d_xThresholdsTable = (MTH_tdxReal *)TMP_M_p_Malloc(sizeof(MTH_tdxReal) * lNbLOD);
    if (p_stLocalVS->d_xThresholdsTable == NULL) return(NULL);

    p_stLocalVS->d_p_stLodDefinitions = (struct GEO_tdstGeometricObject_ **)TMP_M_p_Malloc(sizeof(struct GEO_tdstGeometricObject_ *) * lNbLOD);
    if (p_stLocalVS->d_p_stLodDefinitions == NULL) return(NULL);

    p_stLocalVS->xNbLodDefinitions = lNbLOD;

    for (xLodCounter = 0;
    xLodCounter < lNbLOD;
    xLodCounter ++)
    {
      p_stLocalVS->d_xThresholdsTable[xLodCounter] = 0.0;
      p_stLocalVS->d_p_stLodDefinitions[xLodCounter] = NULL;
    }

    return (p_stLocalVS);
}

void GLI_vGetVisualSetLOD( GEO_tdstVisualSet *p_stVisualSet, long lNumberOfLodToGet, MTH_tdxReal *p_xThreshold, GEO_tdstGeometricObject **h_stObject )
{
    if (lNumberOfLodToGet < (long)p_stVisualSet->xNbLodDefinitions)
    {
        *p_xThreshold = p_stVisualSet->d_xThresholdsTable[lNumberOfLodToGet];
        *h_stObject = p_stVisualSet->d_p_stLodDefinitions[lNumberOfLodToGet];
    }
}

struct GEO_tdstGeometricObject_ *__cdecl GLI_hGetVisualSetGeometricForADistance(GEO_tdstVisualSet *p_stVSE, MTH_tdxReal xThreshold)
{
    int i;
    int nKeys = (int)p_stVSE->xNbLodDefinitions;

    for (i = 0; i < nKeys - 1; i++) {
        if (p_stVSE->d_xThresholdsTable[i + 1] > xThreshold) {
            break;
        }
    }
    return p_stVSE->d_p_stLodDefinitions[i];
}

/* 0x0042af60 */
long GLI_lGetVisualSetNumbertOfLOD( GEO_tdstVisualSet *p_stVisualSet )
{
  return( p_stVisualSet->xNbLodDefinitions );
}
#include "GLI/Vpt3D.h"
#include "GLI/matstack.h"
#include "SPO.h"
#include "GLI/Object.h"
#include "POS.h"
#include "GAM.h"
#include "ISI/ISI_Func.h"
#include "HIE/HieSpObj.h"
#include "HDL/HDL.h"
#include "GLI/GLI_BigGlobals.h"
#include "GLI/light.h"
#include <string.h>

/* the start colours of an object that has more points than its list has colours (BUGS.md#53) */
#define GLI_C_lMaxRLIPoints     2500    /* GLI_xSendObjectToViewportWithLights draws no larger object */
static ISI_tdstColor GLI_gs_a_stCompletedRLI[GLI_C_lMaxRLIPoints];

/* A colour for every point: one without takes the colour of the point at its place, or none (0) */
void GLI_fn_vCompleteRLI(ISI_tdstColor *d_stDest, const ISI_tdstColor *d_stColor, long lNbColors, const GEO_tdstGeometricObject *p_stObj)
{
    const MTH3D_tdstVector *d_stPoint = p_stObj->d_stListOfPoints;
    long lNbPoints = p_stObj->xNbPoints;
    long lPoint, lOther;
#ifdef RAYMAN2_WIDE_LEVELS
    const GEO_tdstGeometricObject *p_stSkinned = GLI_fn_p_stGetSkinned(p_stObj);

    if (p_stSkinned != p_stObj)
    {
        static ISI_tdstColor s_a_stSkinned[GLI_C_lMaxRLIPoints];

        GLI_fn_vCompleteRLI(s_a_stSkinned, d_stColor, lNbColors, p_stSkinned);
        GLI_fn_vSetSkinColors(d_stDest, s_a_stSkinned, p_stObj);
        return;
    }
#endif /* RAYMAN2_WIDE_LEVELS */

    if (lNbColors > lNbPoints)
        lNbColors = lNbPoints;
    memset(d_stDest, 0, lNbPoints * sizeof(ISI_tdstColor));
    if (lNbColors > 0)
        memcpy(d_stDest, d_stColor, lNbColors * sizeof(ISI_tdstColor));
    for (lPoint = lNbColors; lPoint < lNbPoints; lPoint++)
    {
        for (lOther = 0; lOther < lNbColors; lOther++)
        {
            if (d_stPoint[lOther].xX == d_stPoint[lPoint].xX && d_stPoint[lOther].xY == d_stPoint[lPoint].xY
                && d_stPoint[lOther].xZ == d_stPoint[lPoint].xZ)
            {
                d_stDest[lPoint] = d_stColor[lOther];
                break;
            }
        }
    }
}

#ifdef RAYMAN2_WIDE_LEVELS
/* While the played actor holds something, one of its parts draws nothing and is where that goes.
   A radius: between two steps of the game the ball is drawn some way from there, most when he runs */
long GLI_fn_bIsHeldAt(const MTH3D_tdstVector *_p_stPlace, MTH_tdxReal _xRadius)
{
    HIE_tdstSuperObject *hActor = g_stEngineStructure.g_hMainActor, *hChild;
    ACP_tdxIndex i;

    if (hActor == NULL)
        return 0;
    HIE_M_ForEachChildOf(hActor, hChild, i)
    {
        MTH3D_tdstVector stWay;

        if (HIE_fn_ulGetSuperObjectType(hChild) != HIE_C_ulSuperObject || HIE_fn_hGetSuperObjectGlobalMatrix(hChild) == NULL)
            continue;
        MTH3D_M_vSubVector(&stWay, &HIE_fn_hGetSuperObjectGlobalMatrix(hChild)->stTranslationVectorPriv, _p_stPlace);
        if (MTH3D_M_xNormVector(&stWay) < _xRadius)
            return 1;
    }
    return 0;
}
#endif /* RAYMAN2_WIDE_LEVELS */

/* What is drawn for a level of detail (GLI/GLI_skins.c); NULL: nothing */
static GEO_tdstGeometricObject *GLI_fn_p_stDrawnLod(GEO_tdstVisualSet *_hVS, long _lLod)
{
    return GLI_fn_p_stGetSkin(_hVS->d_p_stLodDefinitions[_lLod]);
}

/* The list, or a completed copy of it */
static ISI_tdstColor *GLI_fn_d_stCompleteRLI(ISI_tdstColor *d_stColor, long lNbColors, GEO_tdstGeometricObject *p_stObj)
{
    if (d_stColor == NULL || p_stObj->xNbPoints > GLI_C_lMaxRLIPoints
        || (lNbColors >= p_stObj->xNbPoints && !GLI_M_bIsSkin(p_stObj)))
        return d_stColor;
    GLI_fn_vCompleteRLI(GLI_gs_a_stCompletedRLI, d_stColor, lNbColors, p_stObj);
    return GLI_gs_a_stCompletedRLI;
}

/* 0x0042af70 */
void GLI_lSendVisualSetToViewportWithRLI2(struct GLD_tdstViewportAttributes_ *_hVpt, GEO_tdstVisualSet *_hVS, MTH3D_tdstVector *_p_stCenter,
                                      long _lDrawMask, ACP_tdxHandleToRadiosity hISI)
{
    MTH3D_tdstVector stVector;
    float fDistance;
    short sIndex;
    GLI_tdstCamera *pCamera;
    GEO_tdstGeometricObject *p_stDrawn;

    GLI_xSetRLIForNextObjectToDraw(NULL, NULL);
    if (_hVS->xNbLodDefinitions != 1 ||
        (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
         GLI_BIG_GLOBALS->p_stActiveFog->xInfinite < 50000.0f))
    {
        POS_fn_vMulMatrixVertex(&stVector, g_p_stCurrentMatrix, _p_stCenter);
        pCamera = ((GLI_tdstSpecificAttributesFor3D *)
                   _hVpt->p_vSpecificToXD)->p_stCam;
        POS_fn_vMulMatrixVertex(&stVector, &pCamera->stMatrix, &stVector);
        fDistance = MTH3D_M_xNormVector(&stVector);
        if (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
            fDistance >= GLI_BIG_GLOBALS->p_stActiveFog->xInfinite)
        {
            return;
        }
        for (sIndex = 0; sIndex < _hVS->xNbLodDefinitions - 1; sIndex++) {
            if (_hVS->d_xThresholdsTable[sIndex + 1] > fDistance) {
                break;
            }
        }
    }
    else {
        sIndex = 0;
    }
    p_stDrawn = GLI_fn_p_stDrawnLod(_hVS, sIndex);
    /* FIX(BUGS.md#53): no level of detail past the list's last, no colour past a level's last */
    if ((hISI != NULL) && (sIndex < ISI_fn_xGetNbLOD(hISI)) && p_stDrawn != NULL) {
        /* 0x0042af70 */
        GLI_xSetRLIForNextObjectToDraw(GLI_fn_d_stCompleteRLI(ISI_fn_dGetVertexRLILOD(hISI, sIndex),
                                                              ISI_fn_xGetNbVertexRLILOD(hISI, sIndex),
                                                              p_stDrawn),
                                       p_stDrawn);
    }
    if (p_stDrawn != NULL) {
        GLI_xSendObjectToViewportWithLights(_hVpt, p_stDrawn, _lDrawMask);
    }
}

/* 0x0042b0c0 */
void GLI_lSendVisualSetToViewportBV2(struct GLD_tdstViewportAttributes_ *_hVpt, GEO_tdstVisualSet *_hVS, MTH3D_tdstVector *_p_stCenter,
                                         float _fRadius, long _lDrawMask)
{
    MTH3D_tdstVector stVector;
    float fDistance;
    int   iIdx;
    GLI_tdstCamera *pCamera;
    GEO_tdstGeometricObject *p_stDrawn;

    GLI_xSetRLIForNextObjectToDraw(NULL, NULL);
    if (_hVS->xNbLodDefinitions != 1 ||
        (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
         GLI_BIG_GLOBALS->p_stActiveFog->xInfinite < 50000.0f))
    {
        POS_fn_vMulMatrixVertex(&stVector, g_p_stCurrentMatrix, _p_stCenter);
        pCamera = ((GLI_tdstSpecificAttributesFor3D *)
                   _hVpt->p_vSpecificToXD)->p_stCam;
        POS_fn_vMulMatrixVertex(&stVector, &pCamera->stMatrix, &stVector);
        fDistance = MTH3D_M_xNormVector(&stVector);
        if (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
            fDistance >= GLI_BIG_GLOBALS->p_stActiveFog->xInfinite)
        {
            return;
        }
        for (iIdx = 0; iIdx < _hVS->xNbLodDefinitions - 1; iIdx++) {
            if (_hVS->d_xThresholdsTable[iIdx + 1] > fDistance) {
                break;
            }
        }
    }
    else {
        iIdx = 0;
    }
    p_stDrawn = GLI_fn_p_stDrawnLod(_hVS, iIdx);
    if (p_stDrawn != NULL) {
        GLI_xSendObjectToViewportWithLights(_hVpt, p_stDrawn, _lDrawMask);
    }
}

/* 0x0042b1d0 */
void GLI_lSendVisualSetToViewport(struct GLD_tdstViewportAttributes_ *_hVpt, GEO_tdstVisualSet *_hVS, float _xDistance,
                                                long _lDrawMask)
{
    int    iIndex;
    GEO_tdstGeometricObject *p_stDrawn;

    GLI_xSetRLIForNextObjectToDraw(NULL, NULL);
    for (iIndex = 0; iIndex < _hVS->xNbLodDefinitions - 1; iIndex++) {
        if (_hVS->d_xThresholdsTable[iIndex + 1] > _xDistance) {
            break;
        }
    }
    p_stDrawn = GLI_fn_p_stDrawnLod(_hVS, iIndex);
    if (p_stDrawn != NULL) {
        GLI_xSendObjectToViewportWithLights(_hVpt, p_stDrawn, _lDrawMask);
    }
}

/* 0x0042b230 */
void GLI_lSendVisualSetToViewport2(struct GLD_tdstViewportAttributes_ *_hVpt, GEO_tdstVisualSet *_hVS,
                                                 MTH3D_tdstVector *_p_stCenter, long _lDrawMask)
{
    MTH3D_tdstVector stVector;

    POS_fn_vMulMatrixVertex(&stVector, g_p_stCurrentMatrix, _p_stCenter);
    POS_fn_vMulMatrixVertex(&stVector,
                            &((GLI_tdstSpecificAttributesFor3D *)
                              _hVpt->p_vSpecificToXD)->p_stCam->stMatrix,
                            &stVector);
    GLI_lSendVisualSetToViewport(_hVpt, _hVS,
        MTH3D_M_xNormVector(&stVector),
        _lDrawMask);
}

/* 0x0042b2b0 */
ACP_tdxHandleToRadiosity GLI_hGetRLI ( GEO_tdxHandleToVisualSet hVisualSet, unsigned char ucIndex )
{
    if (ucIndex < hVisualSet->lNumberOfRLI)
        return hVisualSet->d_hRLI[ucIndex];
    return NULL;
}

#include "ISI/ISI_Ext.h"
#include "GLI/Specif/PC_Globals.h"

/* 0x0042B2D0 */
ACP_tdxHandleToRadiosity GLI_hComputeBlendRLI (GEO_tdxHandleToVisualSet hVisualSet,
																							 unsigned char ucIndex1,
																							 unsigned char ucIndex2,
																							 ACP_tdxIndex xNumISILOD,
																							 MTH_tdxReal xPercent) {
	ACP_tdxHandleToRadiosity hRad, hRLI1, hRLI2 ;

	hRad = NULL ;

	if ( ucIndex1 < hVisualSet->lNumberOfRLI && ucIndex2 < hVisualSet->lNumberOfRLI ) {
		hRLI1 = hVisualSet->d_hRLI[ucIndex1] ;
		hRLI2 = hVisualSet->d_hRLI[ucIndex2] ;

		return ISI_hComputeBlendRLI ( hRLI1, hRLI2, xNumISILOD, xPercent ) ;
	}
	return (hRad) ;
}
