#pragma once

#include "DNM/DNM_types.h"
#include "HIE/HIE_types.h"

struct tdstEngineObject_;
void __cdecl fn_vDynamAlloc(struct tdstEngineObject_ *p_stObject);
void __cdecl fn_vDynamCopyClone(struct tdstEngineObject_ *_p_stObjectDest,
                                    struct tdstEngineObject_ *_p_stObjectSrc);
MTH_tdxReal __cdecl fn_xComputeAngleOfPerso(HIE_tdstSuperObject *pSuperObjPerso);

DNM_tdstDynamics * __cdecl fn_p_stDynamGetDynamicsSO(HIE_tdstSuperObject *hSupObj);
/* 0x00419B90 */
void * __cdecl fn_p_stDynamGetDynamics(MS_tdxHandleToDynam h_Dynam);
