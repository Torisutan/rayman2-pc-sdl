#ifndef RAYMAN2_AI_CAM_TOOL_H
#define RAYMAN2_AI_CAM_TOOL_H

#include "ACP/ACP_types.h"
#include "MTH/MTH3D.h"
#include "cpa_expt.h"

struct tdstCineinfo_;
struct CAM_tdstUpdateCamera_;
struct HIE_tdstSuperObject_;
struct tdstInternalStructurCineinfo_;

void CAM_memcpy(void *dest, void *src, long size);   /* 0x00473360 */
void CAM_fn_vSetResetInternalFlag(struct tdstCineinfo_ *_hCineInfo, unsigned short *_p_uwCurrentValue, unsigned short *_p_uwVisibilityValue, unsigned short *_p_uwWorkValue, long _lTypeOfChange, long _lChangingMode, unsigned short _uwFlag); /* 0x004733A0 */
/* 0x00473420 */
extern void			CAM_fn_vForceCameraPos(struct HIE_tdstSuperObject_ *, MTH3D_tdstVector *);
/* 0x00473480 */
extern void			CAM_fn_vForceCameraTgt(struct HIE_tdstSuperObject_ *, MTH3D_tdstVector *, MTH3D_tdstVector *);
/* 0x00473570 */
extern ACP_tdxBool					CAM_fn_bPersoIsMoving(struct CAM_tdstUpdateCamera_ *, MTH3D_tdstVector *);
/* 0x00473600 */
extern ACP_tdxBool					CAM_fn_bPersoIsTurning(struct HIE_tdstSuperObject_ *, MTH_tdxReal *);
/* 0x00473660 */
extern ACP_tdxBool					CAM_fn_bPersoOnFace(struct HIE_tdstSuperObject_ *, MTH3D_tdstVector *);
/* 0x004736B0 */
extern CPA_EXPORT struct HIE_tdstSuperObject_ *	CAM_fn_hGetFather(struct HIE_tdstSuperObject_ *);
/* 0x004736F0 */
extern void			CAM_fn_vComputeProjection(MTH3D_tdstVector *, MTH3D_tdstVector *, MTH3D_tdstVector *);
/* 0x00473790 */
extern MTH_tdxReal	CAM_fn_xComputeRotation(MTH3D_tdstVector *, MTH3D_tdstVector *, MTH3D_tdstVector *);
#if defined(OPTIMIZED_FOR_PC_FLOATS_LIKE_X87)
extern double		CAM_fn_dComputeRotation(MTH3D_tdstVector *, MTH3D_tdstVector *, MTH3D_tdstVector *);
#endif /* OPTIMIZED_FOR_PC_FLOATS_LIKE_X87 */
/* 0x004739D0 */
extern ACP_tdxBool	CAM_fn_bEqualVectorWithEpsilon(MTH3D_tdstVector	*, MTH3D_tdstVector *, MTH_tdxReal);
/* 0x00473AC0 */
extern void			CAM_fn_vComputeAnglesBetweenTwoVectors(struct tdstInternalStructurCineinfo_ *, MTH3D_tdstVector *, MTH3D_tdstVector *, MTH_tdxReal *, MTH_tdxReal *, MTH3D_tdstVector *);
/* 0x00473B10 */
extern MTH_tdxReal	CAM_fn_xSetAngleInIntervalPiPi(MTH_tdxReal);
/* 0x00473B70 */
extern MTH_tdxReal	CAM_fn_xSetAngleInInterval02Pi(MTH_tdxReal);

extern void			CAM_fn_vGetPersoSightAxis(struct CAM_tdstUpdateCamera_ *, MTH3D_tdstVector *, MTH3D_tdstVector *);
/* 0x00474270 */
extern void			CAM_fn_vInitCameraStructure(struct HIE_tdstSuperObject_ *, struct CAM_tdstUpdateCamera_ *);

extern void			CAM_fn_vSendParametersToParsing(struct CAM_tdstUpdateCamera_ *);
/* 0x00473E20 */
extern void			Cam_fn_vComputeMovingOnRail(struct CAM_tdstUpdateCamera_ *, MTH3D_tdstVector *, MTH3D_tdstVector *, MTH3D_tdstVector *, MTH_tdxReal);
/* 0x00473C60 */
extern MTH_tdxReal  Cam_fn_xComputeProjectionRail(MTH3D_tdstVector *,MTH3D_tdstVector *,MTH3D_tdstVector *);
/* 0x004746C0 */
extern void CAM_fn_vForceBestPosition(struct HIE_tdstSuperObject_ *_hCamera);

#endif
