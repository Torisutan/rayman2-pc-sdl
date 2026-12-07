#include "GAM/GAM_types.h"
#include "GLI/Material.h"
#include "GEO/color.h"
#include "GMT/GMT_types.h"
#include "GEO/GeoObj.h"
#include "GEO/Element.h"

#include "GLI/GLD.h"
#include "SHW/ShwConst.h"

/* 0x005115CC */
GLD_tdstDeviceAttributes    g_stDevAttrib;
ACP_tdxHandleOfMaterial     g_hShadowPolygonVisualMaterial;
GMT_tdxHandleToGameMaterial g_hShadowPolygonGameMaterial;
GMT_tdxHandleToGameMaterial g_hShadowPolygonGameMaterialInit;
short                       g_xIndexOfShadow;

ACP_tdxHandleOfObject       p_hHandleOfGeometricShadowObject[SHW_C_xNbMaxOfShadows];
ACP_tdxHandleOfElement      g_p_hHandleOfElementForShadow[SHW_C_xNbMaxOfShadows];

/* 0x005116A4 */
GLI_tdstTexture             *g_p_stTextureOfTextureShadow;

/* 0x0044C310 */
void SHW_fn_vInitShadow(GLD_tdhDevice _hGLDDevice)
{
	ACP_tdxIndex                 xNbMaxOfPoints=SHW_C_xNbMaxOfPointsPerShadow;
	ACP_tdxIndex                 xNbMaxOfFaces=SHW_C_xNbMaxOfFacesPerShadow;
	ACP_tdxIndex                 i;
	ACP_tdxHandleOfObject		 *p_hHandleGeoShwObj;
	ACP_tdxHandleOfElement		 *p_hHandleOfElementForShadow;
	GEO_tdstColor                stColor;

	if (SNA_PC_fn_ucGetLoadType() != 1)
	{
		GLI_xCreateMaterial(&g_hShadowPolygonVisualMaterial);
		stColor.xR = 0.0f;
		stColor.xG = 0.0f;
		stColor.xB = 0.0f;
		stColor.xA = 0.0f;
		GLI_xSetMaterialAmbientCoef(g_hShadowPolygonVisualMaterial, &stColor);
		GLI_xSetMaterialDiffuseCoef(g_hShadowPolygonVisualMaterial, &stColor);
		GLI_xSetMaterialSpecularCoef(g_hShadowPolygonVisualMaterial, 2, &stColor);
		/* 0x00426F40 */
		GLI_xSetMaterialType(g_hShadowPolygonVisualMaterial, 0xFFFFFFFF);
	}

	GLD_bGetDeviceAttributes(_hGLDDevice,&g_stDevAttrib);

	if (SNA_PC_fn_ucGetLoadType() != 1)
	{
		GLI_xSetMaterialTexture(g_hShadowPolygonVisualMaterial, g_p_stTextureOfTextureShadow);
		g_hShadowPolygonGameMaterial = GMT_fn_hCreateGameMaterial();
		GMT_fn_vSetVisualMaterial(g_hShadowPolygonGameMaterial, g_hShadowPolygonVisualMaterial);

		p_hHandleGeoShwObj = p_hHandleOfGeometricShadowObject;
		p_hHandleOfElementForShadow = g_p_hHandleOfElementForShadow;

		for (i=0;i<SHW_C_xNbMaxOfShadows;i++, p_hHandleGeoShwObj++,	p_hHandleOfElementForShadow++)
		{
			GEO_vCreateGeometricObject(p_hHandleGeoShwObj,xNbMaxOfPoints,1);
			GEO_vCreateElementIndexedTriangles(*p_hHandleGeoShwObj,p_hHandleOfElementForShadow,xNbMaxOfFaces,xNbMaxOfPoints);
			GEO_vSetGameMaterialOfIndexedTriangles(*p_hHandleGeoShwObj,*p_hHandleOfElementForShadow,g_hShadowPolygonGameMaterial);
		}
	}

	g_hShadowPolygonGameMaterialInit = g_hShadowPolygonGameMaterial;
}

#include "SCT/Sector.h"
#include "SCT/SectExt.h"
#include "GLI/watrplan.h"
#include "POS/POS_types.h"
#include "MTH/MTH3D.h"
#include "HIE/HieSpObj.h"
#include "GAM/Actions/StdGame.h"
#include "GLI/Object.h"
#include "GLI/GLI_Defn.h"
#include "GAM/PlayAnim.h"
#include "SPO/HieExt.h"
#include "INT/Inters.h"

#define SCT_PC_ABS_F(x)        MTH_M_xAbs(x)

extern unsigned long  AI_g_ulSpoMask;
extern float          SCT_PC_g_xMirrorHeightOffset;   /* 0x005040D4 */
extern void __cdecl GEO_vSetPointOfObject(ACP_tdxHandleOfObject hObject, MTH3D_tdstVector *p_stPoint,
                                          ACP_tdxIndex xIndexOfPoint);
extern void __cdecl GEO_vSetUVOfIndexedTriangles(ACP_tdxHandleOfObject hObject, ACP_tdxHandleOfElement hElement, ACP_tdxIndex xUVIdx,
                                                 ACP_tdst2DUVValues *p_stUV);
extern void __cdecl GEO_vSetFaceOfIndexedTriangles(ACP_tdxHandleOfObject hObject, ACP_tdxHandleOfElement hElement, ACP_tdxIndex xFace,
                                                   ACP_tdxIndex x1, ACP_tdxIndex x2, ACP_tdxIndex x3);
extern void __cdecl GEO_vSetIndexedUVOfFaceOfIndexedTriangles(ACP_tdxHandleOfObject hObject, ACP_tdxHandleOfElement hElement,
                                                              ACP_tdxIndex xFace, ACP_tdxIndex xUV1, ACP_tdxIndex xUV2,
                                                              ACP_tdxIndex xUV3);

/* 0x0044C440 */
void SHW_fn_vInitShadowCounter(void)
{
	g_xIndexOfShadow=0;
}

/* 0x0044C450 */
void __cdecl SHW_fn_vSentToViewPort(void *p_stVpt,
                                                    void *p_stSuperObject,
                                                    long  _lUnused,
                                                    unsigned long ulDrawModeMask,
                                                    void *hObject)
{
    HIE_tdstSuperObject  *p_stSO;
    struct tdstEngineObject_ *p_stEngObj;
    unsigned long  ulCustomBits;
    unsigned long  ulExtraBits;
    unsigned long  ulMask;
    float          xSavedAlpha;
    float          xObjAlpha;
    int            bRestoreAlpha;

    p_stSO        = (HIE_tdstSuperObject *)p_stSuperObject;
    ulExtraBits   = 0;
    ulMask        = ulDrawModeMask;
    bRestoreAlpha = 0;
    xSavedAlpha   = 0.0f;

    p_stEngObj  = (struct tdstEngineObject_ *)p_stSO->hLinkedObject.p_Void;
    g_hShadowPolygonGameMaterial = (GMT_tdxHandleToGameMaterial)((MS_tdxHandleTo3dData)p_stEngObj->h_3dData)->p_stShadowMaterial;

    GEO_vSetGameMaterialOfIndexedTriangles(hObject,
                                           g_p_hHandleOfElementForShadow[g_xIndexOfShadow],
                                           (void *)g_hShadowPolygonGameMaterial);
    HIE_fn_bLoadIdentity();

    ulCustomBits = fn_ulStandardGameGetCustomBitsSO(p_stSuperObject);
    if ((ulCustomBits & 0x200000UL) == 0) {
        if ((p_stSO->lDrawModeMask & 8) == 0) {
            ulMask &= 0xFFFBFFF7UL;
            xSavedAlpha = GLI_vGetGlobalAlpha();
            xObjAlpha   = p_stSO->fTransparenceLevel;
            GLI_vSetGlobalAlpha(xObjAlpha);
            bRestoreAlpha = 1;
        } else {
            ulExtraBits = 0xF7FC0000UL;
        }
    } else {
        xSavedAlpha = GLI_vGetGlobalAlpha();
        xObjAlpha   = p_stSO->fTransparenceLevel;
        GLI_vSetGlobalAlpha(GEO_xGetZFarTransparencyLevel() * xObjAlpha);
        ulMask &= 0xFFFBFFF7UL;
        bRestoreAlpha = 1;
    }

    GLI_xSendObjectToViewportWithLights(p_stVpt, hObject, (long)(ulExtraBits | ulMask));

    if (bRestoreAlpha) {
        GLI_vSetGlobalAlpha(xSavedAlpha);
    }
    HIE_fn_vPopMatrix();
}

/* 0x0044C540 */
MTH_tdxReal SHW_fn_vComputeZofShadowPoint (MTH3D_tdstVector	*_p_stPickedPoint,
										   MTH3D_tdstVector	*_p_stGlobalNormalOfPickedFace,
										   MTH_tdxReal		_xInvGlobalNormalxZ,
										   MTH_tdxReal		_xOffsetX,
										   MTH_tdxReal		_xOffsetY)
{
	return (MTH_M_xSub (_p_stPickedPoint->xZ,
		MTH_M_xMul(_xInvGlobalNormalxZ,
			   MTH_M_xAdd(
				  MTH_M_xMul(_p_stGlobalNormalOfPickedFace->xX, MTH_M_xSub(_xOffsetX, _p_stPickedPoint->xX)),
				  MTH_M_xMul(_p_stGlobalNormalOfPickedFace->xY, MTH_M_xSub(_xOffsetY, _p_stPickedPoint->xY))
											 )
								  )
						)
		   );
}

/* 0x0044C570 */
void __cdecl SHW_fn_vDrawShadow(void *p_stVpt, void *p_stSuperObject,
                                                void *p_stSectorSuperObject, unsigned long ulDrawMask)
{
    HIE_tdstSuperObject *p_ucSO;
    HIE_tdstSuperObject *p_ucSectorSO;
    ACP_tdxHandleOfObject p_ucElem;
    HIE_tdstSuperObject *p_ucFather;
    HIE_tdstSuperObject *p_ucCand;
    struct tdstEngineObject_ *p_ucEngine;
    HIE_tdstSuperObject *hHitSO;
    POS_tdstCompletePosition *p_stMatrix;
    unsigned long       ulCustomBits;
    float               xSizeA;
    float               xSizeB;
    float               xSizeB2;
    float               xInvZ;
    float               xLen;
    float               xInvLen;
    float               xScale;
    float               xAxisX;
    float               xAxisY;
    float               xDepthX;
    float               xDepthY;
    float               xUV[2];
    int                 bHit;
    int                 iCount;
    long                i;
    long                j;
    SECT_tdxHandleOfElementLstCharacter               hCharacterList;
    SECT_tdxHandleOfElementLstCollisionInteraction    hCollisionElement;
    SECT_tdxHandleOfElementLstActivityInteraction     hInteractionElement;
    MTH3D_tdstVector    stOrigin;
    MTH3D_tdstVector    stEnd;
    MTH3D_tdstVector    stBoxMin;
    MTH3D_tdstVector    stBoxMax;
    MTH3D_tdstVector    stHit;
    MTH3D_tdstVector    stNormal;
    MTH3D_tdstVector    stVertex;
    MTH3D_tdstVector    stDouble;

    p_ucSO       = p_stSuperObject;
    p_ucSectorSO = p_stSectorSuperObject;

    if (M_GetMSHandle(p_ucSO, 3dData)->p_stShadowMaterial != 0
        && (p_ucSO->ulFlags & 0x20UL) == 0
        && (M_GetMSHandle(p_ucSO, StandardGame)->ucMiscFlags & 4) != 0
        && ((((ulCustomBits = fn_ulStandardGameGetCustomBitsSO(p_stSuperObject)) & 0x200000UL) == 0)
            || GEO_xGetZFarTransparencyLevel() != 0.0f)
        && M_GetMSHandle(p_ucSO, 3dData)->xShadowQuality != 0
        && g_xIndexOfShadow < SHW_C_xNbMaxOfShadows)
    {
        p_ucEngine   = (struct tdstEngineObject_ *)HIE_fn_hGetSuperObjectObject(p_ucSO);
        p_stMatrix   = HIE_fn_hGetSuperObjectGlobalMatrix(p_ucSO);
        bHit         = 0;
        hHitSO       = 0;
        POS_fn_vGetTranslationVector(p_stMatrix, &stOrigin);
        p_ucElem = p_hHandleOfGeometricShadowObject[g_xIndexOfShadow];

        AI_g_ulSpoMask = 0;
        stOrigin.xZ = stOrigin.xZ + 1.8f;
        p_ucFather = p_ucSO->hFatherDyn;
        xSizeA = SCT_PC_ABS_F(((MS_tdxHandleTo3dData)p_ucEngine->h_3dData)->xShadowScaleX);
        xSizeB = SCT_PC_ABS_F(((MS_tdxHandleTo3dData)p_ucEngine->h_3dData)->xShadowScaleY);
        stEnd.xX = 0.0f;
        stEnd.xY = 0.0f;
        stEnd.xZ = -14.5f;

        if ((p_ucFather->ulTypeOfLinkedObject & HIE_C_ulActor) == 0) {

            SECT_M_ForEachCharListInSector(p_ucSectorSO, hCharacterList, i)
            {
                p_ucCand = SECT_GetCharacterInList(hCharacterList);
                if (p_ucCand != p_ucSO
                    && (fn_ulStandardGameGetCustomBitsSO(p_ucCand) & 0x200UL) != 0
                    && fn_bf1StandardGameGetIsActive(M_GetMSHandle(p_ucCand, StandardGame))
                    && HIE_bIntersectSegmentWithFirstSuperObject(&stOrigin, &stEnd,
                           p_ucCand, &stHit, &stNormal,
                           &hHitSO) != 0)
                {
                    bHit = bHit || (stNormal.xZ > 0.5f);
                }
            }

            AI_g_ulSpoMask = HIE_C_Flag_ulNoShadowOnMe;
            if (HIE_bIntersectSegmentWithFirstSuperObject(&stOrigin, &stEnd,
                    p_ucSectorSO, &stHit, &stNormal,
                    &hHitSO) != 0)
            {
                bHit = bHit || (stNormal.xZ > 0.5f);
            }
            AI_g_ulSpoMask = 0;

            SECT_M_ForEachActivityNodeInActivityInteractionList(p_ucSectorSO, hInteractionElement, i)
            {
                HIE_tdstSuperObject         *hSector;
                SECT_tdxHandleOfSectorObject hSectorObject;

                hSector = SECT_GetSectorInActivityList(hInteractionElement);
                hSectorObject = (SECT_tdxHandleOfSectorObject)HIE_fn_hGetSuperObjectObject(hSector);
                SECT_fn_vGetMinPointInBorder(hSectorObject, &stBoxMin);
                SECT_fn_vGetMaxPointInBorder(hSectorObject, &stBoxMax);
                if (INT_fn_bDetectIntersectSegmentWithBox(&stOrigin, &stEnd, &stBoxMin,
                                                          &stBoxMax, 0) != 0)
                {
                    SECT_M_ForEachCharListInSector(hSector, hCharacterList, j)
                    {
                        p_ucCand = SECT_GetCharacterInList(hCharacterList);
                        if ((fn_ulStandardGameGetCustomBitsSO(p_ucCand) & 0x200UL) != 0
                            && fn_bf1StandardGameGetIsActive(M_GetMSHandle(p_ucCand, StandardGame))
                            && HIE_bIntersectSegmentWithFirstSuperObject(&stOrigin, &stEnd,
                                   p_ucCand, &stHit, &stNormal,
                                   &hHitSO) != 0)
                        {
                            bHit = bHit || (stNormal.xZ > 0.5f);
                        }
                    }
                }
            }

            AI_g_ulSpoMask = HIE_C_Flag_ulNoShadowOnMe;
            SECT_M_ForEachCollisionNodeInCollisionInteractionList(p_ucSectorSO, hCollisionElement, i)
            {
                if (HIE_bIntersectSegmentWithFirstSuperObject(&stOrigin, &stEnd,
                        SECT_GetSectorInCollisionList(hCollisionElement), &stHit, &stNormal,
                        &hHitSO) != 0)
                {
                    bHit = bHit || (stNormal.xZ > 0.5f);
                }
            }
        }
        else {

            if ((fn_ulStandardGameGetCustomBitsSO(p_ucFather) & 0x200UL) != 0
                && (M_GetMSHandle(p_ucFather, StandardGame)->ucMiscFlags & 4) != 0
                && HIE_bIntersectSegmentWithFirstSuperObject(&stOrigin, &stEnd,
                       p_ucFather, &stHit, &stNormal,
                       &hHitSO) != 0)
            {
                if (stNormal.xZ <= 0.5f) {
                    bHit = 0;
                }
                else {
                    bHit = 1;
                }
            }
        }

        if (bHit && 0.5f < stNormal.xZ) {
            xInvZ = 1.0f / stNormal.xZ;
            POS_fn_vGetRotationMatrix(p_stMatrix, &stBoxMin, &stVertex, &stVertex);
            if (SCT_PC_ABS_F(stBoxMin.xX) < 0.1f && SCT_PC_ABS_F(stBoxMin.xY) < 0.1f) {
                stBoxMin.xX = 0.70710677f;
                stBoxMin.xY = 0.70710677f;
            }
            xLen = MTH_M_xSqrt(stBoxMin.xY * stBoxMin.xY + stBoxMin.xX * stBoxMin.xX);
            stBoxMin.xZ = 0.0f;
            xInvLen = 1.0f / xLen;
            xScale = 1.0f / ((stOrigin.xZ - stHit.xZ) * 0.3f - -1.0f);
            stBoxMin.xX = stBoxMin.xX * xInvLen;
            stBoxMin.xY = stBoxMin.xY * xInvLen;
            xSizeA = xSizeA * xScale;
            xSizeB2 = xSizeB * xScale;
            xAxisX = stBoxMin.xX * xSizeA;
            xAxisY = stBoxMin.xY * xSizeA;
            xDepthX = stBoxMin.xX * xSizeB2;
            xDepthY = stBoxMin.xY * xSizeB2;

            if (((((g_cSinusEffectState == 1)
                   && (hHitSO->lDrawModeMask & 0x80000000UL) == 0)
                  || (g_cSinusEffectState == 2
                      && (hHitSO->lDrawModeMask & 0x80000000UL) != 0))
                 || g_cSinusEffectState == 3)
                && (stHit.xZ = stHit.xZ + SCT_PC_g_xMirrorHeightOffset,
                    stOrigin.xZ - stHit.xZ < 0.3))
            {
                stHit.xZ = stOrigin.xZ - 0.3f;
            }

            stVertex.xX = (xAxisX - xDepthY) + stHit.xX;
            stVertex.xY = (xAxisY + xDepthX) + stHit.xY;
            stHit.xZ = stHit.xZ - -0.03f;
            stVertex.xZ = SHW_fn_vComputeZofShadowPoint(&stHit, &stNormal, xInvZ,
                                                      stVertex.xX, stVertex.xY);

            GEO_vSetPointOfObject(p_ucElem, &stVertex, 0);
            xUV[0] = 0.0f;
            xUV[1] = 0.0f;
            GEO_vSetUVOfIndexedTriangles(p_ucElem, 0, 0, xUV);

            stDouble.xX = stHit.xX + stHit.xX;
            stDouble.xY = stHit.xY + stHit.xY;
            stDouble.xZ = stHit.xZ + stHit.xZ;
            stVertex.xX = stDouble.xX - stVertex.xX;
            stVertex.xY = stDouble.xY - stVertex.xY;
            stVertex.xZ = stDouble.xZ - stVertex.xZ;
            GEO_vSetPointOfObject(p_ucElem, &stVertex, 2);
            xUV[0] = 1.0f;
            xUV[1] = 1.0f;
            GEO_vSetUVOfIndexedTriangles(p_ucElem, 0, 2, xUV);

            stVertex.xX = xDepthY + xAxisX + stHit.xX;
            stVertex.xY = (xAxisY - xDepthX) + stHit.xY;
            stVertex.xZ = SHW_fn_vComputeZofShadowPoint(&stHit, &stNormal, xInvZ,
                                                      stVertex.xX, stVertex.xY);
            GEO_vSetPointOfObject(p_ucElem, &stVertex, 1);
            xUV[0] = 1.0f;
            xUV[1] = 0.0f;
            GEO_vSetUVOfIndexedTriangles(p_ucElem, 0, 1, xUV);

            stVertex.xX = stDouble.xX - stVertex.xX;
            stVertex.xY = stDouble.xY - stVertex.xY;
            stVertex.xZ = stDouble.xZ - stVertex.xZ;
            GEO_vSetPointOfObject(p_ucElem, &stVertex, 3);
            xUV[0] = 0.0f;
            xUV[1] = 1.0f;
            GEO_vSetUVOfIndexedTriangles(p_ucElem, 0, 3, xUV);

            GEO_vSetFaceOfIndexedTriangles(p_ucElem, 0, 0, 0, 3, 1);
            GEO_vSetIndexedUVOfFaceOfIndexedTriangles(p_ucElem, 0, 0, 0, 3, 1);
            GEO_vSetFaceOfIndexedTriangles(p_ucElem, 0, 1, 1, 3, 2);
            GEO_vSetIndexedUVOfFaceOfIndexedTriangles(p_ucElem, 0, 1, 1, 3, 2);

            p_ucElem->xNbPoints = 4;
            ((GEO_tdstElementIndexedTriangles *)p_ucElem->d_stListOfElements[0])->xNbFaces = 2;
            SHW_fn_vSentToViewPort(p_stVpt, p_stSuperObject,
                                                   (long)p_stSectorSuperObject, ulDrawMask,
                                                   p_ucElem);
            g_xIndexOfShadow++;
        }
    }
}
