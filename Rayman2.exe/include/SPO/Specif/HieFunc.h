#ifndef __HIEFUNC_H__
#define __HIEFUNC_H__

#ifdef  __cplusplus
extern "C" {
#endif

#include "cpa_expt.h"
#include "acp_base.h"
#include "HDL/HDL.h"
#include "MTH/MTH3D.h"
#include "SPO/HieHand.h"

extern CPA_EXPORT void SPO_ReinitSuperimposedArray(void) ;

extern CPA_EXPORT HIE_tdxHandleToSuperObject HIE_fn_hGetElementFormFixViewport ( ACP_tdxIndex xIndex ) ;

extern CPA_EXPORT GEO_tdxHandleToMatrix HIE_fn_hGetSuperObjectGlobalMatrixAtT0(HIE_tdxHandleToSuperObject _hSprObj);

extern CPA_EXPORT GLI_tdxHandleToLight HIE_fn_hGetSuperObjectLight(HIE_tdxHandleToSuperObject _hSprObj);
extern CPA_EXPORT void HIE_fn_vSetSuperObjectLight(HIE_tdxHandleToSuperObject _hSprObj, GLI_tdxHandleToLight _hLight);

extern CPA_EXPORT void HIE_fn_vSetSuperObjectExcluLight(HIE_tdxHandleToSuperObject _hSprObj, unsigned char _bExcluLight);

extern CPA_EXPORT void SPO_ReinitSuperimposedArray(void);

extern CPA_EXPORT void  HIE_fn_SO_vSetSuperimposedFlag (HIE_tdxHandleToSuperObject _hSO) ;
extern CPA_EXPORT void HIE_fn_SO_vClearSuperimposedFlag(HIE_tdxHandleToSuperObject _hSO) ;

extern CPA_EXPORT void HIE_fn_v_TurnSemiLookAt ( GLD_tdxHandleToViewportAttributes	hVpt, HIE_tdxHandleToSuperObject hSprObj ) ;
extern CPA_EXPORT void HIE_fn_v_TurnLookAt ( GLD_tdxHandleToViewportAttributes	hVpt, HIE_tdxHandleToSuperObject hSprObj ) ;
extern CPA_EXPORT MTH3D_tdstVector *HIE_fn_xGetSemiLookAtVector (HIE_tdxHandleToSuperObject _hSprObj) ;

extern CPA_EXPORT void HIE_fn_vGetParallelBoxFromBoundingVolume(MTH3D_tdstVector * _p_stMaxBoxPoint,
																MTH3D_tdstVector * _p_stMinBoxpoint,
																ACP_tdxHandleOfObject _hBoundingVolume);

#ifndef D_THROW_MGT
extern CPA_EXPORT void HIE_fn_vSetMagnetModification(HIE_tdxHandleToSuperObject _hSprObj, ACP_tdxBool xModified);
extern CPA_EXPORT ACP_tdxBool HIE_fn_bGetMagnetModification(HIE_tdxHandleToSuperObject _hSprObj);
#endif

extern CPA_EXPORT void HIE_fn_SO_vSetVisible( HIE_tdxHandleToSuperObject _hSO );
extern CPA_EXPORT void HIE_fn_SO_vSetInvisible( HIE_tdxHandleToSuperObject _hSO );
extern CPA_EXPORT ACP_tdxBool HIE_fn_SO_bIsVisible( HIE_tdxHandleToSuperObject _hSO );

#ifdef  __cplusplus
}
#endif

#endif
