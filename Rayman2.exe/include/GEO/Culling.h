#ifndef __CULLING_H__
#define __CULLING_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "cpa_expt.h"
#include "GLD/GLD_Pub.h"
#include "POS.h"

#define GEO_C_lCullingOut				0x00
#define GEO_C_lCullingLeft			0x01
#define GEO_C_lCullingRight			0x02
#define GEO_C_lCullingUp				0x04
#define GEO_C_lCullingDown			0x08
#define GEO_C_lCullingNear			0x10
#define GEO_C_lCullingFar				0x20
#define GEO_C_lCullingIntersect	0x40
#define GEO_C_lCullingIn				0x7f

extern float GEO_g_xZFarTransparencyLevel;

extern CPA_EXPORT MTH_tdxReal GEO_xGetZFar( void );
extern CPA_EXPORT void        GEO_vSetZFar( MTH_tdxReal _xZ );
extern CPA_EXPORT MTH_tdxReal GEO_xGetZFarTransparencyZone( void );
extern CPA_EXPORT void        GEO_vSetZFarTransparencyZone( MTH_tdxReal _xZ );
extern CPA_EXPORT MTH_tdxReal GEO_xGetZFarTransparencyLevel( void );

extern CPA_EXPORT void GEO_fn_vComputeCameraParametersForCulling( GLD_tdstViewportAttributes *p_stVpt, MTH_tdxReal _xZFar );

extern CPA_EXPORT long GEO_lCullingSphere
(
	GLD_tdstViewportAttributes	*p_stVpt ,
	MTH3D_tdstVector			*p_stSphereCenter ,
	MTH_tdxReal					xRadius,
	POS_tdstCompletePosition	*p_stMatrix,
	long _lCullingresult
);

extern CPA_EXPORT long GEO_lCullingGlobalSphere
(
	GLD_tdstViewportAttributes	*_p_stVpt,
	MTH3D_tdstVector			*_p_stSphereCenter,
 	MTH_tdxReal					_xRadius,
	long _lCullingresult
);

extern CPA_EXPORT long GEO_lCullingBox
(
	GLD_tdstViewportAttributes	*p_stVpt,
	MTH3D_tdstVector			*p_stMin,
	MTH3D_tdstVector			*p_stMax,
	long _lCullingresult
);

extern CPA_EXPORT long GEO_lCullingSphereNoMMM
(
	GLD_tdstViewportAttributes	*p_stVpt ,
	MTH3D_tdstVector			*p_stShereCenter ,
	MTH_tdxReal					xRadius,
	POS_tdstCompletePosition	*p_stMatrix,
	long _lCullingresult
);

#ifdef __cplusplus
}
#endif

#endif
