#ifndef _COLLISIO_H_
#define _COLLISIO_H_

#if _MSC_VER >= 1000
#pragma once
#endif

#include "cpa_expt.h"
#include "MEC/DNMObsta.h"
#include "POS/POS_types.h"

#if defined(__cplusplus)
extern "C"
{
#endif

/* 0x00494290 */
extern CPA_EXPORT long COL_lHaveITakeSThgIntoTheMug (DNM_tdstMecObstacle           _p_stResultObstacle [] ,
                                                     HIE_tdxHandleToSuperObject _p_stSupObj,
	                                                 POS_tdstCompletePosition * _p_stStartPosition,
	                                                 POS_tdstCompletePosition * _p_stEndPosition);

#if defined(__cplusplus)
}
#endif

#endif
