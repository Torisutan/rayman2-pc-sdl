/*
 =======================================================================================
  Name        : SectLgt.c
  Description : the scenery lit by its sector's lights (RAYMAN2_ADVANCED_SETTINGS,
                docs/PLAN.md "VKL" L1)

  A level's received light intensities (the scenery's RLI) are the sum of its sector's static
  lights flagged for the map (GLI_C_LightMap), unshadowed, by the PC light pipeline's formulas
  (measured on every level, PLAN "VKL0"). With the setting on, the sector's static draw sends
  those lights to the viewport, as its dynamic draw sends the ones flagged for the characters
  (SECT_fn_xSendStaticLightsToViewportForChar), and draws the scenery without its RLI: the same
  colours, computed every frame, so the lights the scripts change light the scenery as well.
  A light switched off (GLI_xSetLightState) is left out: the RLI holds none of the lights off
  when it was made (Learn_10), and the light pipeline itself never reads the switch, so a
  script's switch (Rhop_10) shows only here.

  SECT_fn_bIsFillLight classes a light for the ray-traced shadows (PLAN "VKL3 survey"): the
  levels' lights are placed for the look, and a group of them sits behind walls or ceilings
  of what they light. A light whose light at the scenery's points is mostly stopped by the
  world's collision geometry is a fill light, left unshadowed; every other one is shadowed.
 =======================================================================================
 */
#if defined(RAYMAN2_ADVANCED_SETTINGS)

#include "GLI/light.h"
#include "GLI/misc_trivial.h"
#include "GLI/GLI_Defn.h"
#include "GLI/GLD.h"
#include "SCT/Sector.h"
#include "SCT/SectExt.h"
#include "HIE/HIE_types.h"
#include "GLI/light_st.h"
#include "GLI/VisuSet.h"
#include "IPO/IPOStruc.h"
#include "PO/POProto.h"
#include "GEO/GEO_types.h"
#include "POS/POS_types.h"
#include <math.h>
#ifdef USE_SDL
#include <SDL3/SDL_log.h>
#endif /* USE_SDL */

extern HIE_tdstSuperObject *SECT_hFatherSector;

/* the viewport's light count (GLI/Light.c) */
extern int g_lActiveLightCount;

/* The sector's lights for the map sent to the viewport, each active for the objects drawn next
   (the character draw sets the table again: GLI_vResetTableOfActiveLightsForChar); the draw
   mask without the RLI. Returns the number of lights to pop after the draw, 0 with the setting
   off (nothing changed). */
short __cdecl SECT_fn_xSendStaticLightsToViewportForMap(void *_p_stVpt, HIE_tdstSuperObject *_hSprObjSector,
                                                        long *_p_lDrawMask)
{
	ACP_tdxIndex							xI, xNbAdded = 0;
	long									bOnOff;
	SECT_tdxHandleOfSectorObject			hSectorObject;
	SECT_tdxHandleOfElementLstStaticLights	hStaticLightsElement;
	struct GLI_tdstLight_					*hStaticLight;
	long									lIndex;

	if (GLD_PC_lGetQuality(GLD_PC_C_lQualitySceneryLights) != 1)
		return 0;

	hSectorObject = (SECT_tdxHandleOfSectorObject)HIE_fn_hGetSuperObjectObject(_hSprObjSector);

	LST2_M_StaticForEachElementOf(&hSectorObject->stListOfStaticLights, hStaticLightsElement, xI)
	{
		hStaticLight = hStaticLightsElement->hStaticLights;
		GLI_xGetLightState(hStaticLight, &bOnOff);
		if ((GLI_ucGetObjectLighted(hStaticLight) & GLI_C_LightMap) && bOnOff)
		{
			lIndex = g_lActiveLightCount;
			if (lIndex == C_lMaxLightInViewport)
				break;
			GLI_vAddLightToViewport((struct GLD_tdstViewportAttributes_ *)_p_stVpt, hStaticLight);
			GLI_vSetLightActivityForChar((int)lIndex, 1);
			xNbAdded++;
		}
	}

	*_p_lDrawMask &= ~GLI_C_lIsUseRLI;
	return xNbAdded;
}

/* The class test (PLAN "VKL3 survey"): per scenery point the light lights, its term (luminance
   of the colour times the facing and, spherical, the distance ramp, as the light pipeline's
   formulas give it), and whether a segment from the point (0.1 off its face) to the light
   (parallel: 200 against its axis) meets the world's collision geometry */
#define SECT_C_lMaxClassedLights    4096
#define SECT_C_xClassOffset         0.1f
#define SECT_C_xClassParallel       200.0f
#define SECT_C_xClassMinTerm        0.01f

typedef struct SECT_tdstLightClass_
{
	struct GLI_tdstLight_	*hLight;
	ACP_tdxBool				bFill;
} SECT_tdstLightClass;

static SECT_tdstLightClass	SECT_g_a_stLightClass[SECT_C_lMaxClassedLights];
static long					SECT_g_lNbLightClass;
static HIE_tdstSuperObject	*SECT_g_hClassFather;
static void					*SECT_g_hClassFirstSector;

static MTH_tdxReal SECT_fn_xClassTerm(struct GLI_tdstLight_ *hLight, MTH3D_tdstVector *p_stPoint, MTH3D_tdstVector *p_stNormal)
{
	MTH_tdxReal xLum = (hLight->stColor.xR + hLight->stColor.xG + hLight->stColor.xB) / 3.0f;
	MTH_tdxReal xRsq, xFar2, xNear2, xDot, xRamp;
	MTH3D_tdstVector stD;

	if (hLight->lTypeOfLight == GLI_C_lParallelLight)
	{
		xDot = hLight->stMatrix.stRotationMatrix.stCol_0.xZ * p_stNormal->xX
			 + hLight->stMatrix.stRotationMatrix.stCol_1.xZ * p_stNormal->xY
			 + hLight->stMatrix.stRotationMatrix.stCol_2.xZ * p_stNormal->xZ;
		return xDot < 0.0f ? -xLum * xDot : 0.0f;
	}
	if (hLight->lTypeOfLight != GLI_C_lSphericalLight || hLight->bIsPainting)
		return 0.0f;
	MTH3D_M_vSubVector(&stD, p_stPoint, &hLight->stMatrix.stTranslationVector);
	xRsq = stD.xX * stD.xX + stD.xY * stD.xY + stD.xZ * stD.xZ;
	xFar2 = hLight->xFar * hLight->xFar;
	xNear2 = hLight->xNear * hLight->xNear;
	if (xRsq >= xFar2 && xRsq >= xNear2)
		return 0.0f;
	xDot = p_stNormal->xX * stD.xX + p_stNormal->xY * stD.xY + p_stNormal->xZ * stD.xZ;
	if (!(xDot < 0.0f) || xRsq <= 0.0f)
		return 0.0f;
	xRamp = xRsq < xNear2 || xNear2 == xFar2 ? 1.0f : (xFar2 - xRsq) / (xFar2 - xNear2);
	return -xLum * xDot / sqrtf(xRsq) * xRamp;
}

static void SECT_fn_vClassWalk(HIE_tdstSuperObject *hSprObj, struct GLI_tdstLight_ *hLight, double *p_dSum, double *p_dStopped)
{
	for (; hSprObj != NULL; hSprObj = hSprObj->hNextBrotherDyn)
	{
		if (hSprObj->ulTypeOfLinkedObject & (HIE_C_ulIPO | HIE_C_ulIPO_Mirror))
		{
			IPO_tdstInstanciatedPhysicalObject *hIpo = (IPO_tdstInstanciatedPhysicalObject *)hSprObj->hLinkedObject.p_Void;
			POS_tdstCompletePosition *p_stMatrix = HIE_fn_hGetSuperObjectGlobalMatrix(hSprObj);
			GEO_tdstGeometricObject *p_stObject = NULL;
			MTH_tdxReal xThreshold;
			void *hVisualSet;
			long lPoint;

			if (hIpo != NULL && hIpo->hPhysicalObject != NULL && p_stMatrix != NULL
				&& (hVisualSet = PO_fn_hGetVisualSet(hIpo->hPhysicalObject)) != NULL
				&& GLI_lGetVisualSetNumbertOfLOD(hVisualSet) >= 1)
			{
				GLI_vGetVisualSetLOD(hVisualSet, 0, &xThreshold, &p_stObject);
				for (lPoint = 0; p_stObject != NULL && p_stObject->d_stListOfPointsNormals != NULL
								 && lPoint < p_stObject->xNbPoints; lPoint++)
				{
					MTH3D_tdstVector stP, stN, stA, stAB;
					MTH_tdxReal xLen, xTerm;

					POS_fn_vMulMatrixVertex(&stP, p_stMatrix, &p_stObject->d_stListOfPoints[lPoint]);
					POS_fn_vRotateVector(&stN, p_stMatrix, &p_stObject->d_stListOfPointsNormals[lPoint]);
					xLen = sqrtf(stN.xX * stN.xX + stN.xY * stN.xY + stN.xZ * stN.xZ);
					if (xLen <= 0.0f)
						continue;
					MTH3D_M_vMulScalarVector(&stN, 1.0f / xLen, &stN);
					xTerm = SECT_fn_xClassTerm(hLight, &stP, &stN);
					if (fabsf(xTerm) < SECT_C_xClassMinTerm)
						continue;
					MTH3D_M_vMulScalarVector(&stA, SECT_C_xClassOffset, &stN);
					MTH3D_M_vAddVector(&stA, &stA, &stP);
					if (hLight->lTypeOfLight == GLI_C_lParallelLight)
					{
						stAB.xX = -SECT_C_xClassParallel * hLight->stMatrix.stRotationMatrix.stCol_0.xZ;
						stAB.xY = -SECT_C_xClassParallel * hLight->stMatrix.stRotationMatrix.stCol_1.xZ;
						stAB.xZ = -SECT_C_xClassParallel * hLight->stMatrix.stRotationMatrix.stCol_2.xZ;
					}
					else
					{
						MTH3D_M_vSubVector(&stAB, &hLight->stMatrix.stTranslationVector, &stA);
						xLen = sqrtf(stAB.xX * stAB.xX + stAB.xY * stAB.xY + stAB.xZ * stAB.xZ);
						if (xLen <= 2.0f * SECT_C_xClassOffset)
							continue;
						MTH3D_M_vMulScalarVector(&stAB, (xLen - SECT_C_xClassOffset) / xLen, &stAB);
					}
					*p_dSum += fabsf(xTerm);
					if (HIE_bDetectIntersectSegmentWithSuperObject(&stA, &stAB, SECT_hFatherSector))
						*p_dStopped += fabsf(xTerm);
				}
			}
		}
		if (hSprObj->hFirstElementDyn != NULL)
			SECT_fn_vClassWalk(hSprObj->hFirstElementDyn, hLight, p_dSum, p_dStopped);
	}
}

/* 1: the light is a fill light (unshadowed): over half of its light at the scenery of the
   sectors that hold it is stopped by the world. Measured once per light and level. */
ACP_tdxBool __cdecl SECT_fn_bIsFillLight(struct GLI_tdstLight_ *hLight)
{
	HIE_tdstSuperObject						*hSector;
	SECT_tdxHandleOfSectorObject			hSectorObject;
	SECT_tdxHandleOfElementLstStaticLights	hStaticLightsElement;
	ACP_tdxIndex							xI;
	double									dSum = 0.0, dStopped = 0.0;
	long									lClass;

	if (SECT_hFatherSector == NULL)
		return 0;
	if (SECT_g_hClassFather != SECT_hFatherSector || SECT_g_hClassFirstSector != (void *)SECT_hFatherSector->hFirstElementDyn)
	{
		SECT_g_hClassFather = SECT_hFatherSector;
		SECT_g_hClassFirstSector = (void *)SECT_hFatherSector->hFirstElementDyn;
		SECT_g_lNbLightClass = 0;
	}
	for (lClass = 0; lClass < SECT_g_lNbLightClass; lClass++)
		if (SECT_g_a_stLightClass[lClass].hLight == hLight)
			return SECT_g_a_stLightClass[lClass].bFill;
	if (hLight->lTypeOfLight == GLI_C_lParallelLight || hLight->lTypeOfLight == GLI_C_lSphericalLight)
	{
		for (hSector = SECT_hFatherSector->hFirstElementDyn; hSector != NULL; hSector = hSector->hNextBrotherDyn)
		{
			hSectorObject = (SECT_tdxHandleOfSectorObject)HIE_fn_hGetSuperObjectObject(hSector);
			if (hSectorObject == NULL)
				continue;
			LST2_M_StaticForEachElementOf(&hSectorObject->stListOfStaticLights, hStaticLightsElement, xI)
			{
				if (hStaticLightsElement->hStaticLights == hLight)
				{
					SECT_fn_vClassWalk(hSector->hFirstElementDyn, hLight, &dSum, &dStopped);
					break;
				}
			}
		}
	}
	if (SECT_g_lNbLightClass == SECT_C_lMaxClassedLights)
		return dStopped > 0.5 * dSum;
	SECT_g_a_stLightClass[SECT_g_lNbLightClass].hLight = hLight;
	SECT_g_a_stLightClass[SECT_g_lNbLightClass].bFill = dStopped > 0.5 * dSum;
#ifdef USE_SDL
	if (SECT_g_a_stLightClass[SECT_g_lNbLightClass].bFill)
		SDL_Log("SCT: light %ld a fill light (%.0f %% of its light stopped)", SECT_g_lNbLightClass,
				dSum > 0.0 ? 100.0 * dStopped / dSum : 0.0);
#endif /* USE_SDL */
	return SECT_g_a_stLightClass[SECT_g_lNbLightClass++].bFill;
}

#endif /* RAYMAN2_ADVANCED_SETTINGS */
