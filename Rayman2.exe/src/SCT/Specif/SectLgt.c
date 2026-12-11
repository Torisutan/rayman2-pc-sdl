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

#endif /* RAYMAN2_ADVANCED_SETTINGS */
