#include "SCT/Sector.h"
#include "GLI/watrplan.h"
#include "POS/POS_types.h"
#include "MTH/MTH3D.h"
#include "GAM/GAM_types.h"
#include "HIE/HieSpObj.h"
#include "GEO/GeoMem.h"

#include "GLI/GLI_Defn.h"

#include "SCT/SectExt.h"

/* 0x005040D4 */
float SCT_PC_g_xMirrorHeightOffset;

/* 0x0044B410 */
void __cdecl SCT_fn_vGetSymMatrixOfCameraInMirror(POS_tdstCompletePosition *_p_stSourceMatrix,
                                            POS_tdstCompletePosition *_p_stMirrorMatrix,
                                            MTH3D_tdstVector         *_p_stReflectedPoint,
                                            MTH3D_tdstVector         *_p_stPlaneNormal,
                                            MTH3D_tdstVector         *_p_stPlanePoint)
{
    const float C_xOne      =  1.0f;   /* 0x0049C8E0 */
    const float C_xMinusTwo = -2.0f;   /* 0x0049C8D8 */

    POS_tdstCompletePosition stInvSource;
    POS_tdstCompletePosition stReflection;
    POS_tdstCompletePosition stTmp;
    MTH3D_tdstVector         stI, stJ, stK;
    MTH3D_tdstVector         stTrans;
    MTH3D_tdstVector         stReflected;
    MTH3D_tdstVector         stD;
    MTH3D_tdstVector         stNt;
    float nx = _p_stPlaneNormal->xX;
    float ny = _p_stPlaneNormal->xY;
    float nz = _p_stPlaneNormal->xZ;
    float t;

    POS_fn_vSetIdentityMatrix(&stInvSource);
    POS_fn_vInvertMatrix(&stInvSource, _p_stSourceMatrix);
    POS_fn_vSetIdentityMatrix(&stReflection);

    stI.xX = C_xOne - (nx * nx + nx * nx);
    stI.xY = ny * nx * C_xMinusTwo;
    stI.xZ = nz * nx * C_xMinusTwo;
    stJ.xX = stI.xY;
    stJ.xY = C_xOne - (ny * ny + ny * ny);
    stJ.xZ = ny * nz * C_xMinusTwo;
    stK.xX = stI.xZ;
    stK.xY = stJ.xZ;
    stK.xZ = C_xOne - (nz * nz + nz * nz);
    POS_fn_vSetRotationMatrix(&stReflection, &stI, &stJ, &stK);

    POS_fn_vGetTranslationVector(&stInvSource, &stTrans);

    MTH3D_M_vSubVector(&stD, &stTrans, _p_stPlanePoint);
    t = (ny * stD.xY + nx * stD.xX + nz * stD.xZ) * C_xMinusTwo;
    stNt.xX = nx * t;
    stNt.xY = ny * t;
    stNt.xZ = nz * t;
    MTH3D_M_vAddVector(&stReflected, &stTrans, &stNt);

    stTmp = stInvSource;
    POS_fn_vMulMatrixMatrix(&stInvSource, &stReflection, &stTmp);
    POS_fn_vSetTranslationVector(&stInvSource, &stReflected);
    *_p_stReflectedPoint = stReflected;

    POS_fn_vSetIdentityMatrix(_p_stMirrorMatrix);
    POS_fn_vInvertMatrix(_p_stMirrorMatrix, &stInvSource);
}
void __cdecl SCT_PC_fn_vCollectMirrorsOfSectors(void *_hVpt, HIE_tdstSuperObject *_hSprObjSector,
                                                HIE_tdstSuperObject **_p_hHandleOfMirror,
                                                void **_p_hHandleOfGeometricMirror,
                                                HIE_tdstSuperObject **_p_hSectorList,
                                                short *_p_shNbOfSectors)
{
    SECT_tdxHandleOfSectorObject                 hSectorObject;
    SECT_tdxHandleOfElementLstCharacter          hCharacter;
    HIE_tdstSuperObject                         *hChild;
    SECT_tdxHandleOfElementLstGraphicInteraction hGraphicInteractionChild;
    HIE_tdstSuperObject                         *hNeighbour;
    short                shNbNeighbours;
    short                shLoop;
    short                shIdx;
    short                shCountBefore;

    *_p_shNbOfSectors = 0;
    hSectorObject = (SECT_tdxHandleOfSectorObject)HIE_fn_hGetSuperObjectObject(_hSprObjSector);
    if ((_hSprObjSector->lDrawModeMask & GLI_C_lHasNoMirror) == 0) {
        HIE_fn_hFindAllMirrorsInHierarchy(_hVpt, _hSprObjSector, _p_hHandleOfMirror,
                                          _p_hHandleOfGeometricMirror, _p_shNbOfSectors, 6);
    }
    for (hCharacter = LST2_M_DynamicGetFirstElement(&hSectorObject->stListOfCharacters);
         hCharacter != NULL;
         hCharacter = LST2_M_DynamicGetNextElement(hCharacter)) {
        hChild = hCharacter->hPointerOfCharacter;
        if ((hChild->lDrawModeMask & GLI_C_lHasNoMirror) == 0) {
            HIE_fn_hFindAllMirrorsInHierarchy(_hVpt, hChild, _p_hHandleOfMirror,
                                              _p_hHandleOfGeometricMirror, _p_shNbOfSectors, 6);
        }
    }

    shIdx = 0;
    if (0 < *_p_shNbOfSectors) {
        do {
            _p_hSectorList[shIdx] = _hSprObjSector;
            shIdx = (short)(shIdx + 1);
        } while (shIdx < *_p_shNbOfSectors);
    }

    hGraphicInteractionChild = LST2_M_StaticGetFirstElement(&hSectorObject->stListOfSectorsInGraphicInteraction);
    shNbNeighbours = (short)LST2_M_StaticGetNumberOfElements(&hSectorObject->stListOfSectorsInGraphicInteraction);
    if (0 < shNbNeighbours) {
        shLoop = shNbNeighbours;
        do {
            shCountBefore = *_p_shNbOfSectors;
            shIdx         = shCountBefore;
            hNeighbour    = hGraphicInteractionChild->hPointerOfSectorSO;
            if ((hNeighbour->lDrawModeMask & GLI_C_lHasNoMirror) == 0) {
                HIE_fn_hFindAllMirrorsInHierarchy(_hVpt, hNeighbour, _p_hHandleOfMirror,
                                                  _p_hHandleOfGeometricMirror, _p_shNbOfSectors, 6);
            }
            for (hCharacter = LST2_M_DynamicGetFirstElement(&((SECT_tdxHandleOfSectorObject)HIE_fn_hGetSuperObjectObject(hNeighbour))->stListOfCharacters);
                 hCharacter != NULL;
                 hCharacter = LST2_M_DynamicGetNextElement(hCharacter)) {
                hChild = hCharacter->hPointerOfCharacter;
                if ((hChild->lDrawModeMask & GLI_C_lHasNoMirror) == 0) {
                    HIE_fn_hFindAllMirrorsInHierarchy(_hVpt, hChild, _p_hHandleOfMirror,
                                                      _p_hHandleOfGeometricMirror,
                                                      _p_shNbOfSectors, 6);
                }
            }
            if (shCountBefore < *_p_shNbOfSectors) {
                do {
                    _p_hSectorList[shIdx] = hNeighbour;
                    shIdx = (short)(shIdx + 1);
                } while (shIdx < *_p_shNbOfSectors);
            }
            hGraphicInteractionChild = LST2_M_StaticGetNextElement(hGraphicInteractionChild);
            shLoop   = (short)(shLoop - 1);
        } while (shLoop != 0);
    }
}

/* 0x0044BC10 */
void SECT_fn_vGetMinPointInBorder (SECT_tdxHandleOfSectorObject  _hSector,
								   MTH3D_tdstVector				*_p_stMinPoint)
{
    MTH3D_M_vCopyVector(_p_stMinPoint, &_hSector->stMinMaxPoints[0]);
}

/* 0x0044BC30 */
void SECT_fn_vGetMaxPointInBorder (SECT_tdxHandleOfSectorObject	 _hSector,
								   MTH3D_tdstVector				*_p_stMaxPoint)
{
    MTH3D_M_vCopyVector(_p_stMaxPoint, &_hSector->stMinMaxPoints[1]);
}

/* 0x0044BC50 */
void SECT_fn_vGetCenterOfBorder (SECT_tdxHandleOfSectorObject _hSector,
								 MTH3D_tdstVector			 *_p_stCenter)
{
    MTH3D_M_vAddVector(_p_stCenter, &_hSector->stMinMaxPoints[0], &_hSector->stMinMaxPoints[1]);
    MTH3D_M_vDivScalarVector(_p_stCenter, _p_stCenter, MTH_C_2);
}

SECT_tdxHandleOfElementLstCharacter __cdecl SECT_fn_hCreateElementLstCharacter(void)
{
  SECT_tdxHandleOfElementLstCharacter hCharacterElement;

  GEO_M_CPAMalloc( hCharacterElement, SECT_tdxHandleOfElementLstCharacter, sizeof(struct SECT_tdstListOfSOCharacters_), E_uwGEONotEnoughtMemory);

  LST2_M_DynamicInitElement(hCharacterElement);
  return hCharacterElement;
}

/* 0x0044BCC0 */
SECT_tdxHandleOfElementLstDNMLights SECT_fn_hCreateElementLstDNMLights(void)
{
    SECT_tdxHandleOfElementLstDNMLights hDNMLightsElement;

    GEO_M_CPAMalloc(hDNMLightsElement, SECT_tdxHandleOfElementLstDNMLights,
                    sizeof(struct SECT_tdstListOfDNMLights_), E_uwGEONotEnoughtMemory);

    LST2_M_DynamicInitElement(hDNMLightsElement);
    return hDNMLightsElement;
}

/* 0x0044BDC0 */
BOOL SECT_fn_bIsInBorderBox (MTH3D_tdstVector *_p_stPosition, SECT_tdxHandleOfSectorObject _hSector)
{
    MTH3D_tdstVector stMin, stMax;

    SECT_fn_vGetMinPointInBorder(_hSector, &stMin);
    SECT_fn_vGetMaxPointInBorder(_hSector, &stMax);

    if ((_p_stPosition->xX < stMin.xX) || (_p_stPosition->xX > stMax.xX))
        return FALSE;

    if ((_p_stPosition->xY < stMin.xY) || (_p_stPosition->xY > stMax.xY))
        return FALSE;

    if ((_p_stPosition->xZ < stMin.xZ) || (_p_stPosition->xZ > stMax.xZ))
        return FALSE;

    return TRUE;
}

/* 0x0044BE50 */
HIE_tdstSuperObject *__cdecl SECT_fn_hResearchInWhatSectorIAm(HIE_tdstSuperObject *SECT_hFatherSector,
                                                              MTH3D_tdstVector *p_stAbsolutePosition)
{
    SECT_tdxHandleOfSectorObject hSectorObject;
    HIE_tdstSuperObject *hSectorWhereIAm;
    HIE_tdstSuperObject *hVirtualSectorWhereIAm;
    HIE_tdstSuperObject *hCurrentSector;
    HIE_tdstSuperObject *hLastSector = NULL;
    MTH3D_tdstVector stDistance;
    ACP_tdxIndex xInd;
    MTH_tdxReal xNearDistance;
    MTH_tdxReal xCurrentDistance;
    MTH_tdxReal xVirtualDistance;
    char cCurrentPriority;
    char cVirtualPriority;

    cCurrentPriority = C_SectorMinPriority;
    cVirtualPriority = C_SectorMinPriority;
    xCurrentDistance = MTH_C_InfinitPlus;
    xVirtualDistance = MTH_C_InfinitPlus;
    xNearDistance = MTH_C_InfinitPlus;
    hSectorWhereIAm = NULL;
    hVirtualSectorWhereIAm = NULL;

    HIE_M_ForEachChildOf(SECT_hFatherSector,hCurrentSector,xInd)
    {

        hSectorObject = (SECT_tdxHandleOfSectorObject) HIE_fn_hGetSuperObjectObject(hCurrentSector);

        hLastSector = hCurrentSector;

        if (SECT_fn_bIsInBorderBox(p_stAbsolutePosition, hSectorObject))
        {
            SECT_fn_vGetCenterOfBorder(hSectorObject, &stDistance);
            MTH3D_M_vSubVector(&stDistance, &stDistance, p_stAbsolutePosition);
            xNearDistance = MTH3D_M_xNormVector(&stDistance);
            if (!hSectorObject->xVirtual)
            {
                if (hSectorObject->cPriority > cCurrentPriority)
                {
                    hSectorWhereIAm = hCurrentSector;
                    xCurrentDistance = xNearDistance;
                    cCurrentPriority = hSectorObject->cPriority;
                }
                else if ((hSectorObject->cPriority == cCurrentPriority) && (xNearDistance < xCurrentDistance))
                {
                    hSectorWhereIAm = hCurrentSector;
                    xCurrentDistance = xNearDistance;
                }
            }
            else
            {
                if (hSectorObject->cPriority > cVirtualPriority)
                {
                    hVirtualSectorWhereIAm = hCurrentSector;
                    xVirtualDistance = xNearDistance;
                    cVirtualPriority = hSectorObject->cPriority;
                }
                else if ((hSectorObject->cPriority == cVirtualPriority) && (xNearDistance < xVirtualDistance))
                {
                    hVirtualSectorWhereIAm = hCurrentSector;
                    xVirtualDistance = xNearDistance;
                }
            }
        }
    }

    if (hSectorWhereIAm == NULL)
        hSectorWhereIAm = hVirtualSectorWhereIAm;

    if (hSectorWhereIAm == NULL)
        hSectorWhereIAm = hLastSector;

    return hSectorWhereIAm;
}

void SCT_fn_vTestChangeSectorWithHistory (MTH3D_tdstVector			 *_p_stBeforeAbsolutePosition,
                                          MTH3D_tdstVector			 *_p_stAfterAbsolutePosition,
                                          HIE_tdstSuperObject		**_p_hSectorSOWhereIWas)
{
	SECT_tdxHandleOfElementLstCollisionInteraction	hCollisionNode;
	SECT_tdxHandleOfSectorObject					hSectorObject;
	SECT_tdxHandleOfSectorObject					hCurrentSectorObject;
	HIE_tdstSuperObject								*hCurrentSector, *hCollideSector;
	long											iInd;

    hCurrentSector = *_p_hSectorSOWhereIWas;
	hCurrentSectorObject = (SECT_tdxHandleOfSectorObject) HIE_fn_hGetSuperObjectObject(hCurrentSector);

	if (SECT_fn_bIsInBorderBox(_p_stAfterAbsolutePosition, hCurrentSectorObject) && !hCurrentSectorObject->xVirtual)
	{

		SECT_M_ForEachCollisionNodeInCollisionInteractionList(hCurrentSector, hCollisionNode, iInd)
		{

			hCollideSector = SECT_GetSectorInCollisionList(hCollisionNode);
			hSectorObject = (SECT_tdxHandleOfSectorObject) HIE_fn_hGetSuperObjectObject(hCollideSector);

			if (hSectorObject->cPriority <= hCurrentSectorObject->cPriority)
				return;

			else if( !hSectorObject->xVirtual && SECT_fn_bIsInBorderBox(_p_stAfterAbsolutePosition,hSectorObject) )

			{
				*_p_hSectorSOWhereIWas = hCollideSector;
				return;
			}
		}

		return;
	}

	SECT_M_ForEachCollisionNodeInCollisionInteractionList(hCurrentSector, hCollisionNode, iInd)
	{

		hCollideSector = SECT_GetSectorInCollisionList(hCollisionNode);
		hSectorObject = (SECT_tdxHandleOfSectorObject) HIE_fn_hGetSuperObjectObject(hCollideSector);

		if( !hSectorObject->xVirtual && SECT_fn_bIsInBorderBox(_p_stAfterAbsolutePosition,hSectorObject) )

		{
			*_p_hSectorSOWhereIWas = hCollideSector;
			return;
		}
	}

	*_p_hSectorSOWhereIWas = SECT_fn_hResearchInWhatSectorIAm(HIE_fn_hGetSuperObjectFather(hCurrentSector), _p_stAfterAbsolutePosition);

}

void __cdecl SECT_fn_vIsolateCharListNode(void *_hNode)
{

    LST2_M_DynamicIsolate((SECT_tdxHandleOfElementLstCharacter)_hNode);
}

/* 0x0044c0d0 */
void __cdecl SECT_fn_vAddTailCharListNode(HIE_tdstSuperObject *hSector,
                                          SECT_tdxHandleOfElementLstCharacter hNode)
{
    LST2_M_DynamicAddTail(&((SECT_tdstSector *)HIE_fn_hGetSuperObjectObject(hSector))->stListOfCharacters, hNode);
}

/* 0x0044c170 */
void __cdecl SECT_fn_vAddHeadCharListNode(HIE_tdstSuperObject *hSector,
                                          SECT_tdxHandleOfElementLstCharacter hNode)
{
    LST2_M_DynamicAddHead(&((SECT_tdstSector *)HIE_fn_hGetSuperObjectObject(hSector))->stListOfCharacters, hNode);
}

/* 0x0044c210 */
void __cdecl SECT_fn_vAddTailDNMLightsListNode(HIE_tdstSuperObject *hSector,
                                               SECT_tdxHandleOfElementLstDNMLights hNode)
{
    LST2_M_DynamicAddTail(&((SECT_tdstSector *)HIE_fn_hGetSuperObjectObject(hSector))->stListOfDNMLights, hNode);
}

/* 0x0044C2C0 */
ACP_tdxBool SECT_fn_bIsThisSectorVirtual(HIE_tdstSuperObject *_hSprObjSector)
{
    return ((SECT_tdxHandleOfSectorObject)HIE_fn_hGetSuperObjectObject(_hSprObjSector))->xVirtual;
}

/* 0x0044C2D0 */
char fn_cGetSectorCameraType(HIE_tdstSuperObject *_hSector)
{
    return ((SECT_tdxHandleOfSectorObject)HIE_fn_hGetSuperObjectObject(_hSector))->cCameraType;
}

/* 0x0044C2E0 */
MTH_tdxReal fn_xGetSectorZFar(HIE_tdstSuperObject *_hSprObjSector)
{
    return ((SECT_tdxHandleOfSectorObject)HIE_fn_hGetSuperObjectObject(_hSprObjSector))->xZFar;
}

/* 0x0044C2F0 */
MTH3D_tdstVector *SECT_fn_p_stGetMinPointInBorder(SECT_tdxHandleOfSectorObject _hSector)
{
    return &_hSector->stMinMaxPoints[0];
}

/* 0x0044C300 */
MTH3D_tdstVector *SECT_fn_p_stGetMaxPointInBorder(SECT_tdxHandleOfSectorObject _hSector)
{
    return &_hSector->stMinMaxPoints[1];
}
