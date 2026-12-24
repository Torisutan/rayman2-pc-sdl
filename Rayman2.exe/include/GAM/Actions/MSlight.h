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

void __cdecl fn_vMSLightSetRLIParameter(MS_tdxHandleToMSLight hMSLight, long lNbRLI, long lIndex1, long lIndex2, long lPercent);   /* 0x00416D70 */

#include "cpa_expt.h"
#include "SCT/Sector.h"
#include "GAM/InitEnum.h"
struct tdstEngineObject_;

extern CPA_EXPORT unsigned long fn_ulLightSizeOf();
extern CPA_EXPORT void fn_vLightAlloc(struct tdstEngineObject_ *p_stObject);
extern CPA_EXPORT MS_tdxHandleToMSLight fn_h_LightRealAlloc();
extern CPA_EXPORT void fn_vLightFree(struct tdstEngineObject_ *p_stObject);
extern CPA_EXPORT void fn_vLightInit(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);
extern CPA_EXPORT void fn_vLightDesinit(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);
extern CPA_EXPORT void fn_vLightCopyClone(struct tdstEngineObject_ * _p_stObjectDest,struct tdstEngineObject_ * _p_stObjectSrc);
/* 0x00416020 */
extern CPA_EXPORT unsigned char fn_ucMSLightGetOnOff(MS_tdxHandleToMSLight h_MSLight);

void __cdecl fn_vMSLightSetOnOff(MS_tdxHandleToMSLight h_MSLight, unsigned char bOnOff);
/* 0x00416070 */
extern CPA_EXPORT void fn_vMSCreateLightWithType(MS_tdxHandleToMSLight h_MSLight,long lTypeOfLight);

void __cdecl fn_vMSLightSetTypeOfLight(MS_tdxHandleToMSLight h_MSLight, long lTypeOfLight);

void __cdecl fn_vMSLightSetLittleAlpha(MS_tdxHandleToMSLight h_MSLight, MTH_tdxReal xAlpha);

void __cdecl fn_vMSLightSetBigAlpha(MS_tdxHandleToMSLight h_MSLight, MTH_tdxReal xAlpha);

void __cdecl fn_vMSLightSetColorRGBA(MS_tdxHandleToMSLight h_MSLight, float xR, float xG, float xB, float xA);
/* 0x004161F0 */
struct GLI_tdstLight_;
extern CPA_EXPORT struct GLI_tdstLight_ **fn_pp_stMSLightGetLight(MS_tdxHandleToMSLight h_MSLight);
extern CPA_EXPORT struct GLI_tdstLight_ *fn_p_stMSLightGetLight(MS_tdxHandleToMSLight h_MSLight);
extern CPA_EXPORT void fn_vMSLightSetLight(MS_tdxHandleToMSLight h_MSLight,struct GLI_tdstLight_ *p_stLight);

void __cdecl fn_vMSLightSetNearFar(MS_tdxHandleToMSLight h_MSLight, MTH_tdxReal xNear, MTH_tdxReal xFar);

void __cdecl fn_vMSLightSetGiroPhare(MS_tdxHandleToMSLight h_MSLight, unsigned char bOnOff, MTH_tdxReal xStep);
/* 0x00416270 */
extern CPA_EXPORT unsigned char fn_bMSLightGetGiroPhare(MS_tdxHandleToMSLight h_MSLight);
/* 0x00416290 */
extern CPA_EXPORT void fn_vMSLightSetGiroAngle(MS_tdxHandleToMSLight h_MSLight,MTH_tdxReal xAngle);

void __cdecl fn_vMSLightSetPulse(MS_tdxHandleToMSLight h_MSLight, unsigned char bOnOff, MTH_tdxReal xStep, MTH_tdxReal xMaxRange);
extern CPA_EXPORT unsigned char fn_bMSLightGetPulse(MS_tdxHandleToMSLight h_MSLight);
/* 0x00416310 */
extern CPA_EXPORT void fn_vMSLightSetOffset(MS_tdxHandleToMSLight h_MSLight,MTH_tdxReal xX,MTH_tdxReal xY,MTH_tdxReal xZ);
extern CPA_EXPORT MTH_tdxReal fn_xMSLightGetOffsetX(MS_tdxHandleToMSLight h_MSLight);
/* 0x00415FE0 */
extern CPA_EXPORT SECT_tdxHandleOfElementLstDNMLights fn_hMSLightGetLightNodeInSector(MS_tdxHandleToMSLight _hMSLight);
extern CPA_EXPORT void fn_vMSLightSetLightNodeInSector(MS_tdxHandleToMSLight _hMSLight,SECT_tdxHandleOfElementLstDNMLights _hLightNode);
/* 0x00416220 */
extern CPA_EXPORT unsigned char fn_bMSLightGetLocalLight(MS_tdxHandleToMSLight h_MSLight);
extern CPA_EXPORT void fn_vMSLightSetLocalLight(MS_tdxHandleToMSLight h_MSLight,unsigned char ucLocalLight);
extern CPA_EXPORT unsigned char fn_bMSLightGetOnlyLocalLight(MS_tdxHandleToMSLight h_MSLight);
extern CPA_EXPORT void fn_vMSLightSetOnlyLocalLight(MS_tdxHandleToMSLight h_MSLight,unsigned char ucOnlyLocalLight);
struct HIE_tdstSuperObject_;
/* 0x00416370 */
extern CPA_EXPORT MTH_tdxReal fn_xComputeAngleOfPerso(HIE_tdxHandleToSuperObject p_SuperObjPerso);

void __cdecl fn_vUpdateLight(HIE_tdxHandleToSuperObject hSupObject);
/* 0x00416940 */
extern CPA_EXPORT struct GEO_tdstGeometricObject_ *fn_pCreateSphere(MTH_tdxReal x,MTH_tdxReal y,MTH_tdxReal z,MTH_tdxReal xRadius);
extern CPA_EXPORT struct GEO_tdstGeometricObject_ *fn_pCreateCone(MTH_tdxReal x,MTH_tdxReal y,MTH_tdxReal z,MTH_tdxReal xRadius);

void fn_vLightInitValueSAI(MS_tdxHandleToMSLight _hMSLight);
void fn_vLightFreeInitValueSAI(MS_tdxHandleToMSLight _hMSLight);
/* 0x00416DB0 */
extern CPA_EXPORT struct GLI_tdstLight_ *HIE_fn_hGetSuperObjectLight(HIE_tdxHandleToSuperObject p_SuperObjPerso);

/* 0x00416D40 */
extern CPA_EXPORT unsigned char fn_ucGetNumberOfRLIFromCharacter (HIE_tdxHandleToSuperObject hSprObj, unsigned char *p_ucIndex1, unsigned char *p_ucIndex2, MTH_tdxReal *p_xPercent) ;

#endif
