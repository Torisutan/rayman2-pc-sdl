#if !defined(__IaDnm_H__)
#define __IaDnm_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "SPO/HieHand.h"
#include "HDL/HDL.h"
#include "MTH/MTH_types.h"

struct DNM_stParsingDatas;

#if !defined(CPA_EXPORT)
#define CPA_EXPORT
#endif

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

typedef
	struct DNM_tdstDynamics_ *(* tdpfnDynamicFunction)
	(
		struct DNM_tdstDynamics_ *_p_stDynamics,
        HIE_tdxHandleToSuperObject _hSupObj,
        struct DNM_stParsingDatas *_p_stParsingDatas,
		DNM_tdxHandleToMecIdentityCard _h_MecIdCard,
		MTH_tdxReal _xDT
	);

#define C_NumberOfMechanics 2
EXTERN tdpfnDynamicFunction g_a_pfnDynamicFunction[C_NumberOfMechanics];

void InitArrayOfDynamicFunction(struct DNM_tdstDynamics_* (**)(struct DNM_tdstDynamics_*,HIE_tdxHandleToSuperObject,struct DNM_stParsingDatas *,DNM_tdxHandleToMecIdentityCard,MTH_tdxReal) );

DNM_tdxHandleToMecIdentityCard  fn_h_GetCurrentDNMIdCard(HIE_tdxHandleToSuperObject p_SuperObjPerso);
void fn_vTransferSpeedInformationPLA_DNM(HIE_tdxHandleToSuperObject p_stSuperObj,short sLastFrame);

char fn_cCollideWithWallFunction(HIE_tdxHandleToSuperObject hSuperObjPerso);
char fn_cCollideWithGroundFunction(HIE_tdxHandleToSuperObject hSuperObjPerso);

void fn_vMakeCharacterReact(HIE_tdxHandleToSuperObject);
void fn_vMakeCharacterThink(HIE_tdxHandleToSuperObject);
void fn_vMakeCharacterMechanicallyReact(HIE_tdxHandleToSuperObject);
extern CPA_EXPORT void fn_vAverageLinearSpeed(HIE_tdxHandleToSuperObject p_stSuperObj,unsigned char NbUsedFrames,MTH3D_tdstVector *p_result);
extern CPA_EXPORT void fn_vAveragePosition(HIE_tdxHandleToSuperObject p_stSuperObj,MTH_tdxReal xTimeWindow,MTH3D_tdstVector *p_result);
extern CPA_EXPORT void fn_vAverageSpeed(HIE_tdxHandleToSuperObject p_stSuperObj,MTH_tdxReal xTimeWindow,MTH3D_tdstVector *p_result);
extern CPA_EXPORT void fn_vLinearApprochOnPosition(HIE_tdxHandleToSuperObject p_stSuperObj,MTH_tdxReal xTimeWindow,MTH3D_tdstVector *p_result);

extern CPA_EXPORT void fn_vSuperObjectSetLastCollidedCharacter(HIE_tdxHandleToSuperObject hCharacter,
																HIE_tdxHandleToSuperObject _h_LastCollidedCharacter);
extern CPA_EXPORT HIE_tdxHandleToSuperObject fn_hSuperObjectGetLastCollidedCharacter(HIE_tdxHandleToSuperObject hCharacter);

extern CPA_EXPORT void fn_vGetScrollSpeedMatCollided(HIE_tdxHandleToSuperObject p_stSuperObj,MTH3D_tdstVector * p_stVector,unsigned long ulObstacleType);

#endif
