#if !defined(__Dynam_H__)
#define __Dynam_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "acp_base.h"
#include "GAM/InitEnum.h"
#if !defined(CPA_EXPORT)
#define CPA_EXPORT
#endif
struct tdstEngineObject_;
struct DNM_tdstDynamics_;
struct DNM_stParsingDatas;
struct HIE_tdstSuperObject_;
struct MTH3D_tdstVector_;

#undef EXTERN
#undef extern
#if !defined(D_Dynam_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

#if defined(__cplusplus)
extern "C"
{
#endif

#include "MEC/dnmmecid.h"

#define C_ulMecEngDesc_DEFAULT    0x00000000
#define C_ulMecEngDesc_PATHKNOWN  0x00000001
#define C_ulMecEngDesc_DISTANTOBJ 0x00010000

struct tdstDynam_
{

	struct DNM_tdstDynamics_ *p_stDynamics;

	struct DNM_stParsingDatas *p_stParsingDatas;

	DNM_tdeMechanicsID eUsedMechanics;
};

typedef enum eDynamicSize_
{
	eDynamicSizeBase,
	eDynamicSizeAdvanced,
	eDynamicSizeComplex
} eDynamicSize;

typedef struct tdstDynam_ * MS_tdxHandleToDynam;

#define C_SectionDynamDescription               "Dynam"

#define C_EntryDynamType						"DynamicsType"
#define C_szSlideFactorX						"SlideFactorX"
#define C_szSlideFactorY						"SlideFactorY"
#define C_szSlideFactorZ						"SlideFactorZ"

#define C_szDynamicSizeBase						"Base"
#define C_szDynamicSizeAdvanced					"Advanced"
#define C_szDynamicSizeComplex					"Complex"

extern CPA_EXPORT void fn_vUpdateDynamicsMS(struct tdstEngineObject_ *p_stObject);

extern CPA_EXPORT unsigned long fn_ulDynamSizeOf();
extern CPA_EXPORT void fn_vDynamAlloc(struct tdstEngineObject_ *p_stObject);
extern CPA_EXPORT MS_tdxHandleToDynam fn_h_DynamRealAlloc();                          /* 0x00412C70 */
extern CPA_EXPORT void fn_vDynamFree(struct tdstEngineObject_ *p_stObject);
extern CPA_EXPORT void fn_vDynamInit(struct tdstEngineObject_ *p_stObject,tdeObjectTreeInit eObjectInit);
extern CPA_EXPORT void fn_vDynamDesinit(struct tdstEngineObject_ *p_stObject,enum tdeObjectTreeInit_ eObjectInit);
extern CPA_EXPORT void fn_vDynamCopyClone(struct tdstEngineObject_ * _p_stObjectDest,struct tdstEngineObject_ * _p_stObjectSrc);

extern CPA_EXPORT void fn_v_DynamicAlloc ( MS_tdxHandleToDynam h_Dynam, eDynamicSize eSize, ACP_tdxBool bCollision, ACP_tdxBool bAlways );
extern CPA_EXPORT void fn_v_DynamicFree  ( MS_tdxHandleToDynam h_Dynam );

extern CPA_EXPORT struct DNM_tdstDynamics_ *fn_p_stDynamGetDynamics(MS_tdxHandleToDynam h_Dynam);            /* 0x00419B90 */
extern CPA_EXPORT struct DNM_stParsingDatas *fn_p_stDynamGetParsingDatas(MS_tdxHandleToDynam h_Dynam);       /* 0x0042DE30 */
extern CPA_EXPORT DNM_tdeMechanicsID fn_eDynamGetUsedMechanics(MS_tdxHandleToDynam h_Dynam);

extern CPA_EXPORT ACP_tdxBool fn_b_DynamGetIfCanHangSmthgOn(MS_tdxHandleToDynam h_Dynam);
extern CPA_EXPORT ACP_tdxBool fn_b_DynamGetIfIsAMobile(MS_tdxHandleToDynam h_Dynam);
extern CPA_EXPORT unsigned char fn_uc_DynamGetObjectType(MS_tdxHandleToDynam h_Dynam);
extern CPA_EXPORT unsigned long fn_ulDynamGetMecEngDesc(MS_tdxHandleToDynam h_Dynam);

extern CPA_EXPORT void fn_vDynamSetDynamics(MS_tdxHandleToDynam h_Dynam,struct DNM_tdstDynamics_ *p_stDynam);     /* 0x0042DB20 */
extern CPA_EXPORT void fn_vDynamSetParsingDatas(MS_tdxHandleToDynam h_Dynam,struct DNM_stParsingDatas *p_stParsingDatas);
extern CPA_EXPORT void fn_vDynamSetUsedMechanics(MS_tdxHandleToDynam h_Dynam,DNM_tdeMechanicsID eUsedMechanics);

extern CPA_EXPORT void fn_vDynamSetDefaultMecEngDesc(MS_tdxHandleToDynam h_Dynam);
extern CPA_EXPORT void fn_vDynamSetPathKnown(MS_tdxHandleToDynam h_Dynam);
extern CPA_EXPORT void fn_vDynamSetPathUnknown(MS_tdxHandleToDynam h_Dynam);
extern CPA_EXPORT void fn_vDynamSetDistantObject(MS_tdxHandleToDynam h_Dynam);
extern CPA_EXPORT void fn_vDynamSetNearObject(MS_tdxHandleToDynam h_Dynam);
extern CPA_EXPORT ACP_tdxBool fn_bDynamIsPathKnown(MS_tdxHandleToDynam h_Dynam);
extern CPA_EXPORT ACP_tdxBool fn_bDynamIsObjectDistant(MS_tdxHandleToDynam h_Dynam);

extern CPA_EXPORT ACP_tdxBool fn_bDynamTakeCareOfEnvironment(MS_tdxHandleToDynam h_Dynam);
extern CPA_EXPORT void fn_vDynamSetStableEnvironment(MS_tdxHandleToDynam h_Dynam);
extern CPA_EXPORT void fn_vDynamSetDynamicsEnvironment(MS_tdxHandleToDynam h_Dynam);

extern CPA_EXPORT void fn_vInitDynamicalFunctionPointer(struct tdstDynam_ *p_stDynam);
extern CPA_EXPORT void fn_v_DynamUpdateDNMObjectTypeFromMS(struct tdstDynam_ *p_stDynam);

#ifdef BIN_SaveBin
extern CPA_EXPORT unsigned long Dynam_fn_ulWriteBinaryBloc(unsigned long _ulStructAddress, char* _p_cDestBuffer);
#endif

#ifdef BIN_LoadBin
extern CPA_EXPORT void Dynam_fn_vReadBinaryBloc(unsigned long _ulStructAddress);
#endif

extern CPA_EXPORT struct DNM_tdstDynamics_* fn_p_stDynamGetDynamicsSO (struct HIE_tdstSuperObject_ *hSupObj);   /* 0x00413110 */
ACP_tdxBool fn_bSetPositionWithoutCollideTest(struct HIE_tdstSuperObject_ *p_SuperObjPerso, struct MTH3D_tdstVector_ *p_stVertex);

#if defined(__cplusplus)
}
#endif

#endif
