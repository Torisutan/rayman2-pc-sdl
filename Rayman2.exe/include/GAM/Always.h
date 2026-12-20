#if !defined(__ALWAYS_H__)
#define __ALWAYS_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "SPO/HieHand.h"
#include "GAM/GAMLst.h"
#include "GAM/STRUCTUR/StdObjSt.h"
#include "GAM/InitEnum.h"
#include "POS/POS_types.h"

#if !defined(CPA_EXPORT)
#define CPA_EXPORT
#endif
struct tdstEngineObject_;

#if defined(__cplusplus)
extern "C"
{
#endif

typedef struct tdstAlwaysModelList_
{
	LST2_M_DynamicElementDeclaration(ALW_tdxHandleToModelList)
	tdObjectType				otObjectModelType;
	struct tdstEngineObject_	*p_stAlwaysObject;
} tdstAlwaysModelList;

typedef struct tdstAlways_
{
	unsigned long				ulMaxNumberOfAlways;
	LST2_M_DynamicAnchorDeclaration(ALW_tdxHandleToModelList) ALW_h_LstAlwaysModel;
 	HIE_tdxHandleToSuperObject	d_stAlwaysSuperObject;
	struct tdstEngineObject_	*d_stAlwaysEngineObjectInit;
	HIE_tdxHandleToSuperObject	*d_hAlwaysGenerator;
#if defined(ACTIVE_EDITOR)
	ACP_tdxBool					*d_bIsReferencedInLevel;
#endif
} tdstAlways;

void fn_vFirstInitAlwaysStructure();
void fn_vLastDesinitAlwaysStructure();

extern CPA_EXPORT	void fn_vAddAnAlwaysModel(struct tdstEngineObject_ *p_stAlwaysObject);
void fn_vKillAllAlwaysModel();
void fn_vInitAlwaysModel(enum tdeObjectTreeInit_ eObjIniType);
extern CPA_EXPORT	unsigned char fn_ucIsAnAlwaysObject(struct tdstEngineObject_ *p_stEngineObject);
extern CPA_EXPORT	unsigned char fn_ucIsAnAlwaysModel(struct tdstEngineObject_ *p_stEngineObject);

HIE_tdxHandleToSuperObject fn_p_stAllocateAlways
							(
								tdObjectType otObjectModelType,
								HIE_tdxHandleToSuperObject p_stFatherSuperObject,
								HIE_tdxHandleToSuperObject _hGenerator,
								unsigned short uwAction,
								POS_tdstCompletePosition *p_stMatrix
							);
void fn_vKillAlwaysByPersonalType(tdObjectType otPersonalType);
void fn_vKillAlways(struct tdstEngineObject_ *p_stAlwaysObject);
void fn_vKillAllAlways();

void fn_vInitMindForAlways(void);
void fn_vKillAllAlwaysInNonActiveSectors(void);

extern CPA_EXPORT unsigned char fn_ucIsAlwaysGeneratedByMe( HIE_tdxHandleToSuperObject _hAlways, HIE_tdxHandleToSuperObject _hGenerator );
extern CPA_EXPORT unsigned long fn_ulGetNumberOfAlwaysBelongingToMe(HIE_tdxHandleToSuperObject	_hGenerator);

#if !defined(U64) && !defined(NITRO)
void fn_vClearUnusedAlwaysInDemoMode();
#endif

extern tdstAlways g_stAlways;

#if defined(__cplusplus)
}
#endif

#endif
