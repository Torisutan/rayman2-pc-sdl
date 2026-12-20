#include <stddef.h>
#include "GLI/VisuSet.h"
#include "TMP/Tmp_Ext.h"

#include "ACP/ACP_types.h"
#include "GLI/VisuS_st.h"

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
long GLI_lGetVisualSetNumbertOfLOD(GEO_tdxHandleToVisualSet hVisualSet)
{
    return (long)hVisualSet->xNbLodDefinitions;
}
#include "GLI/Vpt3D.h"
#include "GLI/matstack.h"
#include "HIE/HIE_types.h"
#include "GLI/Object.h"
#include "POS/POS_types.h"
#include "GAM/GAM_types.h"
#include "ISI/ISI_Func.h"
#include "HIE/HieSpObj.h"
#include "HDL/HDL.h"
#include "GLI/GLI_BigGlobals.h"
#include "GLI/light.h"

/* 0x0042af70 */
void GLI_lSendVisualSetToViewportWithRLI2(struct GLD_tdstViewportAttributes_ *_hVpt, GEO_tdstVisualSet *_hVS, MTH3D_tdstVector *_p_stCenter,
                                      long _lDrawMask, ACP_tdxHandleToRadiosity hISI)
{
    float aVector[3];
    float fDistance;
    short sIndex;
    short sCount;
    int   iLast;
    GLI_tdstCamera *pCamera;
    void *hObject;

    GLI_xSetRLIForNextObjectToDraw(NULL, NULL);
    if (_hVS->xNbLodDefinitions != 1 ||
        (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
         GLI_BIG_GLOBALS->p_stActiveFog->xInfinite < 50000.0f))
    {
        POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)aVector, g_p_stCurrentMatrix,
                                _p_stCenter);
        pCamera = ((GLI_tdstSpecificAttributesFor3D *)
                   _hVpt->p_vSpecificToXD)->p_stCam;
        POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)aVector,
                                &pCamera->stMatrix,
                                (MTH3D_tdstVector *)aVector);
        fDistance = MTH_M_xSqrt(aVector[2] * aVector[2] + aVector[0] * aVector[0] + aVector[1] * aVector[1]);
        if (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
            fDistance >= GLI_BIG_GLOBALS->p_stActiveFog->xInfinite)
        {
            return;
        }
        iLast = _hVS->xNbLodDefinitions - 1;
        for (sIndex = 0; sIndex < iLast; sIndex++) {
            if (_hVS->d_xThresholdsTable[sIndex + 1] > fDistance) {
                break;
            }
        }
    }
    else {
        sIndex = 0;
    }
    if (hISI != NULL) {
        sCount = ISI_fn_xGetNbLOD(hISI);
        if (sIndex <= sCount) {
            /* 0x0042af70 */
            GLI_xSetRLIForNextObjectToDraw(ISI_fn_dGetVertexRLILOD(hISI, sIndex), _hVS->d_p_stLodDefinitions[sIndex]);
        }
    }
    hObject = _hVS->d_p_stLodDefinitions[sIndex];
    if (hObject != NULL) {
        GLI_xSendObjectToViewportWithLights(_hVpt, hObject,
                                            _lDrawMask);
    }
}

/* 0x0042b0c0 */
void GLI_lSendVisualSetToViewportBV2(struct GLD_tdstViewportAttributes_ *_hVpt, GEO_tdstVisualSet *_hVS, MTH3D_tdstVector *_p_stCenter,
                                         float _fRadius, long _lDrawMask)
{
    float aVector[3];
    float fDistance;
    int   iLast;
    int   iIdx;
    GLI_tdstCamera *pCamera;
    void *hObject;

    GLI_xSetRLIForNextObjectToDraw(NULL, NULL);
    if (_hVS->xNbLodDefinitions != 1 ||
        (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
         GLI_BIG_GLOBALS->p_stActiveFog->xInfinite < 50000.0f))
    {
        POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)aVector, g_p_stCurrentMatrix,
                                _p_stCenter);
        pCamera = ((GLI_tdstSpecificAttributesFor3D *)
                   _hVpt->p_vSpecificToXD)->p_stCam;
        POS_fn_vMulMatrixVertex((MTH3D_tdstVector *)aVector,
                                &pCamera->stMatrix,
                                (MTH3D_tdstVector *)aVector);
        fDistance = MTH_M_xSqrt(aVector[2] * aVector[2] + aVector[0] * aVector[0] + aVector[1] * aVector[1]);
        if (GLI_BIG_GLOBALS->xFogIsOn != 0 &&
            fDistance >= GLI_BIG_GLOBALS->p_stActiveFog->xInfinite)
        {
            return;
        }
        iLast = _hVS->xNbLodDefinitions - 1;
        for (iIdx = 0; iIdx < iLast; iIdx++) {
            if (_hVS->d_xThresholdsTable[iIdx + 1] > fDistance) {
                break;
            }
        }
    }
    else {
        iIdx = 0;
    }
    hObject = _hVS->d_p_stLodDefinitions[iIdx];
    if (hObject != NULL) {
        GLI_xSendObjectToViewportWithLights(_hVpt, hObject,
                                            _lDrawMask);
    }
}

/* 0x0042b1d0 */
void GLI_lSendVisualSetToViewport(struct GLD_tdstViewportAttributes_ *_hVpt, GEO_tdstVisualSet *_hVS, float _xDistance,
                                                long _lDrawMask)
{
    int    iLastIndex;
    int    iIndex;
    void  *hObject;

    GLI_xSetRLIForNextObjectToDraw(NULL, NULL);
    iLastIndex = _hVS->xNbLodDefinitions - 1;
    for (iIndex = 0; iIndex < iLastIndex; iIndex++) {
        if (_hVS->d_xThresholdsTable[iIndex + 1] > _xDistance) {
            break;
        }
    }
    hObject = _hVS->d_p_stLodDefinitions[iIndex];
    if (hObject != NULL) {
        GLI_xSendObjectToViewportWithLights(_hVpt, hObject,
                                            _lDrawMask);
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

/* 0x0042B2D0 */
ACP_tdxHandleToRadiosity GLI_hComputeBlendRLI (GEO_tdxHandleToVisualSet hVisualSet,
																							 unsigned char ucIndex1,
																							 unsigned char ucIndex2,
																							 ACP_tdxIndex xNumISILOD,
																							 MTH_tdxReal xPercent) {
	ACP_tdxHandleToRadiosity hRLI1, hRLI2 ;

	if ( ucIndex1 < hVisualSet->lNumberOfRLI && ucIndex2 < hVisualSet->lNumberOfRLI ) {
		hRLI1 = hVisualSet->d_hRLI[ucIndex1] ;
		hRLI2 = hVisualSet->d_hRLI[ucIndex2] ;

		return ISI_hComputeBlendRLI ( hRLI1, hRLI2, xNumISILOD, xPercent ) ;
	}
	return NULL ;
}
