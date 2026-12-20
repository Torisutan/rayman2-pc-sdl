#ifndef __POPROTO_H__
#define __POPROTO_H__

#include "PO/POHandl.h"
#include "GLI/VisuSet.h"
#include "PCS/PCS_Hdl.h"
#include "GEO/GeoObj.h"
#include "SPO/HieHand.h"
#include "MTH/MTH_flt.h"

#ifdef  __cplusplus
extern "C" {
#endif

#include "cpa_expt.h"

extern CPA_EXPORT void PO_fn_vFirstInit(void);

extern CPA_EXPORT PO_tdxHandleToPhysicalObject PO_fn_hAllocPhysicalObject(void);
extern CPA_EXPORT void PO_fn_vFreePhysicalObject(PO_tdxHandleToPhysicalObject _hPhysicalObject);

#ifndef D_THROW_VISUAL_SET
extern CPA_EXPORT GEO_tdxHandleToVisualSet PO_fn_hGetVisualSet(PO_tdxHandleToPhysicalObject _hPhysicalObject);
extern CPA_EXPORT void PO_fn_vSetVisualSet(PO_tdxHandleToPhysicalObject _hPhysicalObject
                                          ,GEO_tdxHandleToVisualSet _hNewVisualSet);
#else
#ifndef PO_fn_hGetGeometricObject
extern CPA_EXPORT ACP_tdxHandleOfObject PO_fn_hGetGeometricObject(PO_tdxHandleToPhysicalObject _hPhysicalObject);
#endif
extern CPA_EXPORT void PO_fn_vSetGeometricObject(PO_tdxHandleToPhysicalObject _hPhysicalObject
																							 ,ACP_tdxHandleOfObject _hNewGeometricObject);
#endif

extern CPA_EXPORT PCS_tdxHandleToPhysicalCollSet PO_fn_hGetCollideSet(PO_tdxHandleToPhysicalObject _hPhysicalObject);
extern CPA_EXPORT void PO_fn_vSetCollideSet(PO_tdxHandleToPhysicalObject _hPhysicalObject
                         ,PCS_tdxHandleToPhysicalCollSet _hNewCollideSet);

extern CPA_EXPORT GEO_tdxHandleToBoundingSphere PO_fn_hGetBoundingVolume(PO_tdxHandleToPhysicalObject _hPhysicalObject);
extern CPA_EXPORT void PO_fn_vSetBoundingVolume(PO_tdxHandleToPhysicalObject _hPhysicalObject,
												GEO_tdxHandleToBoundingSphere _hNewBoundingVolume);

extern CPA_EXPORT void HIE_fn_vComputeOnePoBoundingVolume(PO_tdxHandleToPhysicalObject _hPhysicalObject);

extern CPA_EXPORT unsigned char PO_ucGetNumberOfRLIFromCharacter (HIE_tdxHandleToSuperObject hSprObj, unsigned char *ucIndex1, unsigned char *ucIndex2, MTH_tdxReal *p_xPercent) ;

#ifdef  __cplusplus
}
#endif

#endif
