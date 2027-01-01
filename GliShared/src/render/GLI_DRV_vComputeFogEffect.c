#include "GliDX6vf/GliDX6vf.h"
#include "GliDX6vf/GliDX6vf_State.h"
#include "GEO.h"

/* 0x10008c50 */
void __cdecl GLI_DRV_vComputeFogEffect(GLI_tdstInternalGlobalValuesFor3dEngine *p_stGlobaleMT)
{
    if (GLI_BIG_GLOBALS->xFogIsOn == 0)
        return;

    if (GLI_BIG_GLOBALS->p_stLastComputedFog != GLI_BIG_GLOBALS->p_stActiveFog) {
        GLI_UpdateFogParameters((float *)GLI_BIG_GLOBALS->p_stActiveFog);
        GLI_BIG_GLOBALS->p_stLastComputedFog = GLI_BIG_GLOBALS->p_stActiveFog;
    }

    (*MTH_g_stVectorUnit.pfn_vFogPoints)(((GEO_tdstGeometricObject *)p_stGlobaleMT->p_stObj)->xNbPoints,
                                         &p_stGlobaleMT->GLI_TurnedScaledDisplecedPoint[0].xX, GLI_g_FogOffset, GLI_g_FogSlope,
                                         GLI_g_FogEnd, (unsigned int)GLI_g_FogAlphaFar,
                                         (unsigned int *)p_stGlobaleMT->GLI_aDEF_stColorsRLIS);
}
