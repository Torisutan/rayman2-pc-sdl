#pragma once

#include "DNM/DNM_types.h"
#include "HIE/HIE_types.h"
#include "MTH/MTH3D.h"

#include "MEC/MecBase.h"

void __cdecl MEC_fn_vUpdateMatrix(DNM_tdstDynamics *p_stDynamic,
                                  POS_tdxHandleToPosition _hMatrix);
void __cdecl MEC_fn_vCancelTilt(DNM_tdstDynamics *p_stDynamic);

DNM_tdstDynamics * __cdecl DNM_p_stDynamicsCameraMechanics(
    DNM_tdstDynamics *_p_stDynamics,
    HIE_tdstSuperObject *_hSupObj,
    DNM_tdstParsingDatas *_p_stParsingDatas,
    void *_h_MecIdCard,
    MTH_tdxReal _xDT);

static __inline unsigned char MEC_fn_bIsPlatform(DNM_tdstDynamics *p_stDynamic)
{
    return (unsigned char)(DNM_M_hDynamicsGetPlatformSO(p_stDynamic) != NULL);
}
