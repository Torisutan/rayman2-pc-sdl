#include <stddef.h>
#include "acp_base.h"
#include "MTH/MTH_flt.h"
#include "MTH/MTH_xNeg.h"

#include "AI/AI_types.h"
#include "FON/fontext.h"
#include "GAM/GAM_types.h"
#include "DNM/DNM_types.h"
#include "DNM/DNM.h"
#include "MEC/MEC.h"

#include "AI/AITools.h"
#include "PRT/PRT_types.h"

#define _WP_D_WAYPOINT_FRIEND_
#include "AI/WPWayPt.h"
#undef _WP_D_WAYPOINT_FRIEND_

#include "GAM/Actions/cineinfo.h"

/* 0x00487830 */
void WP_fnv_WayPoint_GetVertex
(
 WP_tdhWayPoint _hWayPoint,
 MTH3D_tdstVector*_pstVector
)
{
 WP_M_vWayPointGetVertex(_hWayPoint,_pstVector);
}

/* 0x00487850 */
MTH_tdxReal WP_fnx_WayPoint_GetRadius
(WP_tdhWayPoint _hWayPoint)
{
 return WP_M_xWayPointGetRadius(_hWayPoint);
}

/* 0x00487860 */
void WP_fnv_WayPoint_ComputeLocation( WP_tdhWayPoint _hWayPoint, MTH3D_tdstVector*_p_stVertex)
{
	MTH3D_tdstVector stWPVertex;
	POS_tdxHandleToPosition hGlobalMatrix;

	if (WP_M_hWayPointGetSuperObject(_hWayPoint))
	{
		WP_M_vWayPointGetVertex(_hWayPoint,&stWPVertex);
		hGlobalMatrix = HIE_fn_hGetSuperObjectGlobalMatrix (WP_M_hWayPointGetSuperObject(_hWayPoint));
		POS_fn_vMulMatrixVertex( _p_stVertex, HIE_fn_hGetSuperObjectGlobalMatrix (WP_M_hWayPointGetSuperObject(_hWayPoint)), &stWPVertex );
	}
	else
		WP_M_vWayPointGetVertex(_hWayPoint,_p_stVertex);
}
