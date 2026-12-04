#ifndef GAM_ACTIONS_3DDATA_H
#define GAM_ACTIONS_3DDATA_H

#include "GAM/PlayAnim.h"

/* 0x00418790 */
void __cdecl fn_v3dDataSetFrameRate(MS_tdxHandleTo3dData h_3dData, unsigned char ucFrameRate);
void fn_v3dDataFactorFrameRate(MS_tdxHandleTo3dData _h3dData,unsigned long _ulFactor100);

#undef M_3dData_SAIFlags
#define M_3dData_SAIFlags	(SAI_tdeFlags)(SAI_eInitWhenPlayerDead|SAI_eInitWhenReinitTheMap|SAI_eInitWhenMapLoaded )

static __inline
tdxHandleToFamilyList fn_h3dDataGetFamily(MS_tdxHandleTo3dData h_3dData)
{
	return(h_3dData->h_Family);
}

#endif
