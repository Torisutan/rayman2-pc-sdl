#ifndef __HIEMACRO_H__
#define __HIEMACRO_H__

#ifdef  __cplusplus
extern "C" {
#endif

#include "cpa_expt.h"
#include "HIE/HieSpObj.h"
#include "HDL/HDL.h"

extern CPA_EXPORT HIE_tdxHandleToSuperObject HIE_fn_hGetElementFormFixViewport ( ACP_tdxIndex xIndex ) ;

#define HIE_fn_bIsSuperObjectValid(hSuperObject) ((hSuperObject)!=HIE_C_InvalidSuperObject)

#define HIE_fn_vSetSuperObjectObjectAndType(_hSprObj, _hObj, _lType) \
{\
  HIE_M_vSetSuperObjectMember(_hSprObj, ulTypeOfLinkedObject, _hObj ? _lType : HIE_C_ulSuperObject);\
	HIE_M_vSetSuperObjectMember(_hSprObj, hLinkedObject.p_Void, _hObj);\
}

#define HIE_fn_vInvalidateSuperObject(hSuperObject) {(*hSuperObject)=HIE_C_InvalidSuperObject;}

#define HIE_fn_hGetSuperObjectPrevBrother(_hSprObj) HIE_M_hPrevChild(_hSprObj)
#define HIE_fn_hGetSuperObjectLastChild(_hSprObj) HIE_M_hLastChild(_hSprObj)

extern CPA_EXPORT void  HIE_fn_SO_vSetSuperimposedFlag (HIE_tdxHandleToSuperObject _hSO) ;
extern CPA_EXPORT void HIE_fn_SO_vClearSuperimposedFlag(HIE_tdxHandleToSuperObject _hSO) ;
extern CPA_EXPORT void HIE_fn_SO_SwitchSuperImposedTab (long lParam) ;

extern CPA_EXPORT void HIE_fn_v_TurnSemiLookAt ( GLD_tdxHandleToViewportAttributes	hVpt, HIE_tdxHandleToSuperObject hSprObj ) ;
extern CPA_EXPORT void HIE_fn_v_TurnLookAt ( GLD_tdxHandleToViewportAttributes	hVpt, HIE_tdxHandleToSuperObject hSprObj ) ;

#ifndef D_THROW_MGT
extern CPA_EXPORT void HIE_fn_vSetMagnetModification(HIE_tdxHandleToSuperObject _hSprObj, ACP_tdxBool xModified);
extern CPA_EXPORT ACP_tdxBool HIE_fn_bGetMagnetModification(HIE_tdxHandleToSuperObject _hSprObj);
#endif

#define HIE_fn_SO_bHasZoomInsteadOfScale( _hSO ) (HIE_M_xGetSuperObjectMember( _hSO, ulFlags ) & HIE_C_Flag_ulZoomInsteadOfScale)

extern CPA_EXPORT void HIE_fn_vSetSuperObjectExcluLight(HIE_tdxHandleToSuperObject _hSprObj,unsigned char _bExcluLight);

#ifdef  __cplusplus
}
#endif

#endif
