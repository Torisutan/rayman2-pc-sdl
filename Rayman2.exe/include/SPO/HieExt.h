#ifndef RAYMAN2_SPO_HIEEXT_H
#define RAYMAN2_SPO_HIEEXT_H

#include "HIE/HieSpObj.h"

#include "cpa_expt.h"

/* 0x0045BFF0 */
extern CPA_EXPORT void HIE_fn_vPopMatrix (void);

extern CPA_EXPORT void HIE_fn_vPopOnCameraMatrixStack();

extern CPA_EXPORT struct HIE_tdstSuperObject_ * HIE_fn_hGetChildNumber(struct HIE_tdstSuperObject_ * _hParent, long _lNumber);

#define HIE_M_ForEachMovingChildOf(_hSprObj,_hChild,_hNextChild,_i) \
for														\
(														\
	(_i)=0,(_hChild)=HIE_fn_hGetSuperObjectFirstChild(_hSprObj),(_hNextChild)=HIE_fn_hForceGetSuperObjectNextBrother(_hChild);		\
	HIE_fn_bIsSuperObjectValid(_hChild);									\
	(_i)++,(_hChild)=(_hNextChild),(_hNextChild)=HIE_fn_hForceGetSuperObjectNextBrother(_hChild)			\
)

#endif
