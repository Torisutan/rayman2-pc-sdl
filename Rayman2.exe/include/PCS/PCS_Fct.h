#ifndef __PCS_FUNCT_H__
#define __PCS_FUNCT_H__

#include "PCS/PCS_Hdl.h"
#include "HDL/HDL.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "cpa_expt.h"

extern CPA_EXPORT ACP_tdxHandleOfObject PCS_fn_hGetGeoObjOfPhysicalCollSet(
                                          unsigned char                   ucZoneType,
                                          PCS_tdxHandleToPhysicalCollSet  hPhyCollSet);

extern CPA_EXPORT void PCS_fn_vSetGeoObjOfPhysicalCollSet(
                                          unsigned char                   ucZoneType,
                                          PCS_tdxHandleToPhysicalCollSet  hPhyCollSet,
                                          ACP_tdxHandleOfObject           hGeoObj);

extern CPA_EXPORT void PCS_fn_vAddPhysicalCollSetToBoundingVolume(
                                          ACP_tdxHandleOfObject           _hBoundingVolume,
                                          PCS_tdxHandleToPhysicalCollSet  _hPhyCollSet);

#ifdef __cplusplus
};
#endif

#endif
