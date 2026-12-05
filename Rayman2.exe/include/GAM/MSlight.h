#ifndef RAYMAN2_GAM_MSLIGHT_H
#define RAYMAN2_GAM_MSLIGHT_H

#if defined(D_MSLight_StructureDefine)
struct tdstMSLight_
{
    unsigned char    bLocalLight;
    unsigned char    bOnlyLocalLight;
    unsigned char    bGiroPhare;
    unsigned char    bPulsing;
    MTH3D_tdstVector stOffsetVect;
    MTH3D_tdstVector stAngle;
    MTH_tdxReal      xStepGiro;
    MTH_tdxReal      xStepPulse;
    MTH_tdxReal      xMaxRangePulse;
    MTH_tdxReal      xGiroAngle;
    struct GLI_tdstLight_ *p_stLight;
    void            *p_stVisuLight;
    void            *hLightInSector;

    unsigned char    ucNbRLIUse;
    unsigned char    ucFirstRLI;
    unsigned char    ucSecondRLI;
    MTH_tdxReal      ucBlendPercent;

};
#endif

typedef struct tdstMSLight_ * MS_tdxHandleToMSLight;

void __cdecl fn_vMSLightSetRLIParameter(void *hMSLight, long lNbRLI, long lIndex1, long lIndex2, long lPercent);   /* 0x00416D70 */

#include "cpa_expt.h"
#include "SCT/Sector.h"
/* 0x00415FE0 */
extern CPA_EXPORT SECT_tdxHandleOfElementLstDNMLights fn_hMSLightGetLightNodeInSector(MS_tdxHandleToMSLight _hMSLight);
extern CPA_EXPORT void fn_vMSLightSetLightNodeInSector(MS_tdxHandleToMSLight _hMSLight,SECT_tdxHandleOfElementLstDNMLights _hLightNode);
/* 0x00416210 */
extern CPA_EXPORT void fn_vMSLightSetLocalLight(MS_tdxHandleToMSLight h_MSLight,unsigned char ucLocalLight);
extern CPA_EXPORT void fn_vMSLightSetOnlyLocalLight(MS_tdxHandleToMSLight h_MSLight,unsigned char ucOnlyLocalLight);

#endif
