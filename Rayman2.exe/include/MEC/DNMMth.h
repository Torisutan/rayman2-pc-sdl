#ifndef RAYMAN2_MEC_DNMMTH_H
#define RAYMAN2_MEC_DNMMTH_H

#include "MTH/MTH_types.h"
#include "MTH/MTH3D.h"

#define MTH_M_RotationSetAxis(_p_stRotation,_p_stVector) MTH3D_M_vCopyVector(&(_p_stRotation)->m_stAxis,_p_stVector)

#define MTH_M_MoveSetAngularPosition(_p_stMove,_xAngle,_p_stAxis) {\
        MTH_M_xRotationSetAngle(&(_p_stMove)->m_stAngular,_xAngle);\
        MTH_M_RotationSetAxis(&(_p_stMove)->m_stAngular,_p_stAxis);\
}

#define MTH_M_MoveSetLinear(_p_stMove,_p_stVector) MTH3D_M_vCopyVector(&(_p_stMove)->m_stLinear,_p_stVector)

#define MTH_M_RotationCopyClone(_p_stDst,_p_stSrc) {\
    (_p_stDst)->m_xAngle = (_p_stSrc)->m_xAngle;\
    MTH3D_M_vCopyVector(&(_p_stDst)->m_stAxis,&(_p_stSrc)->m_stAxis);\
}

#define MTH_M_RotationSetNull(_p_stRotation) {\
    (_p_stRotation)->m_xAngle = MTH_C_ZERO;\
    MTH3D_M_vNullVector(&(_p_stRotation)->m_stAxis);\
}

#define MTH_M_MoveCopyClone(_p_stDst,_p_stSrc) {\
    MTH3D_M_vCopyVector(&(_p_stDst)->m_stLinear,&(_p_stSrc)->m_stLinear);\
    MTH_M_RotationCopyClone(&(_p_stDst)->m_stAngular,&(_p_stSrc)->m_stAngular);\
}

#define MTH_M_MoveSetAngularToNull(_p_stMove) MTH_M_RotationSetNull(&(_p_stMove)->m_stAngular)

#define MTH_M_MoveSetNull(_p_stMove) {\
    MTH3D_M_vNullVector(&(_p_stMove)->m_stLinear);\
    MTH_M_RotationSetNull(&(_p_stMove)->m_stAngular);\
}

/* 0x00440990 */
MTH3D_tdstVector *MTH_p_stRotationMulVector
(
	MTH_tdstRotation	*_p_stRotation,
    MTH3D_tdstVector	*_p_stSource,
    MTH3D_tdstVector	*_p_stResult
);

#endif
