#ifndef __HIEPICK_H__
#define __HIEPICK_H__

#ifdef  __cplusplus
extern "C" {
#endif

#include "cpa_expt.h"

#define HIE_C_DepthPickingObjects 3

typedef struct HIE_tdstPickInfo_
{
  HIE_tdxHandleToSuperObject hSprObject;
  ACP_tdxHandleOfObject hGeoObject;
  GLI_tdstPickedObject stPickedObject;
} HIE_tdstPickInfo;

typedef HIE_tdstPickInfo HIE_aDEF_stTabOfPickInfo[HIE_C_DepthPickingObjects];

extern CPA_EXPORT ACP_tdxIndex HIE_bIntersectSegmentWithSuperObject(MTH3D_tdstVector *p_stVertexA,
                                                  MTH3D_tdstVector *p_stVectAB,
                                                  HIE_tdxHandleToSuperObject hSprObj,
                                                  HIE_tdstPickInfo *p_stPickInfo );

extern CPA_EXPORT ACP_tdxBool HIE_bDetectIntersectSegmentWithSuperObject ( MTH3D_tdstVector *p_stVertexA,
                                                         MTH3D_tdstVector *p_stVectAB,
                                                         HIE_tdxHandleToSuperObject hSprObj );

extern CPA_EXPORT ACP_tdxBool fn_bDetectIntersectSegmentWithBoundingSphere(GEO_tdxHandleToMatrix _p_stCurrentMatrix, MTH3D_tdstVector *_p_stVertexA,
																		   MTH3D_tdstVector *_p_stVectAB, GEO_tdxHandleToBoundingSphere	_hBoundingSphere);

extern CPA_EXPORT ACP_tdxBool HIE_bIntersectSegmentWithFirstSuperObject ( MTH3D_tdstVector *_p_stVertexA,
                                             MTH3D_tdstVector *_p_stVectAB,
                                             HIE_tdxHandleToSuperObject hSprObj,
                                             MTH3D_tdstVector *_p_stHit,
                                             MTH3D_tdstVector *_p_stNormal,
											 HIE_tdxHandleToSuperObject *_p_hSprObjHit);

/* 0x0045D150 */
extern ACP_tdxBool HIE_fn_bIsSegmentIntersectedInCameraSector(POS_tdstCompletePosition *p_stMatA,
                                                              POS_tdstCompletePosition *p_stMatB);

#ifdef  __cplusplus
}
#endif

#endif
