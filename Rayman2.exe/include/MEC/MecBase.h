#ifndef _MECBASE_H_
#define _MECBASE_H_

#include "acp_base.h"
#include "MTH/MTH3D.h"
#include "POS/POS_types.h"
#include "HDL/HDL.h"

struct DNM_stParsingDatas;

struct DNM_stDynamics;
struct HIE_tdstSuperObject_;

extern MTH_tdxReal MEC_g_xClimbSpeedLimit;   /* 0x004A10D4 */

extern MTH_tdxReal MEC_g_xBaseCoeff;   /* 0x004B72C4 */
extern MTH_tdxReal MEC_g_xWalkCoeff;   /* 0x004B72C8 */

struct DNM_stDynamics *MEC_p_stDynamicsBaseMechanics   /* 0x00431AD0 */
(
	struct DNM_stDynamics *p_stDynamic,
    struct HIE_tdstSuperObject_ *hSupObj,
    struct DNM_stParsingDatas *p_stParsingDatas,
    DNM_tdxHandleToMecIdentityCard h_MecIdCard,
    MTH_tdxReal _xDT
);

void MEC_vImposeRotationMatrix
(
	struct DNM_stDynamics *p_stDynamic,
	POS_tdxHandleToPosition hRotationMatrix
);

void MEC_vImposeRotationVector
(
	struct DNM_stDynamics *p_stDynamic,
	MTH3D_tdstVector *p_stX,
	MTH3D_tdstVector *p_stY,
	MTH3D_tdstVector *p_stZ
);

void MEC_vImposeRelativeRotation
(
	struct DNM_stDynamics *p_stDynamic,
	MTH3D_tdstMatrix *p_stRotationMatrix
);

void MEC_vImposeTranslation
(
	struct DNM_stDynamics *p_stDynamic,
	MTH3D_tdstVector* p_stVector
);

void MEC_vInitTranslation
(
	struct DNM_stDynamics *p_stDynamic,
	struct HIE_tdstSuperObject_ *hSupObj,
	MTH3D_tdstVector* p_stVector
);

void MEC_fn_vImposeActorMatrix
(
	struct HIE_tdstSuperObject_ *hSupObj
);

void MEC_vTurnAroundZAxis
(
	struct DNM_stDynamics *p_stDynamic,
	MTH_tdxReal xAngle
);

void MEC_vTurnAbsolute
(
	struct DNM_stDynamics *p_stDynamic,
	MTH3D_tdstVector* p_stVector
);

void DNM_fn_vSetHangingLimit
(
	struct DNM_stDynamics *p_stDynamic,
	MTH_tdxReal xValue
);

void MEC_fn_vUpdateSpeed (struct HIE_tdstSuperObject_ *hSupObj);

INLINE
void MEC_fn_vSetClimbSpeedLimit ( MTH_tdxReal xSpeedLimit )
{
	MEC_g_xClimbSpeedLimit = xSpeedLimit;
}

#endif
