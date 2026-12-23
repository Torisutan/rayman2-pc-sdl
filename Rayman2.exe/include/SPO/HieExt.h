#ifndef RAYMAN2_SPO_HIEEXT_H
#define RAYMAN2_SPO_HIEEXT_H

#include "HIE/HieSpObj.h"

#include "cpa_expt.h"

HIE_tdstSuperObject *HIE_fn_hCreateSuperObject(void);

void HIE_fn_vDestroySuperObject(HIE_tdstSuperObject *hOldSuperObject);

HIE_tdstSuperObject *HIE_fn_hForceGetSuperObjectNextBrother(HIE_tdstSuperObject *_hSprObj);

HIE_tdstSuperObject *HIE_fn_hForceGetSuperObjectPrevBrother(HIE_tdstSuperObject *_hSprObj);

void HIE_fn_vInvalidateAllGlobalMatrices(void);

void HIE_fn_vPushMatrix(HIE_tdstSuperObject *hSprObj);

/* 0x0045BFF0 */
extern CPA_EXPORT void HIE_fn_vPopMatrix (void);

void HIE_fn_vPushOnCameraMatrixStack(HIE_tdstSuperObject *_hSprObj);

extern CPA_EXPORT void HIE_fn_vPopOnCameraMatrixStack();

void HIE_fn_vComputeNewRelativeMatrix(HIE_tdstSuperObject *_hSprObj);

void HIE_fn_vComputeNewRelativeScaleMatrix(HIE_tdstSuperObject *_hSprObj);

void HIE_fn_vChangeFather(HIE_tdstSuperObject *_hSprObj, HIE_tdstSuperObject *_hNewFather, unsigned char _bFirstChild);

void HIE_fn_vIsolate(HIE_tdstSuperObject *_hSprObj);

void HIE_fn_vPseudoIsolate(HIE_tdstSuperObject *_hSprObj);

HIE_tdstSuperObject *HIE_fn_p_stCreateSuperObjectTab(long _lSize);

extern CPA_EXPORT struct HIE_tdstSuperObject_ * HIE_fn_hGetChildNumber(struct HIE_tdstSuperObject_ * _hParent, long _lNumber);

void HIE_fn_vInvalidateOneGlobalMatrix(HIE_tdstSuperObject *_hSprObj);

void HIE_fn_vInitGlobalMatrixFrameCounter(long lValue);

void HIE_fn_vRefreshHierarchy(HIE_tdstSuperObject *_hSprObj);

void HIE_fn_vInvalidateHierarchy(HIE_tdstSuperObject *_hSprObj);

#define HIE_M_ForEachMovingChildOf(_hSprObj,_hChild,_hNextChild,_i) \
for														\
(														\
	(_i)=0,(_hChild)=HIE_fn_hGetSuperObjectFirstChild(_hSprObj),(_hNextChild)=HIE_fn_hForceGetSuperObjectNextBrother(_hChild);		\
	HIE_fn_bIsSuperObjectValid(_hChild);									\
	(_i)++,(_hChild)=(_hNextChild),(_hNextChild)=HIE_fn_hForceGetSuperObjectNextBrother(_hChild)			\
)

#endif
